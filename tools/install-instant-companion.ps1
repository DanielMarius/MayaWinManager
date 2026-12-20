param([string]$RuntimeRoot = (Join-Path (Split-Path -Parent $PSScriptRoot) 'runtime\companion-instant'))
$ErrorActionPreference = 'Stop'
$ProgressPreference = 'SilentlyContinue'
$runtime = $RuntimeRoot
if (![IO.Path]::IsPathRooted($runtime)) { throw 'RuntimeRoot must be an absolute path.' }
$model = Join-Path $runtime 'Qwen3-4B-Instruct-2507-Q4_K_M.gguf'
$archive = Join-Path $runtime 'llama-b13547-bin-win-cpu-x64.zip'
$zipHash = '7329563060509840fcfcb8ff527b4f2e446464c8cdc309c338343000444ec77a'
$modelHash = '3605803b982cb64aead44f6c1b2ae36e3acdb41d8e46c8a94c6533bc4c67e597'
function Receive-VerifiedFile($Url, $Path, $Hash) {
    if (Test-Path -LiteralPath $Path) {
        if ((Get-FileHash -LiteralPath $Path -Algorithm SHA256).Hash -ne $Hash) {
            throw "Existing file failed verification. Retained for inspection: $Path"
        }
        return
    }
    $stream = [IO.File]::Open($Path, [IO.FileMode]::CreateNew, [IO.FileAccess]::Write, [IO.FileShare]::None)
    try {
        $client = [Net.Http.HttpClient]::new()
        try {
            $response = $client.GetAsync($Url, [Net.Http.HttpCompletionOption]::ResponseHeadersRead).GetAwaiter().GetResult()
            $response.EnsureSuccessStatusCode() | Out-Null
            $response.Content.CopyToAsync($stream).GetAwaiter().GetResult()
        } finally { $client.Dispose() }
    } finally { $stream.Dispose() }
    if ((Get-FileHash -LiteralPath $Path -Algorithm SHA256).Hash -ne $Hash) {
        throw "Downloaded file failed verification. Retained for inspection: $Path"
    }
}
Add-Type -AssemblyName System.Net.Http
if (!(Test-Path -LiteralPath $runtime)) { New-Item -ItemType Directory -Path $runtime | Out-Null }
Receive-VerifiedFile 'https://github.com/ggml-org/llama.cpp/releases/download/b13547/llama-b13547-bin-win-cpu-x64.zip' $archive $zipHash
Receive-VerifiedFile 'https://huggingface.co/unsloth/Qwen3-4B-Instruct-2507-GGUF/resolve/84c5e204f197d28e017f787f19bd1e7133887a73/Qwen3-4B-Instruct-2507-Q4_K_M.gguf' $model $modelHash
$exe = Join-Path $runtime 'llama-server.exe'
if (!(Test-Path -LiteralPath $exe)) {
    $stage = Join-Path $runtime ('verified-' + [guid]::NewGuid().ToString('N'))
    Expand-Archive -LiteralPath $archive -DestinationPath $stage
    $server = @(Get-ChildItem -LiteralPath $stage -Filter llama-server.exe -File -Recurse)
    if ($server.Count -ne 1) { throw "Expected one llama-server.exe in $stage" }
    # Copy only to unused paths, so an existing runtime can never be overwritten.
    foreach ($file in Get-ChildItem -LiteralPath $server[0].DirectoryName -File) {
        $destination = Join-Path $runtime $file.Name
        if (Test-Path -LiteralPath $destination) { throw "Runtime file already exists: $destination" }
    }
    foreach ($file in Get-ChildItem -LiteralPath $server[0].DirectoryName -File) {
        [IO.File]::Copy($file.FullName, (Join-Path $runtime $file.Name), $false)
    }
}
Write-Output "Verified Instant companion files are ready in $runtime"
