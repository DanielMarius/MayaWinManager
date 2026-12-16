param(
    [Parameter(Mandatory)][string]$MayaRoot,
    [switch]$RealCpuMedia,
    [string]$VcVars64 = 'C:\Program Files\Microsoft Visual Studio\2022\Community\VC\Auxiliary\Build\vcvars64.bat'
)

$ErrorActionPreference = 'Stop'
$repo = (Resolve-Path -LiteralPath (Join-Path $PSScriptRoot '..\..')).Path
$maya = (Resolve-Path -LiteralPath $MayaRoot).Path
if (!(Test-Path -LiteralPath $VcVars64 -PathType Leaf)) { throw 'The Visual Studio x64 compiler was not found.' }
$stamp = (Get-Date).ToUniversalTime().ToString('yyyyMMdd-HHmmss-fff') + '-' + [guid]::NewGuid().ToString('N').Substring(0, 6)
$run = Join-Path $repo ('builds\Broker\tests\service-' + $stamp)
[IO.Directory]::CreateDirectory($run) | Out-Null
if (@(Get-ChildItem -LiteralPath $run -Force).Count) { throw 'The fixture build directory must be empty.' }
$cmd = Join-Path $run 'build.cmd'
$exe = Join-Path $run 'service-integration.exe'
$source = Join-Path $PSScriptRoot 'service_integration_fixture.cpp'
$libraries = 'winhttp.lib advapi32.lib crypt32.lib wintrust.lib ole32.lib oleaut32.lib shell32.lib ws2_32.lib bcrypt.lib wbemuuid.lib iphlpapi.lib comctl32.lib urlmon.lib'
$lines = @(
    '@echo off', 'setlocal', ('set "TMP={0}"' -f $run), ('set "TEMP={0}"' -f $run),
    ('call "{0}" >nul' -f $VcVars64), 'if errorlevel 1 exit /b 1',
    ('cd /d "{0}"' -f $run),
    ('cl /nologo /std:c++17 /utf-8 /EHsc /O2 /MT /W3 /DUNICODE /D_UNICODE /DNOMINMAX "{0}" "{1}\src\runtime.cpp" /Fe"{2}" /link {3}' -f $source, $repo, $exe, $libraries),
    'if errorlevel 1 exit /b 1', 'exit /b 0'
)
[IO.File]::WriteAllLines($cmd, $lines, [Text.Encoding]::ASCII)
$compiler = Start-Process -FilePath $env:ComSpec -ArgumentList @('/d', '/c', ('"' + $cmd + '"')) -WindowStyle Hidden -PassThru -Wait `
    -RedirectStandardOutput "$run\build.out.log" -RedirectStandardError "$run\build.err.log"
if ($compiler.ExitCode -ne 0) { throw "Fixture compilation failed. See $run\build.out.log and build.err.log." }

$certificate = Get-ChildItem Cert:\CurrentUser\My | Where-Object {
    $_.Subject -eq 'CN=Maya Win-Manager Local Publisher' -and $_.HasPrivateKey -and $_.NotAfter -gt (Get-Date)
} | Sort-Object NotAfter -Descending | Select-Object -First 1
if (!$certificate) { throw 'The local Maya signing certificate was not found.' }
$signTool = Get-Command signtool.exe -ErrorAction SilentlyContinue | Select-Object -ExpandProperty Source -First 1
if (!$signTool) {
    $signTool = Get-ChildItem -LiteralPath "${env:ProgramFiles(x86)}\Windows Kits\10\bin" -Filter signtool.exe -File -Recurse |
        Where-Object { $_.DirectoryName -match '\\x64$' } | Sort-Object FullName -Descending | Select-Object -ExpandProperty FullName -First 1
}
if (!$signTool) { throw 'SignTool was not found.' }
$sign = Start-Process -FilePath $signTool -ArgumentList @('sign', '/fd', 'SHA256', '/sha1', $certificate.Thumbprint, ('"' + $exe + '"')) `
    -WindowStyle Hidden -PassThru -Wait -RedirectStandardOutput "$run\sign.out.log" -RedirectStandardError "$run\sign.err.log"
if ($sign.ExitCode -ne 0 -or (Get-AuthenticodeSignature -LiteralPath $exe).Status -ne 'Valid') { throw 'Fixture signing failed.' }

if ($RealCpuMedia) {
    $backend = Join-Path $repo 'builds\Broker\bin\sd-server.exe'
    $manifest = Get-Content -LiteralPath (Join-Path $repo 'builds\Broker\bin\sd-server.build.json') -Raw | ConvertFrom-Json
    if ((Get-FileHash -LiteralPath $backend -Algorithm SHA256).Hash -ne $manifest.sha256) { throw 'Media backend does not match its build manifest.' }
    $copy = Join-Path $run 'real-media.exe'
    [IO.File]::Copy($backend, $copy, $false)
    $sign = Start-Process -FilePath $signTool -ArgumentList @('sign', '/fd', 'SHA256', '/sha1', $certificate.Thumbprint, ('"' + $copy + '"')) `
        -WindowStyle Hidden -PassThru -Wait -RedirectStandardOutput "$run\media-sign.out.log" -RedirectStandardError "$run\media-sign.err.log"
    if ($sign.ExitCode -ne 0 -or (Get-AuthenticodeSignature -LiteralPath $copy).Status -ne 'Valid') { throw 'Media fixture signing failed.' }
}

# The service and both mock runtimes are contained in a Windows job. Its
# handle closes on success, failure, or timeout, stopping only its descendants.
$quote = { param($value) '"' + $value + '"' }
$shell = (Get-Process -Id $PID).Path
if ([string]::IsNullOrWhiteSpace($shell)) { throw 'PowerShell path was not available.' }
$arguments = @('--job', (& $quote (Join-Path $PSScriptRoot 'run-service-integration.ps1')), (& $quote $run), (& $quote $maya), (& $quote $exe), (& $quote $shell)) -join ' '
$previous = $env:MAYA_FIXTURE_REAL_MEDIA
try {
    $env:MAYA_FIXTURE_REAL_MEDIA = if ($RealCpuMedia) { '1' } else { '0' }
    $test = Start-Process -FilePath $exe -ArgumentList $arguments -WindowStyle Hidden -PassThru -Wait `
        -RedirectStandardOutput "$run\test.out.log" -RedirectStandardError "$run\test.err.log"
} finally { $env:MAYA_FIXTURE_REAL_MEDIA = $previous }
if (Test-Path -LiteralPath "$run\result.txt") { Get-Content -LiteralPath "$run\result.txt" }
if (Test-Path -LiteralPath "$run\driver-error.log") { Get-Content -LiteralPath "$run\driver-error.log" }
if ($test.ExitCode -ne 0) { throw "Isolated Broker integration failed. Evidence: $run" }
Write-Output "Integration evidence: $run"
