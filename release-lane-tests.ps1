$ErrorActionPreference = 'Stop'
. (Join-Path $PSScriptRoot 'release-lane.ps1')

$valid = @(
    @{ Version = '0.0.1'; Channel = 'dev'; RefName = 'dev'; RefType = 'branch' },
    @{ Version = '0.0.9'; Channel = 'dev'; RefName = 'v0.0.9'; RefType = 'tag' },
    @{ Version = '0.1.0'; Channel = 'beta'; RefName = 'beta'; RefType = 'branch' },
    @{ Version = '0.1.10'; Channel = 'beta'; RefName = 'v0.1.10'; RefType = 'tag' },
    @{ Version = '1.0.0'; Channel = 'main'; RefName = 'main'; RefType = 'branch' },
    @{ Version = '1.0.1'; Channel = 'main'; RefName = 'main'; RefType = 'branch' },
    @{ Version = '1.1.0'; Channel = 'main'; RefName = 'v1.1.0'; RefType = 'tag' },
    @{ Version = '2.0.0'; Channel = 'main'; RefName = 'v2.0.0'; RefType = 'tag' }
)
foreach ($case in $valid) { Assert-MayaWinManagerReleaseLane @case -RepoRoot $PSScriptRoot }

$invalid = @(
    @{ Version = '0.0.0'; Channel = 'dev'; RefName = 'dev'; RefType = 'branch' },
    @{ Version = '0.1.0'; Channel = 'dev'; RefName = 'dev'; RefType = 'branch' },
    @{ Version = '0.0.6'; Channel = 'beta'; RefName = 'beta'; RefType = 'branch' },
    @{ Version = '1.0.0'; Channel = 'beta'; RefName = 'beta'; RefType = 'branch' },
    @{ Version = '0.1.0'; Channel = 'main'; RefName = 'main'; RefType = 'branch' },
    @{ Version = '0.0.6'; Channel = 'dev'; RefName = 'main'; RefType = 'branch' },
    @{ Version = '0.0.6'; Channel = 'dev'; RefName = 'v0.0.6-beta'; RefType = 'tag' },
    @{ Version = '0.0.9'; Channel = 'dev'; RefName = 'v0.0.9-dev'; RefType = 'tag' },
    @{ Version = '1.0.0'; Channel = 'main'; RefName = 'v1.0.0-main'; RefType = 'tag' },
    @{ Version = '0.0.1'; Channel = 'production'; RefName = 'production'; RefType = 'branch' }
)
foreach ($case in $invalid) {
    $rejected = $false
    try { Assert-MayaWinManagerReleaseLane @case -RepoRoot $PSScriptRoot } catch { $rejected = $true }
    if (!$rejected) { throw "Invalid release-lane combination was accepted: $($case | ConvertTo-Json -Compress)" }
}

Write-Output "Release-lane policy fixtures passed ($($valid.Count) valid, $($invalid.Count) rejected)."
