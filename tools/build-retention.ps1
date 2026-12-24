# Retain the ten newest complete Manager builds. Preview unless -Apply is supplied.
[CmdletBinding(SupportsShouldProcess)]
param([switch]$Apply, [string]$PreservePath = '')

$ErrorActionPreference = 'Stop'
$root = [IO.Path]::GetFullPath((Join-Path $PSScriptRoot '..\builds')).TrimEnd('\')
$prefix = $root + '\'
$pattern = '^\.build-(\d{8}-\d{6}-\d{3})-[0-9a-f]{6}$'

function Select-MayaBuildsForRetention($Builds) {
    @($Builds | Where-Object Complete | Sort-Object -Property @{Expression='Stamp';Descending=$true}, @{Expression={$_.Path.Length};Ascending=$true}, Path | Select-Object -First 10 | ForEach-Object Path)
}

if ($MyInvocation.InvocationName -eq '.') { return }
if (!(Test-Path -LiteralPath $root -PathType Container)) { return }
if ((Get-Item -LiteralPath $root -Force).Attributes -band [IO.FileAttributes]::ReparsePoint) { throw 'Build root is a reparse point.' }

$pending = [Collections.Generic.Stack[string]]::new()
$pending.Push($root)
$builds = @()
$objectDirs = @()
while ($pending.Count) {
    $dir = $pending.Pop()
    foreach ($item in Get-ChildItem -LiteralPath $dir -Directory -Force) {
        if ($item.Attributes -band [IO.FileAttributes]::ReparsePoint) { continue }
        if ($item.Name -match $pattern) {
            $stamp = $Matches[1]
            $complete = @('MayaNative.exe','MayaManagerWorker.exe','MayaMobileBridge.exe' | Where-Object { Test-Path -LiteralPath (Join-Path $item.FullName $_) -PathType Leaf }).Count -eq 3
            $builds += [pscustomobject]@{Path=$item.FullName;Stamp=$stamp;Complete=$complete;Modified=$item.LastWriteTimeUtc}
        } else {
            if ($item.Name -in @('obj','objects')) { $objectDirs += $item.FullName }
            $pending.Push($item.FullName)
        }
    }
}
$keep = @(Select-MayaBuildsForRetention $builds)
if ($PreservePath) {
    $preserve = [IO.Path]::GetFullPath($PreservePath).TrimEnd('\')
    if (!$preserve.StartsWith($prefix, [StringComparison]::OrdinalIgnoreCase)) { throw 'Preserved build is outside the build root.' }
    $keep += $preserve
}
$processes = @(Get-CimInstance Win32_Process | Where-Object {
    ($_.ExecutablePath -and $_.ExecutablePath.StartsWith($prefix, [StringComparison]::OrdinalIgnoreCase)) -or
    ($_.CommandLine -and $_.CommandLine.IndexOf($prefix, [StringComparison]::OrdinalIgnoreCase) -ge 0)
})
function Test-ActivePath([string]$Path) {
    $p = $Path.TrimEnd('\') + '\'
    [bool]($processes | Where-Object {
        ($_.ExecutablePath -and $_.ExecutablePath.StartsWith($p, [StringComparison]::OrdinalIgnoreCase)) -or
        ($_.CommandLine -and $_.CommandLine.IndexOf($p, [StringComparison]::OrdinalIgnoreCase) -ge 0)
    } | Select-Object -First 1)
}

$generatedDirs = @('obj-app','obj-worker','obj-icon','obj-tests','obj-smoke','webview2','mobile-tls')
$generatedFiles = @('compile.cmd','compile.stderr.log','compile.stdout.log','MayaNative.manifest',
    'MayaNative.rc','MayaManagerWorker.rc','MayaNative.res','MayaManagerWorker.res','IconBuilder.exe',
    'MayaNative.exe','MayaManagerWorker.exe','MayaMobileBridge.exe','DeepSeek.ico','Maya.ico',
    'GLM.ico','Hy4.ico','MiniMax.ico','Qwen.ico','InclusionAI.ico','ThinkingMachines.ico')
$legacyExecutables = 0
$legacyRemoved = 0
$planned = 0
$removed = 0
$skipped = 0
foreach ($build in $builds) {
    if ($keep -contains $build.Path) { continue }
    $target = [IO.Path]::GetFullPath($build.Path)
    if (!$target.StartsWith($prefix, [StringComparison]::OrdinalIgnoreCase) -or
        !(Test-Path -LiteralPath (Join-Path $target 'compile.cmd') -PathType Leaf) -or
        $build.Modified -gt [DateTime]::UtcNow.AddMinutes(-30) -or (Test-ActivePath $target)) { $skipped++; continue }
    $safe = $true
    try {
        foreach ($entry in Get-ChildItem -LiteralPath $target -Force) {
            if ($entry.Attributes -band [IO.FileAttributes]::ReparsePoint) { $safe = $false; break }
            if ($entry.PSIsContainer) {
                if ($generatedDirs -notcontains $entry.Name) { $safe = $false; break }
                $stack = [Collections.Generic.Stack[string]]::new()
                $stack.Push($entry.FullName)
                while ($stack.Count -and $safe) {
                    foreach ($child in Get-ChildItem -LiteralPath $stack.Pop() -Force) {
                        if ($child.Attributes -band [IO.FileAttributes]::ReparsePoint) { $safe = $false; break }
                        if ($child.PSIsContainer) { $stack.Push($child.FullName) }
                    }
                }
            } elseif ($generatedFiles -notcontains $entry.Name) { $safe = $false; break }
        }
    } catch { $safe = $false }
    if (!$safe) {
        # Older builds may contain unrelated test fixtures or source. Retire only
        # the named Manager executables in these mixed directories.
        $legacy = @("MayaNative.exe", "MayaManagerWorker.exe") | ForEach-Object { Join-Path $target $_ }
        if (@($legacy | Where-Object { Test-Path -LiteralPath $_ -PathType Leaf }).Count -eq 2) {
            foreach ($exe in $legacy) {
                $item = Get-Item -LiteralPath $exe -Force
                if (($item.Attributes -band [IO.FileAttributes]::ReparsePoint) -or $item.LastWriteTimeUtc -gt [DateTime]::UtcNow.AddMinutes(-30)) { continue }
                $stream = [IO.File]::OpenRead($exe)
                try { $a = $stream.ReadByte(); $b = $stream.ReadByte() } finally { $stream.Dispose() }
                if ($a -ne 0x4d -or $b -ne 0x5a) { continue }
                $legacyExecutables++
                if ($Apply -and $PSCmdlet.ShouldProcess($exe, "Remove old Manager executable")) {
                    Remove-Item -LiteralPath $exe -Force
                    $legacyRemoved++
                }
            }
        }
        $skipped++; continue
    }
    $planned++
    if ($Apply -and $PSCmdlet.ShouldProcess($target, 'Remove old generated build')) {
        Remove-Item -LiteralPath $target -Recurse -Force
        $removed++
    }
}

$objects = 0
$objectsRemoved = 0
foreach ($dir in $objectDirs) {
    if (!$dir.StartsWith($prefix, [StringComparison]::OrdinalIgnoreCase) -or (Test-ActivePath $dir)) { continue }
    if ($keep | Where-Object { $dir.StartsWith($_ + '\', [StringComparison]::OrdinalIgnoreCase) -or $dir -eq $_ } | Select-Object -First 1) { continue }
    foreach ($object in Get-ChildItem -LiteralPath $dir -File -Filter '*.obj' -Force) {
        if (($object.Attributes -band [IO.FileAttributes]::ReparsePoint) -or $object.LastWriteTimeUtc -gt [DateTime]::UtcNow.AddMinutes(-30)) { continue }
        $stream = [IO.File]::OpenRead($object.FullName)
        try { $a = $stream.ReadByte(); $b = $stream.ReadByte() } finally { $stream.Dispose() }
        if (!(($a -eq 0x64 -and $b -eq 0x86) -or ($a -eq 0x4c -and $b -eq 0x01) -or ($a -eq 0x64 -and $b -eq 0xaa))) { continue }
        $objects++
        if ($Apply -and $PSCmdlet.ShouldProcess($object.FullName, 'Remove old compiler object')) {
            Remove-Item -LiteralPath $object.FullName -Force
            $objectsRemoved++
        }
    }
}
Write-Output "Build retention: $($keep.Count) builds protected, $planned eligible, $removed removed, $skipped unrecognized or active; $objects compiler objects eligible, $objectsRemoved removed; $legacyExecutables legacy executables eligible, $legacyRemoved removed."
