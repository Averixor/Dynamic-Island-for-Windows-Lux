# Authenticode-sign one PE file. Credentials stay in env / the cert store — never on the command line.
#   LUX_PFX_PATH + LUX_PFX_PASSWORD     PKCS#12 from a CA or Azure export
#   LUX_SIGN_THUMBPRINT                 SHA1 of a Code Signing cert in CurrentUser\My
#   LUX_AZURE_SIGN_DLIB + LUX_AZURE_SIGN_METADATA
#   LUX_SIGN_REQUIRED=1                 fail if nothing can sign
#   LUX_SIGN_SKIP=1                     do not sign
# Probe: exit 0 = can sign, 2 = skip, 1 = required but unavailable.
param(
    [string]$Path,
    [switch]$Probe
)

$ErrorActionPreference = 'Stop'

function Find-LuxSignTool {
    $roots = @(
        ${env:ProgramFiles(x86)},
        $env:ProgramFiles
    ) | Where-Object { $_ }
    $found = foreach ($root in $roots) {
        $bin = Join-Path $root 'Windows Kits\10\bin'
        if (Test-Path -LiteralPath $bin) {
            Get-ChildItem -LiteralPath $bin -Filter 'signtool.exe' -Recurse -ErrorAction SilentlyContinue |
                Where-Object { $_.Directory.Name -eq 'x64' }
        }
    }
    $found |
        Sort-Object { try { [version]$_.Directory.Parent.Name } catch { [version]'0.0' } } -Descending |
        Select-Object -First 1 -ExpandProperty FullName
}

function Test-LuxCanSign {
    if ($env:LUX_SIGN_SKIP) { return $false }
    if ($env:LUX_AZURE_SIGN_DLIB -and $env:LUX_AZURE_SIGN_METADATA) {
        return (Test-Path -LiteralPath $env:LUX_AZURE_SIGN_DLIB) -and
            (Test-Path -LiteralPath $env:LUX_AZURE_SIGN_METADATA)
    }
    if ($env:LUX_PFX_PATH) { return Test-Path -LiteralPath $env:LUX_PFX_PATH }
    if ($env:LUX_SIGN_THUMBPRINT) {
        $thumb = ($env:LUX_SIGN_THUMBPRINT -replace '\s', '').ToUpperInvariant()
        $cert = Get-ChildItem Cert:\CurrentUser\My | Where-Object { $_.Thumbprint -eq $thumb }
        return [bool]$cert
    }
    return $false
}

function Get-LuxSignSkipReason {
    if ($env:LUX_SIGN_SKIP) { return 'LUX_SIGN_SKIP=1' }
    if ($env:LUX_AZURE_SIGN_DLIB -or $env:LUX_AZURE_SIGN_METADATA) {
        $missing = @()
        if (-not $env:LUX_AZURE_SIGN_DLIB -or -not (Test-Path -LiteralPath $env:LUX_AZURE_SIGN_DLIB)) {
            $missing += 'LUX_AZURE_SIGN_DLIB'
        }
        if (-not $env:LUX_AZURE_SIGN_METADATA -or -not (Test-Path -LiteralPath $env:LUX_AZURE_SIGN_METADATA)) {
            $missing += 'LUX_AZURE_SIGN_METADATA'
        }
        if ($missing.Count) { return "Azure Trusted Signing path missing: $($missing -join ', ')" }
    }
    if ($env:LUX_PFX_PATH) {
        return "LUX_PFX_PATH does not exist: $($env:LUX_PFX_PATH) (that must be a real .pfx from a CA, not an example path)"
    }
    if ($env:LUX_SIGN_THUMBPRINT) {
        return "No CurrentUser\\My code-signing cert with thumbprint $($env:LUX_SIGN_THUMBPRINT)"
    }
    return 'no LUX_PFX_PATH, LUX_SIGN_THUMBPRINT, or Azure Trusted Signing metadata is set'
}

function Get-LuxTimestampServers {
    @(
        'http://timestamp.digicert.com',
        'http://timestamp.acs.microsoft.com',
        'http://timestamp.sectigo.com'
    )
}

if ($Probe) {
    if (Test-LuxCanSign) {
        if (-not (Find-LuxSignTool)) {
            if ($env:LUX_SIGN_REQUIRED) {
                Write-Error 'Authenticode is configured but signtool.exe was not found (Windows SDK).'
                exit 1
            }
            Write-Output 'Authenticode skipped: signtool.exe not found'
            exit 2
        }
        Write-Output 'Authenticode ready'
        exit 0
    }
    if ($env:LUX_SIGN_REQUIRED) {
        Write-Error "LUX_SIGN_REQUIRED=1 but $(Get-LuxSignSkipReason)"
        exit 1
    }
    Write-Output "Authenticode skipped: $(Get-LuxSignSkipReason)"
    exit 2
}

if (-not $Path) { throw 'Pass -Path <file.exe> or -Probe' }
if (-not (Test-Path -LiteralPath $Path)) { throw "Missing file to sign: $Path" }

if (-not (Test-LuxCanSign)) {
    $why = Get-LuxSignSkipReason
    if ($env:LUX_SIGN_REQUIRED) {
        Write-Error "LUX_SIGN_REQUIRED=1 but $why"
        exit 1
    }
    Write-Output "Authenticode skipped for $Path ($why)"
    exit 2
}

$signtool = Find-LuxSignTool
if (-not $signtool) {
    if ($env:LUX_SIGN_REQUIRED) {
        Write-Error 'signtool.exe not found. Install the Windows SDK.'
        exit 1
    }
    Write-Output "Authenticode skipped (no signtool): $Path"
    exit 2
}

$desc = 'Dynamic Island for Windows Lux'
$url = 'https://github.com/Averixor/Dynamic-Island-for-Windows-Lux'
$common = @('sign', '/fd', 'SHA256', '/td', 'SHA256', '/d', $desc, '/du', $url)

if ($env:LUX_AZURE_SIGN_DLIB -and $env:LUX_AZURE_SIGN_METADATA) {
    $common += @('/dlib', $env:LUX_AZURE_SIGN_DLIB, '/dmdf', $env:LUX_AZURE_SIGN_METADATA)
} elseif ($env:LUX_PFX_PATH) {
    $common += @('/f', $env:LUX_PFX_PATH)
    if ($env:LUX_PFX_PASSWORD) { $common += @('/p', $env:LUX_PFX_PASSWORD) }
} else {
    $thumb = ($env:LUX_SIGN_THUMBPRINT -replace '\s', '')
    $common += @('/sha1', $thumb, '/s', 'My', '/a')
}

$signed = $false
$lastError = ''
foreach ($ts in Get-LuxTimestampServers) {
    $args = $common + @('/tr', $ts, $Path)
    $out = & $signtool @args 2>&1 | Out-String
    if ($LASTEXITCODE -eq 0) {
        $signed = $true
        break
    }
    $lastError = $out
}

if (-not $signed) {
    Write-Error "signtool failed for $Path`n$lastError"
    exit 1
}

& $signtool verify /pa $Path
if ($LASTEXITCODE -ne 0) {
    Write-Error "Authenticode verify failed for $Path"
    exit 1
}

Write-Output "Signed $Path"
exit 0
