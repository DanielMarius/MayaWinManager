#requires -Version 7.2
[CmdletBinding()]
param([Parameter(Mandatory)][string]$BuildRoot)

# Use only a new test directory, a separate ADB server and a separate AVD.
$ErrorActionPreference = 'Stop'
$repo = (Resolve-Path -LiteralPath (Join-Path $PSScriptRoot '..\..')).Path
$builds = [IO.Path]::GetFullPath((Join-Path $repo 'builds')) + [IO.Path]::DirectorySeparatorChar
$out = [IO.Path]::GetFullPath($BuildRoot)
if (!$out.StartsWith($builds, [StringComparison]::OrdinalIgnoreCase) -or [IO.Directory]::Exists($out)) { throw 'Choose an unused directory under builds/.' }
[IO.Directory]::CreateDirectory($out) | Out-Null
function Mark([string]$message) {
    [IO.File]::AppendAllText((Join-Path $out 'progress.log'), ([DateTime]::UtcNow.ToString('o') + ' ' + $message + "`n"))
}
Mark 'Preparing isolated build'
$sdk = $env:ANDROID_HOME
if (!$sdk) { $sdk = Join-Path $env:LOCALAPPDATA 'Android\Sdk' }
$sdk = (Resolve-Path -LiteralPath $sdk).Path
$adb = Join-Path $sdk 'platform-tools\adb.exe'
$emulator = Join-Path $sdk 'emulator\emulator.exe'
$javaHome = 'C:\Program Files\Android\Android Studio\jbr'
$gradle = Get-ChildItem -LiteralPath (Join-Path $env:USERPROFILE '.gradle\wrapper\dists\gradle-8.14.2-bin') -Recurse -Filter gradle.bat | Select-Object -First 1 -ExpandProperty FullName
$vc = 'C:\Program Files\Microsoft Visual Studio\2022\Community\VC\Auxiliary\Build\vcvars64.bat'
$tls = $env:MAYA_BC_NUPKG
foreach ($file in @($adb,$emulator,"$javaHome\bin\java.exe",$gradle,$vc,$tls)) {
    if (!$file -or ![IO.File]::Exists($file)) { throw "Missing prerequisite: $file" }
}
if ((Get-FileHash -LiteralPath $tls -Algorithm SHA256).Hash -ne 'F091FFCCAB4D03993E660BACE277659A79DEE0972F54D7F1F4BD46D680966241') {
    throw 'Unexpected Bouncy Castle package hash.'
}
$port = 15037; $console = 5580; $control = 28765; $audioPort = $console + 3000
$node = (Get-Command node.exe -ErrorAction Stop).Source
foreach ($p in @($port,$console,($console+1),$control,28766,$audioPort)) {
    $probe = [Net.Sockets.TcpListener]::new([Net.IPAddress]::Loopback,$p)
    try { $probe.Start() } finally { $probe.Stop() }
}
$mem = Get-CimInstance Win32_OperatingSystem
if ($mem.FreePhysicalMemory -lt 3 * 1MB) { throw 'At least 3 GB of available physical memory is required for isolated testing.' }
$env:JAVA_HOME = $javaHome; $env:ANDROID_HOME = $sdk; $env:ANDROID_SDK_ROOT = $sdk
$env:MAYA_ANDROID_BUILD = Join-Path $out 'android-output'
$env:ANDROID_USER_HOME = Join-Path $out 'android-user'
$env:ANDROID_EMULATOR_HOME = $env:ANDROID_USER_HOME
$env:ANDROID_AVD_HOME = Join-Path $out 'avd'
$env:ANDROID_SDK_HOME = $null # Conflicts with ANDROID_USER_HOME in current Android Gradle Plugin.
$env:ANDROID_ADB_SERVER_PORT = "$port"
$env:ANDROID_EMU_ENABLE_CRASH_REPORTING = '0' # Isolate test runs from the emulator's crash reporter.
$env:ADB_MDNS = '0'
foreach ($dir in @($env:ANDROID_USER_HOME,$env:ANDROID_AVD_HOME,"$out\objects")) { [IO.Directory]::CreateDirectory($dir) | Out-Null }
$avdName = 'MayaProof-' + [guid]::NewGuid().ToString('N').Substring(0,8)
$avdDir = Join-Path $env:ANDROID_AVD_HOME "$avdName.avd"
[IO.Directory]::CreateDirectory($avdDir) | Out-Null
# Generate a synthetic WAV for the bridge check. No host microphone is used.
$tone = Join-Path $out 'tone.b64'
$generator = Start-Process -FilePath $node -ArgumentList ('"' + (Join-Path $PSScriptRoot 'tests\inject-audio.mjs') + '"') -WindowStyle Hidden -Wait -PassThru -RedirectStandardOutput $tone
if ($generator.ExitCode -ne 0) { throw 'Synthetic audio fixture generation failed.' }
$audioFixture = ([IO.File]::ReadAllText($tone)).Trim()
if ($audioFixture.Length -lt 1000 -or $audioFixture.Length -gt 24000) { throw 'Invalid audio fixture size.' }
[IO.File]::WriteAllText((Join-Path $env:ANDROID_AVD_HOME "$avdName.ini"), "avd.ini.encoding=UTF-8`npath=$avdDir`ntarget=android-36.1`n")
[IO.File]::WriteAllText((Join-Path $avdDir 'config.ini'), "AvdId=$avdName`navd.ini.displayname=$avdName`nimage.sysdir.1=system-images\android-36.1\google_apis_playstore\x86_64\`nabi.type=x86_64`nhw.cpu.arch=x86_64`nhw.cpu.ncore=2`nhw.ramSize=1024`nhw.lcd.width=720`nhw.lcd.height=1280`nhw.lcd.density=320`nhw.gpu.enabled=yes`nhw.gpu.mode=swiftshader_indirect`nhw.audioInput=yes`ndisk.dataPartition.size=2147483648`nfastboot.forceColdBoot=yes`n")
$gradleInit = Join-Path $out 'outputs.gradle'
[IO.File]::WriteAllText($gradleInit, "allprojects { p -> p.layout.buildDirectory.set(file(System.getenv('MAYA_ANDROID_BUILD') + '/' + p.name)) }`n")
$cmd = Join-Path $out 'compile.cmd'
$obj = Join-Path $out 'objects'
$tlsDir = Join-Path $out 'tls'
[IO.Directory]::CreateDirectory($tlsDir) | Out-Null
Add-Type -AssemblyName System.IO.Compression.FileSystem
$zip = [IO.Compression.ZipFile]::OpenRead($tls)
try {
    $entry = $zip.GetEntry('lib/net461/BouncyCastle.Cryptography.dll')
    if (!$entry) { throw 'Bouncy Castle net461 assembly is missing.' }
    [IO.Compression.ZipFileExtensions]::ExtractToFile($entry,(Join-Path $tlsDir 'BouncyCastle.Cryptography.dll'),$false)
} finally { $zip.Dispose() }
$bc = Join-Path $tlsDir 'BouncyCastle.Cryptography.dll'
$compile = @"
@echo off
call "$vc" >nul
if errorlevel 1 exit /b 1
cd /d "$repo"
cl /nologo /std:c++17 /utf-8 /EHsc /O2 /MT /DUNICODE /D_UNICODE /DNOMINMAX /Isrc\third_party /Fo"$obj\\" src\native\maya_mobile_device_fixture.cpp src\third_party\qrcodegen\qrcodegen.cpp /Fe"$obj\device-fixture.exe" /link ws2_32.lib crypt32.lib ole32.lib advapi32.lib user32.lib
if errorlevel 1 exit /b 1
cl /nologo /MT /Fo"$obj\\" src\native\maya_voice_fixture.cpp /Fe"$obj\voice-fixture.exe"
if errorlevel 1 exit /b 1
"%WINDIR%\Microsoft.NET\Framework64\v4.0.30319\csc.exe" /nologo /target:winexe /platform:x64 /optimize+ /reference:System.Web.Extensions.dll /reference:System.Security.dll /reference:"$bc" /resource:"$bc",MayaMobile.BouncyCastle.dll /resource:src\mobile\BouncyCastle-LICENSE.md,MayaMobile.BouncyCastle.LICENSE /out:"$obj\bridge.exe" src\mobile\MayaMobileBridge.cs src\mobile\MayaMobileTls.cs
if errorlevel 1 exit /b 1
"%WINDIR%\Microsoft.NET\Framework64\v4.0.30319\csc.exe" /nologo /target:exe /platform:x64 /out:"$obj\job.exe" src\android\OwnedDeviceJob.cs
exit /b %errorlevel%
"@
[IO.File]::WriteAllText($cmd,$compile,[Text.Encoding]::ASCII)
function Invoke-Hidden([string]$exe,[string[]]$arguments,[string]$label,[int]$timeout=600) {
    Mark "Launching $label"
    $quoted = ($arguments | ForEach-Object { '"' + $_.Replace('"','\"') + '"' }) -join ' '
    $p = Start-Process -FilePath $exe -ArgumentList $quoted -WindowStyle Hidden -PassThru `
        -RedirectStandardOutput (Join-Path $out "$label-out.log") -RedirectStandardError (Join-Path $out "$label-err.log")
    $null = $p.Handle # Keep the process handle open so Windows PowerShell can read its exit code.
    Mark "Waiting for $label PID $($p.Id)"
    if (!$p.WaitForExit($timeout * 1000)) { throw "$label timed out. The owned process may still be running." }
    if ($null -eq $p.ExitCode -or $p.ExitCode -ne 0) { throw "$label failed with $($p.ExitCode)." }
    Mark "$label completed"
}
Invoke-Hidden $env:ComSpec @('/d','/c',$cmd) 'compile'
Invoke-Hidden $gradle @('--offline','--no-daemon','--max-workers=1','-Dorg.gradle.jvmargs=-Xmx512m -Dfile.encoding=UTF-8',
    '--project-cache-dir',(Join-Path $out 'gradle-cache'),'--init-script',$gradleInit,'-p',(Join-Path $repo 'src\android'),':app:assembleDeviceProof') 'gradle'
$apk = Get-ChildItem -LiteralPath "$env:MAYA_ANDROID_BUILD\app\outputs\apk\deviceProof" -Filter '*.apk' -File -Recurse | Select-Object -First 1 -ExpandProperty FullName
if (!$apk) { throw 'Device proof APK not produced.' }
Mark 'APK located'
$jobs = [Collections.Generic.List[object]]::new()
function Start-Owned([string]$label,[string]$exe,[string[]]$arguments) {
    Mark "Launching owned $label"
    $stop = Join-Path $out "$label-stop.marker"
    $list = @('900',$stop,(Join-Path $out "$label.log"),$exe) + $arguments
    $quoted = ($list | ForEach-Object { '"' + $_.Replace('"','\"') + '"' }) -join ' '
    # Launch the test supervisor directly without asking Explorer to execute it.
    $start = [Diagnostics.ProcessStartInfo]::new((Join-Path $obj 'job.exe'), $quoted)
    $start.UseShellExecute = $false; $start.CreateNoWindow = $true
    $p = [Diagnostics.Process]::Start($start)
    $null = $p.Handle
    $jobs.Add([pscustomobject]@{ Process=$p; Stop=$stop; Label=$label })
    return $p
}
try {
    Mark 'Starting isolated ADB'
    $adbJob = Start-Owned 'adb' $adb @('-P',"$port",'nodaemon','server')
    $deadline = [DateTime]::UtcNow.AddSeconds(15)
    do { Start-Sleep -Milliseconds 250; $listener = Get-NetTCPConnection -LocalPort $port -State Listen -ErrorAction SilentlyContinue } while (!$listener -and !$adbJob.HasExited -and [DateTime]::UtcNow -lt $deadline)
    if (!$listener -or $adbJob.HasExited) { throw 'Isolated ADB server did not start.' }
    $adbProcess = Get-CimInstance Win32_Process -Filter "ProcessId=$($listener.OwningProcess | Select-Object -First 1)"
    if ($adbProcess.ExecutablePath -ne $adb -or $adbProcess.ParentProcessId -ne $adbJob.Id) { throw 'ADB listener ownership could not be verified.' }
    Mark 'ADB ownership verified'
    $qrBitmap = Join-Path $out 'pairing-camera.bmp'
    $qrPng = Join-Path $out 'pairing-camera.png'
    $fixture = Start-Owned 'fixture' (Join-Path $obj 'device-fixture.exe') @((Join-Path $obj 'bridge.exe'),(Join-Path $obj 'voice-fixture.exe'),"$control",'--lan-test',$qrBitmap)
    $deadline = [DateTime]::UtcNow.AddSeconds(30)
    do {
        Start-Sleep -Milliseconds 250
        $qrReady = Get-Content -LiteralPath (Join-Path $out 'fixture.log') -ErrorAction SilentlyContinue |
            Where-Object { $_ -eq 'Pairing QR ready.' } | Select-Object -First 1
    } while (!$qrReady -and !$fixture.HasExited -and [DateTime]::UtcNow -lt $deadline)
    if (!$qrReady) { throw 'The isolated bridge could not create the camera QR.' }
    Add-Type -AssemblyName System.Drawing
    $bitmap = [Drawing.Bitmap]::new($qrBitmap)
    try {
        $png = [IO.File]::Open($qrPng, [IO.FileMode]::CreateNew, [IO.FileAccess]::Write, [IO.FileShare]::None)
        try { $bitmap.Save($png, [Drawing.Imaging.ImageFormat]::Png) } finally { $png.Dispose() }
    } finally { $bitmap.Dispose() }
    # Use the virtual-scene camera and its supplied walk macro to face the QR poster.
    # Host microphone input remains disabled. AudioRecord uses the emulator's null input.
    $previousAudioDriver = $env:QEMU_AUDIO_DRV
    try {
        $env:QEMU_AUDIO_DRV = 'none' # Virtual silence, without opening host audio devices.
    $emuJob = Start-Owned 'emulator' $emulator @('-avd',$avdName,'-port',"$console",'-no-window','-no-metrics','-no-snapshot','-no-boot-anim','-gpu','swiftshader_indirect','-cores','2','-memory','1024','-datadir',$avdDir,'-camera-back','virtualscene','-virtualscene-poster',("wall=" + $qrPng),'-camera-front','none','-no-direct-adb')
    } finally { $env:QEMU_AUDIO_DRV = $previousAudioDriver }
    $launchDeadline = [DateTime]::UtcNow.AddSeconds(60)
    $deadline = [DateTime]::UtcNow.AddMinutes(6); $boot = $false
    while ([DateTime]::UtcNow -lt $deadline -and !$emuJob.HasExited -and !$fixture.HasExited) {
        $fatal = Get-Content -LiteralPath (Join-Path $out 'emulator.log') -ErrorAction SilentlyContinue |
            Where-Object { $_ -match '^ERROR\s+\|' } | Select-Object -First 1
        if ($fatal) { throw "Isolated emulator startup failed: $fatal" }
        $free = (Get-CimInstance Win32_OperatingSystem).FreePhysicalMemory
        if ($free -lt 1536KB) { throw 'Available memory fell below 1.5 GB. Stopping only the isolated test jobs.' }
        if ([DateTime]::UtcNow -gt $launchDeadline -and !(Get-NetTCPConnection -LocalPort $console -State Listen -ErrorAction SilentlyContinue)) {
            throw 'Isolated emulator did not open its console within 60 seconds. Inspect emulator.log.'
        }
        $devices = & $adb -P $port devices 2>&1
        if ($LASTEXITCODE -eq 0 -and $devices -match "emulator-$console\s+device") {
            $value = & $adb -P $port -s "emulator-$console" shell getprop sys.boot_completed 2>&1
            if ($LASTEXITCODE -eq 0 -and ($value -join '').Trim() -eq '1') { $boot = $true; break }
        }
        Start-Sleep -Seconds 3
    }
    if (!$boot) { throw 'Isolated emulator did not boot within six minutes.' }
    Mark 'Emulator booted'
    # This is the newly created isolated AVD, never the physical device.
    & $adb -P $port -s "emulator-$console" shell input keyevent KEYCODE_WAKEUP
    & $adb -P $port -s "emulator-$console" shell wm dismiss-keyguard
    & $adb -P $port -s "emulator-$console" shell settings put global stay_on_while_plugged_in 7
    Start-Sleep -Seconds 3
    $macro = Join-Path $sdk 'emulator\resources\macros\Walk_to_image_room'
    if (![IO.File]::Exists($macro)) { throw 'The emulator image-room macro is unavailable.' }
    $poster = & $adb -P $port -s "emulator-$console" emu virtualscene-image wall $qrPng 2>&1
    if ($LASTEXITCODE -ne 0 -or ($poster -join ' ') -match 'KO:') { throw 'The QR poster could not be installed in the isolated scene.' }
    $walk = & $adb -P $port -s "emulator-$console" emu automation play $macro 2>&1
    if ($LASTEXITCODE -ne 0 -or ($walk -join ' ') -match 'KO:') { throw 'The image-room macro could not be played.' }
    Start-Sleep -Seconds 20 # The macro runs asynchronously for about 15 seconds.
    Mark 'QR scene prepared'
    $bridgePort = 0; $deadline = [DateTime]::UtcNow.AddSeconds(20)
    do {
        $line = Get-Content -LiteralPath (Join-Path $out 'fixture.log') -ErrorAction SilentlyContinue |
            Where-Object { $_ -match '^Bridge port: (\d+)$' } | Select-Object -First 1
        if ($line -and $line -match '^Bridge port: (\d+)$') { $bridgePort = [int]$Matches[1]; break }
        Start-Sleep -Milliseconds 250
    } while (!$fixture.HasExited -and [DateTime]::UtcNow -lt $deadline)
    $bridgeListener = if ($bridgePort -ge 1024) { Get-NetTCPConnection -LocalPort $bridgePort -State Listen -ErrorAction SilentlyContinue }
    if (!$bridgeListener) {
        throw 'Isolated bridge listener did not start.'
    }
    $fixtureProcess = Get-CimInstance Win32_Process -Filter "ParentProcessId=$($fixture.Id)" |
        Where-Object { $_.ExecutablePath -eq (Join-Path $obj 'device-fixture.exe') } | Select-Object -First 1
    $bridgeProcess = Get-CimInstance Win32_Process -Filter "ProcessId=$($bridgeListener.OwningProcess | Select-Object -First 1)"
    if (!$fixtureProcess -or !$bridgeProcess -or $bridgeProcess.ExecutablePath -ne (Join-Path $obj 'bridge.exe') -or
        $bridgeProcess.ParentProcessId -ne $fixtureProcess.ProcessId) { throw 'Isolated bridge ownership could not be verified.' }
    # Only the test-control channel uses ADB reverse. Pairing uses the private LAN address.
    & $adb -P $port -s "emulator-$console" reverse "tcp:$control" "tcp:$control"
    if ($LASTEXITCODE -ne 0) { throw 'Could not establish the isolated ADB control mapping.' }
    & $adb -P $port -s "emulator-$console" install -r $apk
    if ($LASTEXITCODE -ne 0) { throw 'Installing the isolated test package failed.' }
    $instrument = Start-Owned 'instrumentation' $adb @('-P',"$port",'-s',"emulator-$console",'shell','am','instrument','-w','-e','controlPort',"$control",'-e','audioFixture',$audioFixture,'org.danielmarius.maya.deviceproof/org.danielmarius.maya.DeviceProof')
    if (!$instrument.WaitForExit(90000)) { throw 'Android instrumentation timed out.' }
    # Collect bounded camera diagnostics and screenshots from this isolated package only.
    & $adb -P $port -s "emulator-$console" logcat -d -s 'MayaQrCamera:I' '*:S' |
        Set-Content -LiteralPath (Join-Path $out 'camera-diagnostics.log')
    foreach ($name in @('pairing-dialog.png','scanner-private.png','paired-chat.png','voice-draft.png','voice-sent.png','full-message.png','live-steering.png')) {
        $start = [Diagnostics.ProcessStartInfo]::new($adb, "-P $port -s emulator-$console exec-out run-as org.danielmarius.maya.deviceproof cat files/$name")
        $start.UseShellExecute = $false; $start.CreateNoWindow = $true; $start.RedirectStandardOutput = $true
        $child = [Diagnostics.Process]::Start($start)
        $destination = [IO.File]::Open((Join-Path $out $name), [IO.FileMode]::CreateNew, [IO.FileAccess]::Write, [IO.FileShare]::None)
        try { $child.StandardOutput.BaseStream.CopyTo($destination) } finally { $destination.Dispose() }
        $child.WaitForExit(); $child.Dispose()
    }
    $proof = Get-Content -LiteralPath (Join-Path $out 'instrumentation.log') -Raw
    if ($instrument.ExitCode -ne 0 -or $proof -notmatch 'proof=PASS:') {
        throw 'Android instrumentation or audio failed. See instrumentation.log.'
    }
    [IO.File]::WriteAllText((Join-Path $out 'result.txt'),'PASS Android QR pairing, Keystore, pinned TLS, streaming, steering, queue editing, stop, inline questions, interrupt-and-send, text pages and voice.')
} catch {
    [IO.File]::WriteAllText((Join-Path $out 'result.txt'), 'FAIL ' + $_.Exception.Message)
    throw
} finally {
    foreach ($job in $jobs) { if (!$job.Process.HasExited) { [IO.File]::WriteAllText($job.Stop,'stop owned test job') } }
    foreach ($job in $jobs) { if (!$job.Process.WaitForExit(15000)) { throw "Owned $($job.Label) supervisor did not exit." } }
}
