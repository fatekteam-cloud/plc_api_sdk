#Requires -Version 5.1
<#
.SYNOPSIS
    Copy the built installers into the release tree.

.DESCRIPTION
    build-installers.ps1 writes its .exe files into Communication_API\installer\.
    This script copies them to

        <repo>\release\<version>\<Protocol>\<arch>\Fatek_<Protocol>_<arch>_Setup_V<version>.exe

    where <version> comes from Communication_API\sdk_version.ini - the same
    single source of truth the CMake build, the installers and the HTML manuals
    read. Nothing is typed here, so the folder name always matches the
    installer that ends up inside it.

    Binary and ASCII are versioned independently. When their versions differ,
    each protocol gets its own <version> folder.

    After copying, the script calls sync-readme-version.ps1, which stamps the
    same version into README.md, README.zh-CN.md, README.zh-TW.md and
    release\README.md. Publishing a release therefore also updates the
    documentation that describes it.

.PARAMETER Arch
    x64 (default), x86, or Both - which architectures to publish.

.PARAMETER Protocol
    Both (default), Binary or Ascii - which products to publish.

.PARAMETER Move
    Move the installers instead of copying them (leaves installer\ empty).

.PARAMETER Clean
    Delete any previous release tree for the versions being published first.

.EXAMPLE
    .\publish-release.ps1
    Publishes both protocols, both architectures, from the installers already
    present in installer\.

.EXAMPLE
    .\publish-release.ps1 -Protocol Ascii -Arch x64 -Clean
#>
[CmdletBinding()]
param(
    [ValidateSet('x64', 'x86', 'Both')]
    [string]$Arch = 'x64',

    [ValidateSet('Binary', 'Ascii', 'Both')]
    [string]$Protocol = 'Both',

    [switch]$Move,
    [switch]$Clean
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

# ------------------------------------------------------------------ paths ---
$scriptDir    = Split-Path -Parent $MyInvocation.MyCommand.Path   # ...\Communication_API\installer
$srcDir       = Split-Path -Parent $scriptDir                     # ...\Communication_API
$repoDir      = Split-Path -Parent $srcDir                        # repo root
$installerDir = $scriptDir
$releaseDir   = Join-Path $repoDir 'release'

# ---------------------------------------------------------------- version ---
# Same parsing rules as build-installers.ps1: 'key = value', ';'/'#' comments,
# '[section]' lines ignored.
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
        foreach ($part in @('major', 'minor', 'patch', 'build')) {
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

$sdkVersion = Read-SdkVersion

# ------------------------------------------------------------- selection ---
$archs = if ($Arch -eq 'Both') { @('x64', 'x86') } else { @($Arch) }

$products = @()
if ($Protocol -eq 'Both' -or $Protocol -eq 'Binary') {
    $products += [pscustomobject]@{ Name = 'Binary'; Flavour = 'binary' }
}
if ($Protocol -eq 'Both' -or $Protocol -eq 'Ascii') {
    $products += [pscustomobject]@{ Name = 'ASCII';  Flavour = 'ascii'  }
}

# ------------------------------------------------------------------ copy ---
if ($Clean) {
    # Remove previously published packages but keep the folder skeleton (the
    # .gitkeep files that track the layout in git). Binary and ASCII may share
    # a version folder, so de-duplicate.
    $versionDirs = $products |
        ForEach-Object { Join-Path $releaseDir $sdkVersion[$_.Flavour] } |
        Sort-Object -Unique
    foreach ($verDir in $versionDirs) {
        if (Test-Path -LiteralPath $verDir) {
            Write-Info "clean: removing packages under $verDir"
            Get-ChildItem -LiteralPath $verDir -Recurse -File |
                Where-Object { $_.Extension -in @('.exe', '.zip') } |
                ForEach-Object { Remove-Item -LiteralPath $_.FullName -Force }
        }
    }
}

$copied = @()
$missing = @()

foreach ($p in $products) {
    $ver = $sdkVersion[$p.Flavour]
    foreach ($a in $archs) {
        $exeName = "Fatek_$($p.Name)_${a}_Setup_V${ver}.exe"
        $source  = Join-Path $installerDir $exeName
        $destDir = Join-Path $releaseDir "$ver\$($p.Name)\$a"
        $dest    = Join-Path $destDir $exeName

        if (-not (Test-Path -LiteralPath $source)) {
            Write-Err "missing installer: $exeName (run build-installers.ps1 first)"
            $missing += $exeName
            continue
        }

        if (-not (Test-Path -LiteralPath $destDir)) {
            New-Item -ItemType Directory -Path $destDir -Force | Out-Null
        }
        # Keep the layout visible to git: the .exe files are ignored, so without
        # a .gitkeep a freshly published version folder would leave no trace.
        $gitkeep = Join-Path $destDir '.gitkeep'
        if (-not (Test-Path -LiteralPath $gitkeep)) {
            New-Item -ItemType File -Path $gitkeep -Force | Out-Null
        }

        if ($Move) {
            Move-Item -LiteralPath $source -Destination $dest -Force
        }
        else {
            Copy-Item -LiteralPath $source -Destination $dest -Force
        }
        Write-Ok "release\$ver\$($p.Name)\$a\$exeName"
        $copied += $dest
    }
}

Write-Step 'DONE'
foreach ($f in $copied) { Write-Info $f }
if ($missing.Count -gt 0) {
    Write-Err "$($missing.Count) installer(s) not found: $($missing -join ', ')"
    exit 1
}
if ($copied.Count -eq 0) {
    Write-Err 'nothing copied'
    exit 1
}

# ------------------------------------------------------------------ readmes ---
# Publishing a release is also the moment the documentation starts describing
# it, so stamp the version into README.md / README.zh-CN.md / README.zh-TW.md
# and release\README.md. Both scripts read sdk_version.ini, so the folders, the
# installer names and the text can never drift apart.
$syncScript = Join-Path $scriptDir 'sync-readme-version.ps1'
if (-not (Test-Path -LiteralPath $syncScript)) {
    Write-Err "sync-readme-version.ps1 not found: $syncScript"
    exit 1
}
$LASTEXITCODE = 0
& $syncScript
if ($LASTEXITCODE -ne 0) {
    Write-Err "sync-readme-version.ps1 failed (exit $LASTEXITCODE)"
    exit $LASTEXITCODE
}

