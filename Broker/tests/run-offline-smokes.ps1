param(
    [string]$VcVars64Path = 'C:\Program Files\Microsoft Visual Studio\2022\Community\VC\Auxiliary\Build\vcvars64.bat',
    [string]$BuildRoot = '',
    [switch]$CredentialStoreSmoke
)

$ErrorActionPreference = 'Stop'
$repoRoot = (Resolve-Path -LiteralPath (Join-Path $PSScriptRoot '..\..')).Path
$buildsRoot = [IO.Path]::GetFullPath((Join-Path $repoRoot 'builds'))
$buildRoot = if ([string]::IsNullOrWhiteSpace($BuildRoot)) {
    Join-Path $buildsRoot 'Broker\tests'
} else {
    [IO.Path]::GetFullPath($BuildRoot)
}
$buildRoot = [IO.Path]::GetFullPath($buildRoot)
$buildsPrefix = $buildsRoot.TrimEnd([IO.Path]::DirectorySeparatorChar) + [IO.Path]::DirectorySeparatorChar
if (-not $buildRoot.StartsWith($buildsPrefix, [StringComparison]::OrdinalIgnoreCase)) {
    throw "Offline smoke output must stay under builds/: $buildRoot"
}
if (-not (Test-Path -LiteralPath $VcVars64Path -PathType Leaf)) {
    throw "Visual Studio x64 setup was not found: $VcVars64Path"
}

$stamp = (Get-Date).ToUniversalTime().ToString('yyyyMMdd-HHmmss-fff') + '-' + [guid]::NewGuid().ToString('N').Substring(0, 6)
$runRoot = Join-Path $buildRoot ('offline-smokes-' + $stamp)
if (Test-Path -LiteralPath $runRoot) { throw "Smoke output already exists: $runRoot" }
$objectRoot = Join-Path $runRoot 'obj'
$mediaFixtureRoot = Join-Path $runRoot 'media-reparse-fixture'
$mediaDataRoot = Join-Path $mediaFixtureRoot 'data'
$mediaExternalRoot = Join-Path $mediaFixtureRoot 'external'
$mediaParentTarget = Join-Path $mediaFixtureRoot 'parent-target'
$mediaParentTargetRoot = Join-Path $mediaParentTarget 'data'
$mediaResultDataRoot = Join-Path $runRoot 'media-result-data'
New-Item -ItemType Directory -Path $objectRoot, $mediaDataRoot, $mediaExternalRoot, $mediaParentTarget, $mediaParentTargetRoot, $mediaResultDataRoot -Force | Out-Null
$mediaBrokerJunction = Join-Path $mediaDataRoot 'Broker'
$mediaExternalRoot = [IO.Path]::GetFullPath($mediaExternalRoot)
$junction = New-Item -ItemType Junction -Path $mediaBrokerJunction -Target $mediaExternalRoot -ErrorAction Stop
if ($junction.LinkType -ne 'Junction' -or
    -not ([IO.Path]::GetFullPath($junction.Target).Equals($mediaExternalRoot, [StringComparison]::OrdinalIgnoreCase))) {
    throw 'The offline Broker reparse fixture was not created as the expected directory junction.'
}
$mediaParentJunction = Join-Path $runRoot 'media-parent-junction'
$mediaParentJunctionRoot = Join-Path $mediaParentJunction 'data'
$parentJunction = New-Item -ItemType Junction -Path $mediaParentJunction -Target $mediaParentTarget -ErrorAction Stop
if ($parentJunction.LinkType -ne 'Junction' -or
    -not ([IO.Path]::GetFullPath($parentJunction.Target).Equals([IO.Path]::GetFullPath($mediaParentTarget), [StringComparison]::OrdinalIgnoreCase))) {
    throw 'The offline Broker ancestor-reparse fixture was not created as the expected directory junction.'
}

$tests = @(
    'avi_mjpeg_frames_smoke',
    'broker_paths_smoke',
    'hf_account_policy_smoke',
    'hf_asset_policy_smoke',
    'hf_download_response_smoke',
    'hf_integrity_smoke',
    'hf_lfs_oid_smoke',
    'http_server_smoke',
    'mcp_stdio_cancel_smoke',
    'media_artifact_smoke',
    'media_runtime_trust_smoke',
    'media_selection_smoke',
    'media_tool_result_smoke',
    'media_vision_smoke',
    'maya_vision_handoff_smoke',
    'media_handoff_fixture',
    'policy_smoke',
    'proxy_smoke',
    'ui_midcheck_smoke'
)
if ($CredentialStoreSmoke) { $tests += 'hf_account_store_smoke' }
$libraries = 'winhttp.lib advapi32.lib crypt32.lib wintrust.lib ole32.lib oleaut32.lib shell32.lib ws2_32.lib bcrypt.lib wbemuuid.lib iphlpapi.lib comctl32.lib urlmon.lib'
$commands = [Collections.Generic.List[string]]::new()
$commands.Add('@echo off')
$commands.Add('setlocal')
$commands.Add(('set "TMP={0}"' -f $objectRoot))
$commands.Add(('set "TEMP={0}"' -f $objectRoot))
$commands.Add('set "MAYA_XS_ROOT="')
$commands.Add(('call "{0}" >nul' -f $VcVars64Path))
$commands.Add('if errorlevel 1 exit /b 1')
$commands.Add(('cd /d "{0}"' -f $runRoot))
$commands.Add(('set "LIBS={0}"' -f $libraries))

foreach ($test in $tests) {
    $source = Join-Path $PSScriptRoot ($test + '.cpp')
    if (-not (Test-Path -LiteralPath $source -PathType Leaf)) { throw "Smoke source is missing: $source" }
    $object = Join-Path $objectRoot ($test + '.obj')
    $executable = Join-Path $runRoot ($test + '.exe')
    $commands.Add(('cl /nologo /std:c++17 /utf-8 /EHsc /O2 /MT /W3 /DUNICODE /D_UNICODE /DNOMINMAX /I"{0}" /Fo"{1}" "{2}" /Fe"{3}" /link %LIBS%' -f (Join-Path $repoRoot 'src'), $object, $source, $executable))
    $commands.Add('if errorlevel 1 exit /b 1')
    if ($test -eq 'broker_paths_smoke') {
        $commands.Add(('"{0}" "{1}" "{2}" "{3}"' -f $executable, $mediaDataRoot, $mediaExternalRoot, $mediaParentJunctionRoot))
    } elseif ($test -eq 'media_artifact_smoke') {
        $commands.Add(('"{0}" "{1}" "{2}" "{3}" "{4}"' -f $executable, $mediaDataRoot, $mediaExternalRoot, $mediaParentJunctionRoot, $mediaParentTargetRoot))
    } elseif ($test -eq 'media_tool_result_smoke') {
        $commands.Add(('"{0}" "{1}"' -f $executable, $mediaResultDataRoot))
    } else {
        $commands.Add(('"{0}"' -f $executable))
    }
    $commands.Add('if errorlevel 1 exit /b 1')
    $commands.Add(('echo {0}=passed' -f $test))
}

$commandPath = Join-Path $runRoot 'run-offline-smokes.cmd'
$stdoutPath = Join-Path $runRoot 'stdout.log'
$stderrPath = Join-Path $runRoot 'stderr.log'
[IO.File]::WriteAllLines($commandPath, $commands, [Text.Encoding]::ASCII)
$process = Start-Process -FilePath $env:ComSpec -ArgumentList @('/d', '/c', ('"' + $commandPath + '"')) `
    -WindowStyle Hidden -PassThru -Wait -RedirectStandardOutput $stdoutPath -RedirectStandardError $stderrPath
if (Test-Path -LiteralPath $stdoutPath) { Get-Content -LiteralPath $stdoutPath }
if (Test-Path -LiteralPath $stderrPath) {
    $stderr = Get-Content -LiteralPath $stderrPath -Raw
    if ($stderr) { Write-Output $stderr }
    if ($stderr -match '(?i)Assertion failed:') {
        throw "Offline Broker smoke checks printed a CRT assertion. Output retained under $runRoot"
    }
}
if ($process.ExitCode -ne 0) {
    $global:LASTEXITCODE = $process.ExitCode
    throw "Offline Broker smoke checks failed with exit code $($process.ExitCode). Output retained under $runRoot"
}

$global:LASTEXITCODE = 0
Write-Output "Offline Broker smoke checks passed: $($tests.Count) targets. Output: $runRoot"
