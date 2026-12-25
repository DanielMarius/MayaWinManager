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
$rg = (Get-Command rg.exe -ErrorAction Stop).Source
$found = @(& $rg --files --hidden --no-ignore -g MayaNative.exe -g MayaManagerWorker.exe -g MayaMobileBridge.exe -g MayaBroker.exe -g '*.apk' -- $source)
if ($LASTEXITCODE -gt 1) { throw 'Build inventory failed.' }
$processes = @(Get-CimInstance Win32_Process)
$paths = [Collections.Generic.HashSet[string]]::new([StringComparer]::OrdinalIgnoreCase)
foreach ($path in $found) {
    $full = [IO.Path]::GetFullPath($path)
    if (!$full.StartsWith($source + '\', 'OrdinalIgnoreCase')) { throw 'Inventory escaped source root.' }
    $relative = [IO.Path]::GetRelativePath($source, $full)
    if ($relative -match '^(Broker[\\/](bin|build-cache|backups)|build-cache)[\\/]') { continue }
    [void]$paths.Add($full)
    if ([IO.Path]::GetExtension($full) -eq '.exe') {
        $base = [IO.Path]::GetFileNameWithoutExtension($full)
        foreach ($sibling in Get-ChildItem -LiteralPath (Split-Path -Parent $full) -File -Force) {
            if ($sibling.BaseName -eq $base -and $sibling.Extension -in @('.pdb','.obj','.res','.lib','.exp','.manifest')) {
                [void]$paths.Add($sibling.FullName)
            }
        }
    }
}
$stamp = (Get-Date).ToUniversalTime().ToString('yyyyMMdd-HHmmss-fff') + '-' + [guid]::NewGuid().ToString('N').Substring(0,6)
$audit = Join-Path $dest ('artifact-audit-' + $stamp)
if ($Apply) { [IO.Directory]::CreateDirectory($audit) | Out-Null }
$moved = 0; $skipped = 0; $index = 0
foreach ($from in $paths) {
    $index++
    $relative = [IO.Path]::GetRelativePath($source, $from)
    $to = [IO.Path]::GetFullPath((Join-Path $dest $relative))
    if (!$to.StartsWith($dest + '\', 'OrdinalIgnoreCase')) { throw 'Destination escaped build root.' }
    $cursor = Get-Item -LiteralPath $from -Force
    $safe = $true
    while ($cursor -and $cursor.FullName.Length -gt $source.Length) {
        if ($cursor.Attributes -band [IO.FileAttributes]::ReparsePoint) { $safe = $false; break }
        $cursor = Get-Item -LiteralPath (Split-Path -Parent $cursor.FullName) -Force
    }
    if (!$safe -or (Test-Path -LiteralPath $to)) { Write-Output "SKIP unsafe or existing $from"; $skipped++; continue }
    $parent = Split-Path -Parent $from
    if ($processes | Where-Object { $_.ProcessId -ne $PID -and
        (($_.ExecutablePath -and $_.ExecutablePath.Equals($from, 'OrdinalIgnoreCase')) -or
         ($_.CommandLine -and $_.CommandLine.IndexOf($parent + '\', [StringComparison]::OrdinalIgnoreCase) -ge 0)) } |
        Select-Object -First 1) { Write-Output "SKIP active $from"; $skipped++; continue }
    if (!$Apply -or !$PSCmdlet.ShouldProcess($from, "Move to $to")) { Write-Output "PLAN $from -> $to"; continue }
    $hash = (Get-FileHash -LiteralPath $from -Algorithm SHA256).Hash
    $length = (Get-Item -LiteralPath $from).Length
    $record = [pscustomobject]@{source=$from; destination=$to; length=$length; sha256=$hash}
    [IO.File]::WriteAllText((Join-Path $audit ($index.ToString('D5') + '.json')),
        ($record | ConvertTo-Json -Compress), [Text.UTF8Encoding]::new($false))
    [IO.Directory]::CreateDirectory((Split-Path -Parent $to)) | Out-Null
    Move-Item -LiteralPath $from -Destination $to -ErrorAction Stop
    if ((Get-FileHash -LiteralPath $to -Algorithm SHA256).Hash -ne $hash -or
        (Get-Item -LiteralPath $to).Length -ne $length) { throw "Verification failed: $to" }
    Write-Output "MOVED verified $from -> $to"; $moved++
}
Write-Output "Artifact summary: moved=$moved skipped=$skipped audit=$audit"
