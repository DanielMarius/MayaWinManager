function Assert-MayaWinManagerReleaseLane {
    [CmdletBinding()]
    param(
        [Parameter(Mandatory)][string]$Version,
        [Parameter(Mandatory)][string]$Channel,
        [string]$RefName = '',
        [string]$RefType = '',
        [Parameter(Mandatory)][string]$RepoRoot
    )

    if ($Version -notmatch '^(\d+)\.(\d+)\.(\d+)$') {
        throw "Invalid Win-Manager version: $Version"
    }
    $major = [int]$Matches[1]
    $minor = [int]$Matches[2]
    $patch = [int]$Matches[3]
    $versionIsValid = switch ($Channel) {
        'dev'  { $major -eq 0 -and $minor -eq 0 -and $patch -ge 1; break }
        'beta' { $major -eq 0 -and $minor -ge 1 -and $patch -eq 0; break }
        'main' { $major -ge 1; break }
        default { $false }
    }
    if (!$versionIsValid) {
        if ($Version -eq '0.0.0') { throw '0.0.0 is the reserved baseline and cannot be packaged or released.' }
        throw "Version $Version does not match the $Channel lane (dev 0.0.x, beta 0.x.0, main 1.x.x or later)."
    }

    if ([string]::IsNullOrWhiteSpace($RefName)) {
        $RefName = (& git -C $RepoRoot branch --show-current 2>$null)
        if ($LASTEXITCODE -ne 0 -or [string]::IsNullOrWhiteSpace($RefName)) {
            throw 'Cannot determine the Git branch or release tag for version-lane validation.'
        }
        $RefName = $RefName.Trim()
        $RefType = 'branch'
    }
    if ([string]::IsNullOrWhiteSpace($RefType)) {
        $RefType = if ($RefName.StartsWith('v', [StringComparison]::Ordinal)) { 'tag' } else { 'branch' }
    }

    if ($RefType -eq 'branch') {
        if ($RefName -cne $Channel) {
            throw "Channel $Channel and version $Version cannot be built from branch $RefName."
        }
        return
    }
    if ($RefType -ne 'tag') { throw "Unsupported Git ref type: $RefType" }

    $expectedTag = if ($Channel -eq 'main') { "v$Version" } else { "v$Version-$Channel" }
    if ($RefName -cne $expectedTag) {
        throw "Tag $RefName does not match channel $Channel and version $Version; expected $expectedTag."
    }
}
