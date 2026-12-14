param(
    [Parameter(Mandatory = $true)][string]$Path,
    [Parameter(Mandatory = $true)][string]$Expected
)

$ErrorActionPreference = 'Stop'
$info = (Get-Item -LiteralPath $Path).VersionInfo
if ($info.FileVersion -ne $Expected -or $info.ProductVersion -ne $Expected) {
    throw "Version mismatch for '$Path'. CMake=$Expected, FileVersion=$($info.FileVersion), ProductVersion=$($info.ProductVersion). Reconfigure and rebuild before packaging."
}
Write-Output "Verified $Path (FileVersion=$($info.FileVersion), ProductVersion=$($info.ProductVersion))"
