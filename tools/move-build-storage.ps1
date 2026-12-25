[CmdletBinding(SupportsShouldProcess)]
param([Parameter(Mandatory)][string]$SourceRoot, [Parameter(Mandatory)][string]$DestinationRoot, [switch]$Apply)

$ErrorActionPreference = 'Stop'
$source = [IO.Path]::GetFullPath($SourceRoot).TrimEnd('\')
$destination = [IO.Path]::GetFullPath($DestinationRoot).TrimEnd('\')
if ($source -eq $destination -or $destination.StartsWith($source + '\', 'OrdinalIgnoreCase') -or
    $source.StartsWith($destination + '\', 'OrdinalIgnoreCase')) { throw 'Build roots must be separate.' }
foreach ($path in @($source, $destination)) {
    $item = Get-Item -LiteralPath $path -Force
    if (!$item.PSIsContainer -or ($item.Attributes -band [IO.FileAttributes]::ReparsePoint)) { throw "Unsafe root: $path" }
}
function Get-BuildManifest([string]$Directory) {
    $pending = [Collections.Generic.Stack[string]]::new()
    $pending.Push($Directory)
    $files = [Collections.Generic.List[object]]::new()
    while ($pending.Count) {
        foreach ($entry in Get-ChildItem -LiteralPath $pending.Pop() -Force) {
            if ($entry.Attributes -band [IO.FileAttributes]::ReparsePoint) { throw "Contains a reparse point: $($entry.FullName)" }
            if ($entry.PSIsContainer) { $pending.Push($entry.FullName); continue }
            if ($entry.Attributes -band [IO.FileAttributes]::SparseFile) { throw "Contains a sparse file: $($entry.FullName)" }
            $hash = (Get-FileHash -LiteralPath $entry.FullName -Algorithm SHA256).Hash
            $files.Add([pscustomobject]@{path=[IO.Path]::GetRelativePath($Directory,$entry.FullName);length=$entry.Length;sha256=$hash})
        }
    }
    return @($files | Sort-Object path)
}
$groups = [Collections.Generic.List[object]]::new()
function Add-NativeBuild([string]$Path, [string]$Relative) {
    if (!(Test-Path -LiteralPath (Join-Path $Path 'MayaNative.exe') -PathType Leaf)) { return }
    if (!(Test-Path -LiteralPath (Join-Path $Path 'compile.cmd') -PathType Leaf) -and
        !(Test-Path -LiteralPath (Join-Path $Path 'MayaManagerWorker.exe') -PathType Leaf)) { return }
    $groups.Add([pscustomobject]@{source=$Path;relative=$Relative})
}
$managerBuilds = Join-Path $source 'WinManager'
if (Test-Path -LiteralPath $managerBuilds -PathType Container) {
    foreach ($child in Get-ChildItem -LiteralPath $managerBuilds -Directory -Force) {
        Add-NativeBuild $child.FullName ('WinManager\' + $child.Name)
        $candidate = Join-Path $child.FullName 'candidate'
        if (Test-Path -LiteralPath $candidate -PathType Container) {
            foreach ($build in Get-ChildItem -LiteralPath $candidate -Directory -Filter '.build-*' -Force) {
                Add-NativeBuild $build.FullName ('WinManager\' + $child.Name + '\candidate\' + $build.Name)
            }
        }
        foreach ($build in Get-ChildItem -LiteralPath $child.FullName -Directory -Filter '.build-*' -Force) {
            Add-NativeBuild $build.FullName ('WinManager\' + $child.Name + '\' + $build.Name)
        }
    }
}
foreach ($area in @('android-app','native-regressions')) {
    $areaPath = Join-Path $source $area
    if (!(Test-Path -LiteralPath $areaPath -PathType Container)) { continue }
    foreach ($child in Get-ChildItem -LiteralPath $areaPath -Directory -Force) {
        if ($area -eq 'android-app') {
            if (Test-Path -LiteralPath (Join-Path $child.FullName 'apk-output') -PathType Container) {
                $groups.Add([pscustomobject]@{source=$child.FullName;relative=($area + '\' + $child.Name)})
            }
        } else {
            foreach ($run in Get-ChildItem -LiteralPath $child.FullName -Directory -Filter 'run-*' -Force) {
                $groups.Add([pscustomobject]@{source=$run.FullName;relative=($area + '\' + $child.Name + '\' + $run.Name)})
            }
        }
    }
}
foreach ($item in Get-ChildItem -LiteralPath $source -Directory -Force) {
    if ($item.Name -like 'android-debug-*' -and (Test-Path -LiteralPath (Join-Path $item.FullName 'android-output') -PathType Container)) {
        $groups.Add([pscustomobject]@{source=$item.FullName;relative=$item.Name})
    }
    if ($item.Name -like 'legacy-maya-xs-migration-*') {
        $legacy = Join-Path $item.FullName 'residual-native'
        if (Test-Path -LiteralPath $legacy -PathType Container) {
            foreach ($child in Get-ChildItem -LiteralPath $legacy -Directory -Filter 'release-*' -Force) {
                Add-NativeBuild $child.FullName ($item.Name + '\residual-native\' + $child.Name)
            }
        }
    }
    if ($item.Name -eq 'Broker') {
        foreach ($child in Get-ChildItem -LiteralPath $item.FullName -Directory -Filter 'candidate-*' -Force) {
            if (Test-Path -LiteralPath (Join-Path $child.FullName 'MayaBroker.exe') -PathType Leaf) {
                $groups.Add([pscustomobject]@{source=$child.FullName;relative=('Broker\' + $child.Name)})
            }
        }
    }
}
# Older Qwen compiler outputs were staged under the Manager build tree.
$managerRoot = Join-Path $source 'WinManager'
if (Test-Path -LiteralPath $managerRoot -PathType Container) {
    foreach ($item in Get-ChildItem -LiteralPath $managerRoot -Directory -Filter 'Qwen4-build-*' -Force) {
        if ((Test-Path -LiteralPath (Join-Path $item.FullName 'build.cmd') -PathType Leaf) -and
            (Test-Path -LiteralPath (Join-Path $item.FullName 'out\CMakeCache.txt') -PathType Leaf)) {
            $groups.Add([pscustomobject]@{source=$item.FullName;relative=('WinManager\' + $item.Name)})
        }
    }
}
foreach ($item in Get-ChildItem -LiteralPath $source -Directory -Filter 'attachment-cache-*' -Force) {
    if ((Test-Path -LiteralPath (Join-Path $item.FullName 'build-q4.cmd') -PathType Leaf) -and
        (Test-Path -LiteralPath (Join-Path $item.FullName 'q4\CMakeCache.txt') -PathType Leaf)) {
        $groups.Add([pscustomobject]@{source=$item.FullName;relative=$item.Name})
    }
}
$processes = @(Get-CimInstance Win32_Process)
$stamp = (Get-Date).ToUniversalTime().ToString('yyyyMMdd-HHmmss-fff') + '-' + [guid]::NewGuid().ToString('N').Substring(0,6)
$audit = Join-Path $destination ('migration-audit-' + $stamp)
if (Test-Path -LiteralPath $audit) { throw 'Audit directory already exists.' }
if ($Apply) { [IO.Directory]::CreateDirectory($audit) | Out-Null }
$index = 0; $moved = 0; $skipped = 0; $failed = 0
foreach ($group in $groups) {
    $index++
    $from = [IO.Path]::GetFullPath($group.source)
    $to = [IO.Path]::GetFullPath((Join-Path $destination $group.relative))
    if (!$from.StartsWith($source + '\', 'OrdinalIgnoreCase') -or !$to.StartsWith($destination + '\', 'OrdinalIgnoreCase')) {
        throw 'A migration path escaped its root.'
    }
    if (Test-Path -LiteralPath $to) { Write-Output "SKIP existing $from"; $skipped++; continue }
    $prefix = $from + '\'
    if ($processes | Where-Object { $_.ProcessId -ne $PID -and
        (($_.ExecutablePath -and $_.ExecutablePath.StartsWith($prefix, 'OrdinalIgnoreCase')) -or
         ($_.CommandLine -and $_.CommandLine.IndexOf($prefix, [StringComparison]::OrdinalIgnoreCase) -ge 0)) } |
        Select-Object -First 1) { Write-Output "SKIP active $from"; $skipped++; continue }
    try { $manifest = @(Get-BuildManifest $from) } catch {
        Write-Output "SKIP unsafe $from : $($_.Exception.Message)"; $skipped++; continue
    }
    if (!$Apply -or !$PSCmdlet.ShouldProcess($from, "Move to $to")) { Write-Output "PLAN $from -> $to"; continue }
    $drive = [IO.DriveInfo]::new([IO.Path]::GetPathRoot($destination))
    $logical = ($manifest | Measure-Object length -Sum).Sum
    if ($drive.AvailableFreeSpace -lt ($logical + 5GB)) { Write-Output "SKIP insufficient space $from"; $skipped++; continue }
    $manifestPath = Join-Path $audit ($index.ToString('D4') + '.json')
    [IO.File]::WriteAllText($manifestPath, (ConvertTo-Json -InputObject $manifest -Depth 4 -Compress), [Text.UTF8Encoding]::new($false))
    try {
        [IO.Directory]::CreateDirectory((Split-Path -Parent $to)) | Out-Null
        Move-Item -LiteralPath $from -Destination $to -ErrorAction Stop
        $after = @(Get-BuildManifest $to)
        if ($manifest.Count -ne $after.Count) { throw 'File count differs.' }
        for ($i=0; $i -lt $manifest.Count; $i++) {
            if ($manifest[$i].path -ne $after[$i].path -or $manifest[$i].length -ne $after[$i].length -or
                $manifest[$i].sha256 -ne $after[$i].sha256) { throw "Verification differs at $($manifest[$i].path)." }
        }
        Write-Output "MOVED verified $from -> $to"; $moved++
    } catch { Write-Output "FAILED $from -> $to : $($_.Exception.Message)"; $failed++; break }
}
Write-Output "Migration summary: moved=$moved skipped=$skipped failed=$failed audit=$audit"
if ($failed) { throw 'Migration stopped on the first failure. Inspect the audit and both paths.' }
