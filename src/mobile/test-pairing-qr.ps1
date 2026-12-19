[CmdletBinding()]
param(
    [Parameter(Mandatory)][string]$ZxingJar,
    [string]$VcVars64 = 'C:\Program Files\Microsoft Visual Studio\2022\Community\VC\Auxiliary\Build\vcvars64.bat'
)
$ErrorActionPreference = 'Stop'
$root = (Resolve-Path (Join-Path $PSScriptRoot '..\..')).Path
$jar = (Resolve-Path -LiteralPath $ZxingJar).Path
$out = Join-Path $root ('builds\pair-qr-test\' + [guid]::NewGuid().ToString('N'))
[IO.Directory]::CreateDirectory($out) | Out-Null
$command = Join-Path $out 'compile.cmd'
$cpp = Join-Path $root 'src\native\mobile_pair_qr_tests.cpp'
$qr = Join-Path $root 'src\third_party\qrcodegen\qrcodegen.cpp'
$exe = Join-Path $out 'qr-test.exe'
$lines = @('@echo off', ('call "' + $VcVars64 + '" >nul'), 'if errorlevel 1 exit /b 1',
    ('cd /d "' + $out + '"'), ('cl /nologo /std:c++17 /EHsc /utf-8 "' + $cpp + '" "' + $qr + '" /Fe"' + $exe + '"'),
    'exit /b %errorlevel%')
[IO.File]::WriteAllLines($command, $lines, [Text.Encoding]::ASCII)
$compile = Start-Process $env:ComSpec -ArgumentList @('/d','/c',('"' + $command + '"')) -WindowStyle Hidden -Wait -PassThru
if ($compile.ExitCode) { throw 'QR fixture compilation failed.' }
$classes = Join-Path $out 'classes'
[IO.Directory]::CreateDirectory($classes) | Out-Null
$src = Join-Path $root 'src\android\app\src\main\java\org\danielmarius\maya'
$test = Join-Path $root 'src\android\tests\PairingQrTest.java'
$javac = (Get-Command javac.exe -CommandType Application | Select-Object -First 1).Source
& $javac -encoding UTF-8 -cp $jar -d $classes (Join-Path $src 'Endpoint.java') (Join-Path $src 'PairingQr.java') $test
if ($LASTEXITCODE) { throw 'Java QR fixture compilation failed.' }
$image = Join-Path $out 'fixture.bmp'
$payload = Join-Path $out 'fixture.txt'
& $exe $image $payload
if ($LASTEXITCODE) { throw 'QR fixture generation failed.' }
$java = (Get-Command java.exe -CommandType Application | Select-Object -First 1).Source
& $java '-Djava.awt.headless=true' -cp ($classes + ';' + $jar) 'org.danielmarius.maya.PairingQrTest' $image $payload
if ($LASTEXITCODE) { throw 'Java QR fixture failed.' }
