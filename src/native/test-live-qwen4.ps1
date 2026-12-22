param(
    [string]$MayaRoot = (Split-Path -Parent (Split-Path -Parent (Split-Path -Parent $PSScriptRoot))),
    [switch]$Audit
)

$ErrorActionPreference = 'Stop'
$ProgressPreference = 'SilentlyContinue'
$maya = (Resolve-Path -LiteralPath $MayaRoot).Path
$root = (Resolve-Path (Join-Path $PSScriptRoot '..\..')).Path
if ((Join-Path $maya 'WinManager') -ne $root) { throw 'The test must run from the Maya WinManager checkout.' }
$model = Join-Path $maya 'models\Qwen4-35B-A3B\Qwen4-35B-A3B-FITQ-4.0bpw\model.fitq'
foreach ($file in @($model, (Join-Path $maya 'build\maya-qwen4moe.exe'),
        (Join-Path $maya 'runtime\Python311\python.exe'), (Join-Path $maya 'models\Qwen4-35B-A3B\maya-qwen4moe\tokenizer\chat_template.jinja'))) {
    if (!(Test-Path -LiteralPath $file -PathType Leaf)) { throw "Missing fixture dependency: $file" }
}
$os = Get-CimInstance Win32_OperatingSystem
if ($os.FreePhysicalMemory -lt 24GB / 1KB) { throw 'At least 24 GiB of available RAM is needed for the isolated Qwen4 test.' }
$out = Join-Path $root ('builds\live-qwen4-test\' + (Get-Date -Format 'yyyyMMdd-HHmmss-fff') + '-' + [guid]::NewGuid().ToString('N'))
if (Test-Path -LiteralPath $out) { throw 'Test output already exists.' }
[IO.Directory]::CreateDirectory($out) | Out-Null
$vc = 'C:\Program Files\Microsoft Visual Studio\2022\Community\VC\Auxiliary\Build\vcvars64.bat'
$libs = 'user32.lib gdi32.lib gdiplus.lib comctl32.lib shell32.lib ole32.lib oleaut32.lib advapi32.lib winhttp.lib ws2_32.lib iphlpapi.lib wbemuuid.lib crypt32.lib bcrypt.lib comdlg32.lib dwmapi.lib urlmon.lib shlwapi.lib uxtheme.lib imm32.lib oleacc.lib version.lib wintrust.lib'
$cmd = Join-Path $out 'compile.cmd'
$compile = 'cl /nologo /std:c++17 /utf-8 /EHsc /O2 /MT /W3 /DUNICODE /D_UNICODE /DNOMINMAX /Isrc/third_party /Fo"' +
    $out + '\\" src\native\maya_agent_qwen4_integration_tests.cpp /Fe"' + $out + '\qwen4-integration-test.exe" /link ' + $libs
[IO.File]::WriteAllLines($cmd, @('@echo off', ('call "' + $vc + '" >nul'), 'if errorlevel 1 exit /b 1',
    ('cd /d "' + $root + '"'), $compile, 'exit /b %errorlevel%'), [Text.Encoding]::ASCII)
$build = Start-Process -FilePath $env:ComSpec -ArgumentList @('/d','/c',('"' + $cmd + '"')) -WindowStyle Hidden -Wait -PassThru -RedirectStandardOutput (Join-Path $out 'compile.log') -RedirectStandardError (Join-Path $out 'compile-error.log')
if ($build.ExitCode -ne 0) { throw "Compilation failed. See $out" }
$exe = Join-Path $out 'qwen4-integration-test.exe'
$cert = Get-ChildItem Cert:\CurrentUser\My -CodeSigningCert | Where-Object Subject -eq 'CN=Maya Win-Manager Local Publisher' |
    Sort-Object NotAfter -Descending | Select-Object -First 1
if (!$cert) { throw 'The local publisher certificate is unavailable.' }
$sign = Get-ChildItem 'C:\Program Files (x86)\Windows Kits\10\bin' -Filter signtool.exe -Recurse -File |
    Where-Object DirectoryName -match '\\x64$' | Sort-Object FullName -Descending | Select-Object -First 1 -ExpandProperty FullName
if (!$sign) { throw 'SignTool is unavailable.' }
$signing = Start-Process -FilePath $sign -ArgumentList @('sign','/fd','SHA256','/sha1',$cert.Thumbprint,('"' + $exe + '"')) -WindowStyle Hidden -Wait -PassThru
if ($signing.ExitCode -ne 0 -or (Get-AuthenticodeSignature -LiteralPath $exe).Status -ne 'Valid') { throw 'Test signing failed.' }
$arguments = @(('"' + $maya + '"'), ('"' + $out + '"'))
if ($Audit) { $arguments += '--audit' }
$test = Start-Process -FilePath $exe -ArgumentList $arguments -WindowStyle Hidden -PassThru -RedirectStandardOutput (Join-Path $out 'result.log') -RedirectStandardError (Join-Path $out 'error.log')
# Keep the process handle open so Windows PowerShell can read its exit code after WaitForExit.
$testHandle = $test.Handle
if (!$test.WaitForExit(900000)) {
    # This handle identifies only the test process we just created. Its job owns its children.
    $test.Kill(); $test.WaitForExit(10000) | Out-Null
    throw "Isolated Qwen4 test exceeded 15 minutes. See $out"
}
$exitCode = $test.ExitCode
Get-Content (Join-Path $out 'result.log')
Get-Content (Join-Path $out 'error.log')
Write-Output "QWEN4_TEST_OUTPUT=$out EXIT=$exitCode"
if ($null -eq $exitCode -or $exitCode -ne 0) { throw "Isolated Qwen4 test failed. See $out" }
