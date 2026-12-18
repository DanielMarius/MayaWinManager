param([Parameter(Mandatory = $true)][string]$Destination)

$ErrorActionPreference = 'Stop'
$version = '1.0.4402.50'
$hash = 'CE932A5FC2E49A050839434EEC3D31F8FF0B7CB8E2FFCC79CB541B256F4B1F2B'
if (Test-Path -LiteralPath $Destination) { throw "SDK destination already exists: $Destination" }
[IO.Directory]::CreateDirectory($Destination) | Out-Null
$package = Join-Path $Destination 'webview2.nupkg'
if ($env:MAYA_WEBVIEW2_NUPKG) {
    if ((Get-FileHash -LiteralPath $env:MAYA_WEBVIEW2_NUPKG -Algorithm SHA256).Hash -ne $hash) {
        throw 'The supplied WebView2 SDK package has an unexpected hash.'
    }
    [IO.File]::Copy($env:MAYA_WEBVIEW2_NUPKG, $package, $false)
} else {
    $uri = "https://api.nuget.org/v3-flatcontainer/microsoft.web.webview2/$version/microsoft.web.webview2.$version.nupkg"
    Invoke-WebRequest -Uri $uri -OutFile $package
}
if ((Get-FileHash -LiteralPath $package -Algorithm SHA256).Hash -ne $hash) {
    throw 'The WebView2 SDK package has an unexpected hash.'
}
Add-Type -AssemblyName System.IO.Compression.FileSystem
$archive = [IO.Compression.ZipFile]::OpenRead($package)
try {
    foreach ($entryName in @('build/native/include/WebView2.h', 'build/native/x64/WebView2LoaderStatic.lib')) {
        $entry = $archive.GetEntry($entryName)
        if (!$entry) { throw "The WebView2 SDK is missing $entryName." }
        $target = Join-Path $Destination ($entryName -replace '^build/native/', '')
        [IO.Directory]::CreateDirectory([IO.Path]::GetDirectoryName($target)) | Out-Null
        [IO.Compression.ZipFileExtensions]::ExtractToFile($entry, $target, $false)
    }
} finally { $archive.Dispose() }
