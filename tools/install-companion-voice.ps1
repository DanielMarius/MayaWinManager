[CmdletBinding()]
param(
    [string]$CacheDirectory = '',
    [string]$Destination = (Join-Path (Split-Path -Parent $PSScriptRoot) 'runtime\voice\kokoro-v1')
)

$ErrorActionPreference = 'Stop'
$ProgressPreference = 'SilentlyContinue'
[Net.ServicePointManager]::SecurityProtocol = [Net.SecurityProtocolType]::Tls12
$destinationPath = [IO.Path]::GetFullPath($Destination)
if (Test-Path -LiteralPath $destinationPath) { throw "Destination already exists: $destinationPath. Choose an unused path." }
$stage = Join-Path (Split-Path -Parent $destinationPath) ('voice-stage-' + [Guid]::NewGuid().ToString('N'))
[IO.Directory]::CreateDirectory($stage) | Out-Null
$assets = @(
    @{Name='sherpa-onnx-v1.13.5-win-x64-shared-MT-Release.tar.bz2'; Url='https://github.com/k2-fsa/sherpa-onnx/releases/download/v1.13.5/sherpa-onnx-v1.13.5-win-x64-shared-MT-Release.tar.bz2'; Hash='70B7193E40CE5C393A218C6383069A64CF6479962AE87CDC19373B8B57E3F285'},
    @{Name='kokoro-en-v0_19.tar.bz2'; Url='https://github.com/k2-fsa/sherpa-onnx/releases/download/tts-models/kokoro-en-v0_19.tar.bz2'; Hash='912804855A04745FA77A30BE545B3F9A5D15C4D66DB00B88CBCD4921DF605AC7'},
    @{Name='lexicon-en-us.txt'; Url='https://github.com/k2-fsa/sherpa-onnx/releases/download/tts-models/lexicon-en-us.txt'; Hash='8B67AE549A465EEE78F92ECB74644AD90C3C58CE65F19C68BAF85878A10EF73A'},
    @{Name='sharpziplib.1.4.2.nupkg'; Url='https://api.nuget.org/v3-flatcontainer/sharpziplib/1.4.2/sharpziplib.1.4.2.nupkg'; Hash='FE0895AA2930A2B1B65CAA9F37DB8BCA35125EBDF9CC1B99D855F6AFC5FF5946'}
)
$files = @{}
foreach ($asset in $assets) {
    $cached = if ($CacheDirectory) { Join-Path $CacheDirectory $asset.Name } else { '' }
    $path = if ($cached -and (Test-Path -LiteralPath $cached -PathType Leaf)) { $cached } else { Join-Path $stage $asset.Name }
    if ($path -ne $cached) {
        Write-Host "Downloading $($asset.Name)"
        Invoke-WebRequest -UseBasicParsing -Uri $asset.Url -OutFile $path
    }
    if ((Get-FileHash -LiteralPath $path -Algorithm SHA256).Hash -ne $asset.Hash) { throw "Hash mismatch: $($asset.Name)" }
    $files[$asset.Name] = $path
}
Add-Type -AssemblyName System.IO.Compression.FileSystem
$zip = [IO.Compression.ZipFile]::OpenRead($files['sharpziplib.1.4.2.nupkg'])
try {
    $entry = $zip.GetEntry('lib/netstandard2.0/ICSharpCode.SharpZipLib.dll')
    if (!$entry) { throw 'SharpZipLib assembly missing.' }
    $assembly = Join-Path $stage 'ICSharpCode.SharpZipLib.dll'
    [IO.Compression.ZipFileExtensions]::ExtractToFile($entry, $assembly)
} finally { $zip.Dispose() }
# Load the hash-verified package assembly from bytes for Windows PowerShell.
[Reflection.Assembly]::Load([IO.File]::ReadAllBytes($assembly)) | Out-Null
$tar = Join-Path $env:SystemRoot 'System32\tar.exe'
foreach ($name in @($assets[0].Name, $assets[1].Name)) {
    $archive = Join-Path $stage ($name -replace '\.bz2$', '')
    $source = [IO.File]::OpenRead($files[$name])
    $output = [IO.File]::Open($archive, [IO.FileMode]::CreateNew)
    $bz = $null
    try {
        $bz = New-Object ICSharpCode.SharpZipLib.BZip2.BZip2InputStream($source)
        $bz.CopyTo($output)
    } finally { if ($bz) { $bz.Dispose() }; $source.Dispose(); $output.Dispose() }
    $list = & $tar -tf $archive
    if ($LASTEXITCODE -ne 0 -or !$list) { throw "Cannot inspect $name" }
    foreach ($item in $list) {
        if ($item -match '(^[/\\]|^[A-Za-z]:|(^|[/\\])\.\.([/\\]|$))') { throw "Unsafe archive path in $name" }
    }
    $extract = Join-Path $stage ($name + '.files')
    [IO.Directory]::CreateDirectory($extract) | Out-Null
    & $tar -xf $archive -C $extract
    if ($LASTEXITCODE -ne 0) { throw "Cannot extract $name" }
}
$bin = Join-Path $destinationPath 'bin'
$model = Join-Path $destinationPath 'model'
[IO.Directory]::CreateDirectory($bin) | Out-Null
[IO.Directory]::CreateDirectory($model) | Out-Null
$runtime = Join-Path $stage ($assets[0].Name + '.files\sherpa-onnx-v1.13.5-win-x64-shared-MT-Release')
$kokoro = Join-Path $stage ($assets[1].Name + '.files\kokoro-en-v0_19')
foreach ($name in @('sherpa-onnx-c-api.dll','onnxruntime.dll')) {
    [IO.File]::Copy((Join-Path $runtime ('lib\' + $name)), (Join-Path $bin $name), $false)
}
foreach ($name in @('model.onnx','voices.bin','tokens.txt','LICENSE','README.md')) {
    [IO.File]::Copy((Join-Path $kokoro $name), (Join-Path $model $name), $false)
}
Copy-Item -LiteralPath (Join-Path $kokoro 'espeak-ng-data') -Destination $model -Recurse
[IO.File]::Copy($files['lexicon-en-us.txt'], (Join-Path $model 'lexicon-en-us.txt'), $false)
Write-Host "Companion voice installed at $destinationPath. Restart only Win-Manager to use it."
Write-Host "Verified download and extraction staging retained at $stage."
