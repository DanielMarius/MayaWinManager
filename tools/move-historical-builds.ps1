[CmdletBinding(SupportsShouldProcess)]
param([Parameter(Mandatory)][string]$SourceRoot, [Parameter(Mandatory)][string]$DestinationRoot, [switch]$Apply)

$ErrorActionPreference = 'Stop'
$source = [IO.Path]::GetFullPath($SourceRoot).TrimEnd('\')
$dest = [IO.Path]::GetFullPath($DestinationRoot).TrimEnd('\')
if ($source -eq $dest -or $dest.StartsWith($source + '\', 'OrdinalIgnoreCase') -or
    $source.StartsWith($dest + '\', 'OrdinalIgnoreCase')) { throw 'Build roots must be separate.' }
foreach ($root in @($source, $dest)) {
    $item = Get-Item -LiteralPath $root -Force
    if (!$item.PSIsContainer -or ($item.Attributes -band [IO.FileAttributes]::ReparsePoint)) { throw "Unsafe root: $root" }
}
function Get-Manifest([string]$directory) {
    $stack = [Collections.Generic.Stack[string]]::new(); $stack.Push($directory)
    $files = [Collections.Generic.List[object]]::new()
    while ($stack.Count) {
        foreach ($entry in Get-ChildItem -LiteralPath $stack.Pop() -Force) {
            if ($entry.Attributes -band ([IO.FileAttributes]::ReparsePoint -bor [IO.FileAttributes]::SparseFile)) {
                throw "Link or sparse file: $($entry.FullName)"
            }
            if ($entry.PSIsContainer) { $stack.Push($entry.FullName); continue }
            $files.Add([pscustomobject]@{path=[IO.Path]::GetRelativePath($directory,$entry.FullName);
                length=$entry.Length; sha256=(Get-FileHash -LiteralPath $entry.FullName -Algorithm SHA256).Hash})
        }
    }
    return @($files | Sort-Object path)
}
$processes = @(Get-CimInstance Win32_Process)
$stamp = (Get-Date).ToUniversalTime().ToString('yyyyMMdd-HHmmss-fff') + '-' + [guid]::NewGuid().ToString('N').Substring(0,6)
$audit = Join-Path $dest ('history-audit-' + $stamp)
if ($Apply) { [IO.Directory]::CreateDirectory($audit) | Out-Null }
$moved = 0; $skipped = 0; $index = 0
foreach ($item in Get-ChildItem -LiteralPath $source -Directory -Force) {
    # These are mixed stores, source backups or live runtime dependencies, not isolated builds.
    if ($item.Name -in @('Broker','WinManager','source-backups','build-cache') -or
        $item.Name -like 'legacy-*' -or $item.Name -like 'wt-*' -or $item.Name -like '*source-backup*' -or
        $item.Name -like 'daniel-talk-*' -or $item.Name -like '*-live*' -or ($item.Attributes -band [IO.FileAttributes]::ReparsePoint)) { continue }
    $from = $item.FullName
    $to = [IO.Path]::GetFullPath((Join-Path $dest ('history\' + $item.Name)))
    if (!$from.StartsWith($source + '\', 'OrdinalIgnoreCase') -or !$to.StartsWith($dest + '\', 'OrdinalIgnoreCase')) {
        throw 'Path escaped build roots.'
    }
    if (Test-Path -LiteralPath $to) { Write-Output "SKIP existing $from"; $skipped++; continue }
    $prefix = $from + '\'
    if ($processes | Where-Object { $_.ProcessId -ne $PID -and
        (($_.ExecutablePath -and $_.ExecutablePath.StartsWith($prefix, 'OrdinalIgnoreCase')) -or
         ($_.CommandLine -and $_.CommandLine.IndexOf($prefix, [StringComparison]::OrdinalIgnoreCase) -ge 0)) } |
        Select-Object -First 1) { Write-Output "SKIP active $from"; $skipped++; continue }
    try { $manifest = @(Get-Manifest $from) } catch { Write-Output "SKIP unsafe $from : $($_.Exception.Message)"; $skipped++; continue }
    if ($manifest | Where-Object { $_.path -match "(^|[\\/])\.git([\\/]|$)|\.(gguf|safetensors)$" -or $_.length -gt 256MB } | Select-Object -First 1)
    { Write-Output "SKIP source or model data $from"; $skipped++; continue }
    if (!($manifest | Where-Object { $_.path -match "(^|[\\/])(compile\.cmd|build\.cmd|MayaNative\.(res|pdb)|MayaManagerWorker\.(res|pdb)|[^\\/]+_tests\.(obj|exe))$" } | Select-Object -First 1))
    { Write-Output "SKIP no build evidence $from"; $skipped++; continue }
    if (!$Apply -or !$PSCmdlet.ShouldProcess($from, "Move to $to")) { Write-Output "PLAN $from -> $to"; continue }
    $logical = ($manifest | Measure-Object length -Sum).Sum
    $drive = [IO.DriveInfo]::new([IO.Path]::GetPathRoot($dest))
    if ($drive.AvailableFreeSpace -lt ($logical + 5GB)) { Write-Output "SKIP space $from"; $skipped++; continue }
    $index++
    [IO.File]::WriteAllText((Join-Path $audit ($index.ToString('D4') + '.json')),
        (ConvertTo-Json -InputObject $manifest -Depth 4 -Compress), [Text.UTF8Encoding]::new($false))
    [IO.Directory]::CreateDirectory((Split-Path -Parent $to)) | Out-Null
    Move-Item -LiteralPath $from -Destination $to -ErrorAction Stop
    $after = @(Get-Manifest $to)
    if ($manifest.Count -ne $after.Count) { throw "File count mismatch: $to" }
    for ($i=0; $i -lt $manifest.Count; $i++) {
        if ($manifest[$i].path -ne $after[$i].path -or $manifest[$i].length -ne $after[$i].length -or
            $manifest[$i].sha256 -ne $after[$i].sha256) { throw "Verification mismatch: $to" }
    }
    Write-Output "MOVED verified $from -> $to"; $moved++
}
Write-Output "History summary: moved=$moved skipped=$skipped audit=$audit"
