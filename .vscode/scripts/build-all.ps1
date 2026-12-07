<#
.SYNOPSIS
    Build every FATEK SDK combination in one go.

.DESCRIPTION
    Configures, builds and installs all four protocol/architecture combinations
    from a single command:

        BINARY x x86   BINARY x x64   ASCII x x86   ASCII x x64

    Each combination gets its own build and install tree, mirroring what
    installer\build-installers.ps1 uses, so a later packaging run can reuse the
    output without rebuilding:

        build-<flavour>-<arch>
        install\<arch>\<flavour>

    This script only BUILDS. It does not run makensis; use
    installer\build-installers.ps1 -PackageOnly to package the trees afterwards.

    A summary table is printed at the end. The script exits non-zero if any
    combination failed, but it keeps going so one broken configuration does not
    hide the state of the other three.

.PARAMETER Protocol
    Both (default), Binary or Ascii.

.PARAMETER Arch
    Both (default), x86 or x64.

.PARAMETER Config
    Release (default), Debug, RelWithDebInfo or MinSizeRel.

.PARAMETER Clean
    Delete the build and install trees for each combination first.

.PARAMETER PythonBindings
    Auto (default) turns the bindings off for a combination whose target
    bitness does not match the available Python.
    Off never builds them.
    ForceOn always tries (configure will fail on a bitness mismatch).

.PARAMETER PythonRootX64
    Root of the 64-bit Python to build bindings against. Empty = auto-detect.

.PARAMETER PythonRootX86
    Root of the 32-bit Python for x86 builds. Empty = auto-detect, which
    normally finds only a 64-bit interpreter and therefore disables the
    bindings for x86.

.PARAMETER NoBuild
    Configure only.

.PARAMETER NoInstall
    Build but do not install.

.EXAMPLE
    powershell -ExecutionPolicy Bypass -File .vscode\scripts\build-all.ps1

.EXAMPLE
    powershell -ExecutionPolicy Bypass -File .vscode\scripts\build-all.ps1 `
        -Arch x64 -Protocol Ascii -Config Debug
#>
[CmdletBinding()]
param(
    [ValidateSet('Both', 'Binary', 'Ascii')]
    [string]$Protocol = 'Both',

    [ValidateSet('Both', 'x86', 'x64')]
    [string]$Arch = 'Both',

    [ValidateSet('Debug', 'Release', 'RelWithDebInfo', 'MinSizeRel')]
    [string]$Config = 'Release',

    [ValidateSet('Auto', 'ForceOn', 'Off')]
    [string]$PythonBindings = 'Auto',

    [string]$PythonRootX64 = '',
    [string]$PythonRootX86 = '',

    # Empty => the Communication_API folder that contains this script's repo.
    [string]$SourceDir = '',

    [string]$Generator = '',

    [switch]$Clean,
    [switch]$NoBuild,
    [switch]$NoInstall
)

$ErrorActionPreference = 'Stop'

# Native tools write warnings to stderr; under PowerShell 5.1 with
# $ErrorActionPreference='Stop' that would abort the script, so all native
# calls go through Invoke-Native and rely on $LASTEXITCODE.
if (Get-Variable -Name PSNativeCommandUseErrorActionPreference -ErrorAction SilentlyContinue) {
    $PSNativeCommandUseErrorActionPreference = $false
}

function Invoke-Native {
    param(
        [Parameter(Mandatory)][string]$Exe,
        [Parameter(ValueFromRemainingArguments = $true)][string[]]$Args
    )
    $prev = $ErrorActionPreference
    $ErrorActionPreference = 'Continue'
    try {
        & $Exe @Args 2>&1 | ForEach-Object { Write-Host "    $_" }
    }
    finally {
        $ErrorActionPreference = $prev
    }
    return $LASTEXITCODE
}

function Write-Banner([string]$Text) {
    Write-Host ''
    Write-Host ('=' * 70) -ForegroundColor DarkCyan
    Write-Host "  $Text" -ForegroundColor Cyan
    Write-Host ('=' * 70) -ForegroundColor DarkCyan
}
function Write-Step([string]$Text) {
    Write-Host ''
    Write-Host ('-' * 70) -ForegroundColor DarkGray
    Write-Host "  $Text" -ForegroundColor White
    Write-Host ('-' * 70) -ForegroundColor DarkGray
}
function Write-Info([string]$T) { Write-Host "  $T" -ForegroundColor Gray }
function Write-Ok([string]$T)   { Write-Host "  [OK] $T" -ForegroundColor Green }
function Write-Err([string]$T)  { Write-Host "  [XX] $T" -ForegroundColor Red }
function Write-Warn2([string]$T){ Write-Host "  [!!] $T" -ForegroundColor Yellow }

# ------------------------------------------------------------- resolution ---

if ([string]::IsNullOrWhiteSpace($SourceDir)) {
    # This script lives in <repo>\.vscode\scripts\
    $repoRoot  = Split-Path -Parent (Split-Path -Parent $PSScriptRoot)
    $SourceDir = Join-Path $repoRoot 'Communication_API'
}
if (-not (Test-Path -LiteralPath (Join-Path $SourceDir 'CMakeLists.txt'))) {
    Write-Err "No CMakeLists.txt in source dir: $SourceDir"
    exit 1
}
$SourceDir = [System.IO.Path]::GetFullPath($SourceDir)

$cmake = Get-Command cmake -ErrorAction SilentlyContinue
if (-not $cmake) { Write-Err 'cmake was not found on PATH.'; exit 1 }

function Resolve-VSGenerator {
    if (-not [string]::IsNullOrWhiteSpace($Generator)) { return $Generator }
    $root = 'C:\Program Files\Microsoft Visual Studio'
    if (Test-Path -LiteralPath $root) {
        $vswhere = Join-Path ${env:ProgramFiles(x86)} 'Microsoft Visual Studio\Installer\vswhere.exe'
        if (Test-Path -LiteralPath $vswhere) {
            $ver = & $vswhere -latest -property installationVersion 2>$null
            if ($ver) {
                $major = ($ver -split '\.')[0]
                if ($major -ge 18) { return 'Visual Studio 18 2026' }
                if ($major -eq 17) { return 'Visual Studio 17 2022' }
                if ($major -eq 16) { return 'Visual Studio 16 2019' }
            }
        }
    }
    return 'Visual Studio 17 2022'
}

function Get-PythonBits([string]$root) {
    if ([string]::IsNullOrWhiteSpace($root)) { return 0 }
    $exe = Join-Path $root 'python.exe'
    if (-not (Test-Path -LiteralPath $exe)) { $exe = Join-Path $root 'tools\python.exe' }
    if (-not (Test-Path -LiteralPath $exe)) { return 0 }
    $prev = $ErrorActionPreference; $ErrorActionPreference = 'Continue'
    try {
        $out = & $exe -c "import struct;print(struct.calcsize('P')*8)" 2>&1
    }
    finally { $ErrorActionPreference = $prev }
    if ("$out" -match '^\s*(32|64)\s*$') { return [int]$Matches[1] }
    return 0
}

function Get-DefaultPythonBits {
    $prev = $ErrorActionPreference; $ErrorActionPreference = 'Continue'
    try {
        $out = & python -c "import struct;print(struct.calcsize('P')*8)" 2>&1
    }
    finally { $ErrorActionPreference = $prev }
    if ("$out" -match '^\s*(32|64)\s*$') { return [int]$Matches[1] }
    return 0
}

# ------------------------------------------------------------------ plan ----

$flavours = switch ($Protocol) {
    'Binary' { @(@{ Name = 'BINARY'; Flavour = 'binary' }) }
    'Ascii'  { @(@{ Name = 'ASCII';  Flavour = 'ascii'  }) }
    default  { @(@{ Name = 'BINARY'; Flavour = 'binary' },
                 @{ Name = 'ASCII';  Flavour = 'ascii'  }) }
}
$arches = switch ($Arch) {
    'x86'   { @('x86') }
    'x64'   { @('x64') }
    default { @('x86', 'x64') }
}

$vsGenerator = Resolve-VSGenerator
$defaultPythonBits = Get-DefaultPythonBits

Write-Banner 'FATEK SDK: build ALL combinations'
Write-Info "cmake          : $($cmake.Source)"
Write-Info "source dir     : $SourceDir"
Write-Info "generator      : $vsGenerator"
Write-Info "config         : $Config"
Write-Info "protocols      : $(($flavours | ForEach-Object { $_.Name }) -join ', ')"
Write-Info "architectures  : $($arches -join ', ')"
Write-Info "python (host)  : $(if ($defaultPythonBits) { "$defaultPythonBits-bit" } else { 'unknown' })"

$results = @()

foreach ($a in $arches) {
    $vsPlatform = if ($a -eq 'x86') { 'Win32' } else { 'x64' }
    $targetBits = if ($a -eq 'x86') { 32 } else { 64 }

    foreach ($f in $flavours) {
        $label     = "$($f.Name) / $a"
        $buildDir  = Join-Path $SourceDir "build-$($f.Flavour)-$a"
        $installDir = Join-Path $SourceDir "install\$a\$($f.Flavour)"

        Write-Step "Building $label ($Config)"

        $record = [pscustomobject]@{
            Target   = $label
            Configure = 'not run'
            Build     = 'not run'
            Install   = 'not run'
            Time      = $null
        }
        $sw = [System.Diagnostics.Stopwatch]::StartNew()

        # ---- clean ----
        if ($Clean) {
            foreach ($d in @($buildDir, $installDir)) {
                if (Test-Path -LiteralPath $d) {
                    Write-Info "removing $d"
                    try { Remove-Item -LiteralPath $d -Recurse -Force -ErrorAction Stop }
                    catch {
                        Write-Err "could not remove '$d' (locked?). Close any running exe / VS / terminal."
                        $record.Configure = 'FAILED (clean)'
                        $sw.Stop(); $record.Time = $sw.Elapsed
                        $results += $record
                        continue
                    }
                }
            }
        }

        # ---- python bindings gate ----
        $bindingsArg = @()
        if ($PythonBindings -eq 'Off') {
            $bindingsArg = @('-DBUILD_PYTHON_BINDINGS=OFF')
        }
        elseif ($PythonBindings -eq 'ForceOn') {
            $bindingsArg = @('-DBUILD_PYTHON_BINDINGS=ON')
        }
        else {
            $root = if ($a -eq 'x86') { $PythonRootX86 } else { $PythonRootX64 }
            $bits = if ($root) { Get-PythonBits $root } else { $defaultPythonBits }
            if ($bits -ne 0 -and $bits -ne $targetBits) {
                Write-Warn2 "Python is $bits-bit but target is $targetBits-bit -> BUILD_PYTHON_BINDINGS=OFF"
                $bindingsArg = @('-DBUILD_PYTHON_BINDINGS=OFF')
            }
            elseif ($bits -eq 0) {
                # No interpreter of known bitness: let CMake decide.
                Write-Info 'python: bitness unknown, leaving the bindings to CMake'
            }
            else {
                Write-Info "python: $bits-bit matches target"
            }
        }

        # ---- configure ----
        $cfgArgs = @(
            '-S', $SourceDir,
            '-B', $buildDir,
            '-G', $vsGenerator,
            '-A', $vsPlatform,
            "-DFATEK_PROTOCOL=$($f.Name)",
            "-DCMAKE_INSTALL_PREFIX=$installDir"
        ) + $bindingsArg

        Write-Info ('cmake ' + ($cfgArgs -join ' '))
        $rc = Invoke-Native cmake @cfgArgs
        if ($rc -ne 0) {
            Write-Err "configure failed for $label (exit $rc)"
            $record.Configure = 'FAILED'
            $sw.Stop(); $record.Time = $sw.Elapsed
            $results += $record
            continue
        }
        $record.Configure = 'ok'
        Write-Ok 'configure'

        # ---- build ----
        if ($NoBuild) {
            $sw.Stop(); $record.Time = $sw.Elapsed
            $results += $record
            continue
        }

        Write-Info "cmake --build $buildDir --config $Config --parallel"
        $rc = Invoke-Native cmake --build $buildDir --config $Config --parallel
        if ($rc -ne 0) {
            Write-Err "build failed for $label (exit $rc)"
            $record.Build = 'FAILED'
            $sw.Stop(); $record.Time = $sw.Elapsed
            $results += $record
            continue
        }
        $record.Build = 'ok'
        Write-Ok 'build'

        # ---- install ----
        if ($NoInstall) {
            $sw.Stop(); $record.Time = $sw.Elapsed
            $results += $record
            continue
        }

        Write-Info "cmake --install $buildDir --config $Config"
        $rc = Invoke-Native cmake --install $buildDir --config $Config
        if ($rc -ne 0) {
            Write-Err "install failed for $label (exit $rc)"
            $record.Install = 'FAILED'
            $sw.Stop(); $record.Time = $sw.Elapsed
            $results += $record
            continue
        }
        $record.Install = 'ok'
        Write-Ok "installed -> $installDir"

        $sw.Stop(); $record.Time = $sw.Elapsed
        $results += $record
    }
}

# ------------------------------------------------------------------ summary -

Write-Banner 'Summary'

$fmt = '{0,-18} {1,-11} {2,-8} {3,-9} {4,8}'
Write-Host ($fmt -f 'TARGET', 'CONFIGURE', 'BUILD', 'INSTALL', 'TIME') -ForegroundColor White
Write-Host ('-' * 60) -ForegroundColor DarkGray
foreach ($r in $results) {
    $color = if ($r.Configure -eq 'ok' -and $r.Build -in @('ok', 'not run') -and $r.Install -in @('ok', 'not run')) {
        'Green'
    } else { 'Red' }
    $t = if ($r.Time) { '{0:n1}s' -f $r.Time.TotalSeconds } else { '-' }
    Write-Host ($fmt -f $r.Target, $r.Configure, $r.Build, $r.Install, $t) -ForegroundColor $color
}

$failed = @($results | Where-Object {
    $_.Configure -eq 'FAILED' -or $_.Build -eq 'FAILED' -or $_.Install -eq 'FAILED'
})

Write-Host ''
if ($failed.Count -gt 0) {
    Write-Err "$($failed.Count) of $($results.Count) combination(s) FAILED:"
    foreach ($r in $failed) { Write-Err "  - $($r.Target)" }
    exit 1
}

Write-Ok "All $($results.Count) combination(s) completed ($Config)."
if ($NoBuild) {
    Write-Info 'Configure-only run: nothing was compiled or installed.'
}
elseif ($NoInstall) {
    Write-Info 'Install skipped (-NoInstall): build trees exist but install trees were not refreshed.'
}
else {
    Write-Info 'Install trees are ready for packaging:'
    Write-Info '  installer\build-installers.ps1 -PackageOnly -Arch Both -Protocol Both'
}
exit 0
