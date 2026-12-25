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
$found = @(& $rg --files --hidden --no-ignore -g MayaNative.exe -g MayaManagerWorker.exe -g MayaMobileBridge.exe -g MayaBroker.exe -g MayaBroker.verify.exe -g MayaNative-polished.exe -g MayaManager.exe -g MayaControl.exe -g 'MayaWinManager-*-Setup*.exe' -g 'MayaWinManager-*-win-x64*.zip' -g '*Tests.exe' -g '*Test.exe' -g '*_tests.exe' -g '*_smoke.exe' -g 'MayaNative-validation.exe' -g '*.apk' -- $source)
if ($LASTEXITCODE -gt 1) { throw 'Build inventory failed.' }
$processes = @(Get-CimInstance Win32_Process)
$paths = [Collections.Generic.HashSet[string]]::new([StringComparer]::OrdinalIgnoreCase)
# The old migration archive contains compiler outputs alongside preserved source and test data.
$legacy = Join-Path $source 'legacy-maya-xs-migration-20261216\residual-native'
if (Test-Path -LiteralPath $legacy -PathType Container) {
    foreach ($group in Get-ChildItem -LiteralPath $legacy -Directory -Force) {
        $command = Join-Path $group.FullName 'compile.cmd'
        if (!(Test-Path -LiteralPath $command -PathType Leaf)) { continue }
        $text = Get-Content -LiteralPath $command -Raw
        $outputs = [regex]::Matches($text, '/Fe"([^"]+)"', [Text.RegularExpressions.RegexOptions]::IgnoreCase)
        foreach ($output in $outputs) {
            $name = [IO.Path]::GetFileName($output.Groups[1].Value)
            if ([IO.Path]::GetExtension($name) -ne '.exe') { continue }
            foreach ($folder in @($group.FullName, (Join-Path $group.FullName 'obj'), (Join-Path $group.FullName 'install-test-obj'))) {
                $file = Join-Path $folder $name
                if (Test-Path -LiteralPath $file -PathType Leaf) { [void]$paths.Add($file) }
            }
        }
        foreach ($folder in @($group.FullName, (Join-Path $group.FullName 'obj'), (Join-Path $group.FullName 'install-test-obj'))) {
            if (!(Test-Path -LiteralPath $folder -PathType Container)) { continue }
            if ((Get-Item -LiteralPath $folder -Force).Attributes -band [IO.FileAttributes]::ReparsePoint) { continue }
            foreach ($file in Get-ChildItem -LiteralPath $folder -File -Force |
                Where-Object Extension -in @('.obj','.res','.pdb','.lib','.exp')) {
                [void]$paths.Add($file.FullName)
            }
        }
    }
}
foreach ($path in $found) {
    $full = [IO.Path]::GetFullPath($path)
    if (!$full.StartsWith($source + '\', 'OrdinalIgnoreCase')) { throw 'Inventory escaped source root.' }
    $relative = [IO.Path]::GetRelativePath($source, $full)
    if ($relative -match '(^|[\\/])(node_modules|\.git|\.venv|build-cache)([\\/]|$)|^(Broker[\\/](bin|backups|record-backups))[\\/]') { continue }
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
