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
$markers = @(& $rg --files --hidden --no-ignore -g 'compile*.cmd' -g 'build*.cmd' -g 'run-tests.cmd' -g 'test.cmd' -g 'validate.cmd' -g 'run-ui*.cmd' -g 'run.cmd' -- $source)
if ($LASTEXITCODE -gt 1) { throw 'Inventory failed.' }
$files = [Collections.Generic.HashSet[string]]::new([StringComparer]::OrdinalIgnoreCase)
foreach ($marker in $markers) {
    $dir = [IO.Path]::GetFullPath((Split-Path -Parent $marker))
    $rel = [IO.Path]::GetRelativePath($source, $dir)
    if (!$dir.StartsWith($source + '\', 'OrdinalIgnoreCase') -or
        $rel -match '(^|[\\/])(\.git|\.venv|node_modules|source-backups|build-cache)([\\/]|$)' -or
        $rel -match '^Broker[\\/](bin|backups|record-backups)[\\/]') { continue }
    $text = Get-Content -LiteralPath $marker -Raw
    if ($text -notmatch '(?im)^\s*cl(?:\.exe)?\s') { continue }
    $names = [regex]::Matches($text, '/F[eo]"([^"]+)"|/out:"([^"]+)"', [Text.RegularExpressions.RegexOptions]::IgnoreCase) |
        ForEach-Object { [IO.Path]::GetFileName(($_.Groups | Select-Object -Skip 1 | Where-Object Success | Select-Object -First 1).Value) } |
        Where-Object { $_ -and [IO.Path]::GetExtension($_) -in @('.exe','.obj','.res','.pdb') } | Sort-Object -Unique
    $folders = @($dir) + @(Get-ChildItem -LiteralPath $dir -Directory -Force |
        Where-Object { $_.Name -match '^(obj($|-)|objects$|install-test-obj$)' -and
            !($_.Attributes -band [IO.FileAttributes]::ReparsePoint) } | ForEach-Object FullName)
    foreach ($folder in $folders) {
        foreach ($name in $names) {
            $file = Join-Path $folder $name
            if (Test-Path -LiteralPath $file -PathType Leaf) { [void]$files.Add($file) }
        }
    }
}
# Historical archives also contain compiler output without a local command file.
# Require a Windows compiler file signature before moving these files.
$compiled = @(& $rg --files --hidden --no-ignore -g '*.obj' -g '*.res' -g '*.pdb' -- $source)
if ($LASTEXITCODE -gt 1) { throw 'Compiler file inventory failed.' }
foreach ($file in $compiled) {
    $full = [IO.Path]::GetFullPath($file)
    if (!$full.StartsWith($source + '\', 'OrdinalIgnoreCase')) { throw 'Inventory escaped source root.' }
    $relative = [IO.Path]::GetRelativePath($source, $full)
    if ($relative -match '(^|[\\/])(\.git|\.venv|node_modules|build-cache|source-backups|backups|record-backups)([\\/]|$)' -or
        $relative -match '^wt-[^\\/]+[\\/]') { continue }
    $item = Get-Item -LiteralPath $full -Force
    if ($item.Length -lt 16 -or $item.Length -gt 256MB -or
        ($item.Attributes -band ([IO.FileAttributes]::ReparsePoint -bor [IO.FileAttributes]::SparseFile))) { continue }
    $stream = [IO.File]::OpenRead($full)
    try { $header = [byte[]]::new(32); $count = $stream.Read($header, 0, $header.Length) }
    finally { $stream.Dispose() }
    $coff = $header[0] -eq 0x64 -and $header[1] -in @(0x86,0xaa) -or
            $header[0] -eq 0x4c -and $header[1] -eq 0x01 -or
            $header[0] -eq 0 -and $header[1] -eq 0 -and $header[2] -eq 0xff -and $header[3] -eq 0xff
    $resource = $header[0] -eq 0 -and $header[1] -eq 0 -and $header[2] -eq 0 -and $header[3] -eq 0 -and
                $header[4] -eq 0x20 -and $header[5] -eq 0 -and $header[6] -eq 0 -and $header[7] -eq 0
    $pdb = [Text.Encoding]::ASCII.GetString($header).StartsWith('Microsoft C/C++ MSF')
    if (($item.Extension -eq '.obj' -and $coff) -or ($item.Extension -eq '.res' -and $resource) -or
        ($item.Extension -eq '.pdb' -and $pdb)) { [void]$files.Add($full) }
}
$processes = @(Get-CimInstance Win32_Process)
$stamp = (Get-Date).ToUniversalTime().ToString('yyyyMMdd-HHmmss-fff') + '-' + [guid]::NewGuid().ToString('N').Substring(0,6)
$audit = Join-Path $dest ('compiler-audit-' + $stamp)
if ($Apply) { [IO.Directory]::CreateDirectory($audit) | Out-Null }
$moved = 0; $skipped = 0; $index = 0
foreach ($from in $files) {
    if (!$from.StartsWith($source + '\', 'OrdinalIgnoreCase')) { throw 'Source escaped build root.' }
    $to = [IO.Path]::GetFullPath((Join-Path $dest ('compiler-history\' + [IO.Path]::GetRelativePath($source,$from))))
    if (!$to.StartsWith($dest + '\', 'OrdinalIgnoreCase') -or (Test-Path -LiteralPath $to)) { Write-Output "SKIP destination $from"; $skipped++; continue }
    $item = Get-Item -LiteralPath $from -Force
    $cursor = $item; $safe = $true
    while ($cursor.FullName.Length -gt $source.Length) {
        if ($cursor.Attributes -band ([IO.FileAttributes]::ReparsePoint -bor [IO.FileAttributes]::SparseFile)) { $safe = $false; break }
        $cursor = Get-Item -LiteralPath (Split-Path -Parent $cursor.FullName) -Force
    }
    if (!$safe -or $item.Length -gt 256MB -or
        ($processes | Where-Object { $_.ProcessId -ne $PID -and $_.ExecutablePath -and
            $_.ExecutablePath.Equals($from,'OrdinalIgnoreCase') } | Select-Object -First 1)) {
        Write-Output "SKIP unsafe or active $from"; $skipped++; continue
    }
    if (!$Apply -or !$PSCmdlet.ShouldProcess($from, "Move to $to")) { Write-Output "PLAN $from -> $to"; continue }
    $hash = (Get-FileHash -LiteralPath $from -Algorithm SHA256).Hash
    $index++
    $record = [pscustomobject]@{source=$from;destination=$to;length=$item.Length;sha256=$hash}
    [IO.File]::WriteAllText((Join-Path $audit ($index.ToString('D6') + '.json')),
        ($record | ConvertTo-Json -Compress), [Text.UTF8Encoding]::new($false))
    [IO.Directory]::CreateDirectory((Split-Path -Parent $to)) | Out-Null
    Move-Item -LiteralPath $from -Destination $to -ErrorAction Stop
    if ((Get-FileHash -LiteralPath $to -Algorithm SHA256).Hash -ne $hash -or
        (Get-Item -LiteralPath $to).Length -ne $item.Length) { throw "Verification failed: $to" }
    $moved++
}
Write-Output "Compiler output summary: moved=$moved skipped=$skipped audit=$audit"
