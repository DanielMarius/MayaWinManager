[CmdletBinding()]
param(
    [ValidateSet('Debug', 'Release')][string]$Variant = 'Debug',
    [string]$BuildRoot = '',
    [string]$Gradle = '',
    [switch]$Offline
)

$ErrorActionPreference = 'Stop'
$repo = (Resolve-Path -LiteralPath (Join-Path $PSScriptRoot '..\..')).Path
. (Join-Path $repo 'tools\build-storage.ps1')
$builds = [IO.Path]::GetFullPath((Get-MayaBuildStorageRoot $repo)) + [IO.Path]::DirectorySeparatorChar
if (!$BuildRoot) {
    $BuildRoot = Join-Path $builds ('android-app\' + (Get-Date -Format 'yyyyMMdd-HHmmssfff') + '-' + [guid]::NewGuid().ToString('N').Substring(0, 8))
}
$out = [IO.Path]::GetFullPath($BuildRoot)
if (!$out.StartsWith($builds, [StringComparison]::OrdinalIgnoreCase) -or [IO.Directory]::Exists($out) -or [IO.File]::Exists($out)) {
    throw 'BuildRoot must be a previously unused path under builds/.'
}
$sdk = $env:ANDROID_HOME
if (!$sdk) { $sdk = Join-Path $env:LOCALAPPDATA 'Android\Sdk' }
$sdk = (Resolve-Path -LiteralPath $sdk).Path
if (!$Gradle) {
    $command = Get-Command gradle.bat -ErrorAction SilentlyContinue | Select-Object -First 1
    if ($command) { $Gradle = $command.Source }
    else {
        $cache = Join-Path $env:USERPROFILE '.gradle\wrapper\dists\gradle-8.14.2-bin'
        if (Test-Path -LiteralPath $cache) {
            $Gradle = Get-ChildItem -LiteralPath $cache -Recurse -Filter gradle.bat -File | Select-Object -First 1 -ExpandProperty FullName
        }
    }
}
$signer = Join-Path $sdk 'build-tools\35.0.0\lib\apksigner.jar'
if (!$Gradle -or !(Test-Path -LiteralPath $Gradle -PathType Leaf) -or !(Test-Path -LiteralPath $signer -PathType Leaf)) {
    throw 'Gradle 8.14.2 and Android SDK build-tools 35.0.0 are required.'
}
if ($Variant -eq 'Release') {
    foreach ($name in @('MAYA_ANDROID_KEYSTORE','MAYA_ANDROID_STORE_PASSWORD','MAYA_ANDROID_KEY_ALIAS','MAYA_ANDROID_KEY_PASSWORD')) {
        if (![Environment]::GetEnvironmentVariable($name, 'Process')) { throw "Set $name for release signing." }
    }
    if (![IO.File]::Exists($env:MAYA_ANDROID_KEYSTORE)) { throw 'The Android release keystore was not found.' }
}

[IO.Directory]::CreateDirectory($out) | Out-Null
$init = Join-Path $out 'outputs.gradle'
[IO.File]::WriteAllText($init, "allprojects { p -> p.layout.buildDirectory.set(file(System.getenv('MAYA_ANDROID_BUILD') + '/' + p.name)) }`n")
$envNames = @('MAYA_ANDROID_BUILD','ANDROID_HOME','ANDROID_SDK_ROOT','JAVA_HOME')
$old = @{}; foreach ($name in $envNames) { $old[$name] = [Environment]::GetEnvironmentVariable($name, 'Process') }
try {
    $env:MAYA_ANDROID_BUILD = Join-Path $out 'apk-output'
    $env:ANDROID_HOME = $sdk; $env:ANDROID_SDK_ROOT = $sdk
    # Prefer the JDK shipped with Android Studio when the default Java is too old.
    $studioJdk = Join-Path $env:ProgramFiles 'Android\Android Studio\jbr'
    if (!$env:JAVA_HOME -and (Test-Path -LiteralPath (Join-Path $studioJdk 'bin\javac.exe') -PathType Leaf)) {
        $env:JAVA_HOME = $studioJdk
    }
    $arguments = @('--no-daemon','--max-workers=1','"-Dorg.gradle.jvmargs=-Xmx512m -Dfile.encoding=UTF-8"',
        '--project-cache-dir', ('"' + (Join-Path $out 'gradle-cache') + '"'), '--init-script', ('"' + $init + '"'),
        '-p', ('"' + $PSScriptRoot + '"'), (':app:assemble' + $Variant))
    if ($Offline) { $arguments += '--offline' }
    $build = Start-Process -FilePath $Gradle -ArgumentList $arguments -WindowStyle Hidden -Wait -PassThru `
        -RedirectStandardOutput (Join-Path $out 'gradle-out.log') -RedirectStandardError (Join-Path $out 'gradle-error.log')
    if ($build.ExitCode -ne 0) { throw "Gradle failed with exit code $($build.ExitCode). See $out." }
    $apk = Get-ChildItem -LiteralPath (Join-Path $out "apk-output\app\outputs\apk\$($Variant.ToLowerInvariant())") -Filter '*.apk' -File | Select-Object -First 1
    if (!$apk) { throw 'Gradle did not produce an APK.' }
    $java = if ($env:JAVA_HOME) { Join-Path $env:JAVA_HOME 'bin\java.exe' } else { (Get-Command java.exe -ErrorAction Stop).Source }
    if (!(Test-Path -LiteralPath $java -PathType Leaf)) { throw 'Java was not found for APK verification.' }
    $verifyLog = Join-Path $out 'apk-signature.log'
    $verify = Start-Process -FilePath $java -ArgumentList @('-jar', ('"' + $signer + '"'), 'verify', '--verbose', '--print-certs', ('"' + $apk.FullName + '"')) -WindowStyle Hidden -Wait -PassThru -RedirectStandardOutput $verifyLog -RedirectStandardError (Join-Path $out 'apk-signature-error.log')
    if ($verify.ExitCode -ne 0) { throw 'APK signature verification failed.' }
    $signature = Get-Content -LiteralPath $verifyLog
    $fingerprint = $signature | Select-String 'certificate SHA-256 digest:' | Select-Object -First 1
    [pscustomobject]@{ Variant = $Variant; Apk = $apk.FullName; Sha256 = (Get-FileHash -LiteralPath $apk.FullName).Hash; Signer = $fingerprint.Line }
}
finally { foreach ($name in $envNames) { [Environment]::SetEnvironmentVariable($name, $old[$name], 'Process') } }
