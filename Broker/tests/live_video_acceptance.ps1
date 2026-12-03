param(
    [switch]$RunLiveVideoTest,
    [string]$BrokerExecutable,
    [int]$PublicPort = 8082,
    [int]$TimeoutMinutes = 20
)

$ErrorActionPreference = 'Stop'
if (-not $RunLiveVideoTest) {
    throw 'This test performs a Broker media catalog read and video generation, unloading and restoring Maya. Re-run with -RunLiveVideoTest only while Maya is idle.'
}
if ($TimeoutMinutes -lt 2 -or $TimeoutMinutes -gt 40) {
    throw 'TimeoutMinutes must be between 2 and 40.'
}

$managerRoot = (Resolve-Path (Join-Path $PSScriptRoot '..\..')).Path
if ([string]::IsNullOrWhiteSpace($BrokerExecutable)) {
    $BrokerExecutable = Join-Path $managerRoot 'builds\Broker\MayaBroker.exe'
}
if (-not (Test-Path -LiteralPath $BrokerExecutable -PathType Leaf)) {
    throw 'The selected native Maya Broker executable is missing.'
}
$gallery = Join-Path $managerRoot 'Broker\gallery'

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
function Get-MediaSnapshot {
    $gpu = $null
    try {
        $line = @(& nvidia-smi.exe '--query-gpu=memory.used,memory.total' '--format=csv,noheader,nounits' 2>$null |
            Select-Object -First 1)
        if ($line.Count -gt 0) {
            $parts = ([string]$line[0]).Split(',')
            if ($parts.Count -ge 2) {
                $gpu = [pscustomobject]@{
                    usedMiB = [int]$parts[0].Trim()
                    totalMiB = [int]$parts[1].Trim()
                }
            }
        }
    } catch { }
    $os = Get-CimInstance Win32_OperatingSystem
    $processes = @(Get-CimInstance Win32_Process | Where-Object { $_.Name -in @('maya-ds4.exe', 'sd-server.exe') })
    [pscustomobject]@{
        atUtc = [DateTime]::UtcNow.ToString('o')
        brokerState = (Get-BrokerStatus).state
        mediaLease = (Get-BrokerStatus).media_lease
        mayaUnloaded = (Get-MayaHealth).unloaded
        mayaModel = (Get-MayaHealth).model
        mayaPids = @($processes | Where-Object Name -eq 'maya-ds4.exe' | ForEach-Object { [int]$_.ProcessId })
        mediaPids = @($processes | Where-Object Name -eq 'sd-server.exe' | ForEach-Object { [int]$_.ProcessId })
        mayaWorkingSetMiB = [math]::Round((($processes | Where-Object Name -eq 'maya-ds4.exe' | Measure-Object WorkingSetSize -Sum).Sum) / 1MB, 0)
        mediaWorkingSetMiB = [math]::Round((($processes | Where-Object Name -eq 'sd-server.exe' | Measure-Object WorkingSetSize -Sum).Sum) / 1MB, 0)
        gpuUsedMiB = if ($gpu) { $gpu.usedMiB } else { $null }
        gpuTotalMiB = if ($gpu) { $gpu.totalMiB } else { $null }
        availableRamMiB = [math]::Round($os.FreePhysicalMemory / 1024, 0)
    }
}

$beforeBroker = Get-BrokerStatus
$beforeStatus = Get-MayaStatus
$beforeHealth = Get-MayaHealth
if ($beforeBroker.state -ne 'ready' -or $beforeBroker.media_lease -or
    $beforeStatus.busy -or $beforeStatus.queued -ne 0 -or
    $beforeHealth.status -ne 'ok' -or $beforeHealth.unloaded) {
    throw 'Preflight refused: Broker must be ready and Maya must be idle and loaded.'
}
$beforeProfile = $beforeBroker.profile
$galleryBefore = Get-GalleryIds
$bridgeInfo = New-Object System.Diagnostics.ProcessStartInfo
$bridgeInfo.FileName = $BrokerExecutable
$bridgeInfo.Arguments = "--mcp-stdio $PublicPort"
$bridgeInfo.UseShellExecute = $false
$bridgeInfo.CreateNoWindow = $true
$bridgeInfo.WindowStyle = [System.Diagnostics.ProcessWindowStyle]::Hidden
$bridgeInfo.RedirectStandardInput = $true
$bridgeInfo.RedirectStandardOutput = $true
$bridgeInfo.RedirectStandardError = $true
$bridge = New-Object System.Diagnostics.Process
$bridge.StartInfo = $bridgeInfo
$bridgeStarted = $false
$inputClosed = $false
$samples = New-Object System.Collections.Generic.List[object]
$result = $null
$recipeId = 'wan21-t2v'

function Send-McpRequest {
    param([System.Diagnostics.Process]$Process, [hashtable]$Request, [int]$Minutes)
    $task = $Process.StandardOutput.ReadLineAsync()
    $Process.StandardInput.WriteLine(($Request | ConvertTo-Json -Compress -Depth 12))
    $Process.StandardInput.Flush()
    $deadline = [DateTime]::UtcNow.AddMinutes($Minutes)
    while (-not $task.IsCompleted -and [DateTime]::UtcNow -lt $deadline) {
        if ($Request.method -eq 'tools/call' -and $Request.params.name -eq 'media_generation') {
            $script:samples.Add((Get-MediaSnapshot))
        }
        Start-Sleep -Milliseconds 900
    }
    if (-not $task.IsCompleted) {
        $cancel = @{
            jsonrpc = '2.0'
            method = 'notifications/cancelled'
            params = @{ requestId = $Request.id; reason = 'Bounded live video acceptance timeout' }
        }
        $Process.StandardInput.WriteLine(($cancel | ConvertTo-Json -Compress -Depth 5))
        $Process.StandardInput.Flush()
        if (-not $task.Wait([TimeSpan]::FromMinutes(3))) {
            throw 'The video request did not return after Broker cancellation was sent.'
        }
    }
    if ([string]::IsNullOrWhiteSpace($task.Result)) { throw 'The native MCP bridge returned an empty response.' }
    return ($task.Result | ConvertFrom-Json)
}

try {
    if (-not $bridge.Start()) { throw 'Could not start the hidden native MCP bridge.' }
    $bridgeStarted = $true
    $stderrTask = $bridge.StandardError.ReadToEndAsync()

    $catalogResponse = Send-McpRequest -Process $bridge -Minutes 6 -Request @{
        jsonrpc = '2.0'; id = ('video-catalog-' + [guid]::NewGuid().ToString('N'))
        method = 'tools/call'; params = @{ name = 'media_catalog'; arguments = @{} }
    }
    if ($catalogResponse.error) { throw ('media_catalog failed: ' + $catalogResponse.error.message) }
    $catalog = $catalogResponse.result.structuredContent
    if (-not $catalog) { throw 'media_catalog returned no structured catalog.' }
    $recipe = @($catalog.recipes.recipes | Where-Object { $_.id -eq $recipeId } | Select-Object -First 1)
    if (-not $recipe.Count) { throw 'The pinned media backend does not advertise the Wan 2.1 T2V recipe.' }
    $files = @($catalog.model_files.files)
    $diffusion = @($files | Where-Object { $_.name -match 'wan2\.1_t2v_1\.3B_fp16\.safetensors$' } | Select-Object -First 1)
    $textEncoder = @($files | Where-Object { $_.name -match 'umt5-xxl-encoder-Q8_0\.gguf$' } | Select-Object -First 1)
    $vae = @($files | Where-Object { $_.name -match 'wan_2\.1_vae\.safetensors$' } | Select-Object -First 1)
    if (-not $diffusion.Count -or -not $textEncoder.Count -or -not $vae.Count) {
        throw 'The Wan recipe is present but one or more SHA-verified model assets are missing from the backend catalog.'
    }
    $model = @{ recipe = $recipeId; models = @{
        diffusion_model = $diffusion[0].id
        t5xxl = $textEncoder[0].id
        vae = $vae[0].id
    } }
    $generationRequestId = 'video-generation-' + [guid]::NewGuid().ToString('N')
    $result = Send-McpRequest -Process $bridge -Minutes $TimeoutMinutes -Request @{
        jsonrpc = '2.0'; id = $generationRequestId; method = 'tools/call'
        params = @{ name = 'media_generation'; arguments = @{
            mode = 'video'; prompt = 'A small blue glass sphere rolling slowly on a clean white studio surface.'
            negative_prompt = ''; model = $model; width = 256; height = 256
            video_frames = 5; fps = 8; seed = 43; steps = 4
        } }
    }
    $bridge.StandardInput.Close()
    $inputClosed = $true
    if (-not $bridge.WaitForExit(15000)) { throw 'The native MCP bridge did not exit after the completed video response.' }
    if ($result.error) { throw ('media_generation failed: ' + $result.error.message) }
    if (-not $result.result -or $result.result.isError) {
        $message = if ($result.result.content.Count) { $result.result.content[0].text } else { 'No error detail returned.' }
        throw ('media_generation returned an MCP error: ' + $message)
    }

    $restoreDeadline = [DateTime]::UtcNow.AddMinutes(4)
    do {
        $afterBroker = Get-BrokerStatus
        $afterStatus = Get-MayaStatus
        $afterHealth = Get-MayaHealth
        if ($afterBroker.state -eq 'ready' -and -not $afterBroker.media_lease -and
            $afterHealth.status -eq 'ok' -and -not $afterHealth.unloaded -and
            -not $afterStatus.busy -and $afterStatus.queued -eq 0) { break }
        Start-Sleep -Milliseconds 1000
    } while ([DateTime]::UtcNow -lt $restoreDeadline)

    $afterBroker = Get-BrokerStatus
    $afterHealth = Get-MayaHealth
    $afterStatus = Get-MayaStatus
    $galleryAfter = Get-GalleryIds
    $newIds = @($galleryAfter | Where-Object { $_ -notin $galleryBefore })
    $videoArtifacts = @($newIds | ForEach-Object {
        $metadataPath = Join-Path $gallery ($_ + '.json')
        if (Test-Path -LiteralPath $metadataPath) { Get-Content -LiteralPath $metadataPath -Raw | ConvertFrom-Json }
    } | Where-Object { $_.mode -eq 'video' })
    $mediaProcesses = @(Get-CimInstance Win32_Process | Where-Object { $_.Name -eq 'sd-server.exe' })
    $restored = $afterBroker.state -eq 'ready' -and -not $afterBroker.media_lease -and
        $afterHealth.status -eq 'ok' -and -not $afterHealth.unloaded -and
        $afterHealth.model -eq $beforeHealth.model -and $afterBroker.profile -eq $beforeProfile -and
        -not $afterStatus.busy -and $afterStatus.queued -eq 0
    if (-not $restored) { throw 'The same Maya profile/model did not return healthy and idle after video generation.' }
    if ($videoArtifacts.Count -ne 1) { throw 'The gallery did not receive exactly one new video artifact.' }
    if ($mediaProcesses.Count -ne 0) { throw 'The video media server did not exit after the job.' }

    [pscustomobject]@{
        result = 'passed'
        recipe = $recipeId
        diffusion = $diffusion[0].name
        textEncoder = $textEncoder[0].name
        vae = $vae[0].name
        videoFrames = 5
        steps = 4
        artifact = $videoArtifacts[0].file
        artifactBytes = $videoArtifacts[0].size_bytes
        restoredModel = $afterHealth.model
        brokerState = $afterBroker.state
        mayaBusy = $afterStatus.busy
        mayaQueued = $afterStatus.queued
        mediaServerExited = ($mediaProcesses.Count -eq 0)
        sampleCount = $samples.Count
        minimumAvailableRamMiB = if ($samples.Count) { ($samples | Measure-Object availableRamMiB -Minimum).Minimum } else { $null }
        maximumMediaWorkingSetMiB = if ($samples.Count) { ($samples | Measure-Object mediaWorkingSetMiB -Maximum).Maximum } else { $null }
        gpuTotalMemoryRangeMiB = if ($samples.Count) { @(($samples | Measure-Object gpuUsedMiB -Minimum).Minimum, ($samples | Measure-Object gpuUsedMiB -Maximum).Maximum) } else { $null }
        mayaLoadedSamples = @($samples | Where-Object { -not $_.mayaUnloaded }).Count
        mayaUnloadedSamples = @($samples | Where-Object { $_.mayaUnloaded }).Count
        mayaWorkingSetWhileLoadedMiBRange = if (@($samples | Where-Object { -not $_.mayaUnloaded }).Count) {
            $loaded = @($samples | Where-Object { -not $_.mayaUnloaded }); @(($loaded | Measure-Object mayaWorkingSetMiB -Minimum).Minimum, ($loaded | Measure-Object mayaWorkingSetMiB -Maximum).Maximum)
        } else { $null }
        mayaWorkingSetWhileUnloadedMiBRange = if (@($samples | Where-Object { $_.mayaUnloaded }).Count) {
            $unloaded = @($samples | Where-Object { $_.mayaUnloaded }); @(($unloaded | Measure-Object mayaWorkingSetMiB -Minimum).Minimum, ($unloaded | Measure-Object mayaWorkingSetMiB -Maximum).Maximum)
        } else { $null }
        gpuUsedWhileMayaLoadedMiBRange = if (@($samples | Where-Object { -not $_.mayaUnloaded -and $_.gpuUsedMiB -ne $null }).Count) {
            $loadedGpu = @($samples | Where-Object { -not $_.mayaUnloaded -and $_.gpuUsedMiB -ne $null }); @(($loadedGpu | Measure-Object gpuUsedMiB -Minimum).Minimum, ($loadedGpu | Measure-Object gpuUsedMiB -Maximum).Maximum)
        } else { $null }
        gpuUsedWhileMayaUnloadedMiBRange = if (@($samples | Where-Object { $_.mayaUnloaded -and $_.gpuUsedMiB -ne $null }).Count) {
            $unloadedGpu = @($samples | Where-Object { $_.mayaUnloaded -and $_.gpuUsedMiB -ne $null }); @(($unloadedGpu | Measure-Object gpuUsedMiB -Minimum).Minimum, ($unloadedGpu | Measure-Object gpuUsedMiB -Maximum).Maximum)
        } else { $null }
    } | ConvertTo-Json -Depth 6
} finally {
    if ($bridgeStarted -and -not $inputClosed) {
        try { $bridge.StandardInput.Close() } catch { }
    }
    if ($bridgeStarted) {
        if (-not $bridge.HasExited) { [void]$bridge.WaitForExit(15000) }
        $bridge.Dispose()
    }
}
