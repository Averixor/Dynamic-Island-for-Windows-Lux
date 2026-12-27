# Shared Windows smoke suite. Run from app/build.bat or CI.
param(
    [string]$Path = (Join-Path $PSScriptRoot '..\build\Release\Dynamic Island Lux.exe'),
    [ValidateRange(15, 300)][int]$TimeoutSeconds = 60
)
$ErrorActionPreference = 'Stop'
$exe = (Get-Item -LiteralPath $Path -ErrorAction Stop).FullName
$checks = @(
    '--test-json'
    '--smoke-test --no-workers'
    '--smoke-test'
    '--smoke-test --backdrop=blur'
    '--smoke-test --backdrop=acrylic'
)
foreach ($check in $checks) {
    Write-Host "=== $check ==="
    $p = Start-Process -FilePath $exe -ArgumentList $check -PassThru
    try {
        if (!$p.WaitForExit($TimeoutSeconds * 1000)) {
            $p.Kill()
            $p.WaitForExit()
            throw "Timed out: $check"
        }
        Write-Host "$check -> $($p.ExitCode)"
        if ($p.ExitCode -ne 0) { exit $p.ExitCode }
    } finally {
        $p.Dispose()
    }
}
Write-Host 'All five checks passed.'
