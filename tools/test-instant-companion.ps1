param([string]$ManagerRoot = (Split-Path -Parent $PSScriptRoot))
$ErrorActionPreference = 'Stop'
$ProgressPreference = 'SilentlyContinue'
$runtime = Join-Path $ManagerRoot 'runtime\companion-instant'
$exe = Join-Path $runtime 'llama-server.exe'
$model = Join-Path $runtime 'Qwen3-4B-Instruct-2507-Q4_K_M.gguf'
if (!(Test-Path -LiteralPath $exe) -or !(Test-Path -LiteralPath $model)) { throw 'Install Instant companion first.' }
if (Get-NetTCPConnection -LocalPort 18083 -State Listen -ErrorAction SilentlyContinue) { throw 'Port 18083 is already occupied.' }
$bytes = New-Object byte[] 24
$rng = [Security.Cryptography.RandomNumberGenerator]::Create()
try { $rng.GetBytes($bytes) } finally { $rng.Dispose() }
$key = [Convert]::ToBase64String($bytes)
$start = [Diagnostics.ProcessStartInfo]::new()
$start.FileName = $exe
$start.Arguments = "--model `"$model`" --host 127.0.0.1 --port 18083 --ctx-size 4096 --n-gpu-layers 0 --threads 4 --parallel 1 --alias maya-companion --jinja --no-ui"
$start.WorkingDirectory = $runtime
$start.UseShellExecute = $false
$start.CreateNoWindow = $true
$start.RedirectStandardOutput = $true
$start.RedirectStandardError = $true
$start.EnvironmentVariables['LLAMA_API_KEY'] = $key
$process = [Diagnostics.Process]::Start($start)
$outTask = $process.StandardOutput.ReadToEndAsync()
$errTask = $process.StandardError.ReadToEndAsync()
Add-Type -AssemblyName System.Net.Http
$client = [Net.Http.HttpClient]::new()
$client.Timeout = [TimeSpan]::FromSeconds(120)
$client.DefaultRequestHeaders.Authorization = [Net.Http.Headers.AuthenticationHeaderValue]::new('Bearer', $key)
try {
    $watch = [Diagnostics.Stopwatch]::StartNew()
    $ready = $false
    while ($watch.Elapsed.TotalSeconds -lt 120 -and !$process.HasExited) {
        $listener = Get-NetTCPConnection -LocalPort 18083 -State Listen -ErrorAction SilentlyContinue |
            Where-Object OwningProcess -eq $process.Id
        if ($listener) {
            try {
                $response = $client.GetAsync('http://127.0.0.1:18083/v1/models').GetAwaiter().GetResult()
                if ($response.IsSuccessStatusCode) { $ready = $true; break }
            } catch {}
        }
        Start-Sleep -Milliseconds 400
    }
    if (!$ready) { throw 'The owned companion server did not become ready.' }
    Write-Output ("Ready in {0:N1}s" -f $watch.Elapsed.TotalSeconds)
    function Invoke-Chat($Body) {
        $json = $Body | ConvertTo-Json -Depth 20 -Compress
        $content = [Net.Http.StringContent]::new($json, [Text.Encoding]::UTF8, 'application/json')
        $timer = [Diagnostics.Stopwatch]::StartNew()
        $reply = $client.PostAsync('http://127.0.0.1:18083/v1/chat/completions', $content).GetAwaiter().GetResult()
        $text = $reply.Content.ReadAsStringAsync().GetAwaiter().GetResult()
        if (!$reply.IsSuccessStatusCode) { throw "Chat HTTP $([int]$reply.StatusCode) $text" }
        $timer.Stop()
        Write-Output ("Chat completed in {0:N2}s" -f $timer.Elapsed.TotalSeconds) | Out-Host
        return ($text | ConvertFrom-Json).choices[0].message
    }
    $answer = Invoke-Chat @{ model='maya-companion'; max_tokens=60; temperature=0; messages=@(@{role='user';content='Reply with the word ready.'}) }
    if ($answer.content -notmatch 'ready') { throw 'Conversation response did not contain ready.' }
    $schema = @{type='function';function=@{name='web_search';description='Search the web for current information.';parameters=@{type='object';properties=@{query=@{type='string'}};required=@('query')}}}
    $call = Invoke-Chat @{model='maya-companion';max_tokens=150;temperature=0;tools=@($schema);tool_choice='required';messages=@(@{role='user';content='Search for the latest Maya release.'})}
    if (!$call.tool_calls -or $call.tool_calls[0].function.name -ne 'web_search') { throw 'Expected a web_search tool call.' }
    $tool = $call.tool_calls[0]
    $follow = Invoke-Chat @{model='maya-companion';max_tokens=80;temperature=0;tools=@($schema);messages=@(
        @{role='user';content='Search for the latest Maya release.'}, $call,
        @{role='tool';tool_call_id=$tool.id;content='The test result is release v9.9.9.'})}
    if ($follow.content -notmatch '9\.9\.9') { throw 'Tool result was not reflected in the answer.' }
    Write-Output 'PASS: conversation, tool call, and tool-result round trip.'
} finally {
    if (!$process.HasExited) { $process.Kill(); $process.WaitForExit(5000) | Out-Null }
    $process.Dispose()
    $client.Dispose()
}
