param(
    [string]$VisualStudioInstance = 'C:\Program Files\Microsoft Visual Studio\2022\Community',
    [string]$SourceRevision = '3d0df004429e5fe2f3bd0005873721ece7c0a3ea',
    [int]$ParallelBuilds = 4,
    [switch]$PreflightOnly
)

$ErrorActionPreference = 'Stop'
$brokerRoot = $PSScriptRoot
$managerRoot = Split-Path -Parent $brokerRoot
$mayaRoot = Split-Path -Parent $managerRoot
$cacheRoot = Join-Path $brokerRoot 'build-cache'
$sourceRoot = Join-Path $cacheRoot 'stable-diffusion.cpp'
$buildRoot = Join-Path $cacheRoot 'stable-diffusion-cuda'
$outputRoot = Join-Path $brokerRoot 'bin'
$outputExe = Join-Path $outputRoot 'sd-server.exe'
$manifestPath = Join-Path $outputRoot 'sd-server.build.json'
$upstream = 'https://github.com/leejet/stable-diffusion.cpp.git'

function Invoke-Native([string]$Exe, [string[]]$Arguments, [string]$WorkingDirectory) {
    $previous = $ErrorActionPreference
    $ErrorActionPreference = 'Continue'
    try { & $Exe @Arguments 2>&1 | ForEach-Object { Write-Output $_ } }
    finally { $ErrorActionPreference = $previous }
    if ($LASTEXITCODE -ne 0) { throw ("Command failed with exit code {0}: {1}" -f $LASTEXITCODE, $Exe) }
}

if ($ParallelBuilds -lt 1 -or $ParallelBuilds -gt 8) { throw 'ParallelBuilds must be between 1 and 8.' }
if ($SourceRevision -notmatch '^[0-9a-f]{40}$') { throw 'The pinned upstream revision must be a full commit SHA.' }
if (!(Test-Path -LiteralPath (Join-Path $mayaRoot 'maya.py') -PathType Leaf)) {
    throw 'Broker must remain inside the Maya-XS WinManager repository.'
}

$git = (Get-Command git.exe -ErrorAction Stop).Source
$cmake = Get-Command cmake.exe -ErrorAction SilentlyContinue
if (!$cmake) {
    $candidate = Join-Path $VisualStudioInstance 'Common7\IDE\CommonExtensions\Microsoft\CMake\CMake\bin\cmake.exe'
    if (Test-Path -LiteralPath $candidate -PathType Leaf) { $cmake = @{ Source = $candidate } }
}
if (!$cmake) { throw 'CMake was not found. Install the Visual Studio C++ CMake tools, then retry Broker activation.' }

$nvcc = Get-Command nvcc.exe -ErrorAction SilentlyContinue
if (!$nvcc -and $env:CUDA_PATH) {
    $candidate = Join-Path $env:CUDA_PATH 'bin\nvcc.exe'
    if (Test-Path -LiteralPath $candidate -PathType Leaf) { $nvcc = @{ Source = $candidate } }
}
if (!$nvcc) { throw 'CUDA Toolkit nvcc was not found. Install a CUDA Toolkit compatible with the installed NVIDIA driver.' }
$vswhere = Join-Path $VisualStudioInstance 'Common7\IDE\CommonExtensions\Microsoft\CMake\CMake\bin\cmake.exe'
if (!(Test-Path -LiteralPath $vswhere -PathType Leaf) -and !(Test-Path -LiteralPath (Join-Path $VisualStudioInstance 'VC\Auxiliary\Build\vcvars64.bat') -PathType Leaf)) {
    throw 'The Visual Studio 2022 x64 C++ build tools were not found.'
}

$drive = [IO.DriveInfo]::new([IO.Path]::GetPathRoot($brokerRoot))
$freeGiB = [math]::Floor($drive.AvailableFreeSpace / 1GB)
if ($freeGiB -lt 50) { throw "Broker build needs at least 50 GiB free on $($drive.Name); only $freeGiB GiB is available." }
if ($PreflightOnly) {
    Write-Output "PREFLIGHT PASS | Git, CMake, CUDA nvcc and Visual Studio x64 tools found | $freeGiB GiB free on $($drive.Name) | pinned stable-diffusion.cpp $SourceRevision | CUDA SM 89 | server frontend disabled"
    exit 0
}

New-Item -ItemType Directory -Path $cacheRoot,$outputRoot -Force | Out-Null
if ((Test-Path -LiteralPath $outputExe -PathType Leaf) -and
    (Test-Path -LiteralPath $manifestPath -PathType Leaf)) {
    try {
        $manifest = Get-Content -LiteralPath $manifestPath -Raw | ConvertFrom-Json
        $outputInfo = Get-Item -LiteralPath $outputExe
        $outputHash = (Get-FileHash -LiteralPath $outputExe -Algorithm SHA256).Hash
        if ($manifest.schema -eq 1 -and
            $manifest.source_revision -eq $SourceRevision -and
            $manifest.architecture -eq 'x64' -and
            $manifest.cuda_architecture -eq '89' -and
            $manifest.frontend -eq $false -and
            $manifest.size_bytes -eq $outputInfo.Length -and
            $manifest.sha256 -eq $outputHash) {
            Write-Output "REUSE | stable-diffusion.cpp $SourceRevision | verified x64 CUDA SM 89 server | $($outputInfo.Length) bytes | $outputHash"
            exit 0
        }
    } catch {
        Write-Output 'Existing media runtime manifest could not be verified; rebuilding the pinned version.'
    }
}
if (!(Test-Path -LiteralPath $sourceRoot -PathType Container)) {
    Invoke-Native $git @('clone','--filter=blob:none','--no-checkout',$upstream,$sourceRoot) $cacheRoot
} elseif (!(Test-Path -LiteralPath (Join-Path $sourceRoot '.git') -PathType Container)) {
    throw "The media source cache exists but is not a Git checkout: $sourceRoot"
}

$remote = (& $git -C $sourceRoot remote get-url origin 2>$null).Trim()
if ($LASTEXITCODE -ne 0 -or $remote -ne $upstream) { throw 'The media source cache has an unexpected Git origin; no files were changed.' }
$dirty = & $git -C $sourceRoot status --porcelain --untracked-files=normal
if ($LASTEXITCODE -ne 0) { throw 'Could not inspect the media source checkout.' }
if ($dirty) { throw "The media source checkout has local edits. It was left unchanged: $sourceRoot" }

Invoke-Native $git @('-C',$sourceRoot,'fetch','--filter=blob:none','origin',$SourceRevision) $sourceRoot
Invoke-Native $git @('-C',$sourceRoot,'checkout','--detach',$SourceRevision) $sourceRoot
Invoke-Native $git @('-C',$sourceRoot,'submodule','update','--init','--recursive') $sourceRoot
$actual = (& $git -C $sourceRoot rev-parse HEAD).Trim()
if ($LASTEXITCODE -ne 0 -or $actual -ne $SourceRevision) { throw 'The checked-out media source does not match the pinned revision.' }

$cmakeArgs = @(
    '-S', $sourceRoot, '-B', $buildRoot, '-G', 'Visual Studio 17 2022', '-A', 'x64', '-T', 'host=x64',
    '-DSD_BUILD_EXAMPLES=ON', '-DSD_CUDA=ON', '-DSD_SERVER_BUILD_FRONTEND=OFF',
    '-DCMAKE_CUDA_ARCHITECTURES=89', "-DSD_MSVC_MP_COUNT=$ParallelBuilds", '-DCMAKE_BUILD_TYPE=Release'
)
Invoke-Native $cmake.Source $cmakeArgs $sourceRoot
Invoke-Native $cmake.Source @('--build',$buildRoot,'--config','Release','--target','sd-server','--parallel',[string]$ParallelBuilds) $sourceRoot

$built = Join-Path $buildRoot 'bin\Release\sd-server.exe'
if (!(Test-Path -LiteralPath $built -PathType Leaf)) { throw "The pinned source build did not produce sd-server.exe at $built" }
$dumpbin = Get-Command dumpbin.exe -ErrorAction SilentlyContinue
if ($dumpbin) {
    $machine = & $dumpbin.Source /headers $built 2>&1 | Select-String -SimpleMatch '8664 machine (x64)'
    if (!$machine) { throw 'The media server build is not x64.' }
}

if (Test-Path -LiteralPath $outputExe -PathType Leaf) {
    $backupRoot = Join-Path $managerRoot 'audit-backups'
    if (!(Test-Path -LiteralPath $backupRoot -PathType Container)) { throw "Verified backup root is missing: $backupRoot" }
    $stamp = (Get-Date).ToUniversalTime().ToString('yyyyMMdd-HHmmss-fff') + '-' + [guid]::NewGuid().ToString('N').Substring(0,6)
    $backup = Join-Path $backupRoot ('sd-server-' + $stamp + '.exe')
    if (Test-Path -LiteralPath $backup) { throw "Backup already exists: $backup" }
    [IO.File]::Copy($outputExe,$backup,$false)
    if ((Get-FileHash -LiteralPath $outputExe -Algorithm SHA256).Hash -ne (Get-FileHash -LiteralPath $backup -Algorithm SHA256).Hash) {
        throw 'The existing media server backup did not verify; the active binary was not replaced.'
    }
    Write-Output "Verified previous media server backup: $backup"
}

$tempExe = Join-Path $outputRoot ('sd-server-' + [guid]::NewGuid().ToString('N') + '.tmp')
[IO.File]::Copy($built,$tempExe,$false)
if ((Get-FileHash -LiteralPath $built -Algorithm SHA256).Hash -ne (Get-FileHash -LiteralPath $tempExe -Algorithm SHA256).Hash) {
    throw 'The newly built media server failed its copy verification.'
}
if (Test-Path -LiteralPath $outputExe -PathType Leaf) { [IO.File]::Replace($tempExe,$outputExe,$null) }
else { [IO.File]::Move($tempExe,$outputExe) }

$info = Get-Item -LiteralPath $outputExe
$outputHash = (Get-FileHash -LiteralPath $outputExe -Algorithm SHA256).Hash
$manifest = [ordered]@{
    schema = 1
    source_revision = $actual
    architecture = 'x64'
    cuda_architecture = '89'
    frontend = $false
    size_bytes = $info.Length
    sha256 = $outputHash
}
$manifestTemp = Join-Path $outputRoot ('sd-server-build-' + [guid]::NewGuid().ToString('N') + '.tmp')
[IO.File]::WriteAllText($manifestTemp, ($manifest | ConvertTo-Json -Depth 4) + [Environment]::NewLine, [Text.UTF8Encoding]::new($false))
if (Test-Path -LiteralPath $manifestPath -PathType Leaf) {
    $backupRoot = Join-Path $managerRoot 'audit-backups'
    if (!(Test-Path -LiteralPath $backupRoot -PathType Container)) { throw "Verified backup root is missing: $backupRoot" }
    $stamp = (Get-Date).ToUniversalTime().ToString('yyyyMMdd-HHmmss-fff') + '-' + [guid]::NewGuid().ToString('N').Substring(0,6)
    $backup = Join-Path $backupRoot ('sd-server-manifest-' + $stamp + '.json')
    if (Test-Path -LiteralPath $backup) { throw "Backup already exists: $backup" }
    [IO.File]::Copy($manifestPath,$backup,$false)
    if ((Get-FileHash -LiteralPath $manifestPath -Algorithm SHA256).Hash -ne (Get-FileHash -LiteralPath $backup -Algorithm SHA256).Hash) {
        throw 'The existing media runtime manifest backup did not verify.'
    }
    [IO.File]::Replace($manifestTemp,$manifestPath,$null)
} else {
    [IO.File]::Move($manifestTemp,$manifestPath)
}
Write-Output "stable-diffusion.cpp $actual | CUDA SM 89 | frontend OFF | $($info.Length) bytes | $outputHash"
