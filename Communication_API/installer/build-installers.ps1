<#
.SYNOPSIS
    Build the FATEK SDK installers (Binary and ASCII, x86 and x64).

.DESCRIPTION
    Each protocol/architecture combination is configured, built and installed
    into its own CMake install trees, then packaged by its own NSIS script:

        install/<arch>/binary            install_binding/<arch>/binary
        install/<arch>/ascii             install_binding/<arch>/ascii

    The NSIS scripts only copy those trees verbatim, so nothing is packaged
    from the build directory or from the source tree. Documentation is not
    packaged.

    Up to four independent .exe files are produced:
        installer\Fatek_Binary_x86_Setup_V<ver>.exe
        installer\Fatek_Binary_x64_Setup_V<ver>.exe
        installer\Fatek_ASCII_x86_Setup_V<ver>.exe
        installer\Fatek_ASCII_x64_Setup_V<ver>.exe

.PARAMETER Arch
    x64 (default), x86, or Both. Python bindings need a Python whose bitness
    matches the target; when none is found for an architecture the bindings
    are disabled for that architecture (the SDK still builds).

.PARAMETER Config
    Release (default), Debug, RelWithDebInfo, MinSizeRel.

.PARAMETER Protocol
    Both (default), Binary or Ascii - which installer(s) to produce.

.PARAMETER PythonRootX64
    Root of the 64-bit Python to build the bindings against, e.g.
    C:\Python312. Empty = let CMake auto-detect.

.PARAMETER PythonRootX86
    Root of the 32-bit Python for x86 builds, e.g. C:\Python312-32.
    When empty, an x86 build falls back to auto-detection and disables the
    Python bindings if no 32-bit interpreter is present.

.PARAMETER Clean
    Remove the build/install trees first.

.PARAMETER PackageOnly
    Skip the CMake build/install and only re-run makensis on existing trees.

.EXAMPLE
    powershell -ExecutionPolicy Bypass -File installer\build-installers.ps1 -Arch Both

.EXAMPLE
    powershell -ExecutionPolicy Bypass -File installer\build-installers.ps1 -Arch Both `
    -PythonRootX64 C:\Python312 -PythonRootX86 C:\Python312-32
#>
[CmdletBinding()]
param(
    [ValidateSet('x86', 'x64', 'Both')]
    [string]$Arch = 'x64',

    [ValidateSet('Debug', 'Release', 'RelWithDebInfo', 'MinSizeRel')]
    [string]$Config = 'Release',

    [ValidateSet('Both', 'Binary', 'Ascii')]
    [string]$Protocol = 'Both',

    # Python used for the bindings, per architecture. Empty = auto-detect.
    [string]$PythonRootX64 = '',
    [string]$PythonRootX86 = '',

    # Qt runtime bundled next to the debug tool. Empty = skip.
    [string]$QtPathBinary = 'C:\Qt\Qt5.15.17\5.15.17\msvc2019\bin',
    [string]$QtPathAscii  = 'C:\Qt\6.8.3\msvc2022_64\bin',

    [switch]$Clean,

    # Skip the CMake build/install and only re-run makensis on existing trees.
    [switch]$PackageOnly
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

function Get-VsPlatform([string]$a) { if ($a -eq 'x86') { 'Win32' } else { 'x64' } }

# ---------------------------------------------------------------- version ---
# sdk_version.ini at the repository root is the single source of truth for the
# released version (the CMake build and the HTML manuals read the same file).
# Parsing it here keeps the installer file name and its version resource in
# step with the binaries without a second place to edit.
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
        $result[$flavour] = [pscustomobject]@{
            Short = "$($parts[0]).$($parts[1]).$($parts[2])"
            Full  = "$($parts[0]).$($parts[1]).$($parts[2]).$($parts[3])"
        }
    }
    return $result
}

$sdkVersion = Read-SdkVersion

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
# The .nsi filenames are fixed; the architecture is passed via /DARCH.
$protocols = @()
if ($Protocol -eq 'Both' -or $Protocol -eq 'Binary') {
    $protocols += [pscustomobject]@{
        Name      = 'Binary'
        Protocol  = 'BINARY'
        Flavour   = 'binary'
        Nsi       = 'Fatek_Binary_Installer.nsi'
        ExePrefix = 'Fatek_Binary'
        QtPath    = $QtPathBinary
    }
}
if ($Protocol -eq 'Both' -or $Protocol -eq 'Ascii') {
    $protocols += [pscustomobject]@{
        Name      = 'ASCII'
        Protocol  = 'ASCII'
        Flavour   = 'ascii'
        Nsi       = 'Fatek_ASCII_Installer.nsi'
        ExePrefix = 'Fatek_ASCII'
        QtPath    = $QtPathAscii
    }
}

$arches = switch ($Arch) { 'Both' { @('x86', 'x64') } default { @($Arch) } }

# ------------------------------------------------------------------ docs ---
# The SDK manual is generated from Markdown (docs/manual/*.md) into static HTML
# under docs/build/manual/<flavour>. CMake installs the matching flavour into
# <install>/docs, so it has to exist before configure/install runs.
function Build-Manuals {
    if ($PackageOnly) { return }

    $builder = Join-Path $srcDir 'docs\manual\build_docs.py'
    if (-not (Test-Path -LiteralPath $builder)) {
        Write-Info 'docs/manual/build_docs.py not found - skipping manual build'
        return
    }

    Write-Step 'Generating HTML manuals'

    # Prefer an interpreter that already has the 'markdown' package.
    $candidates = @()
    if ($env:MPLC_DOCS_PYTHON) { $candidates += $env:MPLC_DOCS_PYTHON }
    $candidates += 'python'

    $ok = $false
    foreach ($exe in $candidates) {
        try {
            & $exe $builder 2>&1 | ForEach-Object { Write-Info $_ }
            if ($LASTEXITCODE -eq 0) { $ok = $true; break }
        }
        catch {
            Write-Info "  ($exe failed: $($_.Exception.Message))"
        }
    }

    if (-not $ok) {
        Write-Err 'manual generation failed - needs python with "pip install markdown"'
        Write-Err 'the SDK will install without documentation'
    }
}

Build-Manuals

# --------------------------------------------------------------- builder ---
$produced = @()

foreach ($a in $arches) {
    $vsPlatform = Get-VsPlatform $a
    $pythonRoot = if ($a -eq 'x86') { $PythonRootX86 } else { $PythonRootX64 }
    $targetBits = if ($a -eq 'x86') { 32 } else { 64 }

    foreach ($t in $protocols) {
        Write-Step "Building $($t.Name) ($a / $Config)"

        $buildDir   = Join-Path $srcDir "build-$($t.Flavour)-$a"
        $installDir = Join-Path $srcDir "install\$a\$($t.Flavour)"

        if ($Clean -and -not $PackageOnly) {
            foreach ($d in @($buildDir, $installDir)) {
                if (Test-Path -LiteralPath $d) {
                    Write-Info "removing $d"
                    Remove-Item -LiteralPath $d -Recurse -Force
                }
            }
        }

        if (-not $PackageOnly) {
            # ---- Python bindings ----
            # The interpreter must match the target architecture. Prefer an
            # explicit -PythonRootX86/-PythonRootX64; otherwise auto-detect and
            # disable the bindings when no matching interpreter is present.
            $bindingsArg = @()

            if ($pythonRoot) {
                if (-not (Test-Path -LiteralPath $pythonRoot)) {
                    Write-Err "Python root not found: $pythonRoot"
                    exit 1
                }
                $exe = Join-Path $pythonRoot 'python.exe'
                if (-not (Test-Path -LiteralPath $exe)) {
                    $exe = Join-Path $pythonRoot 'tools\python.exe'
                }
                if (Test-Path -LiteralPath $exe) {
                    $bits = & $exe -c "import struct;print(struct.calcsize('P')*8)" 2>$null
                    if ($bits -and ([int]$bits.Trim() -ne $targetBits)) {
                        Write-Err "$exe is $($bits.Trim())-bit but the target is $targetBits-bit."
                        exit 1
                    }
                }
                Write-Info "python ($a): $pythonRoot"
                $bindingsArg = @("-DPython_ROOT_DIR=$pythonRoot")
            }
            else {
                # Auto-detect, then pin the interpreter we verified. CMake's
                # FindPython also searches the registry, so leaving it to its
                # own devices can pick a different install than the one whose
                # bitness we just checked (and the resulting .pyd then fails to
                # import). Passing Python_ROOT_DIR removes that ambiguity.
                $auto = $null
                foreach ($cand in @((Get-Command python  -ErrorAction SilentlyContinue).Source,
                                    (Get-Command python3 -ErrorAction SilentlyContinue).Source)) {
                    if (-not $cand) { continue }
                    $bits = & $cand -c "import struct;print(struct.calcsize('P')*8)" 2>$null
                    if ($bits -and ([int]$bits.Trim() -eq $targetBits)) { $auto = $cand; break }
                }
                if ($auto) {
                    # A venv or the py launcher reports the interpreter that
                    # is really used, but CMake needs the base installation
                    # (the one that has Lib\ and python3xx.dll). Ask Python
                    # for sys.base_prefix instead of guessing from the path.
                    $autoRoot = Split-Path -Parent $auto
                    $baseRoot = & $auto -c "import sys;print(sys.base_prefix)" 2>$null
                    if ($baseRoot) { $baseRoot = $baseRoot.Trim() }
                    if ($baseRoot -and (Test-Path -LiteralPath (Join-Path $baseRoot 'Lib'))) {
                        $autoRoot = $baseRoot
                    }

                    if (Test-Path -LiteralPath (Join-Path $autoRoot 'Lib')) {
                        Write-Info "python ($a): auto-detected $autoRoot"
                        $bindingsArg = @("-DPython_ROOT_DIR=$autoRoot")
                    }
                    else {
                        Write-Info "python ($a): auto-detected $auto (no Lib beside it, letting CMake resolve)"
                    }
                }
                else {
                    Write-Info "python ($a): no $targetBits-bit interpreter found -> BUILD_PYTHON_BINDINGS=OFF"
                    $bindingsArg = @('-DBUILD_PYTHON_BINDINGS=OFF')
                }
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
            Write-Ok "installed -> $installDir (+ install_binding\$a\$($t.Flavour))"
        }

        # ---- package ----
        Write-Step "Packaging $($t.Name) ($a)"
        $nsi = Join-Path $installerDir $t.Nsi
        if (-not (Test-Path -LiteralPath $nsi)) { Write-Err "missing $nsi"; exit 1 }

        Push-Location $installerDir
        try {
            $nsisArgs = @("/DARCH=$a")
            # Version from sdk_version.ini, so the .nsi never hard-codes it.
            $ver = $sdkVersion[$t.Flavour]
            $nsisArgs += "/DPRODUCT_VERSION=$($ver.Short)"
            $nsisArgs += "/DPRODUCT_VERSION_NUM=$($ver.Full)"
            if ($t.QtPath -and (Test-Path -LiteralPath (Join-Path $t.QtPath '..\plugins\platforms'))) {
                $nsisArgs += "/DQT_PATH=$($t.QtPath)"
            }
            else {
                if ($t.QtPath) {
                    Write-Info "Qt runtime not found at '$($t.QtPath)' -> packaging without it"
                }
                $nsisArgs += '/DNO_QT'
            }

            $nsisArgs += $t.Nsi
            Write-Info ('makensis ' + ($nsisArgs -join ' '))
            Invoke-Native $makensis @nsisArgs
            Assert-ExitCode 'makensis'
        }
        finally { Pop-Location }

        # OutFile is "<Prefix>_<arch>_Setup_V<version>.exe".
        $exe = Get-ChildItem -LiteralPath $installerDir -Filter "$($t.ExePrefix)_${a}_Setup_V*.exe" |
               Sort-Object LastWriteTime -Descending |
               Select-Object -First 1
        if ($exe) {
            $produced += $exe.FullName
            Write-Ok "package: $($exe.FullName)"
        }
        else {
            Write-Err "no installer produced for $($t.Name) $a"
        }
    }
}

Write-Step 'DONE'
foreach ($p in $produced) { Write-Info $p }
