<#
.SYNOPSIS
    Build the two independent FATEK SDK installers (Binary and ASCII).

.DESCRIPTION
    Each protocol is configured, built and installed into its own CMake
    install trees, then packaged by its own NSIS script:

        install/<arch>/binary            install_binding/<arch>/binary
        install/<arch>/ascii             install_binding/<arch>/ascii

    The NSIS scripts only copy those trees verbatim, so nothing is packaged
    from the build directory or from the source tree.

    Two separate .exe files are produced:
        installer\MPlc_Binary_Setup_V<ver>.exe
        installer\FBsSDK_ASCII_Setup_V<ver>.exe

.PARAMETER Arch
    x86 or x64 (default x64). Python bindings require the target bitness to
    match the installed Python; with x86 they are skipped automatically.

.PARAMETER Config
    Release (default), Debug, RelWithDebInfo, MinSizeRel.

.PARAMETER Protocol
    Both (default), Binary or Ascii — which installer(s) to produce.

.PARAMETER Clean
    Remove the build/install trees first.

.EXAMPLE
    powershell -ExecutionPolicy Bypass -File installer\build-installers.ps1

.EXAMPLE
    powershell -ExecutionPolicy Bypass -File installer\build-installers.ps1 -Arch x86 -Protocol Binary
#>
[CmdletBinding()]
param(
    [ValidateSet('x86', 'x64')]
    [string]$Arch = 'x64',

    [ValidateSet('Debug', 'Release', 'RelWithDebInfo', 'MinSizeRel')]
    [string]$Config = 'Release',

    [ValidateSet('Both', 'Binary', 'Ascii')]
    [string]$Protocol = 'Both',

    [switch]$Clean,

    # Skip the CMake build/install and only re-run makensis on existing trees.
    [switch]$PackageOnly,

    # Qt runtime folders bundled next to the debug tool. Pass empty to skip.
    [string]$QtPathBinary = 'C:\Qt\Qt5.15.17\5.15.17\msvc2019\bin',
    [string]$QtPathAscii  = 'C:\Qt\6.8.3\msvc2022_64\bin'
)

$ErrorActionPreference = 'Stop'

if (Get-Variable -Name PSNativeCommandUseErrorActionPreference -ErrorAction SilentlyContinue) {
    $PSNativeCommandUseErrorActionPreference = $false
}

function Invoke-Native {
    param(
        [Parameter(Mandatory)][string]$Exe,
        [Parameter(ValueFromRemainingArguments = $true)][string[]]$Arguments
    )
    $saved = $ErrorActionPreference
    $ErrorActionPreference = 'Continue'
    try { & $Exe @Arguments } finally { $ErrorActionPreference = $saved }
}

function Write-Step([string]$Text) {
    Write-Host ''
    Write-Host ('=' * 74) -ForegroundColor DarkCyan
    Write-Host "  $Text" -ForegroundColor Cyan
    Write-Host ('=' * 74) -ForegroundColor DarkCyan
}
function Write-Info([string]$T) { Write-Host "  $T" -ForegroundColor Gray }
function Write-Ok([string]$T)   { Write-Host "  [OK] $T" -ForegroundColor Green }
function Write-Err([string]$T)  { Write-Host "  [XX] $T" -ForegroundColor Red }

function Assert-ExitCode([string]$What) {
    if ($LASTEXITCODE -ne 0) {
        Write-Err "$What failed (exit $LASTEXITCODE)"
        exit $LASTEXITCODE
    }
}

# ------------------------------------------------------------------ paths ---
$scriptDir  = Split-Path -Parent $MyInvocation.MyCommand.Path   # ...\installer
$srcDir     = Split-Path -Parent $scriptDir                     # ...\Communication_API
$installerDir = $scriptDir

$vsPlatform = switch ($Arch) { 'x86' { 'Win32' } 'x64' { 'x64' } }

function Find-NSIS {
    $candidates = @(
        "${env:ProgramFiles(x86)}\NSIS\makensis.exe",
        "$env:ProgramFiles\NSIS\makensis.exe"
    )
    foreach ($c in $candidates) { if (Test-Path -LiteralPath $c) { return $c } }
    $cmd = Get-Command makensis -ErrorAction SilentlyContinue
    if ($cmd) { return $cmd.Source }
    return $null
}

$makensis = Find-NSIS
if (-not $makensis) {
    Write-Err 'makensis.exe not found. Install NSIS (https://nsis.sourceforge.io) and retry.'
    exit 1
}

# ------------------------------------------------------------- protocols ---
$targets = @()
if ($Protocol -eq 'Both' -or $Protocol -eq 'Binary') {
    $targets += [pscustomobject]@{
        Name       = 'Binary'
        Protocol   = 'BINARY'
        Flavour    = 'binary'
        Nsi        = 'MPlc_Binary_Installer.nsi'
        ExePrefix  = 'MPlc_Binary'
        QtPath     = $QtPathBinary
    }
}
if ($Protocol -eq 'Both' -or $Protocol -eq 'Ascii') {
    $targets += [pscustomobject]@{
        Name       = 'ASCII'
        Protocol   = 'ASCII'
        Flavour    = 'ascii'
        Nsi        = 'FBsSDK_ASCII_Installer.nsi'
        ExePrefix  = 'FBsSDK_ASCII'
        QtPath     = $QtPathAscii
    }
}

# --------------------------------------------------------------- builder ---
$produced = @()

foreach ($t in $targets) {
    Write-Step "Building $($t.Name) ($Arch / $Config)"

    $buildDir   = Join-Path $srcDir "build-$($t.Flavour)-$Arch"
    $installDir = Join-Path $srcDir "install\$Arch\$($t.Flavour)"

    if ($Clean -and -not $PackageOnly) {
        foreach ($d in @($buildDir, $installDir)) {
            if (Test-Path -LiteralPath $d) {
                Write-Info "removing $d"
                Remove-Item -LiteralPath $d -Recurse -Force
            }
        }
    }

    if (-not $PackageOnly) {
        # Python bindings: pybind11 needs the Python bitness to match the target.
        $targetBits = if ($Arch -eq 'x86') { 32 } else { 64 }
        $pythonBits = 0
        try {
            $pyExe = (Get-Command python -ErrorAction Stop).Source
            $bits = & $pyExe -c "import struct,sys;print(struct.calcsize('P')*8)"
            if ($bits) { $pythonBits = [int]$bits.Trim() }
        }
        catch { $pythonBits = 0 }

        $bindingsArg = @()
        if ($pythonBits -ne 0 -and $pythonBits -ne $targetBits) {
            Write-Info "python is $pythonBits-bit, target is $targetBits-bit -> BUILD_PYTHON_BINDINGS=OFF"
            $bindingsArg = @('-DBUILD_PYTHON_BINDINGS=OFF')
        }

        # ---- configure ----
        $cfgArgs = @(
            '-S', $srcDir,
            '-B', $buildDir,
            '-G', 'Visual Studio 18 2026',
            '-A', $vsPlatform,
            "-DFATEK_PROTOCOL=$($t.Protocol)",
            "-DCMAKE_INSTALL_PREFIX=$installDir",
            '-DINSTALL_LIBRARY_SOURCES=ON',
            '-DINSTALL_BINDINGS=ON'
        ) + $bindingsArg
        Write-Info ('cmake ' + ($cfgArgs -join ' '))
        Invoke-Native cmake @cfgArgs
        Assert-ExitCode 'configure'

        # ---- build ----
        Write-Info "cmake --build $buildDir --config $Config --parallel"
        Invoke-Native cmake --build $buildDir --config $Config --parallel
        Assert-ExitCode 'build'

        # ---- install (SDK + separate binding prefix) ----
        Write-Info "cmake --install $buildDir --config $Config"
        Invoke-Native cmake --install $buildDir --config $Config
        Assert-ExitCode 'install'
        Write-Ok "installed -> $installDir (+ install_binding\$Arch\$($t.Flavour))"
    }

    # ---- package ----
    Write-Step "Packaging $($t.Name)"
    $nsi = Join-Path $installerDir $t.Nsi
    if (-not (Test-Path -LiteralPath $nsi)) { Write-Err "missing $nsi"; exit 1 }

    Push-Location $installerDir
    try {
        $nsisArgs = @("/DARCH=$Arch")
        if ($t.QtPath) {
            if (Test-Path -LiteralPath (Join-Path $t.QtPath '..\plugins\platforms')) {
                $nsisArgs += "/DQT_PATH=$($t.QtPath)"
            }
            else {
                Write-Info "Qt runtime not found at '$($t.QtPath)' -> packaging without it"
                $nsisArgs += '/DNO_QT'
            }
        }
        else { $nsisArgs += '/DNO_QT' }

        $nsisArgs += $t.Nsi
        Write-Info ('makensis ' + ($nsisArgs -join ' '))
        Invoke-Native $makensis @nsisArgs
        Assert-ExitCode 'makensis'
    }
    finally { Pop-Location }

    # OutFile is "<Base>_Setup_V<version>.exe"; match this protocol's prefix so
    # packaging Binary never reports the ASCII .exe and vice versa.
    $exe = Get-ChildItem -LiteralPath $installerDir -Filter "$($t.ExePrefix)_Setup_V*.exe" |
           Sort-Object LastWriteTime -Descending |
           Select-Object -First 1
    if ($exe) { $produced += $exe.FullName; Write-Ok "package: $($exe.FullName)" }
    else { Write-Err "no installer produced for $($t.Name)" }
}

Write-Step 'DONE'
foreach ($p in $produced) { Write-Info $p }
