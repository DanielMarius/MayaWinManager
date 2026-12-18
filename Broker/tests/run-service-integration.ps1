param(
    [Parameter(Mandatory)][string]$RunRoot,
    [Parameter(Mandatory)][string]$MayaRoot,
    [Parameter(Mandatory)][string]$FixtureExecutable
)

$ErrorActionPreference = 'Stop'
trap {
    $diagnostic = $_.Exception.Message + "`n" + $_.InvocationInfo.PositionMessage
    [IO.File]::WriteAllText((Join-Path $RunRoot 'driver-error.log'), $diagnostic)
    exit 1
}
Add-Type -AssemblyName System.Net.Http
$check = [Diagnostics.ProcessStartInfo]::new($FixtureExecutable, '--credential-check')
$check.UseShellExecute = $false; $check.CreateNoWindow = $true
$probe = [Diagnostics.Process]::Start($check)
try { $probe.WaitForExit(); if ($probe.ExitCode -ne 0) { throw 'Fixture requires an existing Broker key and no Maya API override.' } }
finally { $probe.Dispose() }
$repo = (Resolve-Path -LiteralPath (Join-Path $PSScriptRoot '..\..')).Path
$run = (Resolve-Path -LiteralPath $RunRoot).Path
$builds = [IO.Path]::GetFullPath((Join-Path $repo 'builds')) + '\'
if (!$run.StartsWith($builds, [StringComparison]::OrdinalIgnoreCase)) { throw 'Fixture must be under builds/.' }
$maya = Join-Path $run 'maya'
$manager = Join-Path $run 'manager'
if ((Test-Path -LiteralPath $maya) -or (Test-Path -LiteralPath $manager)) { throw 'Fixture paths must be unused.' }
foreach ($dir in @("$maya\serve\web", "$maya\.venv\Scripts", "$manager\builds\Broker\bin", "$run\tmp")) {
    [IO.Directory]::CreateDirectory($dir) | Out-Null
}
function Write-FixtureFile([string]$Path, [string]$Text) {
    $stream = [IO.File]::Open($Path, [IO.FileMode]::CreateNew, [IO.FileAccess]::Write, [IO.FileShare]::Read)
    try { $bytes = [Text.UTF8Encoding]::new($false).GetBytes($Text); $stream.Write($bytes, 0, $bytes.Length) }
    finally { $stream.Dispose() }
}
function Copy-FixtureFile([string]$From, [string]$To) { [IO.File]::Copy($From, $To, $false) }
Write-FixtureFile "$maya\fixture.marker" 'CPU-only fixture'
Write-FixtureFile "$manager\fixture.marker" 'CPU-only fixture'
Write-FixtureFile "$maya\source-root.txt" $MayaRoot
Write-FixtureFile "$manager\normal.gate" 'contained job'
Copy-FixtureFile (Join-Path $PSScriptRoot 'mock_maya_service.py') "$maya\serve\server.py"
Copy-FixtureFile (Join-Path $PSScriptRoot 'mock_maya_service.py') "$maya\maya.py"
Copy-FixtureFile "$MayaRoot\serve\chat_template.jinja" "$maya\serve\chat_template.jinja"
Copy-FixtureFile "$MayaRoot\.venv\Scripts\python.exe" "$maya\.venv\Scripts\python.exe"
$homeLine = Get-Content -LiteralPath "$MayaRoot\.venv\pyvenv.cfg" | Where-Object { $_ -like 'home = *' } | Select-Object -First 1
if (!$homeLine) { throw 'Maya Python home was not found.' }
Write-FixtureFile "$maya\.venv\pyvenv.cfg" ($homeLine + "`ninclude-system-site-packages = false`n")
Copy-FixtureFile $FixtureExecutable "$manager\builds\Broker\bin\sd-server.exe"
$assetGuard = $null
if ($env:MAYA_FIXTURE_REAL_MEDIA -eq '1') {
    $asset = Join-Path $repo 'Broker\assets\checkpoints\v1-5-pruned-emaonly.safetensors'
    if (!(Test-Path -LiteralPath $asset -PathType Leaf)) { throw 'The local SD 1.5 checkpoint is missing.' }
    [IO.Directory]::CreateDirectory("$manager\Broker\assets\checkpoints") | Out-Null
    # A hard link avoids duplicating the checkpoint. The backend maps model files privately.
    New-Item -ItemType HardLink -Path "$manager\Broker\assets\checkpoints\v1-5-pruned-emaonly.safetensors" -Target $asset | Out-Null
    $assetGuard = [IO.File]::Open($asset, [IO.FileMode]::Open, [IO.FileAccess]::Read, [IO.FileShare]::Read)
}
$broker = "$manager\builds\Broker\MayaBroker.exe"
Copy-FixtureFile "$repo\builds\Broker\MayaBroker.exe" $broker
foreach ($binary in @($FixtureExecutable, $broker)) {
    if ((Get-AuthenticodeSignature -LiteralPath $binary).Status -ne 'Valid') { throw 'Fixture executables must be locally signed.' }
}

$listener = [Net.Sockets.TcpListener]::new([Net.IPAddress]::Loopback, 0)
$listener.Start(); $port = $listener.LocalEndpoint.Port; $listener.Stop()
if ($port -eq 8082) { throw 'Refusing to use the production port.' }
$profile = "$maya\maya-fixture.json"
Write-FixtureFile $profile (@{ host = '127.0.0.1'; port = $port; model_name = 'fixture'; api_key = '';
    model_management = $true; web_ui = $false; idle_unload_s = 0; env = @{ MAYA_DS4_SLOT_KEEP = '1' } } | ConvertTo-Json -Depth 6)
$env:TEMP = "$run\tmp"; $env:TMP = "$run\tmp"
$env:PYTHONDONTWRITEBYTECODE = '1'
$env:MAYA_SERVER_LOG = '0'; $env:MAYA_SAVINGS_PATH = 'off'
$python = "$maya\.venv\Scripts\python.exe"
$normal = Start-Process -FilePath $python -ArgumentList "-u `"$maya\serve\server.py`" --engine mock --config `"$profile`" --host 127.0.0.1 --port $port" `
    -WindowStyle Hidden -PassThru -RedirectStandardOutput "$run\normal.out.log" -RedirectStandardError "$run\normal.err.log"

$handler = [Net.Http.HttpClientHandler]::new(); $handler.UseProxy = $false
$client = [Net.Http.HttpClient]::new($handler); $client.Timeout = [TimeSpan]::FromMinutes(4)
$base = "http://127.0.0.1:$port"
function Request-Fixture([string]$Method, [string]$Path, $Body = $null, [string]$Key = '') {
    $req = [Net.Http.HttpRequestMessage]::new([Net.Http.HttpMethod]::new($Method), $base + $Path)
    try {
        if ($Key) { $req.Headers.Authorization = [Net.Http.Headers.AuthenticationHeaderValue]::new('Bearer', $Key) }
        if ($null -ne $Body) {
            $json = ConvertTo-Json -InputObject $Body -Depth 25 -Compress
            $req.Content = [Net.Http.StringContent]::new($json, [Text.Encoding]::UTF8, 'application/json')
        }
        $res = $client.SendAsync($req).GetAwaiter().GetResult()
        try {
            $bytes = $res.Content.ReadAsByteArrayAsync().GetAwaiter().GetResult()
            return @{ status = [int]$res.StatusCode; bytes = $bytes; text = [Text.Encoding]::UTF8.GetString($bytes) }
        } finally { $res.Dispose() }
    } finally { $req.Dispose() }
}
function Wait-Fixture([string]$Path, [scriptblock]$Predicate, $Process, [int]$Seconds = 90) {
    $deadline = [DateTime]::UtcNow.AddSeconds($Seconds)
    while ([DateTime]::UtcNow -lt $deadline) {
        if ($Process -and $Process.HasExited) { throw "Owned fixture process exited before $Path became ready." }
        try {
            $reply = Request-Fixture 'GET' $Path
            if ($reply.status -eq 200) {
                $data = $reply.text | ConvertFrom-Json
                if (& $Predicate $data) { return $data }
            }
        } catch { if ($_.Exception.Message -like 'Owned fixture*') { throw } }
        Start-Sleep -Milliseconds 250
    }
    throw "Timed out waiting for $Path."
}
function Assert-Fixture([bool]$Condition, [string]$Message) { if (!$Condition) { throw $Message } }

try {
    $null = Wait-Fixture '/health' { param($v) $v.model -eq 'fixture' -and !$v.unloaded } $normal
    # Read the existing Broker credential into memory only. Never print or write it.
    $si = [Diagnostics.ProcessStartInfo]::new($broker, '--broker-access-key')
    $si.UseShellExecute = $false; $si.CreateNoWindow = $true
    $si.RedirectStandardOutput = $true; $si.RedirectStandardError = $true
    $kp = [Diagnostics.Process]::Start($si)
    try {
        $keyReply = $kp.StandardOutput.ReadToEnd(); $null = $kp.StandardError.ReadToEnd(); $kp.WaitForExit()
        if ($kp.ExitCode -ne 0) { throw 'Could not read the existing Broker credential.' }
        $key = ($keyReply | ConvertFrom-Json).access_key
        if (!$key) { throw 'No existing Broker credential was returned.' }
    } finally { $kp.Dispose(); $keyReply = $null }
    $service = Start-Process -FilePath $FixtureExecutable -ArgumentList "--service `"$maya`" `"$manager`" `"$profile`"" `
        -WindowStyle Hidden -PassThru -RedirectStandardOutput "$run\service.out.log" -RedirectStandardError "$run\service.err.log"
    Write-FixtureFile "$manager\service.gate" 'contained job'
    $state = Wait-Fixture '/broker/status' { param($v) $v.state -eq 'ready' } $service
    Assert-Fixture ($state.maya_private -and $state.maya_was_running_before_broker -and $state.maya_model_was_loaded_before_broker) 'Initial Broker handoff was not confirmed.'
    Assert-Fixture ((Request-Fixture 'GET' '/health').status -eq 200) 'The Maya health proxy failed.'
    Assert-Fixture ((Request-Fixture 'POST' '/broker/mcp' @{ jsonrpc='2.0'; id=1; method='tools/list' }).status -eq 401) 'Unauthenticated MCP access was not rejected.'
    $list = Request-Fixture 'POST' '/broker/mcp' @{ jsonrpc='2.0'; id=2; method='tools/list' } $key
    $names = (($list.text | ConvertFrom-Json).result.tools | ForEach-Object name) -join ','
    Assert-Fixture ($names -match 'media_catalog' -and $names -match 'media_generation') 'Broker tools were not listed.'
    $catalog = Request-Fixture 'POST' '/broker/mcp' @{ jsonrpc='2.0'; id=3; method='tools/call'; params=@{ name='media_catalog'; arguments=@{} } } $key
    $cat = $catalog.text | ConvertFrom-Json
    $realMedia = $env:MAYA_FIXTURE_REAL_MEDIA -eq '1'
    $expectedRecipe = if ($realMedia) { 'sd1-checkpoint' } else { 'fixture' }
    Assert-Fixture (!$cat.result.isError -and $cat.result.content[0].text -match $expectedRecipe) 'The media catalog did not return the expected recipe.'
    $mediaArgs = if ($realMedia) {
        @{ mode='image'; prompt='A small blue glass sphere on a white studio surface'; width=256; height=256; steps=2; seed=43;
           model=@{ recipe='sd1-checkpoint'; models=@{ model='checkpoints/v1-5-pruned-emaonly.safetensors' } } }
    } else {
        @{ mode='image'; prompt='fixture image'; width=64; height=64; model=@{ recipe='fixture'; models=@{ model='fixture.safetensors' } } }
    }
    $generated = Request-Fixture 'POST' '/broker/mcp' @{ jsonrpc='2.0'; id=4; method='tools/call'; params=@{ name='media_generation'; arguments=$mediaArgs } } $key
    $result = $generated.text | ConvertFrom-Json
    Assert-Fixture ($result.result.structuredContent.mime_type -eq 'image/png' -and !$result.result.isError) 'Media generation did not return a PNG artifact.'
    Assert-Fixture ($result.result.content[0].text -match 'Fixture vision received the PNG') 'Maya did not complete the fixture vision review.'
    $artifact = $result.result.structuredContent
    $image = Request-Fixture 'GET' ('/broker/artifacts/' + $artifact.id) $null $key
    Assert-Fixture ($image.status -eq 200 -and $image.bytes.Length -eq $artifact.size_bytes -and $image.bytes[0] -eq 137) 'Gallery artifact bytes did not match.'
    $hash = [Security.Cryptography.SHA256]::Create()
    try { $sha = [BitConverter]::ToString($hash.ComputeHash($image.bytes)).Replace('-', '').ToLowerInvariant() } finally { $hash.Dispose() }
    Assert-Fixture ($sha -eq $artifact.sha256) 'Gallery artifact hash did not match.'
    Assert-Fixture (Test-Path -LiteralPath "$maya\vision-fixture\$sha.png") 'Vision did not receive the gallery image bytes.'
    if (!$realMedia) {
        $mediaArgs.prompt = 'fail-media'
        $failed = Request-Fixture 'POST' '/broker/mcp' @{ jsonrpc='2.0'; id=5; method='tools/call'; params=@{ name='media_generation'; arguments=$mediaArgs } } $key
        Assert-Fixture (($failed.text | ConvertFrom-Json).result.isError) 'Synthetic media failure was not reported.'
    }
    $health = (Request-Fixture 'GET' '/health').text | ConvertFrom-Json
    Assert-Fixture ($health.model -eq 'fixture' -and !$health.unloaded) 'Maya was not restored after media failure.'
    $chat = Request-Fixture 'POST' '/v1/chat/completions' @{ model='fixture'; messages=@(@{ role='user'; content='Generate the fixture image.' }); strata_mcp=$true; stream=$true; max_tokens=1024 }
    $events = @()
    foreach ($line in ($chat.text -split "`n")) {
        if ($line -match '^data:\s*(\{.*\})\s*$') {
            try {
                $chunk = $Matches[1] | ConvertFrom-Json
                if ($chunk.strata_mcp) { $events += @{ event=$chunk.strata_mcp.event; ok=$chunk.strata_mcp.ok; text=([string]$chunk.strata_mcp.text).Substring(0, [Math]::Min(250, ([string]$chunk.strata_mcp.text).Length)) } }
                if ($chunk.choices) { $events += @{ content=$chunk.choices[0].delta.content; finish=$chunk.choices[0].finish_reason } }
            } catch {}
        }
    }
    [IO.File]::WriteAllText("$run\chat-summary.json", (@{ status=$chat.status; done=($chat.text -match '\[DONE\]'); events=$events } | ConvertTo-Json -Depth 8))
    $content = ($events | ForEach-Object { $_.content }) -join ''
    $resultEvent = $events | Where-Object { $_.event -eq 'result' } | Select-Object -First 1
    Assert-Fixture ($chat.status -eq 200 -and $resultEvent.ok -and $content -match 'Fixture handoff completed' -and $chat.text -match '\[DONE\]') 'The scripted agent did not complete its streamed MCP handoff.'
    $continuation = Get-Content -LiteralPath "$manager\agent-continuation.json" -Raw | ConvertFrom-Json
    Assert-Fixture ($continuation.user_prompt -and $continuation.media_result) 'The resumed model prompt lost the user request or the media result.'
    $state = (Request-Fixture 'GET' '/broker/status').text | ConvertFrom-Json
    Assert-Fixture ($state.state -eq 'ready' -and !$state.media_lease) 'Broker did not return to ready.'
    $stop = Request-Fixture 'POST' '/broker/control/stop' @{} $key
    Assert-Fixture ($stop.status -eq 202) 'Broker did not accept the owned fixture stop.'
    if (!$service.WaitForExit(90000) -or $service.ExitCode -ne 0) { throw 'Broker did not finish its owned fixture shutdown.' }
    $restored = Wait-Fixture '/health' { param($v) $v.model -eq 'fixture' -and !$v.unloaded } $null
    $resultText = if ($realMedia) {
        'PASS: real CPU SD 1.5 generation and streamed agent handoff, native Broker, gallery SHA256, fixture vision, mock Maya restoration. Live GPU/Maya untouched.'
    } else {
        'PASS: native Broker, Maya mock API, MCP catalog/generation/failure, gallery SHA256, fixture vision, streamed agent continuation, normal Maya restoration.'
    }
    [IO.File]::WriteAllText("$run\result.txt", $resultText)
} finally {
    $key = $null
    $client.Dispose(); $handler.Dispose()
    if ($assetGuard) { $assetGuard.Dispose() }
}
