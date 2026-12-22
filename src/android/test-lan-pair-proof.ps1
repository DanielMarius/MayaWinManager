[CmdletBinding()]
param(
    [Parameter(Mandatory)][string]$Bridge,
    [Parameter(Mandatory)][ValidatePattern('^[a-zA-Z0-9._-]+$')][string]$SshHost,
    [Parameter(Mandatory)][ValidatePattern('^[a-zA-Z0-9._:-]+$')][string]$Serial
)

# Headless Android proof against an isolated, temporary LAN bridge.
# This does not install an APK, open the phone UI, or modify the live Manager.
$ErrorActionPreference = 'Stop'
$repo = (Resolve-Path -LiteralPath (Join-Path $PSScriptRoot '..\..')).Path
$bridgePath = (Resolve-Path -LiteralPath $Bridge).Path
$sdk = if ($env:ANDROID_HOME) { $env:ANDROID_HOME } else { Join-Path $env:LOCALAPPDATA 'Android\Sdk' }
$jdk = Join-Path $env:ProgramFiles 'Android\Android Studio\jbr'
$android = Join-Path $sdk 'platforms\android-35\android.jar'
$d8 = Join-Path $sdk 'build-tools\35.0.0\d8.bat'
$ssh = Join-Path $env:WINDIR 'System32\OpenSSH\ssh.exe'
$csc = Join-Path $env:WINDIR 'Microsoft.NET\Framework64\v4.0.30319\csc.exe'
foreach ($file in @($bridgePath, $android, $d8, $ssh, $csc, "$jdk\bin\javac.exe")) {
    if (![IO.File]::Exists($file)) { throw "Missing prerequisite: $file" }
}
$out = Join-Path $repo ('builds\lan-device-proof\' + (Get-Date -Format 'yyyyMMdd-HHmmss-fff') + '-' + [guid]::NewGuid().ToString('N'))
if ([IO.Directory]::Exists($out)) { throw 'Output already exists.' }
$classes = Join-Path $out 'classes'
$dex = Join-Path $out 'dex'
[IO.Directory]::CreateDirectory($classes) | Out-Null
[IO.Directory]::CreateDirectory($dex) | Out-Null
$pkg = Join-Path $repo 'src\android\app\src\main\java\org\danielmarius\maya'
$oldJava = $env:JAVA_HOME
try {
    $env:JAVA_HOME = $jdk
    & "$jdk\bin\javac.exe" -encoding UTF-8 -source 8 -target 8 -classpath $android -d $classes "$pkg\Endpoint.java" "$pkg\PairingQr.java" "$pkg\PinnedHttps.java" (Join-Path $repo 'src\android\tests\LanDeviceProof.java')
    if ($LASTEXITCODE) { throw 'Java compilation failed.' }
    $files = @(Get-ChildItem -LiteralPath $classes -Recurse -Filter '*.class' -File | Select-Object -ExpandProperty FullName)
    & $d8 --min-api 26 --lib $android --output $dex @files
    if ($LASTEXITCODE) { throw 'DEX compilation failed.' }
} finally { $env:JAVA_HOME = $oldJava }
Add-Type -AssemblyName System.IO.Compression.FileSystem
$jar = Join-Path $out 'proof.jar'
[IO.Compression.ZipFile]::CreateFromDirectory($dex, $jar)
$fixture = Join-Path $out 'MayaLanDeviceProof.exe'
& $csc /nologo /target:exe /platform:x64 /optimize+ /reference:System.Web.Extensions.dll ("/out:" + $fixture) (Join-Path $repo 'src\mobile\MayaLanDeviceProof.cs')
if ($LASTEXITCODE) { throw 'Fixture compilation failed.' }

function Start-PrivateProcess([string]$file, [string]$arguments) {
    $info = [Diagnostics.ProcessStartInfo]::new($file, $arguments)
    $info.UseShellExecute = $false
    $info.CreateNoWindow = $true
    $info.RedirectStandardInput = $true
    $info.RedirectStandardOutput = $true
    $info.RedirectStandardError = $true
    return [Diagnostics.Process]::Start($info)
}
$remoteScript = @'
import base64, json, subprocess
p = json.loads(base64.b64decode("__PAYLOAD__"))
serial = p["serial"]
path = "/data/local/tmp/maya-lan-proof-" + p["nonce"] + ".jar"
def adb(args, data, timeout):
    return subprocess.run(["adb", "-s", serial] + args, input=data, stdout=subprocess.PIPE,
                          stderr=subprocess.PIPE, timeout=timeout)
try:
    put = adb(["shell", "-T", "umask 077; set -C; base64 -d > " + path + " && chmod 444 " + path],
              p["jar"].encode("ascii"), 20)
    if put.returncode:
        raise RuntimeError("Could not stage the unique test DEX on Android.")
    run = adb(["shell", "-T", "CLASSPATH=" + path +
               " app_process /system/bin org.danielmarius.maya.LanDeviceProof"],
              (p["qr"] + "\n").encode("utf-8"), 45)
    output = run.stdout.decode("utf-8", "replace")
    if run.returncode or "PASS: physical Android private-LAN" not in output:
        raise RuntimeError("Android proof failed: " + output.strip()[:160])
    print(output.strip())
finally:
    print("Test DEX path: " + path)
'@
$fixtureProcess = $null
$remoteProcess = $null
try {
    $fixtureProcess = Start-PrivateProcess $fixture ('"' + $bridgePath + '"')
    $lineTask = $fixtureProcess.StandardOutput.ReadLineAsync()
    if (!$lineTask.Wait(40000) -or !$lineTask.Result) { throw 'Isolated LAN bridge did not start.' }
    $qr = ($lineTask.Result | ConvertFrom-Json).qr
    if (!$qr) { throw 'The bridge did not provide a pairing payload.' }
    $data = @{ serial = $Serial; jar = [Convert]::ToBase64String([IO.File]::ReadAllBytes($jar)); qr = $qr; nonce = [guid]::NewGuid().ToString('N') } | ConvertTo-Json -Compress
    $encoded = [Convert]::ToBase64String([Text.Encoding]::UTF8.GetBytes($data))
    $script = $remoteScript.Replace('__PAYLOAD__', $encoded)
    $command = [Convert]::ToBase64String([Text.Encoding]::UTF8.GetBytes($script))
    # Pairing details travel over SSH stdin and never through command-line arguments.
    $remoteProcess = Start-PrivateProcess $ssh ('-o BatchMode=yes -o ConnectTimeout=8 ' + $SshHost + ' "base64 -d | python3 -"')
    $stdout = $remoteProcess.StandardOutput.ReadToEndAsync()
    $stderr = $remoteProcess.StandardError.ReadToEndAsync()
    $remoteProcess.StandardInput.Write($command)
    $remoteProcess.StandardInput.Close()
    if (!$remoteProcess.WaitForExit(90000)) { throw 'Android proof timed out.' }
    $result = $stdout.Result
    if ($remoteProcess.ExitCode -ne 0 -or $result -notmatch 'PASS: physical Android private-LAN') {
        throw ('Android proof failed. ' + $result + $stderr.Result)
    }
    Write-Output $result.Trim()
    Write-Output ("Local proof output: " + $out)
} finally {
    if ($remoteProcess) {
        if (!$remoteProcess.HasExited) { $remoteProcess.Kill(); $remoteProcess.WaitForExit(3000) | Out-Null }
        $remoteProcess.Dispose()
    }
    if ($fixtureProcess) {
        if (!$fixtureProcess.HasExited) {
            try { $fixtureProcess.StandardInput.WriteLine(); $fixtureProcess.StandardInput.Close() } catch {}
            if (!$fixtureProcess.WaitForExit(5000)) { $fixtureProcess.Kill(); $fixtureProcess.WaitForExit(3000) | Out-Null }
        }
        $fixtureProcess.Dispose()
    }
}
