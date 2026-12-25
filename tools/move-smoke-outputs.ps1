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
$markers = @(& $rg --files --hidden --no-ignore -g 'run-offline-smokes.cmd' -- $source)
if ($LASTEXITCODE -gt 1) { throw 'Inventory failed.' }
$processes = @(Get-CimInstance Win32_Process)
$stamp = (Get-Date).ToUniversalTime().ToString('yyyyMMdd-HHmmss-fff') + '-' + [guid]::NewGuid().ToString('N').Substring(0,6)
$audit = Join-Path $dest ('smoke-audit-' + $stamp)
if ($Apply) { [IO.Directory]::CreateDirectory($audit) | Out-Null }
$moved = 0; $skipped = 0; $index = 0
foreach ($marker in $markers) {
    $dir = [IO.Path]::GetFullPath((Split-Path -Parent $marker))
    if (!$dir.StartsWith($source + '\', 'OrdinalIgnoreCase') -or
        (Split-Path -Leaf $dir) -notmatch '^offline-smokes-\d{8}-\d{6}-\d{3}-[0-9a-f]{6}$') { continue }
    $cursor = Get-Item -LiteralPath $dir -Force; $safe = $true
    while ($cursor.FullName.Length -gt $source.Length) {
        if ($cursor.Attributes -band [IO.FileAttributes]::ReparsePoint) { $safe = $false; break }
        $cursor = Get-Item -LiteralPath (Split-Path -Parent $cursor.FullName) -Force
    }
    if (!$safe) { Write-Output "SKIP linked $dir"; $skipped++; continue }
    $prefix = $dir + '\'
    if ($processes | Where-Object { $_.ProcessId -ne $PID -and
        (($_.ExecutablePath -and $_.ExecutablePath.StartsWith($prefix, 'OrdinalIgnoreCase')) -or
         ($_.CommandLine -and $_.CommandLine.IndexOf($prefix, [StringComparison]::OrdinalIgnoreCase) -ge 0)) } |
        Select-Object -First 1) { Write-Output "SKIP active $dir"; $skipped++; continue }
    $scriptText = Get-Content -LiteralPath $marker -Raw
    $outputs = [regex]::Matches($scriptText, '/F[eo]"([^"]+)"') | ForEach-Object { $_.Groups[1].Value } | Sort-Object -Unique
    foreach ($output in $outputs) {
        # Archived builds can retain their original absolute paths in the command file.
        # Resolve only the declared output's basename beside this verified build marker.
        $declared = [IO.Path]::GetFullPath($output)
        $extension = [IO.Path]::GetExtension($declared)
        if ($extension -notin @('.exe','.obj')) { continue }
        $parent = if ($extension -eq '.obj') { Join-Path $dir 'obj' } else { $dir }
        $from = Join-Path $parent ([IO.Path]::GetFileName($declared))
        if (!(Test-Path -LiteralPath $from -PathType Leaf)) { continue }
        $item = Get-Item -LiteralPath $from -Force
        if (($item.Attributes -band [IO.FileAttributes]::ReparsePoint) -or
            ($item.Attributes -band [IO.FileAttributes]::SparseFile) -or $item.Length -gt 256MB) { Write-Output "SKIP unsafe $from"; $skipped++; continue }
        if ($parent -ne $dir -and ((Get-Item -LiteralPath $parent -Force).Attributes -band [IO.FileAttributes]::ReparsePoint)) {
            Write-Output "SKIP linked parent $from"; $skipped++; continue
        }
        $to = [IO.Path]::GetFullPath((Join-Path $dest ('smoke-history\' + [IO.Path]::GetRelativePath($source,$from))))
        if (!$to.StartsWith($dest + '\', 'OrdinalIgnoreCase') -or (Test-Path -LiteralPath $to)) {
            Write-Output "SKIP destination $from"; $skipped++; continue
        }
        if (!$Apply -or !$PSCmdlet.ShouldProcess($from, "Move to $to")) { Write-Output "PLAN $from -> $to"; continue }
        $hash = (Get-FileHash -LiteralPath $from -Algorithm SHA256).Hash
        $record = [pscustomobject]@{source=$from;destination=$to;length=$item.Length;sha256=$hash}
        $index++
        [IO.File]::WriteAllText((Join-Path $audit ($index.ToString('D6') + '.json')),
            ($record | ConvertTo-Json -Compress), [Text.UTF8Encoding]::new($false))
        [IO.Directory]::CreateDirectory((Split-Path -Parent $to)) | Out-Null
        Move-Item -LiteralPath $from -Destination $to -ErrorAction Stop
        if ((Get-FileHash -LiteralPath $to -Algorithm SHA256).Hash -ne $hash -or
            (Get-Item -LiteralPath $to).Length -ne $item.Length) { throw "Verification failed: $to" }
        $moved++
    }
}
Write-Output "Smoke build summary: moved=$moved skipped=$skipped audit=$audit"
