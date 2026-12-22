param([string]$Runtime = (Join-Path (Split-Path -Parent (Split-Path -Parent $PSScriptRoot)) 'runtime\companion-instant'))

$ErrorActionPreference = 'Stop'
$ProgressPreference = 'SilentlyContinue'
$root = (Resolve-Path (Join-Path $PSScriptRoot '..\..')).Path
$runtimePath = (Resolve-Path -LiteralPath $Runtime).Path
$archive = Join-Path $runtimePath 'llama-b13547-bin-win-cpu-x64.zip'
$model = Join-Path $runtimePath 'Qwen3-4B-Instruct-2507-Q4_K_M.gguf'
if ((Get-FileHash -LiteralPath $archive -Algorithm SHA256).Hash -ne '7329563060509840FCFCB8FF527B4F2E446464C8CDC309C338343000444EC77A' -or
    (Get-FileHash -LiteralPath $model -Algorithm SHA256).Hash -ne '3605803B982CB64AEAD44F6C1B2AE36E3ACDB41D8E46C8A94C6533BC4C67E597') {
    throw 'The companion archive or model differs from its pinned digest.'
}
Add-Type -AssemblyName System.IO.Compression.FileSystem
$zip = [IO.Compression.ZipFile]::OpenRead($archive)
try {
    $entries = @($zip.Entries | Where-Object { $_.Name -match '\.(dll|exe)$' })
    if (!$entries.Count -or !($entries.Name -contains 'llama-server.exe')) { throw 'Invalid runtime archive.' }
    foreach ($entry in $entries) {
        $file = Join-Path $runtimePath $entry.Name
        $hash = [Security.Cryptography.SHA256]::Create()
        $stream = $entry.Open()
        try { $expected = ([BitConverter]::ToString($hash.ComputeHash($stream))).Replace('-', '') }
        finally { $stream.Dispose(); $hash.Dispose() }
        if (!(Test-Path -LiteralPath $file -PathType Leaf) -or (Get-FileHash -LiteralPath $file -Algorithm SHA256).Hash -ne $expected) {
            throw "Runtime file does not match the pinned archive: $($entry.Name)"
        }
    }
    foreach ($file in Get-ChildItem -LiteralPath $runtimePath -File | Where-Object Extension -in @('.dll', '.exe')) {
        if ($entries.Name -notcontains $file.Name) { throw "Unexpected runtime binary: $($file.Name)" }
    }
} finally { $zip.Dispose() }

$os = Get-CimInstance Win32_OperatingSystem
if ($os.FreePhysicalMemory -lt 8GB / 1KB) { throw 'At least 8 GiB of available RAM is needed for this isolated test.' }
$out = Join-Path $root ('builds\live-companion-test\' + (Get-Date -Format 'yyyyMMdd-HHmmss-fff') + '-' + [guid]::NewGuid().ToString('N'))
if (Test-Path -LiteralPath $out) { throw 'Test output already exists.' }
[IO.Directory]::CreateDirectory($out) | Out-Null
$vc = 'C:\Program Files\Microsoft Visual Studio\2022\Community\VC\Auxiliary\Build\vcvars64.bat'
$libs = 'user32.lib gdi32.lib gdiplus.lib comctl32.lib shell32.lib ole32.lib oleaut32.lib advapi32.lib winhttp.lib ws2_32.lib iphlpapi.lib wbemuuid.lib crypt32.lib bcrypt.lib comdlg32.lib dwmapi.lib urlmon.lib shlwapi.lib uxtheme.lib imm32.lib oleacc.lib version.lib wintrust.lib'
$cmd = Join-Path $out 'compile.cmd'
$compile = 'cl /nologo /std:c++17 /utf-8 /EHsc /O2 /MT /W3 /DUNICODE /D_UNICODE /DNOMINMAX /Isrc/third_party /Fo"' +
    $out + '\\" src\native\maya_agent_live_companion_tests.cpp /Fe"' + $out + '\live-companion-test.exe" /link ' + $libs
[IO.File]::WriteAllLines($cmd, @('@echo off', ('call "' + $vc + '" >nul'), 'if errorlevel 1 exit /b 1',
    ('cd /d "' + $root + '"'), $compile, 'exit /b %errorlevel%'), [Text.Encoding]::ASCII)
$build = Start-Process -FilePath $env:ComSpec -ArgumentList @('/d','/c',('"' + $cmd + '"')) -WindowStyle Hidden -Wait -PassThru -RedirectStandardOutput (Join-Path $out 'compile.log') -RedirectStandardError (Join-Path $out 'compile-error.log')
if ($build.ExitCode -ne 0) { throw "Compilation failed. See $out" }
$exe = Join-Path $out 'live-companion-test.exe'
$cert = Get-ChildItem Cert:\CurrentUser\My -CodeSigningCert | Where-Object Subject -eq 'CN=Maya Win-Manager Local Publisher' |
    Sort-Object NotAfter -Descending | Select-Object -First 1
if ($cert) {
    $sign = Get-ChildItem 'C:\Program Files (x86)\Windows Kits\10\bin' -Filter signtool.exe -Recurse -File |
        Where-Object DirectoryName -match '\\x64$' | Sort-Object FullName -Descending | Select-Object -First 1 -ExpandProperty FullName
    if (!$sign) { throw 'SignTool is unavailable.' }
    & $sign sign /fd SHA256 /sha1 $cert.Thumbprint $exe | Out-Null
    if ($LASTEXITCODE -ne 0 -or (Get-AuthenticodeSignature -LiteralPath $exe).Status -ne 'Valid') { throw 'Test signing failed.' }
}
$test = Start-Process -FilePath $exe -ArgumentList @(('"' + $runtimePath + '"'), ('"' + $out + '"')) -WindowStyle Hidden -Wait -PassThru -RedirectStandardOutput (Join-Path $out 'result.log') -RedirectStandardError (Join-Path $out 'error.log')
Get-Content (Join-Path $out 'result.log')
Get-Content (Join-Path $out 'error.log')
Write-Output "LIVE_COMPANION_OUTPUT=$out EXIT=$($test.ExitCode)"
if ($test.ExitCode -ne 0) { throw "Live companion test failed. See $out" }
