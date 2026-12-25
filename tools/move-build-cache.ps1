[CmdletBinding(SupportsShouldProcess)]
param([Parameter(Mandatory)][string]$ManagerRoot, [Parameter(Mandatory)][string]$DestinationRoot, [switch]$Apply)

$ErrorActionPreference = 'Stop'
$root = [IO.Path]::GetFullPath($ManagerRoot).TrimEnd('\')
$dest = [IO.Path]::GetFullPath($DestinationRoot).TrimEnd('\')
if ($dest.Equals($root, 'OrdinalIgnoreCase') -or $dest.StartsWith($root + '\', 'OrdinalIgnoreCase') -or
    $root.StartsWith($dest + '\', 'OrdinalIgnoreCase')) { throw 'Build roots must be separate.' }
foreach ($path in @($root, $dest)) {
    $item = Get-Item -LiteralPath $path -Force
    if (!$item.PSIsContainer -or ($item.Attributes -band [IO.FileAttributes]::ReparsePoint)) { throw "Unsafe root: $path" }
}
$cache = Join-Path $root 'builds\Broker\build-cache'
$cacheDest = Join-Path $dest 'Broker\build-cache'
$objects = @(Get-ChildItem -LiteralPath $root -File -Filter '*.obj' -Force)
$tracked = @(git -C $root ls-files -- '*.obj')
if ($LASTEXITCODE -ne 0) { throw 'Could not verify tracked compiler objects.' }
$items = [Collections.Generic.List[object]]::new()
if (Test-Path -LiteralPath $cache -PathType Container) {
    $items.Add([pscustomobject]@{source=$cache; destination=$cacheDest; directory=$true})
}
foreach ($object in $objects) {
    if ($tracked -contains $object.Name) { throw "Tracked object: $($object.FullName)" }
    $stream = [IO.File]::OpenRead($object.FullName)
    try { $a=$stream.ReadByte(); $b=$stream.ReadByte() } finally { $stream.Dispose() }
    if (!(($a -eq 0x64 -and $b -eq 0x86) -or ($a -eq 0x4c -and $b -eq 1) -or ($a -eq 0x64 -and $b -eq 0xaa))) {
        throw "Unrecognized compiler object: $($object.FullName)"
    }
    $items.Add([pscustomobject]@{source=$object.FullName; destination=(Join-Path $dest ('loose-objects\' + $object.Name)); directory=$false})
}
function Get-CacheManifest([string]$path, [bool]$directory) {
    if (!$directory) {
        $item=Get-Item -LiteralPath $path -Force
        if ($item.Attributes -band ([IO.FileAttributes]::ReparsePoint -bor [IO.FileAttributes]::SparseFile)) { throw "Unsafe file: $path" }
        return @([pscustomobject]@{path=$item.Name; length=$item.Length; sha256=(Get-FileHash -LiteralPath $path -Algorithm SHA256).Hash})
    }
    $stack=[Collections.Generic.Stack[string]]::new(); $stack.Push($path)
    $files=[Collections.Generic.List[object]]::new()
    while($stack.Count) {
        foreach($item in Get-ChildItem -LiteralPath $stack.Pop() -Force) {
            if ($item.Attributes -band ([IO.FileAttributes]::ReparsePoint -bor [IO.FileAttributes]::SparseFile)) { throw "Unsafe cache entry: $($item.FullName)" }
            if($item.PSIsContainer) { $stack.Push($item.FullName); continue }
            $files.Add([pscustomobject]@{path=[IO.Path]::GetRelativePath($path,$item.FullName);length=$item.Length;
                sha256=(Get-FileHash -LiteralPath $item.FullName -Algorithm SHA256).Hash})
        }
    }
    return @($files | Sort-Object path)
}
$processes=@(Get-CimInstance Win32_Process)
$stamp=(Get-Date).ToUniversalTime().ToString('yyyyMMdd-HHmmss-fff')+'-'+[guid]::NewGuid().ToString('N').Substring(0,6)
$audit=Join-Path $dest ('cache-audit-'+$stamp)
if ($Apply) { [IO.Directory]::CreateDirectory($audit) | Out-Null }
$i=0
foreach($item in $items) {
    $i++
    if (Test-Path -LiteralPath $item.destination) { throw "Destination already exists: $($item.destination)" }
    $prefix=$item.source+'\'
    if ($processes | Where-Object { $_.ProcessId -ne $PID -and
        (($_.ExecutablePath -and ($_.ExecutablePath.Equals($item.source,'OrdinalIgnoreCase') -or $_.ExecutablePath.StartsWith($prefix,'OrdinalIgnoreCase'))) -or
         ($_.CommandLine -and $_.CommandLine.IndexOf($item.source,[StringComparison]::OrdinalIgnoreCase) -ge 0)) } | Select-Object -First 1) {
        throw "An active process references $($item.source)."
    }
    if (!$Apply -or !$PSCmdlet.ShouldProcess($item.source, "Move to $($item.destination)")) {
        Write-Output "PLAN $($item.source) -> $($item.destination)"; continue
    }
    $manifest=@(Get-CacheManifest $item.source $item.directory)
    $bytes=($manifest | Measure-Object length -Sum).Sum
    $drive=[IO.DriveInfo]::new([IO.Path]::GetPathRoot($dest))
    if ($drive.AvailableFreeSpace -lt ($bytes+5GB)) { throw 'Insufficient destination space.' }
    [IO.File]::WriteAllText((Join-Path $audit ($i.ToString('D4')+'.json')),
        (ConvertTo-Json -InputObject $manifest -Depth 4 -Compress),[Text.UTF8Encoding]::new($false))
    [IO.Directory]::CreateDirectory((Split-Path -Parent $item.destination)) | Out-Null
    Move-Item -LiteralPath $item.source -Destination $item.destination -ErrorAction Stop
    $after=@(Get-CacheManifest $item.destination $item.directory)
    if ($manifest.Count -ne $after.Count) { throw "Count mismatch: $($item.destination)" }
    for($j=0;$j -lt $manifest.Count;$j++) {
        if($manifest[$j].path -ne $after[$j].path -or $manifest[$j].length -ne $after[$j].length -or
           $manifest[$j].sha256 -ne $after[$j].sha256) { throw "Hash mismatch: $($item.destination)" }
    }
    Write-Output "MOVED verified $($item.source) -> $($item.destination)"
}
Write-Output "Cache migration complete. Items=$i audit=$audit"
