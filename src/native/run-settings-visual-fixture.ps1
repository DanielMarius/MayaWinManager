param(
    [Parameter(Mandatory)][string]$CandidateBuild,
    [Parameter(Mandatory)][string]$PrivateDesktopRunner
)

$ErrorActionPreference = 'Stop'
$ProgressPreference = 'SilentlyContinue'
$root = (Resolve-Path (Join-Path $PSScriptRoot '..\..')).Path
$candidate = (Resolve-Path -LiteralPath $CandidateBuild).Path
$runner = (Resolve-Path -LiteralPath $PrivateDesktopRunner).Path
. (Join-Path $root 'tools\build-storage.ps1')
$out = Join-Path (Get-MayaBuildStorageRoot $root) ('settings-visual\' + (Get-Date -Format 'yyyyMMdd-HHmmss') + '-' + [guid]::NewGuid().ToString('N').Substring(0,6))
if (Test-Path -LiteralPath $out) { throw 'Fixture output already exists.' }
[IO.Directory]::CreateDirectory($out) | Out-Null
$vc = 'C:\Program Files\Microsoft Visual Studio\2022\Community\VC\Auxiliary\Build\vcvars64.bat'
$libs = 'delayimp.lib user32.lib gdi32.lib gdiplus.lib comctl32.lib shell32.lib ole32.lib oleaut32.lib advapi32.lib winhttp.lib ws2_32.lib iphlpapi.lib wbemuuid.lib crypt32.lib bcrypt.lib comdlg32.lib dwmapi.lib urlmon.lib shlwapi.lib uxtheme.lib imm32.lib oleacc.lib mfplay.lib mfplat.lib mfuuid.lib version.lib wintrust.lib'
$cmd = Join-Path $out 'compile.cmd'
$line = 'cl /nologo /std:c++17 /utf-8 /EHsc /O1 /MT /bigobj /W3 /DUNICODE /D_UNICODE /DNOMINMAX /I"' + $candidate + '\webview2\include" /Fo"' + $out + '\\" src\native\maya_settings_visual_fixture.cpp src\third_party\qrcodegen\qrcodegen.cpp /Fe"' + $out + '\settings-fixture.exe" /link /SUBSYSTEM:CONSOLE "' + $candidate + '\MayaNative.res" "' + $candidate + '\webview2\x64\WebView2LoaderStatic.lib" ' + $libs
[IO.File]::WriteAllLines($cmd, @('@echo off', ('call "' + $vc + '" >nul'), 'if errorlevel 1 exit /b 1', ('cd /d "' + $root + '"'), $line, 'exit /b %errorlevel%'), [Text.Encoding]::ASCII)
$p = Start-Process -FilePath $env:ComSpec -ArgumentList @('/d','/c',('"' + $cmd + '"')) -WindowStyle Hidden -Wait -PassThru -RedirectStandardOutput (Join-Path $out 'compile-out.log') -RedirectStandardError (Join-Path $out 'compile-err.log')
Get-Content (Join-Path $out 'compile-out.log'); Get-Content (Join-Path $out 'compile-err.log')
if ($p.ExitCode -ne 0) { throw "Fixture compilation failed: $out" }
$exe = Join-Path $out 'settings-fixture.exe'
$cert = Get-ChildItem Cert:\CurrentUser\My -CodeSigningCert | Where-Object Subject -eq 'CN=Maya Win-Manager Local Publisher' | Sort-Object NotAfter -Descending | Select-Object -First 1
if (!$cert) { throw 'Local signing certificate missing.' }
$sign = Get-ChildItem 'C:\Program Files (x86)\Windows Kits\10\bin' -Filter signtool.exe -Recurse -File | Where-Object DirectoryName -match '\\x64$' | Sort-Object FullName -Descending | Select-Object -First 1 -ExpandProperty FullName
& $sign sign /fd SHA256 /sha1 $cert.Thumbprint $exe | Out-Null
if ($LASTEXITCODE -ne 0 -or (Get-AuthenticodeSignature -LiteralPath $exe).Status -ne 'Valid') { throw 'Fixture signature invalid.' }
$env:MAYA_VISUAL_REPO = $root
$q = Start-Process -FilePath $runner -ArgumentList ('"' + $exe + '"') -WindowStyle Hidden -Wait -PassThru -RedirectStandardOutput (Join-Path $out 'fixture-out.log') -RedirectStandardError (Join-Path $out 'fixture-err.log')
Get-Content (Join-Path $out 'fixture-out.log'); Get-Content (Join-Path $out 'fixture-err.log')
Get-ChildItem -LiteralPath $out -Filter '*.png' | Select-Object FullName, Length
if ($q.ExitCode -ne 0) { throw "Fixture failed with $($q.ExitCode): $out" }
Write-Output "VISUAL_OUTPUT=$out"
