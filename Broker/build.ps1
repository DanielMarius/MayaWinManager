param(
    [string]$VcVars64Path = 'C:\Program Files\Microsoft Visual Studio\2022\Community\VC\Auxiliary\Build\vcvars64.bat',
    [string]$OutputRoot = '',
    [string]$DataRoot = '',
    [switch]$CandidateOnly,
    [switch]$AllowUnsigned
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
$localSigningSubject = 'CN=Maya Win-Manager Local Publisher'
$signingEku = '1.3.6.1.5.5.7.3.3'
$certificateStore = [Security.Cryptography.X509Certificates.X509Store]::new(
    [Security.Cryptography.X509Certificates.StoreName]::My,
    [Security.Cryptography.X509Certificates.StoreLocation]::CurrentUser
)
try {
    $certificateStore.Open([Security.Cryptography.X509Certificates.OpenFlags]::ReadOnly)
    $signingCertificate = $certificateStore.Certificates |
        Where-Object {
            $ekuExtension = $_.Extensions | Where-Object { $_.Oid.Value -eq '2.5.29.37' } | Select-Object -First 1
            $hasSigningEku = if ($ekuExtension) {
                @($ekuExtension.EnhancedKeyUsages | Where-Object { $_.Value -eq $signingEku }).Count -gt 0
            } else { $false }
            $_.Subject -eq $localSigningSubject -and $_.HasPrivateKey -and $_.NotAfter -gt (Get-Date) -and $hasSigningEku
        } |
        Sort-Object NotAfter -Descending | Select-Object -First 1
}
finally { $certificateStore.Close() }
$signTool = Get-Command signtool.exe -ErrorAction SilentlyContinue | Select-Object -ExpandProperty Source -First 1
if (!$signTool) {
    $kitBin = Join-Path ([Environment]::GetFolderPath([Environment+SpecialFolder]::ProgramFilesX86)) 'Windows Kits\10\bin'
    $signTool = Get-ChildItem -LiteralPath $kitBin -Filter signtool.exe -File -Recurse -ErrorAction SilentlyContinue |
        Where-Object { $_.DirectoryName -match '\\x64$' } |
        Sort-Object FullName -Descending | Select-Object -ExpandProperty FullName -First 1
}
$ciUnsignedBuild = $AllowUnsigned -and $CandidateOnly -and $env:GITHUB_ACTIONS -eq 'true' -and
    ![string]::IsNullOrWhiteSpace($env:GITHUB_WORKSPACE) -and
    ![string]::IsNullOrWhiteSpace($env:GITHUB_RUN_ID)
if ($AllowUnsigned -and !$ciUnsignedBuild) {
    throw '-AllowUnsigned is reserved for candidate-only builds running in GitHub Actions.'
}
if ($ciUnsignedBuild) {
    $signingCertificate = $null
} else {
    if (!$signingCertificate) { throw 'A local Maya Win-Manager code-signing certificate with a private key is required to build a launchable Broker.' }
    if (!$signTool) { throw 'A local signing certificate exists, but SignTool is unavailable.' }
    $trustedRoot = Get-ChildItem Cert:\CurrentUser\Root | Where-Object Thumbprint -eq $signingCertificate.Thumbprint
    $trustedPublisher = Get-ChildItem Cert:\CurrentUser\TrustedPublisher | Where-Object Thumbprint -eq $signingCertificate.Thumbprint
    if (!$trustedRoot -or !$trustedPublisher) {
        throw 'The local signing certificate must be trusted in CurrentUser Root and TrustedPublisher before building.'
    }
}
 . (Join-Path $managerRoot 'tools\build-storage.ps1')
$buildsRoot = [IO.Path]::GetFullPath((Get-MayaBuildStorageRoot $managerRoot)).TrimEnd([IO.Path]::DirectorySeparatorChar)
$buildRoot = if ([string]::IsNullOrWhiteSpace($OutputRoot)) {
    Join-Path $buildsRoot 'Broker'
} else {
    $requestedRoot = if ([IO.Path]::IsPathRooted($OutputRoot)) { $OutputRoot } else { Join-Path $dataRoot $OutputRoot }
    [IO.Path]::GetFullPath($requestedRoot)
}
$buildRoot = [IO.Path]::GetFullPath($buildRoot)
$buildsPrefix = $buildsRoot + [IO.Path]::DirectorySeparatorChar
if (-not ($buildRoot.Equals($buildsRoot, [StringComparison]::OrdinalIgnoreCase) -or
          $buildRoot.StartsWith($buildsPrefix, [StringComparison]::OrdinalIgnoreCase))) {
    throw "Broker build output must stay under Win-Manager builds/: $buildRoot"
}
$stamp = (Get-Date).ToUniversalTime().ToString('yyyyMMdd-HHmmss-fff') + '-' + [guid]::NewGuid().ToString('N').Substring(0,6)
$outputRoot = Join-Path $buildRoot ('candidate-' + $stamp)
$objectRoot = Join-Path $outputRoot 'obj'
$executable = Join-Path $outputRoot 'MayaBroker.exe'
$installedExecutable = Join-Path $dataRoot 'builds\Broker\MayaBroker.exe'

if (!(Test-Path -LiteralPath $VcVars64Path -PathType Leaf)) { throw "Visual Studio x64 setup not found: $VcVars64Path" }
if (!(Test-Path -LiteralPath (Join-Path $managerRoot 'src\third_party\nlohmann\json.hpp') -PathType Leaf)) {
    throw 'Win-Manager JSON dependency is missing.'
}

New-Item -ItemType Directory -Path $objectRoot -Force | Out-Null
$backup = $null
if (!$CandidateOnly -and (Test-Path -LiteralPath $installedExecutable -PathType Leaf)) {
    $backupRoot = Join-Path $dataRoot 'audit-backups'
    New-Item -ItemType Directory -Path $backupRoot -Force | Out-Null
    $backup = Join-Path $backupRoot ('MayaBroker-build-' + $stamp + '.exe')
    if (Test-Path -LiteralPath $backup) { throw "Backup already exists: $backup" }
    [IO.File]::Copy($installedExecutable, $backup, $false)
    if ((Get-Sha256Hex $installedExecutable) -ne (Get-Sha256Hex $backup)) { throw 'Broker executable backup verification failed.' }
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
cl /nologo /std:c++17 /utf-8 /EHsc /O2 /MT /W3 /DUNICODE /D_UNICODE /DNOMINMAX /Fo"$objectRoot\\" Broker\src\main.cpp src\runtime.cpp /Fe"$executable" /link winhttp.lib advapi32.lib crypt32.lib wintrust.lib ole32.lib oleaut32.lib shell32.lib ws2_32.lib bcrypt.lib wbemuuid.lib iphlpapi.lib
if errorlevel 1 exit /b 1
dumpbin /headers "$executable" | findstr /c:"8664 machine (x64)" >nul
if errorlevel 1 (echo MayaBroker.exe is not x64.& exit /b 1)
dumpbin /dependents "$executable" | findstr /i /r /c:"^[ ]*WebView2.*[.]dll$" /c:"^[ ]*msedgewebview2.*[.]dll$" /c:"^[ ]*chrome.*[.]dll$" /c:"^[ ]*libcef.*[.]dll$" /c:"^[ ]*cef.*[.]dll$" /c:"^[ ]*mshtml.*[.]dll$" /c:"^[ ]*ieframe.*[.]dll$" /c:"^[ ]*shdocvw.*[.]dll$" /c:"^[ ]*ieproxy.*[.]dll$" >nul
if not errorlevel 1 (echo MayaBroker.exe imports a browser runtime.& exit /b 1)
echo PE checks passed: x64 native executable, no browser-runtime imports.
"@
[IO.File]::WriteAllText($commandPath, $command, [Text.Encoding]::ASCII)
$process = Start-Process -FilePath $env:ComSpec -ArgumentList @('/d','/c',('"' + $commandPath + '"')) `
    -WindowStyle Hidden -PassThru -Wait -RedirectStandardOutput $stdout -RedirectStandardError $stderr
Get-Content -LiteralPath $stdout
Get-Content -LiteralPath $stderr
if ($process.ExitCode -ne 0) { throw "Maya Broker build/check failed. Logs retained under $buildRoot" }

$candidateTrust = if ($signingCertificate) { 'locally signed and verified' } else { 'unsigned CI packaging artifact only' }
if ($signingCertificate) {
    & $signTool sign /fd SHA256 /sha1 $signingCertificate.Thumbprint $executable | Out-Null
    if ($LASTEXITCODE -ne 0) { throw 'Maya Broker Authenticode signing failed.' }
    & $signTool verify /pa $executable | Out-Null
    if ($LASTEXITCODE -ne 0) { throw 'Maya Broker Authenticode verification failed.' }
    $signature = Get-AuthenticodeSignature -LiteralPath $executable
    if ($signature.Status -ne 'Valid' -or !$signature.SignerCertificate -or
        $signature.SignerCertificate.Thumbprint -ne $signingCertificate.Thumbprint) {
        throw 'Windows did not validate the expected local Maya Win-Manager publisher signature on the Broker.'
    }
    Write-Output "MayaBroker.exe | signature verified before launch | $localSigningSubject"
} else {
    Write-Output 'MayaBroker.exe | unsigned CI packaging artifact; it will not be executed.'
}

$info = Get-Item -LiteralPath $executable
if ($CandidateOnly) {
    if ($signingCertificate) {
        $version = (& $executable --version | ConvertFrom-Json)
        if ($LASTEXITCODE -ne 0 -or $version.architecture -ne 'x64' -or $version.version -ne '0.0.1') {
            throw 'Candidate Broker version/architecture verification failed.'
        }
    } else {
        Write-Output 'Skipped the Broker self-test because unsigned CI output must never be launched.'
    }
    Write-Output "Candidate build complete: $executable | $($info.Length) bytes | $(Get-Sha256Hex $executable) | $candidateTrust. Production Broker was not replaced."
    return
}
[IO.Directory]::CreateDirectory((Split-Path -Parent $installedExecutable)) | Out-Null
[IO.File]::Copy($executable, $installedExecutable, $true)
if ((Get-Sha256Hex $executable) -ne (Get-Sha256Hex $installedExecutable) -or
    ($signingCertificate -and (Get-AuthenticodeSignature -LiteralPath $installedExecutable).Status -ne 'Valid')) {
    throw 'Published Broker verification failed. The previous binary was backed up.'
}
Write-Output "MayaBroker.exe | 0.0.1 | $($info.Length) bytes | $(Get-Sha256Hex $executable) | $candidateTrust"
