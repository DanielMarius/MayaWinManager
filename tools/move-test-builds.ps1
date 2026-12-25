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
function Get-TestManifest([string]$directory) {
    $stack = [Collections.Generic.Stack[string]]::new(); $stack.Push($directory)
    $files = [Collections.Generic.List[object]]::new()
    while ($stack.Count) {
        foreach ($entry in Get-ChildItem -LiteralPath $stack.Pop() -Force) {
            $relative = [IO.Path]::GetRelativePath($directory, $entry.FullName)
            $synthetic = $false
            if (!$entry.PSIsContainer -and $entry.Extension -eq '.gguf' -and $entry.Length -le 4096 -and
                $relative -match '(^|[\\/])fixture[\\/]model-profile-discovery[\\/]') {
                $bytes = [IO.File]::ReadAllBytes($entry.FullName)
                $synthetic = $bytes.Length -gt 0 -and @($bytes | Where-Object { $_ -ne 0x78 }).Count -eq 0
            }
            # Archive-update tests use an exact marker in place of model weights.
            if (!$entry.PSIsContainer -and $entry.Name -eq 'weights.safetensors' -and $entry.Length -eq 18 -and
                $relative -match '(^|[\\/])temp[\\/]maya-archive-update-\d+-\d+[\\/]installed[\\/]models[\\/]weights\.safetensors$') {
                $marker = [IO.File]::ReadAllBytes($entry.FullName)
                $synthetic = [Text.Encoding]::UTF8.GetString($marker) -ceq "user model marker`n"
            }
            if ($entry.Name -eq '.git' -or $entry.Attributes -band ([IO.FileAttributes]::ReparsePoint -bor [IO.FileAttributes]::SparseFile) -or
                (!$entry.PSIsContainer -and ($entry.Length -gt 256MB -or
                 ($entry.Extension -eq '.safetensors' -and !$synthetic) -or ($entry.Extension -eq '.gguf' -and !$synthetic)))) {
                throw "Source, model, sparse or linked data: $($entry.FullName)"
            }
            if ($entry.PSIsContainer) { $stack.Push($entry.FullName); continue }
            $files.Add([pscustomobject]@{path=[IO.Path]::GetRelativePath($directory,$entry.FullName);
                length=$entry.Length; sha256=(Get-FileHash -LiteralPath $entry.FullName -Algorithm SHA256).Hash})
        }
    }
    return @($files | Sort-Object path)
}
$rg = (Get-Command rg.exe -ErrorAction Stop).Source
$markers = @(& $rg --files --hidden --no-ignore -g 'run-regressions.cmd' -g '*_tests.exe' -- $source)
if ($LASTEXITCODE -gt 1) { throw 'Test build inventory failed.' }
$groups = [Collections.Generic.HashSet[string]]::new([StringComparer]::OrdinalIgnoreCase)
foreach ($marker in $markers) {
    $file = [IO.Path]::GetFullPath($marker)
    if (!$file.StartsWith($source + '\', 'OrdinalIgnoreCase')) { throw 'Inventory escaped source root.' }
    $relative = [IO.Path]::GetRelativePath($source, $file)
    if ($relative -match '^(Broker[\\/](build-cache|bin|backups|record-backups)[\\/]|source-backups[\\/]|wt-|daniel-talk-|build-cache[\\/])') { continue }
    $cursor = Split-Path -Parent $file
    while ($cursor.Length -gt $source.Length) {
        $name = Split-Path -Leaf $cursor
        if ($name -match '^run-\d{8}-\d{6}-\d{3}-[0-9a-f]{6}$') {
            if (Test-Path -LiteralPath (Join-Path $cursor 'run-regressions.cmd') -PathType Leaf) { [void]$groups.Add($cursor) }
            break
        }
        $cursor = Split-Path -Parent $cursor
    }
}
$processes = @(Get-CimInstance Win32_Process)
$stamp = (Get-Date).ToUniversalTime().ToString('yyyyMMdd-HHmmss-fff') + '-' + [guid]::NewGuid().ToString('N').Substring(0,6)
$audit = Join-Path $dest ('test-audit-' + $stamp)
if ($Apply) { [IO.Directory]::CreateDirectory($audit) | Out-Null }
$moved = 0; $skipped = 0; $index = 0
foreach ($from in $groups) {
    $index++
    $to = [IO.Path]::GetFullPath((Join-Path $dest ('test-history\' + [IO.Path]::GetRelativePath($source,$from))))
    if (!$from.StartsWith($source + '\', 'OrdinalIgnoreCase') -or !$to.StartsWith($dest + '\', 'OrdinalIgnoreCase')) { throw 'Path escaped build roots.' }
    $cursor = Get-Item -LiteralPath $from -Force
    $safe = $true
    while ($cursor.FullName.Length -gt $source.Length) {
        if ($cursor.Attributes -band [IO.FileAttributes]::ReparsePoint) { $safe = $false; break }
        $cursor = Get-Item -LiteralPath (Split-Path -Parent $cursor.FullName) -Force
    }
    if (!$safe) { Write-Output "SKIP linked path $from"; $skipped++; continue }
    if (Test-Path -LiteralPath $to) { Write-Output "SKIP existing $to"; $skipped++; continue }
    $prefix = $from + '\'
    if ($processes | Where-Object { $_.ProcessId -ne $PID -and
        (($_.ExecutablePath -and $_.ExecutablePath.StartsWith($prefix, 'OrdinalIgnoreCase')) -or
         ($_.CommandLine -and $_.CommandLine.IndexOf($prefix, [StringComparison]::OrdinalIgnoreCase) -ge 0)) } |
        Select-Object -First 1) { Write-Output "SKIP active $from"; $skipped++; continue }
    try { $manifest = @(Get-TestManifest $from) } catch { Write-Output "SKIP unsafe $from : $($_.Exception.Message)"; $skipped++; continue }
    if (!$Apply -or !$PSCmdlet.ShouldProcess($from, "Move to $to")) { Write-Output "PLAN $from -> $to"; continue }
    $drive = [IO.DriveInfo]::new([IO.Path]::GetPathRoot($dest))
    $logical = ($manifest | Measure-Object length -Sum).Sum
    if ($drive.AvailableFreeSpace -lt ($logical + 5GB)) { Write-Output "SKIP space $from"; $skipped++; continue }
    [IO.File]::WriteAllText((Join-Path $audit ($index.ToString('D4') + '.json')),
        (ConvertTo-Json -InputObject $manifest -Depth 4 -Compress), [Text.UTF8Encoding]::new($false))
    [IO.Directory]::CreateDirectory((Split-Path -Parent $to)) | Out-Null
    Move-Item -LiteralPath $from -Destination $to -ErrorAction Stop
    $after = @(Get-TestManifest $to)
    if ($manifest.Count -ne $after.Count) { throw "File count mismatch: $to" }
    for ($i=0; $i -lt $manifest.Count; $i++) {
        if ($manifest[$i].path -ne $after[$i].path -or $manifest[$i].length -ne $after[$i].length -or
            $manifest[$i].sha256 -ne $after[$i].sha256) { throw "Verification mismatch: $to" }
    }
    Write-Output "MOVED verified $from -> $to"; $moved++
}
Write-Output "Test build summary: moved=$moved skipped=$skipped audit=$audit"
