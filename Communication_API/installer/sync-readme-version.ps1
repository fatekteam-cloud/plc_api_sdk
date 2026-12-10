#Requires -Version 5.1
<#
.SYNOPSIS
    Stamp the released version into the READMEs.

.DESCRIPTION
    sdk_version.ini is the single source of truth for the released version.
    The CMake build, the C#/Python bindings, the NSIS installers and the HTML
    manuals all read it - the READMEs did not, so every release meant editing
    the same number by hand in four files and hoping none was missed.

    This script rewrites the version references found in

        README.md   README.zh-CN.md   README.zh-TW.md   release\README.md

    from sdk_version.ini:

        Current release: **1.3.2**              bold version banner
        Fatek_Binary_x64_Setup_V1.3.2.exe       installer file names
        release\1.3.2\Binary\x64\...            published package paths
        set VER=1.3.2                           manual copy snippet

    Binary and ASCII are versioned independently, so installer names and
    release\ paths are stamped per protocol. The bold banner can only carry one
    number: it uses the Binary version, and the script warns when the two
    products have drifted apart.

    publish-release.ps1 calls this automatically, so publishing a release also
    updates the documentation that describes it.

    Only the patterns below are touched. When a new version reference is added
    to a README, add a rule for it here - run with -Check to see what is stale.

.PARAMETER Check
    Report what would change without writing anything. Exits 1 when a file is
    out of date, so this doubles as a CI gate.

.PARAMETER Version
    Use this version for both products instead of reading sdk_version.ini.
    Mainly for testing the script itself.

.EXAMPLE
    .\sync-readme-version.ps1

.EXAMPLE
    .\sync-readme-version.ps1 -Check
#>
[CmdletBinding()]
param(
    [switch]$Check,
    [string]$Version = ''
)

$ErrorActionPreference = 'Stop'

function Write-Step([string]$Text) {
    Write-Host ''
    Write-Host ('=' * 74) -ForegroundColor DarkCyan
    Write-Host "  $Text" -ForegroundColor Cyan
    Write-Host ('=' * 74) -ForegroundColor DarkCyan
}
function Write-Info([string]$T) { Write-Host "  $T" -ForegroundColor Gray }
function Write-Ok([string]$T)   { Write-Host "  [OK] $T" -ForegroundColor Green }
function Write-Err([string]$T)  { Write-Host "  [XX] $T" -ForegroundColor Red }
function Write-Warn2([string]$T){ Write-Host "  [!!] $T" -ForegroundColor Yellow }

# ------------------------------------------------------------------ paths ---
$scriptDir  = Split-Path -Parent $MyInvocation.MyCommand.Path   # ...\Communication_API\installer
$srcDir     = Split-Path -Parent $scriptDir                     # ...\Communication_API
$repoDir    = Split-Path -Parent $srcDir                        # repo root
$releaseDir = Join-Path $repoDir 'release'

# ---------------------------------------------------------------- version ---
# Same parsing rules as build-installers.ps1 / publish-release.ps1:
# 'key = value', ';'/'#' comments, '[section]' lines ignored.
function Read-SdkVersion {
    $ini = Join-Path $srcDir 'sdk_version.ini'
    if (-not (Test-Path -LiteralPath $ini)) {
        Write-Err "sdk_version.ini not found: $ini"
        exit 1
    }

    $values = @{}
    foreach ($line in Get-Content -LiteralPath $ini) {
        $t = $line.Trim()
        if ($t -eq '' -or $t.StartsWith(';') -or $t.StartsWith('#') -or $t -match '^\[.*\]$') { continue }
        if ($t -match '^([A-Za-z0-9_]+)\s*=\s*(.*)$') {
            $values[$Matches[1]] = $Matches[2].Trim()
        }
    }

    $result = @{}
    foreach ($flavour in @('binary', 'ascii')) {
        $parts = @()
        foreach ($part in @('major', 'minor', 'patch')) {
            $key = "${flavour}_${part}"
            if (-not $values.ContainsKey($key)) {
                Write-Err "sdk_version.ini is missing '$key'"
                exit 1
            }
            $parts += $values[$key]
        }
        $result[$flavour] = "$($parts[0]).$($parts[1]).$($parts[2])"
    }
    return $result
}

if ([string]::IsNullOrWhiteSpace($Version)) {
    $sdkVersion = Read-SdkVersion
    $verBinary  = $sdkVersion['binary']
    $verAscii   = $sdkVersion['ascii']
}
else {
    if ($Version -notmatch '^\d+\.\d+\.\d+$') {
        Write-Err "-Version must look like x.y.z, got '$Version'"
        exit 1
    }
    $verBinary = $Version
    $verAscii  = $Version
}

# The banner carries a single number, so it follows the Binary product.
$verBanner = $verBinary
if ($verBinary -ne $verAscii) {
    Write-Warn2 "Binary is $verBinary but ASCII is $verAscii."
    Write-Warn2 "Protocol-specific lines are stamped correctly; the 'Current release'"
    Write-Warn2 "banner shows the Binary version - adjust that wording by hand if needed."
}

# ------------------------------------------------------------------ rules ---
# Ordered, anchored patterns. Each replacement is built by concatenation so the
# '$' characters that .NET regex gives special meaning stay out of the values.
$rules = @(
    # release\<ver>\Binary\... and release\<ver>\ASCII\...
    @{
        Name        = 'release path (Binary)'
        Pattern     = '(release[\\/])\d+\.\d+\.\d+(?=[\\/]Binary[\\/])'
        Replacement = '${1}' + $verBinary
    },
    @{
        Name        = 'release path (ASCII)'
        Pattern     = '(release[\\/])\d+\.\d+\.\d+(?=[\\/]ASCII[\\/])'
        Replacement = '${1}' + $verAscii
    },
    # Installer file names
    @{
        Name        = 'installer name (Binary)'
        Pattern     = '(Fatek_Binary_(?:x64|x86)_Setup_V)\d+\.\d+\.\d+(?=\.exe)'
        Replacement = '${1}' + $verBinary
    },
    @{
        Name        = 'installer name (ASCII)'
        Pattern     = '(Fatek_ASCII_(?:x64|x86)_Setup_V)\d+\.\d+\.\d+(?=\.exe)'
        Replacement = '${1}' + $verAscii
    },
    # set VER=1.3.2 in the manual copy snippet
    @{
        Name        = 'set VER='
        Pattern     = '(set VER=)\d+\.\d+\.\d+'
        Replacement = '${1}' + $verBanner
    },
    # "Current release: **1.3.2**" / "当前版本：**1.3.2**" / "版本 **1.3.2**。"
    @{
        Name        = 'bold version banner'
        Pattern     = '\*\*\d+\.\d+\.\d+\*\*'
        Replacement = '**' + $verBanner + '**'
    }
)

# ------------------------------------------------------------------ apply ---
$targets = @(
    (Join-Path $repoDir 'README.md'),
    (Join-Path $repoDir 'README.zh-CN.md'),
    (Join-Path $repoDir 'README.zh-TW.md'),
    (Join-Path $releaseDir 'README.md')
)

# The READMEs are UTF-8 without a BOM with CRLF line endings; WriteAllText keeps
# whatever newlines are already in the string.
$utf8NoBom = New-Object System.Text.UTF8Encoding($false)

$changedFiles = 0
$staleFiles   = 0

Write-Step $(if ($Check) { 'Checking README version references' } else { 'Syncing README version references' })
Write-Info "Binary: $verBinary   ASCII: $verAscii"

foreach ($path in $targets) {
    if (-not (Test-Path -LiteralPath $path)) {
        Write-Warn2 "not found, skipped: $path"
        continue
    }

    $relName = $path.Substring($repoDir.Length).TrimStart([char]'\', [char]'/')
    $before  = [System.IO.File]::ReadAllText($path, [System.Text.Encoding]::UTF8)
    $after   = $before
    $hits    = 0

    foreach ($rule in $rules) {
        $n = ([regex]::Matches($after, $rule.Pattern)).Count
        if ($n -gt 0) {
            $after = [regex]::Replace($after, $rule.Pattern, $rule.Replacement)
            $hits += $n
        }
    }

    if ($after -eq $before) {
        Write-Ok "$relName - up to date"
        continue
    }

    # Show which lines move, so a surprising rewrite is obvious.
    $oldLines = $before -split "`r`n|`n"
    $newLines = $after  -split "`r`n|`n"
    for ($i = 0; $i -lt [Math]::Max($oldLines.Count, $newLines.Count); $i++) {
        $o = if ($i -lt $oldLines.Count) { $oldLines[$i] } else { '' }
        $n = if ($i -lt $newLines.Count) { $newLines[$i] } else { '' }
        if ($o -ne $n) {
            Write-Info ("  line {0}" -f ($i + 1))
            Write-Info "    - $($o.Trim())"
            Write-Info "    + $($n.Trim())"
        }
    }

    if ($Check) {
        Write-Err "$relName - STALE ($hits reference(s))"
        $staleFiles++
        continue
    }

    [System.IO.File]::WriteAllText($path, $after, $utf8NoBom)
    Write-Ok "$relName - updated ($hits reference(s))"
    $changedFiles++
}

Write-Step 'DONE'
if ($Check) {
    if ($staleFiles -gt 0) {
        Write-Err "$staleFiles file(s) out of date - run sync-readme-version.ps1 to fix"
        exit 1
    }
    Write-Ok 'all READMEs match sdk_version.ini'
    exit 0
}

if ($changedFiles -eq 0) {
    Write-Info 'nothing to do'
}
else {
    Write-Ok "$changedFiles file(s) updated"
}
exit 0
