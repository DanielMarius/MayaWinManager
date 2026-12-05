param(
    [switch]$RunLiveMediaTest,
    [int]$PublicPort = 8082,
    [int]$CancelDelaySeconds = 5
)

$ErrorActionPreference = 'Stop'
if (-not $RunLiveMediaTest) {
    throw 'This test reloads the Maya model through Broker. Re-run with -RunLiveMediaTest after confirming Maya is idle.'
}
if ($CancelDelaySeconds -lt 2 -or $CancelDelaySeconds -gt 30) {
    throw 'CancelDelaySeconds must be between 2 and 30.'
}

$managerRoot = (Resolve-Path (Join-Path $PSScriptRoot '..\..')).Path
$mayaRoot = Split-Path -Parent $managerRoot
$brokerExe = Join-Path $managerRoot 'builds\Broker\MayaBroker.exe'
$checkpoint = Join-Path $managerRoot 'Broker\assets\checkpoints\v1-5-pruned-emaonly.safetensors'
$gallery = Join-Path $managerRoot 'Broker\gallery'
if (-not (Test-Path -LiteralPath $brokerExe -PathType Leaf)) { throw 'The built MayaBroker.exe is missing.' }
if (-not (Test-Path -LiteralPath $checkpoint -PathType Leaf)) { throw 'The local SD 1.5 checkpoint is missing.' }

function Get-BrokerStatus {
    Invoke-RestMethod -Uri "http://127.0.0.1:$PublicPort/broker/status" -Method Get -TimeoutSec 5
}
function Get-MayaHealth {
    Invoke-RestMethod -Uri "http://127.0.0.1:$PublicPort/health" -Method Get -TimeoutSec 5
}
function Get-MayaStatus {
    Invoke-RestMethod -Uri "http://127.0.0.1:$PublicPort/status" -Method Get -TimeoutSec 5
}
function Get-GalleryIds {
    @(Get-ChildItem -LiteralPath $gallery -Filter 'artifact-*.json' -File -ErrorAction SilentlyContinue |
        Select-Object -ExpandProperty BaseName)
}

$before = Get-BrokerStatus
$beforeMaya = Get-MayaStatus
$beforeHealth = Get-MayaHealth
if ($before.state -ne 'ready' -or $before.media_lease -or $beforeMaya.busy -or $beforeMaya.queued -ne 0 -or
    $beforeHealth.status -ne 'ok' -or $beforeHealth.unloaded) {
    throw 'Preflight refused: Broker must be ready and Maya must be idle and loaded.'
}
$galleryBefore = Get-GalleryIds

$requestId = 'codex-cancel-' + [guid]::NewGuid().ToString('N')
$request = @{
    jsonrpc = '2.0'
    id = $requestId
    method = 'tools/call'
    params = @{
        name = 'media_generation'
        arguments = @{
            mode = 'image'
            prompt = 'A simple red ceramic cube centered on a neutral gray studio background.'
            negative_prompt = ''
            model = @{
                recipe = 'sd1-checkpoint'
                models = @{ model = 'checkpoints/v1-5-pruned-emaonly.safetensors' }
            }
            width = 1024
            height = 1024
            seed = 777
            steps = 100
        }
    }
} | ConvertTo-Json -Compress -Depth 8

$start = New-Object System.Diagnostics.ProcessStartInfo
$start.FileName = $brokerExe
$start.Arguments = "--mcp-stdio $PublicPort"
$start.UseShellExecute = $false
$start.CreateNoWindow = $true
$start.WindowStyle = [System.Diagnostics.ProcessWindowStyle]::Hidden
$start.RedirectStandardInput = $true
$start.RedirectStandardOutput = $true
$start.RedirectStandardError = $true
$bridge = New-Object System.Diagnostics.Process
$bridge.StartInfo = $start
$cancelSent = $false
$mediaReadyAt = $null
$response = $null
$inputClosed = $false

try {
    if (-not $bridge.Start()) { throw 'Could not start the hidden native MCP bridge.' }
    $stderrTask = $bridge.StandardError.ReadToEndAsync()
    $responseTask = $bridge.StandardOutput.ReadLineAsync()
    $bridge.StandardInput.WriteLine($request)
    $bridge.StandardInput.Flush()
    $deadline = [DateTime]::UtcNow.AddMinutes(6)

    while (-not $responseTask.IsCompleted -and [DateTime]::UtcNow -lt $deadline) {
        $status = Get-BrokerStatus
        if ($status.state -eq 'failed') { throw 'Broker entered failed state during the media request.' }

        if ($status.media_lease -and -not $cancelSent) {
            $mediaServer = Get-CimInstance Win32_Process -Filter "name='sd-server.exe'" |
                Select-Object -First 1
            if ($mediaServer -and $mediaServer.CommandLine) {
                $portMatch = [regex]::Match($mediaServer.CommandLine, '--listen-port\s+(\d+)')
                if ($portMatch.Success) {
                    $mediaPort = [int]$portMatch.Groups[1].Value
                    try {
                        $capabilities = Invoke-RestMethod -Uri "http://127.0.0.1:$mediaPort/sdcpp/v1/capabilities" -TimeoutSec 2
                        if ($capabilities.supported_modes -and -not $mediaReadyAt) { $mediaReadyAt = [DateTime]::UtcNow }
                    } catch { }
                    if ($mediaReadyAt -and ([DateTime]::UtcNow - $mediaReadyAt).TotalSeconds -ge $CancelDelaySeconds -and
                        -not $responseTask.IsCompleted) {
                        $notification = @{
                            jsonrpc = '2.0'
                            method = 'notifications/cancelled'
                            params = @{ requestId = $requestId; reason = 'Broker live cancellation acceptance test' }
                        } | ConvertTo-Json -Compress -Depth 4
                        $bridge.StandardInput.WriteLine($notification)
                        $bridge.StandardInput.Flush()
                        $cancelSent = $true
                    }
                }
            }
        }
        Start-Sleep -Milliseconds 250
    }

    if (-not $responseTask.IsCompleted) {
        $bridge.StandardInput.WriteLine((@{
            jsonrpc = '2.0'
            method = 'notifications/cancelled'
            params = @{ requestId = $requestId; reason = 'Broker live cancellation test timeout' }
        } | ConvertTo-Json -Compress -Depth 4))
        $bridge.StandardInput.Flush()
        $cancelSent = $true
        if (-not $responseTask.Wait([TimeSpan]::FromMinutes(3))) {
            throw 'Cancellation was sent, but Maya Broker did not return the MCP response within three minutes.'
        }
    }

    $line = $responseTask.Result
    if ([string]::IsNullOrWhiteSpace($line)) { throw 'The MCP bridge returned an empty response.' }
    $response = $line | ConvertFrom-Json
    $bridge.StandardInput.Close()
    $inputClosed = $true
    if (-not $bridge.WaitForExit(15000)) { throw 'The MCP bridge did not exit after the completed response.' }

    $after = Get-BrokerStatus
    $afterMaya = Get-MayaStatus
    $afterHealth = Get-MayaHealth
    $galleryAfter = Get-GalleryIds
    $isCancelled = $response.error.code -eq -32800
    $newArtifacts = @($galleryAfter | Where-Object { $_ -notin $galleryBefore })

    "cancel_notification_sent=$cancelSent"
    "mcp_error_code=$($response.error.code)"
    "mcp_cancelled=$isCancelled"
    "broker_state=$($after.state) media_lease=$($after.media_lease)"
    "maya_health=$($afterHealth.status) unloaded=$($afterHealth.unloaded) model=$($afterHealth.model) busy=$($afterMaya.busy) queued=$($afterMaya.queued)"
    "gallery_before=$($galleryBefore.Count) gallery_after=$($galleryAfter.Count) new_artifact_count=$($newArtifacts.Count)"

    if (-not $cancelSent -or -not $isCancelled -or $after.state -ne 'ready' -or $after.media_lease -or
        $afterHealth.status -ne 'ok' -or $afterHealth.unloaded -or
        $afterHealth.model -ne $before.model -or $afterMaya.busy -or $afterMaya.queued -ne 0 -or
        $newArtifacts.Count -ne 0) {
        throw 'Live cancellation acceptance failed one or more restoration or no-artifact checks.'
    }
    'Live media cancellation acceptance passed.'
}
finally {
    if ($bridge -and -not $bridge.HasExited) {
        if (-not $inputClosed) { try { $bridge.StandardInput.Close() } catch { } }
        [void]$bridge.WaitForExit(180000)
    }
    if ($bridge) { $bridge.Dispose() }
}
