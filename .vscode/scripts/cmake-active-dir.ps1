<#
.SYNOPSIS
    Clean / Configure / Build / Install the CMake project that owns the
    currently active file's directory.

.DESCRIPTION
    Designed to be launched from a VS Code task, passing ${fileDirname}.
    If that directory has no CMakeLists.txt, the script walks up to the
    nearest parent that does (and reports which one it picked).

    Defaults are tuned for quick local testing:
      - Generator : auto-detected Visual Studio (newest installed)
      - Platform  : x86 (Win32)   <-- default on purpose
      - Config    : Release
      - Build dir : <src>/build-<arch>
      - Inst dir  : <src>/install/<arch>

.EXAMPLE
    powershell -NoProfile -ExecutionPolicy Bypass -File cmake-active-dir.ps1 `
        -SourceDir "F:\repo\Communication_API\packet_maker\src"
#>
[CmdletBinding()]
param(
    # Directory of the active file (VS Code ${fileDirname}). May point at a
    # subdirectory; the script resolves the nearest CMakeLists.txt upwards.
    [string]$SourceDir = '',

    # x86 => "Win32" platform for the Visual Studio generator.
    [ValidateSet('x86', 'x64', 'arm64')]
    [string]$Arch = 'x86',

    [ValidateSet('Debug', 'Release', 'RelWithDebInfo', 'MinSizeRel')]
    [string]$Config = 'Release',

    # Empty => <src>/build-<arch>
    [string]$BuildDir = '',

    # Empty => <src>/install/<arch>
    [string]$InstallDir = '',

    # Empty => auto-detect the newest installed Visual Studio generator.
    [string]$Generator = '',

    # Protocol flavour for this SDK: BINARY / ASCII / COMBINED.
    # Empty => do not pass -DFATEK_PROTOCOL at all (use the project's cache/default).
    [ValidateSet('', 'BINARY', 'ASCII', 'COMBINED')]
    [string]$FatekProtocol = '',

    # Extra -D... options for the configure step, e.g. -DCMAKE_BUILD_TYPE=...
    [string[]]$ExtraArgs = @(),

    # Python bindings (pybind11) require the Python interpreter's bitness to
    # match the target architecture. The default 64-bit Python cannot be linked
    # into an x86 build ("Python is 64-bit, chosen compiler is 32-bit").
    #   Auto    -> disable bindings automatically when arch/bitness mismatch
    #   ForceOn -> always try to build them
    #   Off     -> always disable them (-DBUILD_PYTHON_BINDINGS=OFF)
    [ValidateSet('Auto', 'ForceOn', 'Off')]
    [string]$PythonBindings = 'Auto',

    # Skip individual stages (useful for quick iteration).
    [switch]$NoClean,
    [switch]$NoBuild,
    [switch]$NoInstall
)

$ErrorActionPreference = 'Stop'

# Native tools (cmake, cl, link) routinely write WARNINGS to stderr. Under
# PowerShell 5.1 with $ErrorActionPreference='Stop', any native stderr output
# becomes a terminating NativeCommandError and aborts the script. So native
# invocations are funnelled through Invoke-Native, which relaxes the preference
# for the duration of the call and relies on $LASTEXITCODE instead.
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
    try {
        & $Exe @Arguments
    }
    finally {
        $ErrorActionPreference = $saved
    }
}

# ---------------------------------------------------------------- helpers ---
function Write-Step([string]$Text) {
    Write-Host ''
    Write-Host ('=' * 70) -ForegroundColor DarkCyan
    Write-Host "  $Text" -ForegroundColor Cyan
    Write-Host ('=' * 70) -ForegroundColor DarkCyan
}

function Write-Info([string]$Text) { Write-Host "  $Text" -ForegroundColor Gray }
function Write-Ok([string]$Text)   { Write-Host "  [OK] $Text" -ForegroundColor Green }
function Write-Warn2([string]$Text){ Write-Host "  [!!] $Text" -ForegroundColor Yellow }
function Write-Err([string]$Text)  { Write-Host "  [XX] $Text" -ForegroundColor Red }

function Assert-ExitCode([string]$What) {
    if ($LASTEXITCODE -ne 0) {
        Write-Err "$What failed with exit code $LASTEXITCODE"
        exit $LASTEXITCODE
    }
}

# Resolve the source directory that actually contains a CMakeLists.txt.
#
# A CMakeLists.txt is only usable as a *standalone* source tree if it can stand
# on its own. Several subdirectories in this repo are add_subdirectory()-only
# fragments (e.g. client_lib, cpp_wrapper, tests): they call project() but rely
# on the root for FATEK_PROTOCOL / cmake_minimum_required / global settings, so
# configuring them directly fails with
#   "Unknown FATEK_PROTOCOL" and "No cmake_minimum_required command is present".
#
# To make "active file dir" behave the way a user expects, such fragments are
# detected and the walk continues upward until a self-contained tree is found.
#
# DESIGN DECISION (intentional, do not "simplify" away):
#   packet_maker/ IS treated as a standalone tree and is configured on its own,
#   NOT redirected up to the root project. Its install() rules live in the root
#   CMakeLists, so running the task from packet_maker/ produces a build with an
#   empty install step. That is the point: it lets you verify that the library
#   genuinely builds in isolation (own .rc generation, own C standard/PIC
#   settings). Keep this behaviour.
function Test-StandaloneCMakeTree([string]$Dir) {
    $file = Join-Path $Dir 'CMakeLists.txt'
    if (-not (Test-Path -LiteralPath $file -PathType Leaf)) { return $false }
    $text = Get-Content -LiteralPath $file -Raw -ErrorAction SilentlyContinue
    if ([string]::IsNullOrWhiteSpace($text)) { return $false }

    # Hard requirement for a top-level CMake tree.
    # NOTE: -cmatch (case-sensitive) on purpose: PowerShell's default -match is
    # case-INsensitive, which would make "fatek_protocol.c" look like the
    # FATEK_PROTOCOL cache variable.
    if ($text -cnotmatch '(?im)^\s*cmake_minimum_required\s*\(') { return $false }

    # Fragments of this project that cannot configure on their own:

    # 1) They read FATEK_PROTOCOL but never declare it (root declares it).
    $usesProtocol = $text -cmatch 'FATEK_PROTOCOL'
    $declaresProtocol = $text -cmatch 'set\s*\(\s*FATEK_PROTOCOL'
    if ($usesProtocol -and -not $declaresProtocol) { return $false }

    # 2) They consume a version .rc generated by the ROOT into CMAKE_BINARY_DIR
    #    (e.g. ascii_protocol), so the file simply does not exist standalone.
    if ($text -cmatch '\$\{CMAKE_BINARY_DIR\}[^)\s]*\.rc') { return $false }

    # 3) They require an already-installed SDK (examples/*: find_package(MPlcSDK)).
    if ($text -cmatch 'find_package\s*\(\s*MPlcSDK') { return $false }

    # 3b) ...or they delegate to subdirectories that do (e.g. examples/ has no
    #     find_package itself, but examples/c does). Check one level down.
    foreach ($sub in (Get-ChildItem -LiteralPath $Dir -Directory -ErrorAction SilentlyContinue)) {
        $subFile = Join-Path $sub.FullName 'CMakeLists.txt'
        if (Test-Path -LiteralPath $subFile -PathType Leaf) {
            $subText = Get-Content -LiteralPath $subFile -Raw -ErrorAction SilentlyContinue
            if ($subText -cmatch 'find_package\s*\(\s*MPlcSDK') { return $false }
        }
    }

    return $true

    return $true
}

function Resolve-CMakeSourceDir([string]$Start) {
    if ([string]::IsNullOrWhiteSpace($Start)) {
        $Start = (Get-Location).Path
    }
    if (-not (Test-Path -LiteralPath $Start)) {
        throw "Path does not exist: $Start"
    }

    $dir = (Resolve-Path -LiteralPath $Start).Path

    # If a file path was passed by accident, use its parent directory.
    if (-not (Test-Path -LiteralPath $dir -PathType Container)) {
        $dir = Split-Path -Parent $dir
    }

    $original = $dir
    $levels = 0
    $skipped = @()
    while ($true) {
        $candidate = Join-Path $dir 'CMakeLists.txt'
        if (Test-Path -LiteralPath $candidate -PathType Leaf) {
            if (Test-StandaloneCMakeTree $dir) {
                if ($levels -gt 0) {
                    Write-Warn2 "No usable CMakeLists.txt in '$original'."
                    if ($skipped.Count -gt 0) {
                        Write-Warn2 "Skipped add_subdirectory-only fragment(s):"
                        foreach ($s in $skipped) { Write-Warn2 "    $s" }
                    }
                    Write-Warn2 "Using nearest self-contained project: '$dir'"
                }
                return $dir
            }
            $skipped += $dir
        }
        $parent = Split-Path -Parent $dir
        if ([string]::IsNullOrEmpty($parent) -or $parent -eq $dir) {
            $detail = if ($skipped.Count -gt 0) { " (found but not self-contained: $($skipped -join ', '))" } else { '' }
            throw "No self-contained CMake project found in '$original' or any parent directory.$detail"
        }
        $dir = $parent
        $levels++
        if ($levels -gt 8) {
            throw "No self-contained CMake project found near '$original' (gave up after 8 levels)."
        }
    }
}

# Pick the newest Visual Studio generator that this CMake build supports.
function Resolve-VSGenerator {
    $help = (Invoke-Native cmake --help 2>&1) | Out-String
    $matches = [regex]::Matches($help, 'Visual Studio (\d+) (\d{4})')
    if ($matches.Count -eq 0) {
        throw 'No Visual Studio generator found. Install Visual Studio + CMake integration.'
    }
    # Prefer the highest version number.
    $best = $matches |
        ForEach-Object { [pscustomobject]@{ Ver = [int]$_.Groups[1].Value; Name = $_.Value } } |
        Sort-Object Ver -Descending |
        Select-Object -First 1
    return $best.Name
}

# Detect the default Python interpreter's bitness. Returns 32, 64, or 0 (unknown).
function Get-DefaultPythonBits {
    $candidates = @()
    foreach ($name in @('python', 'python3')) {
        $cmd = Get-Command $name -ErrorAction SilentlyContinue
        if ($cmd) { $candidates += $cmd.Source }
    }
    # Also try the py launcher, which usually resolves the real interpreter.
    $py = Get-Command py -ErrorAction SilentlyContinue
    if ($py) { $candidates += $py.Source }

    foreach ($exe in $candidates) {
        $out = Invoke-Native $exe -c "import struct,sys;print(struct.calcsize('P')*8);print(sys.executable)" 2>&1
        $text = ($out | Out-String)
        if ($text -match '(?m)^\s*(32|64)\s*$') {
            return [pscustomobject]@{ Bits = [int]$Matches[1]; Exe = $exe }
        }
    }
    return [pscustomobject]@{ Bits = 0; Exe = '' }
}

# --------------------------------------------------------------- preamble ---
Write-Step 'CMake task: clean / configure / build / install'

$cmakeExe = (Get-Command cmake -ErrorAction SilentlyContinue)
if (-not $cmakeExe) {
    Write-Err 'cmake was not found on PATH.'
    exit 1
}
Write-Info "cmake          : $($cmakeExe.Source)"

$srcDir = Resolve-CMakeSourceDir $SourceDir
Write-Info "source dir     : $srcDir"

# ------------------------------------------------- protocol / tree sanity ---
# An installed SDK ships exactly ONE protocol module beside client_lib:
#   src/packet_maker   (BINARY)   or   src/ascii_protocol   (ASCII)
# Asking for the other protocol against such a tree would fail deep inside
# CMake with "add_subdirectory ... which is not an existing directory".
# Catch it here, while we can still name the mistake.
if (-not [string]::IsNullOrWhiteSpace($FatekProtocol)) {
    $siblingDir  = Split-Path -Parent $srcDir
    $hasPacket   = Test-Path -LiteralPath (Join-Path $siblingDir 'packet_maker\CMakeLists.txt')
    $hasAscii    = Test-Path -LiteralPath (Join-Path $siblingDir 'ascii_protocol\CMakeLists.txt')

    if ($FatekProtocol -eq 'BINARY' -and $hasAscii -and -not $hasPacket) {
        Write-Err "This source tree is an ASCII SDK (has ascii_protocol, no packet_maker):"
        Write-Err "  $siblingDir"
        Write-Err "Re-run with -FatekProtocol ASCII, or point -SourceDir at the Binary SDK tree."
        exit 1
    }
    if ($FatekProtocol -eq 'ASCII' -and $hasPacket -and -not $hasAscii) {
        Write-Err "This source tree is a BINARY SDK (has packet_maker, no ascii_protocol):"
        Write-Err "  $siblingDir"
        Write-Err "Re-run with -FatekProtocol BINARY, or point -SourceDir at the ASCII SDK tree."
        exit 1
    }
}

if ([string]::IsNullOrWhiteSpace($Generator)) {
    $Generator = Resolve-VSGenerator
}
$isVS = $Generator -match '^Visual Studio'

# x86 must be passed to the VS generator as "Win32".
$platform = switch ($Arch) {
    'x86'   { 'Win32' }
    'x64'   { 'x64'   }
    'arm64' { 'ARM64' }
}

if ([string]::IsNullOrWhiteSpace($BuildDir)) {
    $BuildDir = Join-Path $srcDir "build-$Arch"
}
if ([string]::IsNullOrWhiteSpace($InstallDir)) {
    # Keep each protocol's install tree separate, otherwise building ASCII
    # after BINARY silently overwrites the other one's DLLs in install/<arch>.
    if ([string]::IsNullOrWhiteSpace($FatekProtocol)) {
        $InstallDir = Join-Path $srcDir "install\$Arch"
    }
    else {
        $InstallDir = Join-Path $srcDir "install\$Arch\$($FatekProtocol.ToLower())"
    }
}

$BuildDir   = [System.IO.Path]::GetFullPath($BuildDir)
$InstallDir = [System.IO.Path]::GetFullPath($InstallDir)

# ---------------------------------------------------- python bindings gate ---
# pybind11 links against the Python interpreter, so the interpreter's bitness
# must match the compiler's. The common setup is a single 64-bit Python, which
# makes any x86 (Win32) configure fail with:
#   "Python config failure: Python is 64-bit, chosen compiler is 32-bit"
# In Auto mode we detect the mismatch up front and disable the bindings instead
# of letting configure blow up.
$targetBits = switch ($Arch) { 'x86' { 32 } 'x64' { 64 } 'arm64' { 64 } }
$pythonBits = 0
$pythonExe = ''
$disableBindings = $false

switch ($PythonBindings) {
    'Off' { $disableBindings = $true }
    'ForceOn' { $disableBindings = $false }
    'Auto' {
        $py = Get-DefaultPythonBits
        $pythonBits = $py.Bits
        $pythonExe = $py.Exe
        if ($pythonBits -ne 0 -and $pythonBits -ne $targetBits) {
            $disableBindings = $true
        }
    }
}

Write-Info "generator      : $Generator"
Write-Info "architecture   : $Arch$(if ($isVS) { " ($platform)" })"
Write-Info "config         : $Config"
if ($PythonBindings -eq 'Off') {
    Write-Info "python bindings: disabled (requested)"
}
elseif ($PythonBindings -eq 'ForceOn') {
    Write-Info "python bindings: enabled (forced, bitness not checked)"
}
elseif ($disableBindings) {
    Write-Info "python bindings: disabled (auto)"
    Write-Warn2 "Python is $pythonBits-bit but target is $targetBits-bit."
    Write-Warn2 "pybind11 cannot mix bitness; bindings are turned off for this build."
    Write-Warn2 "Use -Arch x64 to build bindings, or -PythonBindings ForceOn to override."
}
elseif ($pythonBits -ne 0) {
    Write-Info "python bindings: enabled (Python $pythonBits-bit matches)"
}
else {
    Write-Info "python bindings: enabled (Python bitness unknown, not checked)"
}
if (-not [string]::IsNullOrWhiteSpace($FatekProtocol)) {
    Write-Info "protocol       : $FatekProtocol"
}
else {
    Write-Info "protocol       : (project default)"
}
Write-Info "build dir      : $BuildDir"
Write-Info "install dir    : $InstallDir"

# ------------------------------------------------------------------ clean ---
if (-not $NoClean) {
    Write-Step '1/4  clean'
    if (Test-Path -LiteralPath $BuildDir) {
        $removed = $false
        for ($i = 1; $i -le 3; $i++) {
            try {
                Remove-Item -LiteralPath $BuildDir -Recurse -Force -ErrorAction Stop
                $removed = $true
                break
            }
            catch {
                Write-Warn2 "Attempt $i to remove build dir failed (locked?). Retrying..."
                Start-Sleep -Milliseconds 700
            }
        }
        if (-not $removed) {
            Write-Err "Could not delete '$BuildDir'. Close any running exe / Visual Studio / terminal holding it."
            exit 1
        }
        Write-Ok "Removed $BuildDir"
    }
    else {
        Write-Info 'Nothing to clean (build dir does not exist).'
    }
}
else {
    Write-Info 'clean skipped (-NoClean)'
}

# -------------------------------------------------------------- configure ---
Write-Step '2/4  configure'

$configureArgs = @('-S', $srcDir, '-B', $BuildDir, '-G', $Generator)
if ($isVS) {
    $configureArgs += @('-A', $platform)
}
$configureArgs += @("-DCMAKE_INSTALL_PREFIX=$InstallDir")
if (-not [string]::IsNullOrWhiteSpace($FatekProtocol)) {
    $configureArgs += "-DFATEK_PROTOCOL=$FatekProtocol"
}
if ($disableBindings) {
    $configureArgs += '-DBUILD_PYTHON_BINDINGS=OFF'
}
elseif ($PythonBindings -eq 'ForceOn') {
    # Must be explicit: a previous run may have cached OFF, and simply omitting
    # the -D would silently reuse that value.
    $configureArgs += '-DBUILD_PYTHON_BINDINGS=ON'
}
if ($ExtraArgs.Count -gt 0) {
    # Drop empty entries so a blank pickString value cannot produce a bare "".
    $configureArgs += @($ExtraArgs | Where-Object { -not [string]::IsNullOrWhiteSpace($_) })
}

Write-Info ('cmake ' + ($configureArgs -join ' '))
Invoke-Native cmake @configureArgs
Assert-ExitCode 'configure'
Write-Ok 'configure done'

# ------------------------------------------------------------------ build ---
if (-not $NoBuild) {
    Write-Step '3/4  build'
    $buildArgs = @('--build', $BuildDir, '--config', $Config, '--parallel')
    Write-Info ('cmake ' + ($buildArgs -join ' '))
    Invoke-Native cmake @buildArgs
    Assert-ExitCode 'build'
    Write-Ok 'build done'
}
else {
    Write-Info 'build skipped (-NoBuild)'
}

# ---------------------------------------------------------------- install ---
if (-not $NoInstall) {
    Write-Step '4/4  install'
    $installArgs = @('--install', $BuildDir, '--config', $Config)
    Write-Info ('cmake ' + ($installArgs -join ' '))
    Invoke-Native cmake @installArgs
    Assert-ExitCode 'install'
    Write-Ok "install done -> $InstallDir"
}
else {
    Write-Info 'install skipped (-NoInstall)'
}

# ---------------------------------------------------------------- summary ---
Write-Step 'DONE'
Write-Info "source  : $srcDir"
Write-Info "build   : $BuildDir"
Write-Info "install : $InstallDir"
Write-Ok "All requested stages completed ($Config / $Arch)."
