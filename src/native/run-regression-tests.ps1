[CmdletBinding()]
param(
    [string]$VcVars64Path = 'C:\Program Files\Microsoft Visual Studio\2022\Community\VC\Auxiliary\Build\vcvars64.bat',
    [string]$BuildRoot = ''
)

$ErrorActionPreference = 'Stop'
$repoRoot = (Resolve-Path -LiteralPath (Join-Path $PSScriptRoot '..\..')).Path
$buildsRoot = [IO.Path]::GetFullPath((Join-Path $repoRoot 'builds'))
$buildRoot = if ([string]::IsNullOrWhiteSpace($BuildRoot)) {
    Join-Path $buildsRoot 'native-regressions'
} else {
    if ([IO.Path]::IsPathRooted($BuildRoot)) {
        [IO.Path]::GetFullPath($BuildRoot)
    } else {
        [IO.Path]::GetFullPath((Join-Path $repoRoot $BuildRoot))
    }
}
$buildsPrefix = $buildsRoot.TrimEnd([IO.Path]::DirectorySeparatorChar) + [IO.Path]::DirectorySeparatorChar
if (-not $buildRoot.StartsWith($buildsPrefix, [StringComparison]::OrdinalIgnoreCase)) {
    throw "Native regression output must remain under builds/: $buildRoot"
}
if (-not (Test-Path -LiteralPath $VcVars64Path -PathType Leaf)) {
    throw "Visual Studio x64 setup was not found: $VcVars64Path"
}

$stamp = (Get-Date).ToUniversalTime().ToString('yyyyMMdd-HHmmss-fff') + '-' + [guid]::NewGuid().ToString('N').Substring(0, 6)
$runRoot = Join-Path $buildRoot ('run-' + $stamp)
if (Test-Path -LiteralPath $runRoot) { throw "Regression output already exists: $runRoot" }
$objectRoot = Join-Path $runRoot 'obj'
$tempRoot = Join-Path $runRoot 'temp'
$fixtureRoot = Join-Path $runRoot 'fixture'
New-Item -ItemType Directory -Path $objectRoot, $tempRoot, $fixtureRoot -Force | Out-Null

$profilePath = Join-Path $fixtureRoot 'maya-ds4.json'
$profileJson = '{"host":"127.0.0.1","model_name":"fixture","port":8082,"api_key":""}'
[IO.File]::WriteAllText($profilePath, $profileJson, [Text.UTF8Encoding]::new($false))

$commandPath = Join-Path $runRoot 'run-regressions.cmd'
$stdout = Join-Path $runRoot 'stdout.log'
$stderr = Join-Path $runRoot 'stderr.log'
$libraries = 'winhttp.lib advapi32.lib crypt32.lib ole32.lib oleaut32.lib shell32.lib ws2_32.lib bcrypt.lib wbemuuid.lib iphlpapi.lib comctl32.lib urlmon.lib user32.lib gdi32.lib'
$command = @"
@echo off
setlocal
set "ERRORLEVEL="
set "TMP=$tempRoot"
set "TEMP=$tempRoot"
call "$VcVars64Path" >nul
set "commandExitCode=%errorlevel%"
if not "%commandExitCode%"=="0" exit /b 1
cd /d "$repoRoot"
cl /nologo /std:c++17 /utf-8 /EHsc /O2 /MT /W3 /DUNICODE /D_UNICODE /DNOMINMAX /Isrc/third_party /Fo"$objectRoot\\" src\native\settings_flow_tests.cpp /Fe"$objectRoot\settings_flow_tests.exe" /link $libraries
set "commandExitCode=%errorlevel%"
if not "%commandExitCode%"=="0" exit /b 1
"$objectRoot\settings_flow_tests.exe"
set "commandExitCode=%errorlevel%"
if not "%commandExitCode%"=="0" exit /b 1
cl /nologo /std:c++17 /utf-8 /EHsc /O2 /MT /W3 /DUNICODE /D_UNICODE /DNOMINMAX /Isrc/third_party /Fo"$objectRoot\\" src\native\model_profile_discovery_tests.cpp /Fe"$objectRoot\model_profile_discovery_tests.exe" /link $libraries
set "commandExitCode=%errorlevel%"
if not "%commandExitCode%"=="0" exit /b 1
"$objectRoot\model_profile_discovery_tests.exe" "$fixtureRoot"
set "commandExitCode=%errorlevel%"
if not "%commandExitCode%"=="0" exit /b 1
cl /nologo /std:c++17 /utf-8 /EHsc /O2 /MT /W3 /DUNICODE /D_UNICODE /DNOMINMAX /Isrc/third_party /Fo"$objectRoot\\" src\native\runtime_ownership_tests.cpp /Fe"$objectRoot\runtime_ownership_tests.exe" /link $libraries
set "commandExitCode=%errorlevel%"
if not "%commandExitCode%"=="0" exit /b 1
"$objectRoot\runtime_ownership_tests.exe"
set "commandExitCode=%errorlevel%"
if not "%commandExitCode%"=="0" exit /b 1
cl /nologo /std:c++17 /utf-8 /EHsc /O2 /MT /W3 /DUNICODE /D_UNICODE /DNOMINMAX /Isrc/third_party /Fo"$objectRoot\\" src\native\chat_stream_tests.cpp src\runtime.cpp /Fe"$objectRoot\chat_stream_tests.exe" /link $libraries
set "commandExitCode=%errorlevel%"
if not "%commandExitCode%"=="0" exit /b 1
"$objectRoot\chat_stream_tests.exe" "$fixtureRoot"
set "commandExitCode=%errorlevel%"
if not "%commandExitCode%"=="0" exit /b 1
cl /nologo /std:c++17 /utf-8 /EHsc /O2 /MT /W3 /DUNICODE /D_UNICODE /DNOMINMAX /Isrc/third_party /Fo"$objectRoot\\" src\native\monitor_window_geometry_tests.cpp /Fe"$objectRoot\monitor_window_geometry_tests.exe" /link user32.lib gdi32.lib
set "commandExitCode=%errorlevel%"
if not "%commandExitCode%"=="0" exit /b 1
"$objectRoot\monitor_window_geometry_tests.exe"
set "commandExitCode=%errorlevel%"
if not "%commandExitCode%"=="0" exit /b 1
exit /b 0
"@
[IO.File]::WriteAllText($commandPath, $command, [Text.Encoding]::ASCII)

$process = Start-Process -FilePath $env:ComSpec -ArgumentList @('/d', '/c', ('"' + $commandPath + '"')) `
    -WindowStyle Hidden -PassThru -Wait -RedirectStandardOutput $stdout -RedirectStandardError $stderr
if (Test-Path -LiteralPath $stdout) { Get-Content -LiteralPath $stdout }
if ((Test-Path -LiteralPath $stderr) -and (Get-Item -LiteralPath $stderr).Length -gt 0) {
    Get-Content -LiteralPath $stderr
}
if ($process.ExitCode -ne 0) {
    throw "Win-Manager native regression fixtures failed with exit code $($process.ExitCode). Output: $runRoot"
}
Write-Output "Win-Manager native regression fixtures passed (5). Output: $runRoot"
