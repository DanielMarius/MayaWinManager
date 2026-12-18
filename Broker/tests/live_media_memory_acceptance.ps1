param(
    [switch]$RunLiveMediaTest,
    [int]$PublicPort = 8082,
    [int]$Steps = 18
)

$ErrorActionPreference = 'Stop'
if (-not $RunLiveMediaTest) {
    throw 'This test performs a Broker media handoff and reloads Maya. Re-run with -RunLiveMediaTest only while Maya is idle.'
}
if ($Steps -lt 4 -or $Steps -gt 40) {
    throw 'Steps must be between 4 and 40 for this bounded memory acceptance run.'
}

$managerRoot = (Resolve-Path (Join-Path $PSScriptRoot '..\..')).Path
$brokerExe = Join-Path $managerRoot 'builds\Broker\MayaBroker.exe'
$gallery = Join-Path $managerRoot 'Broker\gallery'
if (-not (Test-Path -LiteralPath $brokerExe -PathType Leaf)) { throw 'The built MayaBroker.exe is missing.' }
$nvidiaPath = (Get-Command nvidia-smi.exe -ErrorAction Stop).Source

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
function Get-GpuSnapshot {
    try {
        $line = @(& $nvidiaPath '--query-gpu=name,memory.used,memory.total' '--format=csv,noheader,nounits' 2>$null |
            Select-Object -First 1)
        if ($line.Count -eq 0) { return $null }
        $parts = ([string]$line[0]).Split(',')
        if ($parts.Count -lt 3) { return $null }
        return [pscustomobject]@{
            name = $parts[0].Trim()
            usedMiB = [int]$parts[1].Trim()
            totalMiB = [int]$parts[2].Trim()
        }
    } catch { return $null }
}

function Get-RamAvailableMiB {
    try {
        $os = Get-CimInstance Win32_OperatingSystem
        return [math]::Round($os.FreePhysicalMemory / 1024, 0)
    } catch { return $null }
}
function Get-Snapshot {
    $broker = Get-BrokerStatus
    $health = $null
    try { $health = Get-MayaHealth } catch { }
    $processes = @(Get-CimInstance Win32_Process | Where-Object {
        $_.Name -eq 'maya-ds4.exe' -or $_.Name -eq 'sd-server.exe'
    })
    $maya = @($processes | Where-Object { $_.Name -eq 'maya-ds4.exe' })
    $media = @($processes | Where-Object { $_.Name -eq 'sd-server.exe' })
    $gpu = Get-GpuSnapshot

    $mayaWorkingSetMiB = 0
    if ($maya.Count -gt 0) {
        $mayaWorkingSetMiB = [math]::Round((($maya | Measure-Object -Property WorkingSetSize -Sum).Sum) / 1MB, 0)
    }
    $mediaWorkingSetMiB = 0
    if ($media.Count -gt 0) {
        $mediaWorkingSetMiB = [math]::Round((($media | Measure-Object -Property WorkingSetSize -Sum).Sum) / 1MB, 0)
    }
    [pscustomobject]@{
        atUtc = [DateTime]::UtcNow.ToString('o')
        brokerState = $broker.state
        mediaLease = [bool]$broker.media_lease
        mayaUnloaded = if ($health) { $health.unloaded } else { $null }
        mayaModel = if ($health) { $health.model } else { $null }
        mayaPids = @($maya | ForEach-Object { [int]$_.ProcessId })
        mayaWorkingSetMiB = $mayaWorkingSetMiB
        mayaGpuMiB = $null
        mediaPids = @($media | ForEach-Object { [int]$_.ProcessId })
        mediaWorkingSetMiB = $mediaWorkingSetMiB
        gpuName = if ($gpu) { $gpu.name } else { $null }
        gpuUsedMiB = if ($gpu) { $gpu.usedMiB } else { $null }
        gpuTotalMiB = if ($gpu) { $gpu.totalMiB } else { $null }
        availableRamMiB = Get-RamAvailableMiB
    }
}

$beforeBroker = Get-BrokerStatus
$beforeMaya = Get-MayaStatus
$beforeHealth = Get-MayaHealth
if ($beforeBroker.state -ne 'ready' -or $beforeBroker.media_lease -or
    $beforeMaya.busy -or $beforeMaya.queued -ne 0 -or
    $beforeHealth.status -ne 'ok' -or $beforeHealth.unloaded) {
    throw 'Preflight refused: Broker must be ready and Maya must be idle and loaded.'
}
$beforeSnapshot = Get-Snapshot
$galleryBefore = Get-GalleryIds
$requestId = 'codex-memory-' + [guid]::NewGuid().ToString('N')
$request = @{
    jsonrpc = '2.0'
    id = $requestId
    method = 'tools/call'
    params = @{
        name = 'media_generation'
        arguments = @{
            mode = 'image'
            prompt = 'A small blue glass sphere on a simple white studio surface.'
            negative_prompt = ''
            model = @{
                recipe = 'sd1-checkpoint'
                models = @{ model = 'checkpoints/v1-5-pruned-emaonly.safetensors' }
            }
            width = 512
            height = 512
            seed = 43
            steps = $Steps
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
$response = $null
$responseTask = $null
$inputClosed = $false
$samples = New-Object System.Collections.Generic.List[object]
$cancelSent = $false

try {
    if (-not $bridge.Start()) { throw 'Could not start the hidden native MCP bridge.' }
    $stderrTask = $bridge.StandardError.ReadToEndAsync()
    $responseTask = $bridge.StandardOutput.ReadLineAsync()
    $bridge.StandardInput.WriteLine($request)
    $bridge.StandardInput.Flush()
    $deadline = [DateTime]::UtcNow.AddMinutes(8)

    while (-not $responseTask.IsCompleted -and [DateTime]::UtcNow -lt $deadline) {
        $samples.Add((Get-Snapshot))
        if (-not $responseTask.IsCompleted) { Start-Sleep -Milliseconds 750 }
    }
    if (-not $responseTask.IsCompleted) {
        $notification = @{
            jsonrpc = '2.0'
            method = 'notifications/cancelled'
            params = @{ requestId = $requestId; reason = 'Broker memory acceptance timeout' }
        } | ConvertTo-Json -Compress -Depth 4
        $bridge.StandardInput.WriteLine($notification)
        $bridge.StandardInput.Flush()
        $cancelSent = $true
        if (-not $responseTask.Wait([TimeSpan]::FromMinutes(3))) {
            throw 'The bounded media job did not return after Broker cancellation was sent.'
        }
    }

    $line = $responseTask.Result
    if ([string]::IsNullOrWhiteSpace($line)) { throw 'The native MCP bridge returned an empty response.' }
    $response = $line | ConvertFrom-Json
    $mcpResultError = $false
    if ($response.result -and $response.result.PSObject.Properties['isError']) {
        $mcpResultError = [bool]$response.result.isError
    }
    $bridge.StandardInput.Close()
    $inputClosed = $true
    if (-not $bridge.WaitForExit(15000)) { throw 'The native MCP bridge did not exit after its response.' }

    $restoreDeadline = [DateTime]::UtcNow.AddMinutes(3)
    do {
        $afterBroker = Get-BrokerStatus
        $afterMaya = Get-MayaStatus
        $afterHealth = Get-MayaHealth
        if ($afterBroker.state -eq 'ready' -and -not $afterBroker.media_lease -and
            $afterHealth.status -eq 'ok' -and -not $afterHealth.unloaded -and
            -not $afterMaya.busy -and $afterMaya.queued -eq 0) { break }
        Start-Sleep -Seconds 2
    } while ([DateTime]::UtcNow -lt $restoreDeadline)
    $afterSnapshot = Get-Snapshot
    $galleryAfter = Get-GalleryIds
    $newArtifacts = @($galleryAfter | Where-Object { $_ -notin $galleryBefore })
    $duringSamples = @($samples | Where-Object { $_.mediaLease -or $_.mediaPids.Count -gt 0 })
    $mayaUnloadedObserved = @($samples | Where-Object { $_.mayaUnloaded -eq $true }).Count -gt 0
    $mediaObserved = @($samples | Where-Object { $_.mediaLease -and $_.mediaPids.Count -gt 0 }).Count -gt 0
    $gpuUsedDuring = @($samples | Where-Object { $null -ne $_.gpuUsedMiB } | ForEach-Object { [int]$_.gpuUsedMiB })
    $gpuMinimumDuring = if ($gpuUsedDuring.Count -gt 0) { ($gpuUsedDuring | Measure-Object -Minimum).Minimum } else { $null }
    $gpuDropMiB = if ($null -ne $beforeSnapshot.gpuUsedMiB -and $null -ne $gpuMinimumDuring) {
        [int]$beforeSnapshot.gpuUsedMiB - [int]$gpuMinimumDuring
    } else { $null }

    $gpuReleaseVerified = $mayaUnloadedObserved -and $null -ne $gpuDropMiB -and $gpuDropMiB -ge 1024

    "request_error=$([bool]$response.error)"
    "mcp_result_error=$mcpResultError"
    "mcp_timeout_cancel_sent=$cancelSent"
    "media_samples=$($duringSamples.Count) maya_unloaded_observed=$mayaUnloadedObserved media_process_observed=$mediaObserved"
    "gpu_before_mib=$($beforeSnapshot.gpuUsedMiB) gpu_min_during_mib=$gpuMinimumDuring gpu_drop_mib=$gpuDropMiB gpu_after_mib=$($afterSnapshot.gpuUsedMiB)"
    "per_process_gpu_memory=unavailable_under_WDDM"
    "maya_working_set_before_mib=$($beforeSnapshot.mayaWorkingSetMiB) media_working_set_during_peak_mib=$(if($duringSamples.Count){($duringSamples | Measure-Object -Property mediaWorkingSetMiB -Maximum).Maximum}else{'unknown'}) maya_working_set_after_mib=$($afterSnapshot.mayaWorkingSetMiB)"
    "available_ram_before_mib=$($beforeSnapshot.availableRamMiB) available_ram_during_min_mib=$(if($samples.Count){($samples | Measure-Object -Property availableRamMiB -Minimum).Minimum}else{'unknown'}) available_ram_after_mib=$($afterSnapshot.availableRamMiB)"
    "broker_state=$($afterBroker.state) media_lease=$($afterBroker.media_lease) maya_health=$($afterHealth.status) unloaded=$($afterHealth.unloaded) model=$($afterHealth.model) busy=$($afterMaya.busy) queued=$($afterMaya.queued)"
    "gallery_before=$($galleryBefore.Count) gallery_after=$($galleryAfter.Count) new_artifact_count=$($newArtifacts.Count)"

    if ($response.error -or -not $response.result -or $mcpResultError -or $cancelSent -or
        $afterBroker.state -ne 'ready' -or $afterBroker.media_lease -or
        $afterHealth.status -ne 'ok' -or $afterHealth.unloaded -or
        $afterHealth.model -ne $beforeHealth.model -or
        $afterMaya.busy -or $afterMaya.queued -ne 0 -or
        $newArtifacts.Count -ne 1 -or
        -not $mediaObserved) {
        throw 'Live media generation/restoration acceptance failed one or more lifecycle or artifact checks.'
    }
    if (-not $gpuReleaseVerified) {
        throw 'Generation and restoration succeeded, but the GPU release measurement did not prove at least 1 GiB freed while Maya reported unloaded.'
    }
    'Live media memory and restoration acceptance passed.'
}
finally {
    if ($bridge -and -not $bridge.HasExited) {
        if (-not $inputClosed) {
            try { $bridge.StandardInput.Close(); $inputClosed = $true } catch { }
        }
        [void]$bridge.WaitForExit(180000)
    }
    if ($bridge) { $bridge.Dispose() }
}
