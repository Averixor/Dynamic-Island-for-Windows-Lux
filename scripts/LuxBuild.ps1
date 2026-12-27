# Load in PowerShell with: . .\scripts\LuxBuild.ps1
# Find cmake.exe (PATH, vswhere, or Program Files), then configure and build Lux.

function Build-Lux {
    param([switch]$Clean, [switch]$Debug)

    $ErrorActionPreference = 'Stop'
    $root = Split-Path -Parent $PSScriptRoot
    $source = Join-Path $root 'app'
    $build = Join-Path $root 'build'
    $cache = Join-Path $build 'CMakeCache.txt'
    $cfg = if ($Debug) { 'Debug' } else { 'Release' }

    $programFiles = @([Environment]::GetFolderPath('ProgramFilesX86'), $env:ProgramFiles) |
        Where-Object { $_ } | Select-Object -Unique
    $vswhere = $programFiles | ForEach-Object {
        Join-Path $_ 'Microsoft Visual Studio\Installer\vswhere.exe'
    } | Where-Object { Test-Path -LiteralPath $_ } | Select-Object -First 1
    $vsArgs = @('-latest', '-products', '*', '-requires', 'Microsoft.VisualStudio.Component.VC.Tools.x86.x64')
    $vsVersion = if ($vswhere) { & $vswhere @vsArgs -property installationVersion | Select-Object -First 1 }
    $generator = switch -Regex ($vsVersion) {
        '^17\.' { 'Visual Studio 17 2022'; break }
        '^18\.' { 'Visual Studio 18 2026'; break }
    }

    $cmake = $null
    if (Test-Path -LiteralPath $cache) {
        $entry = Select-String -LiteralPath $cache -Pattern '^CMAKE_COMMAND:INTERNAL='
        if ($entry) { $cmake = $entry.Line.Split('=', 2)[1] }
        $cachedGenerator = Select-String -LiteralPath $cache -Pattern '^CMAKE_GENERATOR:INTERNAL=(.+)$'
        if ($cachedGenerator -and $generator -and $cachedGenerator.Matches[0].Groups[1].Value -ne $generator) {
            throw "Build cache uses a different generator. Remove or rename '$build' before switching Visual Studio versions."
        }
    }
    if (-not $cmake -or -not (Test-Path -LiteralPath $cmake)) {
        $command = Get-Command cmake.exe -CommandType Application -ErrorAction SilentlyContinue |
            Select-Object -First 1
        if ($command) {
            $cmake = $command.Source
        }
    }
    if (-not $cmake) {
        $cmake = @($programFiles + (Join-Path $env:LOCALAPPDATA 'Programs')) | ForEach-Object {
            Join-Path $_ 'CMake\bin\cmake.exe'
        } | Where-Object { Test-Path -LiteralPath $_ } | Select-Object -First 1
    }
    if (-not $cmake -and $vswhere) {
        $cmake = & $vswhere @vsArgs -find 'Common7\IDE\CommonExtensions\Microsoft\CMake\CMake\bin\cmake.exe' |
            Select-Object -First 1
    }
    if (-not $cmake -or -not (Test-Path -LiteralPath $cmake)) {
        throw 'CMake not found. Add cmake.exe to PATH.'
    }

    if ($generator -eq 'Visual Studio 18 2026') {
        $cmakeVersion = & $cmake --version | Select-Object -First 1
        if ($LASTEXITCODE -ne 0 -or $cmakeVersion -notmatch 'cmake version (\d+\.\d+)' -or
            [version]$Matches[1] -lt [version]'4.2') {
            throw 'Visual Studio 2026 requires CMake 4.2 or newer.'
        }
    }
    $configure = @('-S', $source, '-B', $build, '-A', 'x64')
    if ($generator) { $configure += @('-G', $generator) }
    & $cmake @configure
    if ($LASTEXITCODE) { throw 'CMake configure failed' }
    $options = @('--build', $build, '--config', $cfg, '--parallel', '4')
    if ($Clean) { $options += '--clean-first' }
    & $cmake @options
    if ($LASTEXITCODE) { throw "$cfg build failed" }

    $projectVersion = Select-String -LiteralPath $cache -Pattern '^CMAKE_PROJECT_VERSION:STATIC=(.+)$'
    if (-not $projectVersion) { throw 'Missing CMake project version' }
    $exe = Join-Path $build "$cfg\Dynamic Island Lux.exe"
    & "$PSScriptRoot\_check-version.ps1" -Path $exe -Expected $projectVersion.Matches[0].Groups[1].Value
}
