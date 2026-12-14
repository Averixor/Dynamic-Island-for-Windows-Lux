# Load in PowerShell with: . .\scripts\LuxBuild.ps1
function Build-Lux {
    param([switch]$Clean, [switch]$Debug)

    $ErrorActionPreference = 'Stop'
    $root = Split-Path -Parent $PSScriptRoot
    $source = Join-Path $root 'app'
    $build = Join-Path $root 'build'
    $cache = Join-Path $build 'CMakeCache.txt'
    $cfg = if ($Debug) { 'Debug' } else { 'Release' }

    $cmake = $null
    if (Test-Path -LiteralPath $cache) {
        $entry = Select-String -LiteralPath $cache -Pattern '^CMAKE_COMMAND:INTERNAL='
        if ($entry) { $cmake = $entry.Line.Split('=', 2)[1] }
    }
    if (!$cmake -or !(Test-Path -LiteralPath $cmake)) {
        $command = Get-Command cmake.exe -CommandType Application -ErrorAction SilentlyContinue | Select-Object -First 1
        if ($command) {
            $cmake = $command.Source
        } else {
            $cmake = Join-Path ([Environment]::GetFolderPath('ProgramFilesX86')) 'Microsoft Visual Studio\2022\BuildTools\Common7\IDE\CommonExtensions\Microsoft\CMake\CMake\bin\cmake.exe'
        }
    }
    if (!(Test-Path -LiteralPath $cmake)) { throw 'CMake not found. Add cmake.exe to PATH.' }

    & $cmake -S $source -B $build -G 'Visual Studio 17 2022' -A x64
    if ($LASTEXITCODE) { throw 'CMake configure failed' }
    $options = @('--build', $build, '--config', $cfg, '--parallel', '4')
    if ($Clean) { $options += '--clean-first' }
    & $cmake @options
    if ($LASTEXITCODE) { throw "$cfg build failed" }

    $projectVersion = Select-String -LiteralPath $cache -Pattern '^CMAKE_PROJECT_VERSION:STATIC=(.+)$'
    if (!$projectVersion) { throw 'Missing CMake project version' }
    $exe = Join-Path $build "$cfg\Dynamic Island Lux.exe"
    & "$PSScriptRoot\_check-version.ps1" -Path $exe -Expected $projectVersion.Matches[0].Groups[1].Value
}
