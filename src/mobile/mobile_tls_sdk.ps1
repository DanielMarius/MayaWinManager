param([Parameter(Mandatory = $true)][string]$Destination)

$ErrorActionPreference = 'Stop'
$hash = 'F091FFCCAB4D03993E660BACE277659A79DEE0972F54D7F1F4BD46D680966241'
if (Test-Path -LiteralPath $Destination) { throw "TLS SDK destination already exists: $Destination" }
[IO.Directory]::CreateDirectory($Destination) | Out-Null
$package = Join-Path $Destination 'bouncycastle.nupkg'
if ($env:MAYA_BC_NUPKG) {
    if ((Get-FileHash -LiteralPath $env:MAYA_BC_NUPKG -Algorithm SHA256).Hash -ne $hash) { throw 'Unexpected Bouncy Castle package hash.' }
    [IO.File]::Copy($env:MAYA_BC_NUPKG, $package, $false)
} else {
    Invoke-WebRequest -Uri 'https://api.nuget.org/v3-flatcontainer/bouncycastle.cryptography/2.7.0/bouncycastle.cryptography.2.7.0.nupkg' -OutFile $package
}
if ((Get-FileHash -LiteralPath $package -Algorithm SHA256).Hash -ne $hash) { throw 'Unexpected Bouncy Castle package hash.' }
Add-Type -AssemblyName System.IO.Compression.FileSystem
$archive = [IO.Compression.ZipFile]::OpenRead($package)
try {
    $entry = $archive.GetEntry('lib/net461/BouncyCastle.Cryptography.dll')
    if (!$entry) { throw 'Bouncy Castle .NET Framework assembly is missing.' }
    [IO.Compression.ZipFileExtensions]::ExtractToFile($entry, (Join-Path $Destination 'BouncyCastle.Cryptography.dll'), $false)
} finally { $archive.Dispose() }
