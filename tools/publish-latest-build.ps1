[CmdletBinding(SupportsShouldProcess)]
param([Parameter(Mandatory)][string]$Candidate, [string]$ManagerRoot = (Split-Path -Parent $PSScriptRoot))
$ErrorActionPreference = 'Stop'
$root = [IO.Path]::GetFullPath($ManagerRoot).TrimEnd('\')
$from = [IO.Path]::GetFullPath($Candidate).TrimEnd('\')
if (!(Test-Path -LiteralPath (Join-Path $root 'VERSION') -PathType Leaf)) { throw 'Invalid Manager root.' }
$version = (Get-Content -LiteralPath (Join-Path $root 'VERSION') -Raw).Trim()
$revision = (Get-Content -LiteralPath (Join-Path $root 'REVISION') -Raw).Trim()
$names = @('MayaManagerWorker.exe','MayaMobileBridge.exe','MayaNative.exe')
function Hash([string]$Path) { (Get-FileHash -LiteralPath $Path -Algorithm SHA256).Hash }
foreach ($name in $names) {
    $file = Join-Path $from $name
    $signature = Get-AuthenticodeSignature -LiteralPath $file
    $info = (Get-Item -LiteralPath $file).VersionInfo
    if ($signature.Status -ne 'Valid' -or $signature.SignerCertificate.Subject -ne 'CN=Maya Win-Manager Local Publisher' -or
        $info.ProductVersion -ne $version -or $info.PrivateBuild -ne "Rev $revision") { throw "Unverified candidate: $file" }
}
if (!$PSCmdlet.ShouldProcess($root, "Publish signed v$version Rev $revision")) { return }
$backupRoot = Join-Path (Split-Path -Parent $root) '_codex-backups'
[IO.Directory]::CreateDirectory($backupRoot) | Out-Null
if ((Get-Item -LiteralPath $backupRoot -Force).Attributes -band [IO.FileAttributes]::ReparsePoint) { throw 'Backup root cannot be a reparse point.' }
$backup = Join-Path $backupRoot ('WinManager-publish-' + (Get-Date -Format 'yyyyMMdd-HHmmss-fff') + '-' + [guid]::NewGuid().ToString('N'))
if (Test-Path -LiteralPath $backup) { throw 'Backup path already exists.' }
[IO.Directory]::CreateDirectory($backup) | Out-Null
foreach ($name in $names) {
    $target = Join-Path $root $name
    if (Test-Path -LiteralPath $target -PathType Leaf) {
        $copy = Join-Path $backup ('backup-' + $name)
        [IO.File]::Copy($target, $copy, $false)
        if ((Hash $target) -ne (Hash $copy)) { throw "Backup verification failed: $name" }
    }
    $stage = Join-Path $backup ('new-' + $name)
    [IO.File]::Copy((Join-Path $from $name), $stage, $false)
    if ((Hash $stage) -ne (Hash (Join-Path $from $name))) { throw "Staging verification failed: $name" }
}
foreach ($name in $names) {
    $target = Join-Path $root $name
    $previous = Join-Path $backup ('previous-' + $name)
    $stage = Join-Path $backup ('new-' + $name)
    $renamed = $false
    try {
        if (Test-Path -LiteralPath $target -PathType Leaf) { [IO.File]::Move($target, $previous); $renamed = $true }
        [IO.File]::Move($stage, $target)
    } catch {
        if ($renamed -and !(Test-Path -LiteralPath $target)) { [IO.File]::Move($previous, $target) }
        throw "Publication failed for $name. Backups and staged files remain at $backup. $($_.Exception.Message)"
    }
    if ((Hash $target) -ne (Hash (Join-Path $from $name)) -or
        (Get-AuthenticodeSignature -LiteralPath $target).Status -ne 'Valid') { throw "Published file failed verification: $name" }
    & (Join-Path $env:SystemRoot 'System32\icacls.exe') $target /setintegritylevel M | Out-Null
    if ($LASTEXITCODE -ne 0) { throw "Could not set standard integrity on $target. The previous binary is backed up at $backup." }
    Write-Output "Published and verified $name"
}
Write-Output "Published v$version Rev $revision. Backups: $backup. A running Manager was not restarted."
