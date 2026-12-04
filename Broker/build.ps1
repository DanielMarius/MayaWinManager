param(
    [string]$VcVars64Path = 'C:\Program Files\Microsoft Visual Studio\2022\Community\VC\Auxiliary\Build\vcvars64.bat',
    [string]$OutputRoot = '',
    [switch]$CandidateOnly
)

$ErrorActionPreference = 'Stop'

function Get-Sha256Hex([string]$Path) {
    $sha = [Security.Cryptography.SHA256]::Create()
    try {
        $stream = [IO.File]::OpenRead($Path)
        try { return [BitConverter]::ToString($sha.ComputeHash($stream)).Replace('-', '') }
        finally { $stream.Dispose() }
    }
    finally { $sha.Dispose() }
}

$brokerRoot = $PSScriptRoot
$managerRoot = Split-Path -Parent $brokerRoot
$buildsRoot = [IO.Path]::GetFullPath((Join-Path $managerRoot 'builds')).TrimEnd([IO.Path]::DirectorySeparatorChar)
$buildRoot = if ([string]::IsNullOrWhiteSpace($OutputRoot)) {
    Join-Path $buildsRoot 'Broker'
} else {
    $requestedRoot = if ([IO.Path]::IsPathRooted($OutputRoot)) { $OutputRoot } else { Join-Path $managerRoot $OutputRoot }
    [IO.Path]::GetFullPath($requestedRoot)
}
$buildRoot = [IO.Path]::GetFullPath($buildRoot)
$buildsPrefix = $buildsRoot + [IO.Path]::DirectorySeparatorChar
if (-not ($buildRoot.Equals($buildsRoot, [StringComparison]::OrdinalIgnoreCase) -or
          $buildRoot.StartsWith($buildsPrefix, [StringComparison]::OrdinalIgnoreCase))) {
    throw "Broker build output must stay under Win-Manager builds/: $buildRoot"
}
$stamp = (Get-Date).ToUniversalTime().ToString('yyyyMMdd-HHmmss-fff') + '-' + [guid]::NewGuid().ToString('N').Substring(0,6)
$outputRoot = if ($CandidateOnly) { Join-Path $buildRoot ('candidate-' + $stamp) } else { $buildRoot }
$objectRoot = Join-Path $outputRoot 'obj'
$executable = Join-Path $outputRoot 'MayaBroker.exe'

if (!(Test-Path -LiteralPath $VcVars64Path -PathType Leaf)) { throw "Visual Studio x64 setup not found: $VcVars64Path" }
if (!(Test-Path -LiteralPath (Join-Path $managerRoot 'src\third_party\nlohmann\json.hpp') -PathType Leaf)) {
    throw 'Win-Manager JSON dependency is missing.'
}

New-Item -ItemType Directory -Path $objectRoot -Force | Out-Null
$backup = $null
if (!$CandidateOnly -and (Test-Path -LiteralPath $executable -PathType Leaf)) {
    $backupRoot = Join-Path $managerRoot 'audit-backups'
    if (!(Test-Path -LiteralPath $backupRoot -PathType Container)) { throw "Backup root is missing: $backupRoot" }
    $backup = Join-Path $backupRoot ('MayaBroker-build-' + $stamp + '.exe')
    if (Test-Path -LiteralPath $backup) { throw "Backup already exists: $backup" }
    [IO.File]::Copy($executable, $backup, $false)
    if ((Get-Sha256Hex $executable) -ne (Get-Sha256Hex $backup)) { throw 'Broker executable backup verification failed.' }
    Write-Output "Verified executable backup: $backup"
}

$commandPath = Join-Path $outputRoot ('compile-' + $stamp + '.cmd')
$stdout = Join-Path $outputRoot ('compile-' + $stamp + '.stdout.log')
$stderr = Join-Path $outputRoot ('compile-' + $stamp + '.stderr.log')
$command = @"
@echo off
set "TMP=$objectRoot"
set "TEMP=$objectRoot"
call "$VcVars64Path" >nul
if errorlevel 1 exit /b 1
cd /d "$managerRoot"
cl /nologo /std:c++17 /utf-8 /EHsc /O2 /MT /W3 /DUNICODE /D_UNICODE /DNOMINMAX /Fo"$objectRoot\\" Broker\src\main.cpp src\runtime.cpp /Fe"$executable" /link winhttp.lib advapi32.lib crypt32.lib ole32.lib oleaut32.lib shell32.lib ws2_32.lib bcrypt.lib wbemuuid.lib iphlpapi.lib
if errorlevel 1 exit /b 1
dumpbin /headers "$executable" | findstr /c:"8664 machine (x64)" >nul
if errorlevel 1 (echo MayaBroker.exe is not x64.& exit /b 1)
dumpbin /dependents "$executable" | findstr /i /c:"WebView2" /c:"msedgewebview2" /c:"chrome" /c:"cef" /c:"mshtml" /c:"ieframe" /c:"shdocvw" /c:"ieproxy" >nul
if not errorlevel 1 (echo MayaBroker.exe imports a browser runtime.& exit /b 1)
echo PE checks passed: x64 native executable, no browser-runtime imports.
"@
[IO.File]::WriteAllText($commandPath, $command, [Text.Encoding]::ASCII)
$process = Start-Process -FilePath $env:ComSpec -ArgumentList @('/d','/c',('"' + $commandPath + '"')) `
    -WindowStyle Hidden -PassThru -Wait -RedirectStandardOutput $stdout -RedirectStandardError $stderr
Get-Content -LiteralPath $stdout
Get-Content -LiteralPath $stderr
if ($process.ExitCode -ne 0) { throw "Maya Broker build/check failed. Logs retained under $buildRoot" }

$info = Get-Item -LiteralPath $executable
if ($CandidateOnly) {
    $version = (& $executable --version | ConvertFrom-Json)
    if ($LASTEXITCODE -ne 0 -or $version.architecture -ne 'x64' -or $version.version -ne '0.0.1') {
        throw 'Candidate Broker version/architecture verification failed.'
    }
    Write-Output "Candidate build complete: $executable | $($info.Length) bytes | $(Get-Sha256Hex $executable). Production Broker was not replaced."
    return
}
Write-Output "MayaBroker.exe | 0.0.1 | $($info.Length) bytes | $(Get-Sha256Hex $executable)"
