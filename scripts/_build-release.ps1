param([string]$CurrentVersion)

$ErrorActionPreference = 'Stop'
$root = Split-Path -Parent $PSScriptRoot
Set-Location -LiteralPath $root
$build = [IO.Directory]::CreateDirectory((Join-Path $root 'build'))
$lockPath = Join-Path $build.FullName 'release.lock'
$cmake = Join-Path $root 'app\CMakeLists.txt'
$notes = Join-Path $root 'RELEASE_NOTES.md'
$utf8 = [Text.UTF8Encoding]::new($false)

# Only restore files we changed, and never overwrite edits made during a build.
$changes = @{}
function Set-LuxReleaseText($path, $before, $after) {
    if ([IO.File]::ReadAllText($path) -cne $before) { throw "File changed during release: $path" }
    [IO.File]::WriteAllText($path, $after, $utf8)
    $changes[$path] = @{ Before = $before; After = $after }
}

try {
    $lock = [IO.File]::Open($lockPath, 'OpenOrCreate', 'ReadWrite', 'None')
} catch [IO.IOException] {
    throw 'Another release build is running or the release lock is unavailable.'
}

try {
    $source = [IO.File]::ReadAllText($cmake)
    $match = [regex]::Match($source, '(?m)^project\(DynamicIslandLux VERSION (\d+)\.(\d+)\.(\d+) ')
    if (!$match.Success) { throw 'Expected project(DynamicIslandLux VERSION major.minor.patch ...)' }
    $series = $match.Groups[1].Value + '.' + $match.Groups[2].Value
    $patch = [int]$match.Groups[3].Value
    $version = "$series.$patch"
    if ($CurrentVersion) {
        # release.bat already checked the committed version, notes and Git tag.
        if ($version -ne $CurrentVersion) { throw 'Version changed after release preflight.' }
    } else {
        $previous = $version
        $hasGit = (Get-Command git.exe -ErrorAction SilentlyContinue) -and (Test-Path -LiteralPath '.git')
        do {
            if (++$patch -gt 65535) { throw 'Windows patch limit reached. Increase the minor version.' }
            $version = "$series.$patch"
            $output = Join-Path $root "dist\v$version"
            $tagged = $false
            if ($hasGit) {
                $tagged = [bool](git.exe tag --list "v$version")
                if ($LASTEXITCODE) { throw 'Could not check existing tags.' }
            }
        } while ($tagged -or (Test-Path -LiteralPath $output))

        Write-Host "Release version $previous -> $version"
        $part = $match.Groups[3]
        Set-LuxReleaseText $cmake $source ($source.Remove($part.Index, $part.Length).Insert($part.Index, "$patch"))
        $iss = Join-Path $root 'installer\DynamicIslandLux.iss'
        $issText = [IO.File]::ReadAllText($iss)
        $issUpdated = [regex]::Replace($issText, '(?m)^(\s*#define MyAppVersion ")[^"]+(")', ('${1}' + $version + '${2}'))
        if ($issUpdated -cne $issText) { Set-LuxReleaseText $iss $issText $issUpdated }
        $text = [IO.File]::ReadAllText($notes)
        $date = Get-Date -Format 'yyyy-MM-dd'
        $updated = $text -replace ('(?m)^(# Dynamic Island for Windows Lux .*?v)' + [regex]::Escape($previous) + '(?=\r?$)'), ('${1}' + $version)
        $updated = $updated -replace '(?m)^- \*\*Date:\*\* \d{4}-\d{2}-\d{2}', "- **Date:** $date"
        if ($updated -cne $text) { Set-LuxReleaseText $notes $text $updated }
    }

    Write-Host '========== 1/2 Release build and tests =========='
    & "$root\app\build.bat"
    if ($LASTEXITCODE) { throw 'Release build or tests failed.' }
    foreach ($path in $changes.Keys) {
        if ([IO.File]::ReadAllText($path) -cne $changes[$path].After) { throw "File changed during release: $path" }
    }

    Write-Host '========== 2/2 Portable and installer =========='
    $env:LUX_REQUIRE_INSTALLER = '1'
    if (!$CurrentVersion) {
        if (Test-Path -LiteralPath $output) { throw "Release output already exists: $output" }
        $env:LUX_NEW_RELEASE = '1'
        $packaging = $true
    }
    & "$PSScriptRoot\make-release-assets.bat"
    if ($LASTEXITCODE) { throw 'Release packaging failed.' }
    Write-Host "Built v$version in dist\v$version"
} catch {
    foreach ($path in $changes.Keys) {
        if ([IO.File]::ReadAllText($path) -ceq $changes[$path].After) {
            [IO.File]::WriteAllText($path, $changes[$path].Before, $utf8)
        } else {
            Write-Warning "Preserved concurrent changes to $path"
        }
    }
    if ($packaging -and (Test-Path -LiteralPath $output -PathType Container)) {
        Rename-Item -LiteralPath $output -NewName ("failed-v$version-" + [guid]::NewGuid().ToString('N'))
    }
    throw
} finally {
    $lock.Dispose()
}
