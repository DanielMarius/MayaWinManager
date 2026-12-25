# Inspect retained build storage. Automatic deletion is disabled.
[CmdletBinding()]
param([switch]$Apply)

$ErrorActionPreference = 'Stop'
if ($Apply) { throw 'Automatic build deletion is disabled. Builds are retained in the configured storage directory.' }
. (Join-Path $PSScriptRoot 'build-storage.ps1')
$root = Get-MayaBuildStorageRoot (Split-Path -Parent $PSScriptRoot)
if (!(Test-Path -LiteralPath $root -PathType Container)) { Write-Output "Build storage does not exist: $root"; return }
if ((Get-Item -LiteralPath $root -Force).Attributes -band [IO.FileAttributes]::ReparsePoint) { throw 'Build root is a reparse point.' }
$pending = [Collections.Generic.Stack[string]]::new()
$pending.Push($root)
$count = 0
while ($pending.Count) {
    foreach ($item in Get-ChildItem -LiteralPath $pending.Pop() -Directory -Force) {
        if ($item.Attributes -band [IO.FileAttributes]::ReparsePoint) { continue }
        if ($item.Name -match '^\.build-\d{8}-\d{6}-\d{3}-[0-9a-f]{6}$') { $count++; continue }
        $pending.Push($item.FullName)
    }
}
Write-Output "Build storage: $root | $count revision directories retained. No files removed."
