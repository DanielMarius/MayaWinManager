# Shared build location. A machine-local configuration overrides the portable default.
function Get-MayaBuildStorageRoot([string]$ManagerRoot) {
    $root = [IO.Path]::GetFullPath($ManagerRoot)
    $config = Join-Path $root 'local-data\build-storage.json'
    $value = $env:MAYA_WINMANAGER_BUILD_ROOT
    if ([string]::IsNullOrWhiteSpace($value) -and (Test-Path -LiteralPath $config -PathType Leaf)) {
        $value = (Get-Content -LiteralPath $config -Raw | ConvertFrom-Json).root
        if ([string]::IsNullOrWhiteSpace($value)) { throw "Invalid build storage configuration: $config" }
    }
    if ([string]::IsNullOrWhiteSpace($value)) { return Join-Path $root 'builds' }
    if (![IO.Path]::IsPathRooted($value)) { throw 'Build storage must be an absolute path.' }
    return [IO.Path]::GetFullPath($value)
}
