param(
    [string]$VisualStudioInstance = 'C:\Program Files\Microsoft Visual Studio\2022\Community',
    [string]$SourceRevision = '3d0df004429e5fe2f3bd0005873721ece7c0a3ea',
    [int]$ParallelBuilds = 4,
    [string]$DataRoot = '',
    [switch]$PreflightOnly
)

$ErrorActionPreference = 'Stop'
$brokerRoot = $PSScriptRoot
$managerRoot = Split-Path -Parent $brokerRoot
$managerRoot = [IO.Path]::GetFullPath($managerRoot)
function Test-SameOrUnderRoot([string]$Path, [string]$Root) {
    $trimChars = [char[]]@([IO.Path]::DirectorySeparatorChar, [IO.Path]::AltDirectorySeparatorChar)
    $candidate = [IO.Path]::GetFullPath($Path).TrimEnd($trimChars)
    $prefix = [IO.Path]::GetFullPath($Root).TrimEnd($trimChars)
    $comparison = [StringComparison]::OrdinalIgnoreCase
    return $candidate.Equals($prefix, $comparison) -or $candidate.StartsWith($prefix + [IO.Path]::DirectorySeparatorChar, $comparison)
}
$programFiles = [Environment]::GetFolderPath('ProgramFiles')
$programFilesX86 = [Environment]::GetFolderPath('ProgramFilesX86')
$protectedInstall = ($programFiles -and (Test-SameOrUnderRoot $managerRoot $programFiles)) -or
    ($programFilesX86 -and (Test-SameOrUnderRoot $managerRoot $programFilesX86))
$expectedDataRoot = if ($protectedInstall) {
    Join-Path $managerRoot 'UserData'
} else {
    $managerRoot
}
if ([string]::IsNullOrWhiteSpace($expectedDataRoot)) { throw 'Windows did not provide a valid Maya Broker data folder.' }
$dataRoot = if ([string]::IsNullOrWhiteSpace($DataRoot)) { $expectedDataRoot } else { [IO.Path]::GetFullPath($DataRoot) }
if (-not $dataRoot.Equals([IO.Path]::GetFullPath($expectedDataRoot), [StringComparison]::OrdinalIgnoreCase)) {
    throw "Broker data output must use the installation's approved writable root: $expectedDataRoot"
}
$mayaRoot = Split-Path -Parent $managerRoot
 . (Join-Path $managerRoot 'tools\build-storage.ps1')
$cacheRoot = Join-Path (Get-MayaBuildStorageRoot $managerRoot) 'Broker\build-cache'
$sourceRoot = Join-Path $cacheRoot 'stable-diffusion.cpp'
$buildTempRoot = Join-Path $cacheRoot 'msbuild-temp'
$buildRoot = $null
$outputRoot = Join-Path $dataRoot 'builds\Broker\bin'
$outputExe = Join-Path $outputRoot 'sd-server.exe'
$manifestPath = Join-Path $outputRoot 'sd-server.build.json'
$upstream = 'https://github.com/leejet/stable-diffusion.cpp.git'

# nvcc's architecture query can fail in the host's default TEMP directory.
# Keep its temporary files inside the Manager build tree, including preflight.
New-Item -ItemType Directory -Path $cacheRoot, $buildTempRoot -Force | Out-Null
$env:TEMP = $buildTempRoot
$env:TMP = $buildTempRoot

function Get-FileSha256([string]$Path) {
    $stream = [IO.File]::OpenRead($Path)
    $algorithm = [Security.Cryptography.SHA256]::Create()
    try { return [BitConverter]::ToString($algorithm.ComputeHash($stream)).Replace('-', '') }
    finally { $algorithm.Dispose(); $stream.Dispose() }
}

if (-not ('MayaWinManagerNativeFileOps' -as [type])) {
    Add-Type -TypeDefinition @'
using System.Runtime.InteropServices;
public static class MayaWinManagerNativeFileOps {
    [DllImport("kernel32.dll", CharSet = CharSet.Unicode, ExactSpelling = true, SetLastError = true)]
    public static extern bool MoveFileExW(string source, string destination, uint flags);
}
'@
}

function Move-VerifiedReplace([string]$Source, [string]$Destination) {
    $flags = [uint32](0x1 -bor 0x8) # MOVEFILE_REPLACE_EXISTING | MOVEFILE_WRITE_THROUGH
    if (-not [MayaWinManagerNativeFileOps]::MoveFileExW($Source, $Destination, $flags)) {
        $code = [Runtime.InteropServices.Marshal]::GetLastWin32Error()
        throw "Atomic file replacement failed (Win32 error $code): $Destination"
    }
}

function Invoke-Native([string]$Exe, [string[]]$Arguments, [string]$WorkingDirectory) {
    $previous = $ErrorActionPreference
    $ErrorActionPreference = 'Continue'
    try { & $Exe @Arguments 2>&1 | ForEach-Object { Write-Output $_ } }
    finally { $ErrorActionPreference = $previous }
    if ($LASTEXITCODE -ne 0) { throw ("Command failed with exit code {0}: {1}" -f $LASTEXITCODE, $Exe) }
}

$signingCertificate = Get-ChildItem Cert:\CurrentUser\My | Where-Object {
    $eku = $_.Extensions | Where-Object { $_.Oid.Value -eq '2.5.29.37' } | Select-Object -First 1
    $_.Subject -eq 'CN=Maya Win-Manager Local Publisher' -and $_.HasPrivateKey -and
        $_.NotAfter -gt (Get-Date) -and $eku -and
        @($eku.EnhancedKeyUsages | Where-Object Value -eq '1.3.6.1.5.5.7.3.3').Count -gt 0
} | Sort-Object NotAfter -Descending | Select-Object -First 1
if (!$signingCertificate) { throw 'A local Maya code-signing certificate with a private key is required for the media runtime.' }
if (!(Get-ChildItem Cert:\CurrentUser\Root | Where-Object Thumbprint -eq $signingCertificate.Thumbprint) -or
    !(Get-ChildItem Cert:\CurrentUser\TrustedPublisher | Where-Object Thumbprint -eq $signingCertificate.Thumbprint)) {
    throw 'The local Maya signing certificate must be trusted in CurrentUser Root and TrustedPublisher.'
}
$signTool = Get-Command signtool.exe -ErrorAction SilentlyContinue | Select-Object -ExpandProperty Source -First 1
if (!$signTool) {
    $signTool = Get-ChildItem -LiteralPath (Join-Path ([Environment]::GetFolderPath('ProgramFilesX86')) 'Windows Kits\10\bin') -Filter signtool.exe -File -Recurse -ErrorAction SilentlyContinue |
        Where-Object { $_.DirectoryName -match '\\x64$' } | Sort-Object FullName -Descending |
        Select-Object -ExpandProperty FullName -First 1
}
if (!$signTool) { throw 'SignTool was not found. Install the Windows SDK code-signing tools.' }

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

$nvcc = $null
if ($env:CUDA_PATH) {
    $candidate = Join-Path $env:CUDA_PATH 'bin\nvcc.exe'
    if (Test-Path -LiteralPath $candidate -PathType Leaf) { $nvcc = @{ Source = $candidate } }
}
if (!$nvcc) { $nvcc = Get-Command nvcc.exe -ErrorAction SilentlyContinue }
if (!$nvcc) { throw 'CUDA Toolkit nvcc was not found. Install a CUDA Toolkit compatible with the installed NVIDIA driver.' }
$cudaRoot = Split-Path -Parent (Split-Path -Parent $nvcc.Source)
$cudaVersionOutput = & $nvcc.Source --version 2>&1 | Out-String
if ($LASTEXITCODE -ne 0) { throw 'Could not determine the selected CUDA Toolkit version.' }
$cudaVersionMatch = [regex]::Match($cudaVersionOutput, 'release\s+(\d+\.\d+)')
if (!$cudaVersionMatch.Success) { throw 'The selected CUDA Toolkit did not report a recognizable version.' }
$cudaVersion = $cudaVersionMatch.Groups[1].Value
$nvidiaSmi = Get-Command nvidia-smi.exe -ErrorAction SilentlyContinue
if (!$nvidiaSmi) {
    $candidate = Join-Path $programFiles 'NVIDIA Corporation\NVSMI\nvidia-smi.exe'
    if (Test-Path -LiteralPath $candidate -PathType Leaf) { $nvidiaSmi = @{ Source = $candidate } }
}
if (!$nvidiaSmi) { throw 'nvidia-smi was not found. Install a supported NVIDIA driver before building the CUDA media backend.' }

function Convert-ComputeCapabilityToCudaArchitecture([string]$Capability) {
    if ($Capability -notmatch '^(\d+)\.(\d+)$') { throw "NVIDIA reported an invalid compute capability: $Capability" }
    $major = [int]$Matches[1]
    $minor = [int]$Matches[2]
    if ($minor -gt 9) { throw "NVIDIA reported an unsupported compute capability format: $Capability" }
    return [string]($major * 10 + $minor)
}
if ((Convert-ComputeCapabilityToCudaArchitecture '8.9') -ne '89' -or
    (Convert-ComputeCapabilityToCudaArchitecture '12.1') -ne '121') {
    throw 'The CUDA architecture conversion self-check failed.'
}
$reportedCapabilities = @(& $nvidiaSmi.Source --query-gpu=compute_cap --format=csv,noheader 2>$null)
if ($LASTEXITCODE -ne 0) { throw 'Could not query NVIDIA GPU compute capabilities with nvidia-smi.' }
$reportedArchitectures = foreach ($capability in $reportedCapabilities) {
    $capability = ([string]$capability).Trim()
    if ($capability) { Convert-ComputeCapabilityToCudaArchitecture $capability }
}
$cudaArchitectures = @($reportedArchitectures | Sort-Object -Unique)
if ($cudaArchitectures.Count -eq 0) { throw 'No NVIDIA GPU compute capability was reported; the CUDA media backend cannot be configured.' }
$supportedArchitectureOutput = & $nvcc.Source --list-gpu-arch 2>&1 | Out-String
$supportedArchitectureExitCode = $LASTEXITCODE
if ($supportedArchitectureExitCode -ne 0) {
    $diagnostic = $supportedArchitectureOutput.Trim()
    if (!$diagnostic) { $diagnostic = '(no output)' }
    if ($diagnostic.Length -gt 1200) { $diagnostic = $diagnostic.Substring(0, 1200) }
    throw "nvcc --list-gpu-arch failed with exit code $supportedArchitectureExitCode using '$($nvcc.Source)': $diagnostic"
}
$supportedArchitectures = @([regex]::Matches($supportedArchitectureOutput, 'compute_(\d+)') | ForEach-Object { $_.Groups[1].Value } | Sort-Object -Unique)
$unsupportedArchitectures = @($cudaArchitectures | Where-Object { $_ -notin $supportedArchitectures })
if ($unsupportedArchitectures.Count -gt 0) {
    throw "CUDA Toolkit $cudaVersion does not support detected GPU architecture(s) SM $($unsupportedArchitectures -join ', '). Install a Toolkit version that lists them with nvcc --list-gpu-arch."
}
$cudaArchitectureKey = $cudaArchitectures -join ';'
$cudaArchitectureLabel = $cudaArchitectures -join ', '
# CMake caches contain absolute paths. Use a fresh cache when storage moves.
$sha = [Security.Cryptography.SHA256]::Create()
try { $cacheKey = [BitConverter]::ToString($sha.ComputeHash([Text.Encoding]::UTF8.GetBytes($cacheRoot.ToLowerInvariant()))).Replace('-', '').Substring(0, 10).ToLowerInvariant() }
finally { $sha.Dispose() }
$buildRoot = Join-Path $cacheRoot ("stable-diffusion-cuda-$cudaVersion-sm-" + ($cudaArchitectures -join '-') + '-' + $cacheKey)
$vswhere = Join-Path $VisualStudioInstance 'Common7\IDE\CommonExtensions\Microsoft\CMake\CMake\bin\cmake.exe'
if (!(Test-Path -LiteralPath $vswhere -PathType Leaf) -and !(Test-Path -LiteralPath (Join-Path $VisualStudioInstance 'VC\Auxiliary\Build\vcvars64.bat') -PathType Leaf)) {
    throw 'The Visual Studio 2022 x64 C++ build tools were not found.'
}

$drive = [IO.DriveInfo]::new([IO.Path]::GetPathRoot($dataRoot))
$freeGiB = [math]::Floor($drive.AvailableFreeSpace / 1GB)
if ($freeGiB -lt 50) { throw "Broker build needs at least 50 GiB free on $($drive.Name); only $freeGiB GiB is available." }
if ($PreflightOnly) {
    Write-Output "PREFLIGHT PASS | Git, CMake, CUDA $cudaVersion nvcc and Visual Studio x64 tools found | $freeGiB GiB free on $($drive.Name) | pinned stable-diffusion.cpp $SourceRevision | NVIDIA GPU CUDA SM $cudaArchitectureLabel | server frontend disabled"
    exit 0
}

New-Item -ItemType Directory -Path $cacheRoot,$outputRoot,$buildTempRoot -Force | Out-Null
if ((Test-Path -LiteralPath $outputExe -PathType Leaf) -and
    (Test-Path -LiteralPath $manifestPath -PathType Leaf)) {
    try {
        $manifest = Get-Content -LiteralPath $manifestPath -Raw | ConvertFrom-Json
        $outputInfo = Get-Item -LiteralPath $outputExe
        $outputHash = Get-FileSha256 $outputExe
        if ($manifest.schema -eq 2 -and
            $manifest.source_revision -eq $SourceRevision -and
            $manifest.architecture -eq 'x64' -and
            (($manifest.cuda_architectures -join ';') -eq $cudaArchitectureKey) -and
            $manifest.frontend -eq $false -and
            $manifest.size_bytes -eq $outputInfo.Length -and
            $manifest.sha256 -eq $outputHash -and
            (Get-AuthenticodeSignature -LiteralPath $outputExe).Status -eq 'Valid' -and
            (Get-AuthenticodeSignature -LiteralPath $outputExe).SignerCertificate.Thumbprint -eq $signingCertificate.Thumbprint) {
            Write-Output "REUSE | stable-diffusion.cpp $SourceRevision | verified x64 CUDA SM $cudaArchitectureLabel server | $($outputInfo.Length) bytes | $outputHash"
            exit 0
        }
    } catch {
        Write-Output ('Existing media runtime manifest could not be verified; rebuilding the pinned version. Details: ' + $_.Exception.Message)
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
$checkoutItems = @(Get-ChildItem -LiteralPath $sourceRoot -Force | Where-Object { $_.Name -ne '.git' })
$unpopulatedClone = $dirty -and $checkoutItems.Count -eq 0 -and
    @($dirty | Where-Object { -not $_.StartsWith('D  ') }).Count -eq 0
if ($dirty -and -not $unpopulatedClone) {
    throw "The media source checkout has local edits. It was left unchanged: $sourceRoot"
}
if ($unpopulatedClone) {
    Write-Output 'Found a clean, newly cloned --no-checkout source cache; checking out the pinned revision.'
}

Invoke-Native $git @('-C',$sourceRoot,'fetch','--filter=blob:none','origin',$SourceRevision) $sourceRoot
Invoke-Native $git @('-C',$sourceRoot,'checkout','--detach',$SourceRevision) $sourceRoot
Invoke-Native $git @('-C',$sourceRoot,'submodule','update','--init','--recursive') $sourceRoot
$actual = (& $git -C $sourceRoot rev-parse HEAD).Trim()
if ($LASTEXITCODE -ne 0 -or $actual -ne $SourceRevision) { throw 'The checked-out media source does not match the pinned revision.' }
$dirty = & $git -C $sourceRoot status --porcelain --untracked-files=normal
if ($LASTEXITCODE -ne 0 -or $dirty) { throw 'The pinned media source checkout is not clean after checkout and submodule initialization.' }

$cmakeArgs = @(
    '-S', $sourceRoot, '-B', $buildRoot, '-G', 'Visual Studio 17 2022', '-A', 'x64', '-T', 'host=x64',
    '-DSD_BUILD_EXAMPLES=ON', '-DSD_CUDA=ON', '-DSD_SERVER_BUILD_FRONTEND=OFF',
    '-DSD_WEBP=ON', '-DSD_WEBM=ON',
    "-DCMAKE_CUDA_ARCHITECTURES=$cudaArchitectureKey", "-DCMAKE_CUDA_COMPILER=$($nvcc.Source)", "-DCUDAToolkit_ROOT=$cudaRoot",
    "-DSD_MSVC_MP_COUNT=$ParallelBuilds", '-DCMAKE_BUILD_TYPE=Release'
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
    $backupRoot = Join-Path $dataRoot 'audit-backups'
    New-Item -ItemType Directory -Path $backupRoot -Force | Out-Null
    $stamp = (Get-Date).ToUniversalTime().ToString('yyyyMMdd-HHmmss-fff') + '-' + [guid]::NewGuid().ToString('N').Substring(0,6)
    $backup = Join-Path $backupRoot ('sd-server-' + $stamp + '.exe')
    if (Test-Path -LiteralPath $backup) { throw "Backup already exists: $backup" }
    [IO.File]::Copy($outputExe,$backup,$false)
    if ((Get-FileSha256 $outputExe) -ne (Get-FileSha256 $backup)) {
        throw 'The existing media server backup did not verify; the active binary was not replaced.'
    }
    Write-Output "Verified previous media server backup: $backup"
}

$tempExe = Join-Path $outputRoot ('sd-server-' + [guid]::NewGuid().ToString('N') + '.exe')
[IO.File]::Copy($built,$tempExe,$false)
if ((Get-FileSha256 $built) -ne (Get-FileSha256 $tempExe)) {
    throw 'The newly built media server failed its copy verification.'
}
$sign = Start-Process -FilePath $signTool -ArgumentList @('sign','/fd','SHA256','/sha1',$signingCertificate.Thumbprint,('"' + $tempExe + '"')) -WindowStyle Hidden -PassThru -Wait
$signature = Get-AuthenticodeSignature -LiteralPath $tempExe
if ($sign.ExitCode -ne 0 -or $signature.Status -ne 'Valid' -or
    $signature.SignerCertificate.Thumbprint -ne $signingCertificate.Thumbprint) {
    throw 'The new media server did not receive the expected trusted local signature.'
}
if (Test-Path -LiteralPath $outputExe -PathType Leaf) { Move-VerifiedReplace $tempExe $outputExe }
else { [IO.File]::Move($tempExe,$outputExe) }

$info = Get-Item -LiteralPath $outputExe
$outputHash = Get-FileSha256 $outputExe
$manifest = [ordered]@{
    schema = 2
    source_revision = $actual
    architecture = 'x64'
    cuda_architectures = @($cudaArchitectures)
    frontend = $false
    size_bytes = $info.Length
    sha256 = $outputHash
}
$manifestTemp = Join-Path $outputRoot ('sd-server-build-' + [guid]::NewGuid().ToString('N') + '.tmp')
[IO.File]::WriteAllText($manifestTemp, ($manifest | ConvertTo-Json -Depth 4) + [Environment]::NewLine, [Text.UTF8Encoding]::new($false))
if (Test-Path -LiteralPath $manifestPath -PathType Leaf) {
    $backupRoot = Join-Path $dataRoot 'audit-backups'
    New-Item -ItemType Directory -Path $backupRoot -Force | Out-Null
    $stamp = (Get-Date).ToUniversalTime().ToString('yyyyMMdd-HHmmss-fff') + '-' + [guid]::NewGuid().ToString('N').Substring(0,6)
    $backup = Join-Path $backupRoot ('sd-server-manifest-' + $stamp + '.json')
    if (Test-Path -LiteralPath $backup) { throw "Backup already exists: $backup" }
    [IO.File]::Copy($manifestPath,$backup,$false)
    if ((Get-FileSha256 $manifestPath) -ne (Get-FileSha256 $backup)) {
        throw 'The existing media runtime manifest backup did not verify.'
    }
    Move-VerifiedReplace $manifestTemp $manifestPath
} else {
    [IO.File]::Move($manifestTemp,$manifestPath)
}
Write-Output "stable-diffusion.cpp $actual | CUDA SM $cudaArchitectureLabel | frontend OFF | $($info.Length) bytes | $outputHash"
