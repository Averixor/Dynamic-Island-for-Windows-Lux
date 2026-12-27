param(
    [string]$Expected
)

$ErrorActionPreference = 'Stop'
$root = Split-Path -Parent $PSScriptRoot
if (!$Expected) {
    $cmake = Get-Content -LiteralPath (Join-Path $root 'app\CMakeLists.txt') -Raw
    $match = [regex]::Match($cmake, 'project\(DynamicIslandLux VERSION (\d+\.\d+\.\d+)')
    if (!$match.Success) { throw 'Could not read project VERSION from app\CMakeLists.txt' }
    $Expected = $match.Groups[1].Value
}

$checks = @(
    @{ Path = 'app\CMakeLists.txt'; Pattern = 'project\(DynamicIslandLux VERSION ' + [regex]::Escape($Expected) },
    @{ Path = 'app\settings_schema.h'; Pattern = '#define LUX_APP_VERSION_STR "' + [regex]::Escape($Expected) + '"' },
    @{ Path = 'app\media_desktop_rate.cpp'; Pattern = '#define LUX_APP_VERSION_STR "' + [regex]::Escape($Expected) + '"' },
    @{ Path = 'installer\DynamicIslandLux.iss'; Pattern = '#error "MyAppVersion must be supplied by scripts/make-installer.bat"' },
    @{ Path = '.vscode\c_cpp_properties.json'; Pattern = 'LUX_APP_VERSION_STR=\\"' + [regex]::Escape($Expected) + '\\"' },
    @{ Path = '.clangd'; Pattern = 'LUX_APP_VERSION_STR="' + [regex]::Escape($Expected) + '"' },
    @{ Path = 'compile_flags.txt'; Pattern = 'LUX_APP_VERSION_STR="' + [regex]::Escape($Expected) + '"' },
    @{ Path = 'app\lux_clangd_defs.h'; Pattern = '#define LUX_APP_VERSION_STR "' + [regex]::Escape($Expected) + '"' },
    @{ Path = 'app\README.md'; Pattern = [regex]::Escape($Expected) },
    @{ Path = 'RELEASE_NOTES.md'; Pattern = 'v' + [regex]::Escape($Expected) }
)

$failed = $false
foreach ($check in $checks) {
    $path = Join-Path $root $check.Path
    $text = [IO.File]::ReadAllText($path)
    if ($text -notmatch $check.Pattern) {
        Write-Error "Version sync failed: $($check.Path) does not match $Expected"
        $failed = $true
    }
}

$staleFiles = @(
    (Join-Path $root '.vscode\c_cpp_properties.json'),
    (Join-Path $root '.clangd'),
    (Join-Path $root 'compile_flags.txt'),
    (Join-Path $root 'app\lux_clangd_defs.h'),
    (Join-Path $root 'app\settings_schema.h'),
    (Join-Path $root 'app\media_desktop_rate.cpp')
)
foreach ($file in $staleFiles) {
    $hits = Select-String -LiteralPath $file -Pattern '1\.2\.\d+' -AllMatches
    foreach ($hit in $hits) {
        foreach ($m in $hit.Matches) {
            if ($m.Value -ne $Expected) {
                Write-Error "Stale version in $($hit.Path):$($hit.LineNumber): $($m.Value)"
                $failed = $true
            }
        }
    }
}

if ($failed) { exit 1 }
Write-Output "Version source of truth matches $Expected"
