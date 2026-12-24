param(
    [string]$VcVars64Path = 'C:\Program Files\Microsoft Visual Studio\2022\Community\VC\Auxiliary\Build\vcvars64.bat',
    [string]$BuildRoot = '',
    [switch]$KeepBuildScratch,
    [switch]$CandidateOnly,
    [switch]$AllowUnsigned
)

$ErrorActionPreference = 'Stop'
$root = $PSScriptRoot
$mayaRoot = Split-Path -Parent $root
$source = Join-Path $root 'src'
$BuildRoot = if ([string]::IsNullOrWhiteSpace($BuildRoot)) {
    Join-Path $root 'builds\WinManager'
} elseif ([IO.Path]::IsPathRooted($BuildRoot)) {
    [IO.Path]::GetFullPath($BuildRoot)
} else {
    [IO.Path]::GetFullPath((Join-Path $root $BuildRoot))
}
$version = (Get-Content -LiteralPath (Join-Path $root 'VERSION') -Raw).Trim()
$channelPath = Join-Path $root 'CHANNEL'
if (!(Test-Path -LiteralPath $channelPath -PathType Leaf)) { throw 'CHANNEL file is missing.' }
$channel = (Get-Content -LiteralPath $channelPath -Raw).Trim()
$revision = (Get-Content -LiteralPath (Join-Path $root 'REVISION') -Raw).Trim()
if ($revision -notmatch '^(0|[1-9][0-9]{0,8})$') { throw 'REVISION must be a nonnegative integer.' }
. (Join-Path $root 'release-lane.ps1')
Assert-MayaWinManagerReleaseLane -Version $version -Channel $channel -RefName $env:GITHUB_REF_NAME `
    -RefType $env:GITHUB_REF_TYPE -RepoRoot $root

function Get-Sha256Hex([string]$Path) {
    $sha = [Security.Cryptography.SHA256]::Create()
    try {
        $stream = [IO.File]::OpenRead($Path)
        try { return [BitConverter]::ToString($sha.ComputeHash($stream)).Replace('-', '') }
        finally { $stream.Dispose() }
    }
    finally { $sha.Dispose() }
}

if ($version -notmatch '^\d+\.\d+\.\d+$') { throw "Invalid VERSION value: $version" }
if (!$CandidateOnly -and !(Test-Path -LiteralPath (Join-Path $mayaRoot 'maya.py') -PathType Leaf)) {
    throw 'Place WinManager directly under the Maya folder containing maya.py.'
}
if (!(Test-Path -LiteralPath $VcVars64Path -PathType Leaf)) { throw "Visual Studio x64 setup not found: $VcVars64Path" }

# Signed executables built under a Low-integrity workspace can inherit that
# label and lose access to the user's DPAPI pairing identity at startup.
function Set-MayaSignedExecutableIntegrity([string]$Path) {
    $allowed = @('MayaNative.exe', 'MayaManagerWorker.exe', 'MayaMobileBridge.exe')
    if (!$signingCertificate -or $allowed -notcontains [IO.Path]::GetFileName($Path) -or
        ((Get-Item -LiteralPath $Path).Attributes -band [IO.FileAttributes]::ReparsePoint)) {
        throw "Cannot label an unverified executable: $Path"
    }
    $signature = Get-AuthenticodeSignature -LiteralPath $Path
    if ($signature.Status -ne 'Valid' -or !$signature.SignerCertificate -or
        $signature.SignerCertificate.Thumbprint -ne $signingCertificate.Thumbprint) {
        throw "Cannot label an executable without the expected local signature: $Path"
    }
    & (Join-Path $env:SystemRoot 'System32\icacls.exe') $Path /setintegritylevel M | Out-Null
    if ($LASTEXITCODE -ne 0) { throw "Could not set standard integrity on $Path." }
}
$parts = $version.Split('.')
$fileVersion = "$($parts[0]),$($parts[1]),$($parts[2]),0"
$manifestVersion = "$($parts[0]).$($parts[1]).$($parts[2]).0"
$localSigningSubject = 'CN=Maya Win-Manager Local Publisher'
$signingEku = '1.3.6.1.5.5.7.3.3'
$certificateStore = [Security.Cryptography.X509Certificates.X509Store]::new(
    [Security.Cryptography.X509Certificates.StoreName]::My,
    [Security.Cryptography.X509Certificates.StoreLocation]::CurrentUser
)
try {
    $certificateStore.Open([Security.Cryptography.X509Certificates.OpenFlags]::ReadOnly)
    $signingCertificate = $certificateStore.Certificates |
        Where-Object {
            $ekuExtension = $_.Extensions | Where-Object { $_.Oid.Value -eq '2.5.29.37' } | Select-Object -First 1
            $hasSigningEku = if ($ekuExtension) {
                @($ekuExtension.EnhancedKeyUsages | Where-Object { $_.Value -eq $signingEku }).Count -gt 0
            } else { $false }
            $_.Subject -eq $localSigningSubject -and $_.HasPrivateKey -and $_.NotAfter -gt (Get-Date) -and
                $hasSigningEku
        } |
        Sort-Object NotAfter -Descending | Select-Object -First 1
}
finally { $certificateStore.Close() }
$signTool = Get-Command signtool.exe -ErrorAction SilentlyContinue | Select-Object -ExpandProperty Source -First 1
if (!$signTool) {
    $kitBin = Join-Path ([Environment]::GetFolderPath([Environment+SpecialFolder]::ProgramFilesX86)) 'Windows Kits\10\bin'
    $signTool = Get-ChildItem -LiteralPath $kitBin -Filter signtool.exe -File -Recurse -ErrorAction SilentlyContinue |
        Where-Object { $_.DirectoryName -match '\\x64$' } |
        Sort-Object FullName -Descending | Select-Object -ExpandProperty FullName -First 1
}
$ciUnsignedBuild = $AllowUnsigned -and $CandidateOnly -and
    $env:GITHUB_ACTIONS -eq 'true' -and
    ![string]::IsNullOrWhiteSpace($env:GITHUB_WORKSPACE) -and
    ![string]::IsNullOrWhiteSpace($env:GITHUB_RUN_ID)
if ($AllowUnsigned -and !$ciUnsignedBuild) {
    throw '-AllowUnsigned is reserved for candidate-only artifacts built by GitHub Actions.'
}
if ($ciUnsignedBuild) {
    $signingCertificate = $null
} else {
    if (!$signingCertificate) {
        throw 'A local code-signing certificate with a private key is required for every launchable build.'
    }
    if (!$signTool) { throw 'A local signing certificate exists, but SignTool is unavailable.' }
    foreach ($storeName in @('Root', 'TrustedPublisher')) {
        $store = [Security.Cryptography.X509Certificates.X509Store]::new($storeName, 'CurrentUser')
        try {
            $store.Open([Security.Cryptography.X509Certificates.OpenFlags]::ReadOnly)
            $trusted = $store.Certificates.Find([Security.Cryptography.X509Certificates.X509FindType]::FindByThumbprint,
                $signingCertificate.Thumbprint, $false).Count -gt 0
            if (!$trusted) { throw "The local signing certificate must be trusted in CurrentUser $storeName before building." }
        } finally { $store.Close() }
    }
}
$stamp = (Get-Date).ToString('yyyyMMdd-HHmmss-fff') + '-' + [guid]::NewGuid().ToString('N').Substring(0,6)
New-Item -ItemType Directory -Path $BuildRoot -Force | Out-Null
$build = Join-Path $BuildRoot ('.build-' + $stamp)
$release = $root
New-Item -ItemType Directory -Path $build | Out-Null
New-Item -ItemType Directory -Path (Join-Path $build 'obj-app'),(Join-Path $build 'obj-worker'),(Join-Path $build 'obj-icon') | Out-Null
$webviewSdk = Join-Path $build 'webview2'
& (Join-Path $source 'native\webview2_sdk.ps1') -Destination $webviewSdk
$mobileTlsSdk = Join-Path $build 'mobile-tls'
& (Join-Path $source 'mobile\mobile_tls_sdk.ps1') -Destination $mobileTlsSdk

$manifest = @"
<?xml version="1.0" encoding="UTF-8" standalone="yes"?>
<assembly xmlns="urn:schemas-microsoft-com:asm.v1" manifestVersion="1.0">
  <assemblyIdentity version="$manifestVersion" processorArchitecture="amd64" name="DanielMarius.MayaWinManager" type="win32" />
  <dependency>
    <dependentAssembly>
      <assemblyIdentity type="win32" name="Microsoft.Windows.Common-Controls" version="6.0.0.0" processorArchitecture="amd64" publicKeyToken="6595b64144ccf1df" language="*" />
    </dependentAssembly>
  </dependency>
  <trustInfo xmlns="urn:schemas-microsoft-com:asm.v3">
    <security><requestedPrivileges><requestedExecutionLevel level="asInvoker" uiAccess="false" /></requestedPrivileges></security>
  </trustInfo>
</assembly>
"@
$manifestPath = Join-Path $build 'MayaNative.manifest'
[IO.File]::WriteAllText($manifestPath, $manifest, [Text.Encoding]::UTF8)

$versionBlock = @"
1 VERSIONINFO
FILEVERSION $fileVersion
PRODUCTVERSION $fileVersion
FILEFLAGSMASK 0x3fL
FILEFLAGS $(if ($channel -eq 'dev') { '0x8L' } else { '0x0L' })
FILEOS 0x00040004L
FILETYPE 0x00000001L
FILESUBTYPE 0x00000000L
BEGIN
  BLOCK "StringFileInfo"
  BEGIN
    BLOCK "040904B0"
    BEGIN
      VALUE "CompanyName", "DanielMarius\0"
      VALUE "Comments", "$channel\0"
      VALUE "FileVersion", "$version\0"
      VALUE "ProductName", "Maya Win-Manager\0"
      VALUE "ProductVersion", "$version\0"
      VALUE "PrivateBuild", "$(if ($channel -eq 'dev') { "Rev $revision" } else { '' })\0"
    END
  END
  BLOCK "VarFileInfo"
  BEGIN
    VALUE "Translation", 0x409, 1200
  END
END
"@
$nativeRc = @"
101 ICON "$($build.Replace('\','/'))/Maya.ico"
102 ICON "$($build.Replace('\','/'))/DeepSeek.ico"
103 ICON "$($build.Replace('\','/'))/Qwen.ico"
104 ICON "$($build.Replace('\','/'))/GLM.ico"
105 ICON "$($build.Replace('\','/'))/MiniMax.ico"
106 ICON "$($build.Replace('\','/'))/Hy4.ico"
107 ICON "$($build.Replace('\','/'))/InclusionAI.ico"
108 ICON "$($build.Replace('\','/'))/ThinkingMachines.ico"
301 RCDATA "$($source.Replace('\','/'))/assets/companions/geralt.png"
302 RCDATA "$($source.Replace('\','/'))/assets/companions/spike.png"
303 RCDATA "$($source.Replace('\','/'))/assets/companions/kakashi.png"
304 RCDATA "$($source.Replace('\','/'))/assets/companions/levi.png"
305 RCDATA "$($source.Replace('\','/'))/assets/companions/gojou.png"
306 RCDATA "$($source.Replace('\','/'))/assets/companions/tifa.png"
307 RCDATA "$($source.Replace('\','/'))/assets/companions/nier.png"
308 RCDATA "$($source.Replace('\','/'))/assets/companions/motoko.png"
309 RCDATA "$($source.Replace('\','/'))/assets/companions/mel.png"
310 RCDATA "$($source.Replace('\','/'))/assets/companions/zelda.png"
1 24 "$($manifestPath.Replace('\','/'))"
$versionBlock
"@
$workerRc = @"
1 24 "$($manifestPath.Replace('\','/'))"
$versionBlock
"@
$nativeRcPath = Join-Path $build 'MayaNative.rc'
$workerRcPath = Join-Path $build 'MayaManagerWorker.rc'
[IO.File]::WriteAllText($nativeRcPath, $nativeRc, [Text.Encoding]::ASCII)
[IO.File]::WriteAllText($workerRcPath, $workerRc, [Text.Encoding]::ASCII)

$cmd = @"
@echo off
call "$VcVars64Path" >nul
if errorlevel 1 exit /b 1
set "CL=/DNOMINMAX"
cd /d "$root"
cl /nologo /std:c++17 /utf-8 /EHsc /O2 /MT /W3 /DUNICODE /D_UNICODE /DNOMINMAX /Fo"$build\obj-icon\\" src\icon_builder.cpp /Fe"$build\IconBuilder.exe"
if errorlevel 1 exit /b 1
"$build\IconBuilder.exe" "$build\Maya.ico" "$source\assets\maya-icon-192.png"
if errorlevel 1 exit /b 1
"$build\IconBuilder.exe" "$build\DeepSeek.ico" "$source\assets\provider-icons\logo-deepseek.png"
if errorlevel 1 exit /b 1
"$build\IconBuilder.exe" "$build\Qwen.ico" "$source\assets\provider-icons\logo-qwen.png"
if errorlevel 1 exit /b 1
"$build\IconBuilder.exe" "$build\GLM.ico" "$source\assets\provider-icons\logo-glm.png"
if errorlevel 1 exit /b 1
"$build\IconBuilder.exe" "$build\MiniMax.ico" "$source\assets\provider-icons\logo-minimax.png"
if errorlevel 1 exit /b 1
"$build\IconBuilder.exe" "$build\Hy4.ico" "$source\assets\provider-icons\logo-hy4.png"
if errorlevel 1 exit /b 1
"$build\IconBuilder.exe" "$build\InclusionAI.ico" "$source\assets\provider-icons\logo-inclusionai.png"
if errorlevel 1 exit /b 1
"$build\IconBuilder.exe" "$build\ThinkingMachines.ico" "$source\assets\provider-icons\logo-thinkingmachines.png"
if errorlevel 1 exit /b 1
rc /nologo /fo "$build\MayaNative.res" "$nativeRcPath"
if errorlevel 1 exit /b 1
rc /nologo /fo "$build\MayaManagerWorker.res" "$workerRcPath"
if errorlevel 1 exit /b 1
cl /nologo /std:c++17 /utf-8 /EHsc /O2 /MT /bigobj /W3 /DUNICODE /D_UNICODE /DNOMINMAX /I"$webviewSdk\include" /Fo"$build\obj-app\\" "$source\native\MayaNative.cpp" "$source\third_party\qrcodegen\qrcodegen.cpp" /Fe"$build\MayaNative.exe" /link "$build\MayaNative.res" /MANIFEST:NO /SUBSYSTEM:WINDOWS "$webviewSdk\x64\WebView2LoaderStatic.lib" /DELAYLOAD:gdiplus.dll delayimp.lib user32.lib gdi32.lib gdiplus.lib comctl32.lib shell32.lib ole32.lib oleaut32.lib advapi32.lib winhttp.lib ws2_32.lib iphlpapi.lib wbemuuid.lib crypt32.lib bcrypt.lib comdlg32.lib dwmapi.lib urlmon.lib shlwapi.lib uxtheme.lib imm32.lib oleacc.lib mfplay.lib mfplat.lib mfuuid.lib version.lib wintrust.lib
if errorlevel 1 exit /b 1
cl /nologo /std:c++17 /utf-8 /EHsc /O2 /MT /W3 /DUNICODE /D_UNICODE /DNOMINMAX /Fo"$build\obj-worker\\" "$source\worker.cpp" "$source\runtime.cpp" /Fe"$build\MayaManagerWorker.exe" /link "$build\MayaManagerWorker.res" user32.lib shell32.lib ole32.lib oleaut32.lib wbemuuid.lib iphlpapi.lib winhttp.lib advapi32.lib urlmon.lib crypt32.lib wintrust.lib
if errorlevel 1 exit /b 1
"%WINDIR%\Microsoft.NET\Framework64\v4.0.30319\csc.exe" /nologo /target:winexe /platform:x64 /optimize+ /reference:System.Web.Extensions.dll /reference:System.Security.dll /reference:"$mobileTlsSdk\BouncyCastle.Cryptography.dll" /resource:"$mobileTlsSdk\BouncyCastle.Cryptography.dll",MayaMobile.BouncyCastle.dll /resource:"$source\mobile\BouncyCastle-LICENSE.md",MayaMobile.BouncyCastle.LICENSE /win32res:"$build\MayaManagerWorker.res" /out:"$build\MayaMobileBridge.exe" "$source\mobile\MayaMobileBridge.cs" "$source\mobile\MayaMobileTls.cs"
if errorlevel 1 exit /b 1
dumpbin /headers "$build\MayaNative.exe" | findstr /c:"8664 machine (x64)" >nul
if errorlevel 1 (echo MayaNative.exe is not x64.& exit /b 1)
dumpbin /headers "$build\MayaManagerWorker.exe" | findstr /c:"8664 machine (x64)" >nul
if errorlevel 1 (echo MayaManagerWorker.exe is not x64.& exit /b 1)
dumpbin /dependents "$build\MayaNative.exe" | findstr /i /c:"WebView2" /c:"msedgewebview2" /c:"chrome" /c:"cef" /c:"mshtml" /c:"ieframe" /c:"shdocvw" /c:"ieproxy" >nul
if not errorlevel 1 (echo MayaNative.exe imports a browser runtime.& exit /b 1)
dumpbin /dependents "$build\MayaManagerWorker.exe" | findstr /i /c:"WebView2" /c:"msedgewebview2" /c:"chrome" /c:"cef" /c:"mshtml" /c:"ieframe" /c:"shdocvw" /c:"ieproxy" >nul
if not errorlevel 1 (echo MayaManagerWorker.exe imports a browser runtime.& exit /b 1)
echo PE checks passed: both outputs are x64 and have no browser-runtime imports.
"@

$cmdPath = Join-Path $build 'compile.cmd'
$stdout = Join-Path $build 'compile.stdout.log'
$stderr = Join-Path $build 'compile.stderr.log'
[IO.File]::WriteAllText($cmdPath, $cmd, [Text.Encoding]::ASCII)
$process = Start-Process -FilePath $env:ComSpec -ArgumentList @('/d','/c',('"' + $cmdPath + '"')) -WindowStyle Hidden -PassThru -Wait -RedirectStandardOutput $stdout -RedirectStandardError $stderr

Get-Content -LiteralPath $stdout
Get-Content -LiteralPath $stderr
if ($process.ExitCode -ne 0) { throw "Native build failed. Scratch files retained at $build" }

foreach ($name in @('MayaNative.exe', 'MayaManagerWorker.exe', 'MayaMobileBridge.exe')) {
    $candidate = Join-Path $build $name
    $info = [Diagnostics.FileVersionInfo]::GetVersionInfo($candidate)
    if ($info.FileVersion -ne $version -or $info.ProductVersion -ne $version -or
        $info.ProductName -ne 'Maya Win-Manager' -or $info.Comments -ne $channel) {
        throw "Version resource verification failed: $candidate"
    }
}

$outputs = @('MayaNative.exe','MayaManagerWorker.exe','MayaMobileBridge.exe')

foreach ($name in $outputs) {
    $candidate = Join-Path $build $name
    if ($signingCertificate) {
        & $signTool sign /fd SHA256 /sha1 $signingCertificate.Thumbprint $candidate | Out-Null
        if ($LASTEXITCODE -ne 0) { throw "Authenticode signing failed: $candidate" }
        & $signTool verify /pa $candidate | Out-Null
        if ($LASTEXITCODE -ne 0) { throw "Authenticode verification failed before installation: $candidate" }
        $signature = Get-AuthenticodeSignature -LiteralPath $candidate
        if ($signature.Status -ne 'Valid' -or
            !$signature.SignerCertificate -or
            $signature.SignerCertificate.Thumbprint -ne $signingCertificate.Thumbprint) {
            throw "Windows did not validate the expected local publisher signature: $candidate"
        }
        # Candidate builds stay in the build tree. Windows can deny a medium label
        # in a low-integrity workspace; production installation still requires it.
        if (!$CandidateOnly) { Set-MayaSignedExecutableIntegrity $candidate }
        Write-Output "$name | signature verified before installation"
    }
    $info = [Diagnostics.FileVersionInfo]::GetVersionInfo($candidate)
    if ($info.FileVersion -ne $version -or $info.ProductVersion -ne $version -or $info.ProductName -ne 'Maya Win-Manager' -or $info.Comments -ne $channel) {
        throw "Version resource verification failed: $candidate"
    }
}

function Invoke-MayaBuildRetention {
    $retention = Join-Path $root 'tools\build-retention.ps1'
    $builds = [IO.Path]::GetFullPath((Join-Path $root 'builds')).TrimEnd('\') + '\'
    if (!$build.StartsWith($builds, [StringComparison]::OrdinalIgnoreCase)) { return }
    if (!(Test-Path -LiteralPath $retention -PathType Leaf)) { throw 'Build retention helper is missing.' }
    & $retention -Apply -PreservePath $build -Confirm:$false
}

if ($CandidateOnly) {
    Invoke-MayaBuildRetention
    $candidateTrust = if ($signingCertificate) { 'locally signed and verified' } else { 'unsigned CI packaging artifact only' }
    Write-Output "Candidate build complete: Maya Win-Manager v$version (x64), $candidateTrust. Production files were not replaced. Compiler scratch retained at $build"
    return
}

New-Item -ItemType Directory -Path $release -Force | Out-Null
$existing = @($outputs | ForEach-Object { Join-Path $release $_ } | Where-Object { Test-Path -LiteralPath $_ -PathType Leaf })
if ($existing.Count) {
    $backupRoot = Join-Path $mayaRoot '_codex-backups'
    if (!(Test-Path -LiteralPath $backupRoot -PathType Container)) {
        throw "Refusing to replace existing executables without the existing backup root: $backupRoot"
    }
    $backup = Join-Path $backupRoot ('WinManager-build-' + $stamp)
    if (Test-Path -LiteralPath $backup) { throw "Backup already exists: $backup" }
    New-Item -ItemType Directory -Path $backup | Out-Null
    foreach ($path in $existing) {
        $dest = Join-Path $backup (Split-Path $path -Leaf)
        Copy-Item -LiteralPath $path -Destination $dest
        if ((Get-Sha256Hex $path) -ne (Get-Sha256Hex $dest)) {
            throw "Executable backup verification failed: $path"
        }
    }
    Write-Output "Verified replacement backup: $backup"
}

foreach ($name in $outputs) {
    $candidate = Join-Path $build $name
    $target = Join-Path $release $name
    Copy-Item -LiteralPath $candidate -Destination $target -Force
    if ((Get-Sha256Hex $candidate) -ne (Get-Sha256Hex $target)) {
        throw "Output verification failed: $target"
    }
    if ($signingCertificate) {
        & $signTool verify /pa $target | Out-Null
        if ($LASTEXITCODE -ne 0) { throw "Authenticode verification failed: $target" }
        Set-MayaSignedExecutableIntegrity $target
        Write-Output "$name | signed by $localSigningSubject"
    } else {
        Write-Output "$name | unsigned by explicit -AllowUnsigned override"
    }
    $info = [Diagnostics.FileVersionInfo]::GetVersionInfo($target)
    if ($info.FileVersion -ne $version -or $info.ProductVersion -ne $version -or $info.ProductName -ne 'Maya Win-Manager' -or $info.Comments -ne $channel) {
        throw "Version resource verification failed: $target"
    }
    Write-Output "$name | $($info.FileVersion) | $((Get-Item -LiteralPath $target).Length) bytes"
}

Invoke-MayaBuildRetention
Write-Output "Build retained: $build"
Write-Output "Build complete: Maya Win-Manager v$version (x64). Tests were not run."
