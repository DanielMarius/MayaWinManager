param(
    [string]$OutputDirectory = ''
)

$ErrorActionPreference = 'Stop'
$repoRoot = $PSScriptRoot
if ([string]::IsNullOrWhiteSpace($OutputDirectory)) { $OutputDirectory = [IO.Path]::GetTempPath() }
$version = (Get-Content -LiteralPath (Join-Path $repoRoot 'VERSION') -Raw).Trim()
$channel = (Get-Content -LiteralPath (Join-Path $repoRoot 'CHANNEL') -Raw).Trim()
. (Join-Path $repoRoot 'release-lane.ps1')
Assert-MayaWinManagerReleaseLane -Version $version -Channel $channel -RefName $env:GITHUB_REF_NAME `
    -RefType $env:GITHUB_REF_TYPE -RepoRoot $repoRoot

$rootFiles = @(
    'MayaNative.exe', 'MayaManagerWorker.exe', 'MayaMobileBridge.exe', 'VERSION', 'CHANNEL', 'REVISION', 'LICENSE',
    'README.md', 'CHANGELOG.md', 'REQUIREMENTS.md', 'SOUL.md', 'tools/build-storage.ps1', 'tools/publish-latest-build.ps1', 'tools/install-instant-companion.ps1', 'tools/test-instant-companion.ps1', 'tools/build-retention.ps1'
)
$packageEntries = [System.Collections.Generic.List[object]]::new()
foreach ($relative in $rootFiles) {
    $path = Join-Path $repoRoot $relative
    if (!(Test-Path -LiteralPath $path -PathType Leaf)) { throw "Release package input is missing: $relative" }
    $packageEntries.Add([pscustomobject]@{ Source = $path; Name = $relative.Replace('\', '/') })
}

foreach ($name in @('MayaNative.exe', 'MayaManagerWorker.exe', 'MayaMobileBridge.exe')) {
    $path = Join-Path $repoRoot $name
    $signature = Get-AuthenticodeSignature -LiteralPath $path
    if ($signature.Status -ne 'Valid') { throw "$name does not have a valid Authenticode signature: $($signature.Status)" }
    if ($signature.SignerCertificate.Subject -notlike '*CN=Maya Win-Manager Local Publisher*') {
        throw "$name has an unexpected Authenticode publisher: $($signature.SignerCertificate.Subject)"
    }
    $fileVersion = (Get-Item -LiteralPath $path).VersionInfo.FileVersion
    $productVersion = (Get-Item -LiteralPath $path).VersionInfo.ProductVersion
    if ($fileVersion -ne $version -or $productVersion -ne $version) {
        throw "$name version metadata does not match VERSION $version."
    }
}

$trackedSource = @(& git -C $repoRoot ls-files -- src/ Broker/src/ Broker/build.ps1 Broker/build-media.ps1 skills/)
if ($LASTEXITCODE -ne 0) { throw 'Git could not enumerate the tracked Manager and Broker source files.' }
$trackedSource = @($trackedSource | Where-Object { ![string]::IsNullOrWhiteSpace($_) })
if ($trackedSource.Count -eq 0) { throw 'No tracked Manager or Broker source files were found.' }
foreach ($relative in $trackedSource) {
    if ($relative -notmatch '^(src/|Broker/src/|Broker/build\.ps1$|Broker/build-media\.ps1$|skills/)') {
        throw "Unexpected release source path: $relative"
    }
    if ($relative -match '^Broker/(runtime|assets|bin|models|gallery|slots|logs)/|(^|/)(HF\.txt|config\.local\.json|mcp-config[^/]*\.json)$') {
        throw "Private or generated data is not allowed in a release package: $relative"
    }
    $path = Join-Path $repoRoot $relative.Replace('/', '\')
    if (!(Test-Path -LiteralPath $path -PathType Leaf)) { throw "Tracked release source is missing: $relative" }
    $packageEntries.Add([pscustomobject]@{ Source = $path; Name = $relative.Replace('\', '/') })
}

Add-Type -AssemblyName System.IO.Compression
Add-Type -AssemblyName System.IO.Compression.FileSystem
New-Item -ItemType Directory -Path $OutputDirectory -Force | Out-Null
$archiveName = "MayaWinManager-$version-win-x64.zip"
$archivePath = Join-Path $OutputDirectory $archiveName
$checksumPath = $archivePath + '.sha256'
if ((Test-Path -LiteralPath $archivePath) -or (Test-Path -LiteralPath $checksumPath)) {
    throw "Release output already exists; refusing to overwrite: $archivePath"
}

$archive = [System.IO.Compression.ZipFile]::Open($archivePath, [System.IO.Compression.ZipArchiveMode]::Create)
try {
    foreach ($entry in $packageEntries) {
        [System.IO.Compression.ZipFileExtensions]::CreateEntryFromFile(
            $archive, $entry.Source, $entry.Name, [System.IO.Compression.CompressionLevel]::Optimal) | Out-Null
    }
}
finally { $archive.Dispose() }

$verify = [System.IO.Compression.ZipFile]::OpenRead($archivePath)
try {
    $names = @($verify.Entries | ForEach-Object { $_.FullName })
    if ($names.Count -ne $packageEntries.Count) { throw 'Release archive entry count does not match the package manifest.' }
    foreach ($required in @('MayaNative.exe', 'MayaManagerWorker.exe', 'MayaMobileBridge.exe', 'VERSION', 'CHANNEL', 'LICENSE', 'README.md', 'CHANGELOG.md', 'REQUIREMENTS.md', 'src/mobile/MayaMobileBridge.cs', 'src/android/settings.gradle', 'src/native/maya_mobile.h', 'src/third_party/nlohmann/json.hpp', 'src/third_party/webview2/LICENSE.txt', 'src/third_party/webview2/NOTICE.txt', 'src/native/webview2_sdk.ps1', 'src/native/maya_agent_webview.h', 'src/native/maya_agent.h', 'src/native/maya_agent_web.h', 'src/native/maya_agent_mcp.h', 'src/native/agent_skills.h', 'skills/README.md', 'skills/web-research/SKILL.md', 'skills/browser-mcp/SKILL.md', 'skills/maya-vision/SKILL.md', 'skills/broker-media/SKILL.md', 'Broker/src/main.cpp', 'Broker/build.ps1', 'Broker/build-media.ps1')) {
        if ($names -notcontains $required) { throw "Release archive is missing required content: $required" }
    }
    if ($names | Where-Object { $_ -match '^Broker/(runtime|assets|bin|models|gallery|slots|logs)/|(^|/)(HF\.txt|config\.local\.json|mcp-config[^/]*\.json)$' }) {
        throw 'Release archive contains a local runtime, model, or credential path.'
    }
}
finally { $verify.Dispose() }

$hash = (Get-FileHash -LiteralPath $archivePath -Algorithm SHA256).Hash.ToLowerInvariant()
[IO.File]::WriteAllText($checksumPath, "$hash *$archiveName`r`n", [Text.UTF8Encoding]::new($false))
Write-Output "Release package: $archivePath"
Write-Output "SHA256 sidecar: $checksumPath"
Write-Output "SHA256: $hash"
Write-Output "Files: $($packageEntries.Count); native Maya Agent runtime; no DeepSeek Harness or Node runtime; private Broker models and generated media binaries excluded."
