[CmdletBinding()]
param(
    [string]$VcVars64Path = 'C:\Program Files\Microsoft Visual Studio\2022\Community\VC\Auxiliary\Build\vcvars64.bat',
    [string]$BuildRoot = '',
    [switch]$DesktopFixture
)

$ErrorActionPreference = 'Stop'
$repoRoot = (Resolve-Path -LiteralPath (Join-Path $PSScriptRoot '..\..')).Path
. (Join-Path $repoRoot 'tools\build-storage.ps1')
$buildsRoot = [IO.Path]::GetFullPath((Get-MayaBuildStorageRoot $repoRoot))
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
$tempRoot = Join-Path $buildsRoot ('native-test-temp-' + $stamp)
$fixtureRoot = Join-Path $runRoot 'fixture'
$workspaceFixtureRoot = Join-Path $runRoot 'workspace-fixture'
$hostFixtureRoot = Join-Path $buildsRoot ('h-' + [guid]::NewGuid().ToString('N').Substring(0, 10))
$expandedFixtureRoot = Join-Path $buildsRoot ('x-' + [guid]::NewGuid().ToString('N').Substring(0, 10))
New-Item -ItemType Directory -Path $objectRoot, $tempRoot, $fixtureRoot, $workspaceFixtureRoot, $hostFixtureRoot -Force | Out-Null

$profilePath = Join-Path $fixtureRoot 'maya-ds4.json'
$profileJson = '{"host":"127.0.0.1","model_name":"fixture","port":8082,"api_key":""}'
[IO.File]::WriteAllText($profilePath, $profileJson, [Text.UTF8Encoding]::new($false))

$webviewSdk = Join-Path $runRoot 'webview2'
& (Join-Path $PSScriptRoot 'webview2_sdk.ps1') -Destination $webviewSdk
$mobileTlsSdk = Join-Path $runRoot 'mobile-tls'
& (Join-Path $repoRoot 'src\mobile\mobile_tls_sdk.ps1') -Destination $mobileTlsSdk
$commandPath = Join-Path $runRoot 'run-regressions.cmd'
$stdout = Join-Path $runRoot 'stdout.log'
$stderr = Join-Path $runRoot 'stderr.log'
$libraries = 'winhttp.lib advapi32.lib crypt32.lib ole32.lib oleaut32.lib shell32.lib ws2_32.lib bcrypt.lib wbemuuid.lib wintrust.lib iphlpapi.lib comctl32.lib urlmon.lib shlwapi.lib user32.lib gdi32.lib'
# Exercise the same Java TLS code used on Android when a JDK is available.
$java = Get-Command java.exe -ErrorAction SilentlyContinue | Select-Object -First 1
$javac = Get-Command javac.exe -ErrorAction SilentlyContinue | Select-Object -First 1
$javaCompile = ''
$javaArgs = ''
$qrTest = ''
if ($java -and $javac) {
    $javaClasses = Join-Path $runRoot 'java-tls'
    New-Item -ItemType Directory -Path $javaClasses | Out-Null
    $javaCompile = '"' + $javac.Source + '" -encoding UTF-8 -d "' + $javaClasses + '" "' + (Join-Path $repoRoot 'src\android\app\src\main\java\org\danielmarius\maya\Endpoint.java') + '" "' + (Join-Path $repoRoot 'src\android\app\src\main\java\org\danielmarius\maya\PinnedHttps.java') + '" "' + (Join-Path $repoRoot 'src\android\tests\PinnedHttpsTest.java') + '"'
    $javaCompile += [Environment]::NewLine + 'if errorlevel 1 exit /b 1'
    $javaArgs = ' "' + $java.Source + '" "' + $javaClasses + '"'
    $zxing = Get-ChildItem (Join-Path $env:USERPROFILE '.gradle\caches\modules-2\files-2.1\com.google.zxing\core\3.5.3') -Filter 'core-3.5.3.jar' -Recurse -File -ErrorAction SilentlyContinue | Select-Object -First 1
    if ($zxing -and (Get-FileHash -LiteralPath $zxing.FullName -Algorithm SHA256).Hash -eq '8D8064C1636FDAEF7189DD9055C7D59950A8940A12F2293956446EC3C109FD82') {
        $javaCompile += [Environment]::NewLine + '"' + $javac.Source + '" -encoding UTF-8 -cp "' + $zxing.FullName + '" -d "' + $javaClasses + '" "' +
            (Join-Path $repoRoot 'src\android\app\src\main\java\org\danielmarius\maya\Endpoint.java') + '" "' +
            (Join-Path $repoRoot 'src\android\app\src\main\java\org\danielmarius\maya\PairingQr.java') + '" "' +
            (Join-Path $repoRoot 'src\android\tests\PairingQrTest.java') + '"'
        $javaCompile += [Environment]::NewLine + 'if errorlevel 1 exit /b 1'
        $qrTest = '"' + $java.Source + '" -cp "' + $javaClasses + ';' + $zxing.FullName +
            '" org.danielmarius.maya.PairingQrTest "' + (Join-Path $runRoot 'pairing.bmp') + '" "' + (Join-Path $runRoot 'pairing.txt') + '"'
    } else {
        Write-Output 'Android QR decode fixture skipped because the verified ZXing Gradle dependency is unavailable.'
    }
} else {
    Write-Output 'Java TLS client fixture skipped because java.exe or javac.exe is unavailable.'
}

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
cl /nologo /std:c++17 /utf-8 /EHsc /O2 /MT /bigobj /W3 /DUNICODE /D_UNICODE /DNOMINMAX /Isrc/third_party /Fo"$objectRoot\\" src\native\maya_update_rollback_tests.cpp src\runtime.cpp /Fe"$objectRoot\maya_update_rollback_tests.exe" /link $libraries
if errorlevel 1 exit /b 1
"$objectRoot\maya_update_rollback_tests.exe" "$runRoot\rollback-fixtures"
if errorlevel 1 exit /b 1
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
cl /nologo /std:c++17 /utf-8 /EHsc /O2 /MT /W3 /DUNICODE /D_UNICODE /DNOMINMAX /Isrc/third_party /Fo"$objectRoot\\" src\native\maya_continuity_tests.cpp /Fe"$objectRoot\maya_continuity_tests.exe" /link $libraries
if not "%commandExitCode%"=="0" exit /b 1
"$objectRoot\maya_continuity_tests.exe"
set "commandExitCode=%errorlevel%"
if not "%commandExitCode%"=="0" exit /b 1
cl /nologo /std:c++17 /utf-8 /EHsc /O2 /MT /W3 /DUNICODE /D_UNICODE /DNOMINMAX /Isrc/third_party /Fo"$objectRoot\\" src\native\harness_mux_protocol_tests.cpp /Fe"$objectRoot\harness_mux_protocol_tests.exe" /link $libraries
set "commandExitCode=%errorlevel%"
if not "%commandExitCode%"=="0" exit /b 1
"$objectRoot\harness_mux_protocol_tests.exe"
set "commandExitCode=%errorlevel%"
if not "%commandExitCode%"=="0" exit /b 1
cl /nologo /std:c++17 /utf-8 /EHsc /O2 /MT /W3 /DUNICODE /D_UNICODE /DNOMINMAX /Isrc/third_party /Fo"$objectRoot\\" src\native\harness_mux_events_tests.cpp /Fe"$objectRoot\harness_mux_events_tests.exe" /link $libraries
set "commandExitCode=%errorlevel%"
if not "%commandExitCode%"=="0" exit /b 1
"$objectRoot\harness_mux_events_tests.exe"
set "commandExitCode=%errorlevel%"
if not "%commandExitCode%"=="0" exit /b 1
cl /nologo /std:c++17 /utf-8 /EHsc /O2 /MT /W3 /DUNICODE /D_UNICODE /DNOMINMAX /Isrc/third_party /Fo"$objectRoot\\" src\native\harness_transport_tests.cpp /Fe"$objectRoot\harness_transport_tests.exe" /link $libraries
set "commandExitCode=%errorlevel%"
if not "%commandExitCode%"=="0" exit /b 1
"$objectRoot\harness_transport_tests.exe"
set "commandExitCode=%errorlevel%"
if not "%commandExitCode%"=="0" exit /b 1
cl /nologo /std:c++17 /utf-8 /EHsc /O2 /MT /W3 /DUNICODE /D_UNICODE /DNOMINMAX /Isrc/third_party /Fo"$objectRoot\\" src\native\maya_agent_mcp_stdio_tests.cpp /Fe"$objectRoot\maya_agent_mcp_stdio_tests.exe" /link $libraries
set "commandExitCode=%errorlevel%"
if not "%commandExitCode%"=="0" exit /b 1
"$objectRoot\maya_agent_mcp_stdio_tests.exe"
set "commandExitCode=%errorlevel%"
if not "%commandExitCode%"=="0" exit /b 1
cl /nologo /std:c++17 /utf-8 /EHsc /O2 /MT /W3 /DUNICODE /D_UNICODE /DNOMINMAX /Isrc/third_party /Fo"$objectRoot\\" src\native\maya_agent_catalog_tests.cpp /Fe"$objectRoot\maya_agent_catalog_tests.exe" /link $libraries
set "commandExitCode=%errorlevel%"
if not "%commandExitCode%"=="0" exit /b 1
"$objectRoot\maya_agent_catalog_tests.exe"
set "commandExitCode=%errorlevel%"
if not "%commandExitCode%"=="0" exit /b 1
cl /nologo /std:c++17 /utf-8 /EHsc /O2 /MT /W3 /DUNICODE /D_UNICODE /DNOMINMAX /Isrc/third_party /Fo"$objectRoot\\" src\native\maya_agent_roundtrip_tests.cpp /Fe"$objectRoot\maya_agent_roundtrip_tests.exe" /link $libraries
set "commandExitCode=%errorlevel%"
if not "%commandExitCode%"=="0" exit /b 1
"$objectRoot\maya_agent_roundtrip_tests.exe" "$fixtureRoot"
set "commandExitCode=%errorlevel%"
if not "%commandExitCode%"=="0" exit /b 1
cl /nologo /std:c++17 /utf-8 /EHsc /O2 /MT /W3 /DUNICODE /D_UNICODE /DNOMINMAX /Isrc/third_party /Fo"$objectRoot\\" src\native\maya_agent_host_tests.cpp /Fe"$objectRoot\maya_agent_host_tests.exe" /link $libraries
set "commandExitCode=%errorlevel%"
if not "%commandExitCode%"=="0" exit /b 1
"$objectRoot\maya_agent_host_tests.exe" "$hostFixtureRoot"
set "commandExitCode=%errorlevel%"
if not "%commandExitCode%"=="0" exit /b 1
cl /nologo /std:c++17 /utf-8 /EHsc /O2 /MT /W3 /DUNICODE /D_UNICODE /DNOMINMAX /Isrc/third_party /Fo"$objectRoot\\" src\native\maya_agent_jobs_tests.cpp /Fe"$objectRoot\maya_agent_jobs_tests.exe" /link $libraries
set "commandExitCode=%errorlevel%"
if not "%commandExitCode%"=="0" exit /b 1
"$objectRoot\maya_agent_jobs_tests.exe" "$hostFixtureRoot"
set "commandExitCode=%errorlevel%"
if not "%commandExitCode%"=="0" exit /b 1
cl /nologo /std:c++17 /utf-8 /EHsc /O2 /MT /W3 /DUNICODE /D_UNICODE /DNOMINMAX /Isrc/third_party /Fo"$objectRoot\\" src\native\maya_agent_log_watch_tests.cpp /Fe"$objectRoot\maya_agent_log_watch_tests.exe" /link $libraries
set "commandExitCode=%errorlevel%"
if not "%commandExitCode%"=="0" exit /b 1
"$objectRoot\maya_agent_log_watch_tests.exe" "$hostFixtureRoot"
set "commandExitCode=%errorlevel%"
if not "%commandExitCode%"=="0" exit /b 1
cl /nologo /std:c++17 /utf-8 /EHsc /O2 /MT /W3 /DUNICODE /D_UNICODE /DNOMINMAX /Isrc/third_party /Fo"$objectRoot\\" src\native\agent_video_tests.cpp /Fe"$objectRoot\agent_video_tests.exe" /link $libraries
set "commandExitCode=%errorlevel%"
if not "%commandExitCode%"=="0" exit /b 1
"$objectRoot\agent_video_tests.exe"
set "commandExitCode=%errorlevel%"
if not "%commandExitCode%"=="0" exit /b 1
cl /nologo /std:c++17 /utf-8 /EHsc /O2 /MT /W3 /DUNICODE /D_UNICODE /DNOMINMAX /Isrc/third_party /Fo"$objectRoot\\" src\native\agent_workspace_tests.cpp /Fe"$objectRoot\agent_workspace_tests.exe" /link $libraries
set "commandExitCode=%errorlevel%"
if not "%commandExitCode%"=="0" exit /b 1
"$objectRoot\agent_workspace_tests.exe" "$workspaceFixtureRoot"
set "commandExitCode=%errorlevel%"
if not "%commandExitCode%"=="0" exit /b 1
cl /nologo /std:c++17 /utf-8 /EHsc /O2 /MT /W3 /DUNICODE /D_UNICODE /DNOMINMAX /Isrc/third_party /Fo"$objectRoot\\" src\native\agent_expanded_tests.cpp /Fe"$objectRoot\agent_expanded_tests.exe" /link $libraries
set "commandExitCode=%errorlevel%"
if not "%commandExitCode%"=="0" exit /b 1
"$objectRoot\agent_expanded_tests.exe" "$expandedFixtureRoot"
set "commandExitCode=%errorlevel%"
if not "%commandExitCode%"=="0" exit /b 1
"%SystemRoot%\System32\WindowsPowerShell\v1.0\powershell.exe" -NoProfile -NonInteractive -ExecutionPolicy Bypass -File "$PSScriptRoot\document_fixtures.ps1" -Directory "$runRoot\document-fixture"
set "commandExitCode=%errorlevel%"
if not "%commandExitCode%"=="0" exit /b 1
cl /nologo /std:c++17 /utf-8 /EHsc /O2 /MT /W3 /DUNICODE /D_UNICODE /DNOMINMAX /Fo"$objectRoot\\" src\native\agent_document_tests.cpp /Fe"$objectRoot\agent_document_tests.exe" /link ole32.lib
set "commandExitCode=%errorlevel%"
if not "%commandExitCode%"=="0" exit /b 1
"$objectRoot\agent_document_tests.exe" "$runRoot\document-fixture"
set "commandExitCode=%errorlevel%"
if not "%commandExitCode%"=="0" exit /b 1
cl /nologo /std:c++17 /utf-8 /EHsc /O2 /MT /W3 /DUNICODE /D_UNICODE /DNOMINMAX /Isrc/third_party /Fo"$objectRoot\\" src\native\maya_agent_outlook_tests.cpp /Fe"$objectRoot\maya_agent_outlook_tests.exe" /link $libraries
set "commandExitCode=%errorlevel%"
if not "%commandExitCode%"=="0" exit /b 1
"$objectRoot\maya_agent_outlook_tests.exe"
set "commandExitCode=%errorlevel%"
if not "%commandExitCode%"=="0" exit /b 1
cl /nologo /std:c++17 /utf-8 /EHsc /O2 /MT /W3 /DUNICODE /D_UNICODE /DNOMINMAX /Isrc/third_party /Fo"$objectRoot\\" src\native\companion_voice_tests.cpp /Fe"$objectRoot\companion_voice_tests.exe" /link $libraries winmm.lib
if errorlevel 1 exit /b 1
"$objectRoot\companion_voice_tests.exe"
if errorlevel 1 exit /b 1
cl /nologo /std:c++17 /utf-8 /EHsc /O2 /MT /W3 /DUNICODE /D_UNICODE /DNOMINMAX /Isrc/third_party /Fo"$objectRoot\\" src\native\maya_agent_skills_tests.cpp /Fe"$objectRoot\maya_agent_skills_tests.exe" /link $libraries
set "commandExitCode=%errorlevel%"
if not "%commandExitCode%"=="0" exit /b 1
"$objectRoot\maya_agent_skills_tests.exe" "$fixtureRoot"
set "commandExitCode=%errorlevel%"
if not "%commandExitCode%"=="0" exit /b 1
cl /nologo /std:c++17 /utf-8 /EHsc /O2 /MT /W3 /DUNICODE /D_UNICODE /DNOMINMAX /Isrc/third_party /I"$webviewSdk\include" /Fo"$objectRoot\\" src\native\maya_agent_web_tests.cpp /Fe"$objectRoot\maya_agent_web_tests.exe" /link "$webviewSdk\x64\WebView2LoaderStatic.lib" $libraries
set "commandExitCode=%errorlevel%"
if not "%commandExitCode%"=="0" exit /b 1
"$objectRoot\maya_agent_web_tests.exe"
set "commandExitCode=%errorlevel%"
if not "%commandExitCode%"=="0" exit /b 1
cl /nologo /std:c++17 /utf-8 /EHsc /O2 /MT /W3 /DUNICODE /D_UNICODE /DNOMINMAX /Isrc/third_party /Fo"$objectRoot\\" src\native\maya_voice_fixture.cpp /Fe"$objectRoot\maya_voice_fixture.exe"
set "commandExitCode=%errorlevel%"
if not "%commandExitCode%"=="0" exit /b 1
cl /nologo /std:c++17 /utf-8 /EHsc /O2 /MT /W3 /DUNICODE /D_UNICODE /DNOMINMAX /Isrc/third_party /Fo"$objectRoot\\" src\native\agent_plugin_voice_tests.cpp /Fe"$objectRoot\agent_plugin_voice_tests.exe" /link $libraries
set "commandExitCode=%errorlevel%"
if not "%commandExitCode%"=="0" exit /b 1
"$objectRoot\agent_plugin_voice_tests.exe" "$repoRoot\skills" "$objectRoot\maya_voice_fixture.exe" "$workspaceFixtureRoot"
set "commandExitCode=%errorlevel%"
if not "%commandExitCode%"=="0" exit /b 1
"%WINDIR%\Microsoft.NET\Framework64\v4.0.30319\csc.exe" /nologo /target:winexe /platform:x64 /optimize+ /reference:System.Web.Extensions.dll /reference:System.Security.dll /reference:"$mobileTlsSdk\BouncyCastle.Cryptography.dll" /resource:"$mobileTlsSdk\BouncyCastle.Cryptography.dll",MayaMobile.BouncyCastle.dll /resource:src\mobile\BouncyCastle-LICENSE.md,MayaMobile.BouncyCastle.LICENSE /out:"$objectRoot\MayaMobileBridge.fixture.exe" src\mobile\MayaMobileBridge.cs src\mobile\MayaMobileTls.cs
set "commandExitCode=%errorlevel%"
if not "%commandExitCode%"=="0" exit /b 1
"%WINDIR%\Microsoft.NET\Framework64\v4.0.30319\csc.exe" /nologo /target:exe /platform:x64 /reference:System.Web.Extensions.dll /out:"$objectRoot\MayaMobileBridgeTests.exe" src\mobile\MayaMobileBridgeTests.cs
set "commandExitCode=%errorlevel%"
if not "%commandExitCode%"=="0" exit /b 1
$javaCompile
"$objectRoot\MayaMobileBridgeTests.exe" "$objectRoot\MayaMobileBridge.fixture.exe"$javaArgs
set "commandExitCode=%errorlevel%"
if not "%commandExitCode%"=="0" exit /b 1
cl /nologo /std:c++17 /utf-8 /EHsc /O2 /MT /W3 /DUNICODE /D_UNICODE /DNOMINMAX /Isrc/third_party /Fo"$objectRoot\\" src\native\mobile_pair_qr_tests.cpp src\third_party\qrcodegen\qrcodegen.cpp /Fe"$objectRoot\mobile_pair_qr_tests.exe"
if errorlevel 1 exit /b 1
"$objectRoot\mobile_pair_qr_tests.exe" "$runRoot\pairing.bmp" "$runRoot\pairing.txt"
if errorlevel 1 exit /b 1
$qrTest
if errorlevel 1 exit /b 1
cl /nologo /std:c++17 /utf-8 /EHsc /O2 /MT /W3 /DUNICODE /D_UNICODE /DNOMINMAX /Isrc/third_party /Fo"$objectRoot\\" src\native\monitor_window_geometry_tests.cpp /Fe"$objectRoot\monitor_window_geometry_tests.exe" /link user32.lib gdi32.lib
set "commandExitCode=%errorlevel%"
if not "%commandExitCode%"=="0" exit /b 1
"$objectRoot\monitor_window_geometry_tests.exe"
set "commandExitCode=%errorlevel%"
if not "%commandExitCode%"=="0" exit /b 1
cl /nologo /std:c++17 /utf-8 /EHsc /O2 /MT /W3 /DUNICODE /D_UNICODE /DNOMINMAX /Isrc/third_party /Fo"$objectRoot\\" src\native\manager_root_discovery_tests.cpp /Fe"$objectRoot\manager_root_discovery_tests.exe"
set "commandExitCode=%errorlevel%"
if not "%commandExitCode%"=="0" exit /b 1
"$objectRoot\manager_root_discovery_tests.exe"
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
if ($DesktopFixture) {
    # Never switch the user's desktop. The runner owns and bounds its private job.
    $exe = Join-Path $objectRoot 'maya_agent_desktop_tests.exe'
    $runner = Join-Path $objectRoot 'private_desktop_test_runner.exe'
    $compile = Join-Path $runRoot 'compile-desktop-fixture.cmd'
    $resource = @()
    $portraits = @('geralt','spike','kakashi','levi','gojou','tifa','nier','motoko','mel','zelda')
    for ($i=0; $i -lt $portraits.Count; $i++) {
        $image = (Join-Path $repoRoot ('src\assets\companions\' + $portraits[$i] + '.png')).Replace('\','/')
        $resource += ('{0} RCDATA "{1}"' -f (301+$i), $image)
    }
    [IO.File]::WriteAllLines((Join-Path $runRoot 'companion-window.rc'), $resource, [Text.Encoding]::ASCII)
    $compileCommand = @"
@echo off
call "$VcVars64Path" >nul
if errorlevel 1 exit /b 1
cd /d "$repoRoot"
cl /nologo /std:c++17 /utf-8 /EHsc /O2 /MT /W3 /DUNICODE /D_UNICODE /DNOMINMAX /Isrc/third_party /Fo"$objectRoot\\" src\native\maya_agent_desktop_tests.cpp /Fe"$exe" /link $libraries
if errorlevel 1 exit /b 1
cl /nologo /std:c++17 /utf-8 /EHsc /O2 /MT /W3 /DUNICODE /D_UNICODE /Fo"$objectRoot\private_desktop_test_runner.obj" src\native\private_desktop_test_runner.cpp /Fe"$runner" /link user32.lib
if errorlevel 1 exit /b 1
cl /nologo /std:c++17 /utf-8 /EHsc /O2 /MT /W3 /DUNICODE /D_UNICODE /DNOMINMAX /Isrc/third_party /Fo"$objectRoot\approval-dialog.obj" src\native\maya_mobile_approval_dialog_tests.cpp /Fe"$objectRoot\approval-dialog.exe" /link user32.lib comctl32.lib
rc /nologo /fo "$objectRoot\companion-window.res" "$runRoot\companion-window.rc"
if errorlevel 1 exit /b 1
cl /nologo /std:c++17 /utf-8 /EHsc /O2 /MT /W3 /DUNICODE /D_UNICODE /DNOMINMAX /Isrc/third_party /Fo"$objectRoot\companion-window.obj" src\native\maya_companion_window_tests.cpp /Fe"$objectRoot\companion-window.exe" /link "$objectRoot\companion-window.res" user32.lib gdi32.lib gdiplus.lib ole32.lib shlwapi.lib shell32.lib
if errorlevel 1 exit /b 1
exit /b %errorlevel%
"@
    [IO.File]::WriteAllText($compile, $compileCommand, [Text.Encoding]::ASCII)
    $compiler = Start-Process $env:ComSpec -ArgumentList @('/d','/c',('"' + $compile + '"')) -WindowStyle Hidden -Wait -PassThru
    if ($compiler.ExitCode -ne 0) { throw 'Desktop fixture compilation failed.' }
    foreach ($fixtureExe in @($exe, (Join-Path $objectRoot 'approval-dialog.exe'), (Join-Path $objectRoot 'companion-window.exe'))) {
        $fixture = Start-Process $runner -ArgumentList ('"' + $fixtureExe + '"') -WindowStyle Hidden -Wait -PassThru -RedirectStandardOutput (Join-Path $runRoot ('desktop-' + [IO.Path]::GetFileNameWithoutExtension($fixtureExe) + '-out.log')) -RedirectStandardError (Join-Path $runRoot ('desktop-' + [IO.Path]::GetFileNameWithoutExtension($fixtureExe) + '-err.log'))
        Get-Content -LiteralPath (Join-Path $runRoot ('desktop-' + [IO.Path]::GetFileNameWithoutExtension($fixtureExe) + '-out.log'))
        if ($fixture.ExitCode -ne 0) {
            Get-Content -LiteralPath (Join-Path $runRoot ('desktop-' + [IO.Path]::GetFileNameWithoutExtension($fixtureExe) + '-err.log'))
            throw 'Private desktop fixture failed.'
        }
    }
}
Write-Output "Win-Manager native regression fixtures passed (21). Output: $runRoot"
