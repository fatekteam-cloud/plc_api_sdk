#Requires -Version 5.1
<#
.SYNOPSIS
    Tag the current commit with the version from sdk_version.ini.

.DESCRIPTION
    Last step of the release pipeline. After build-installers.ps1 has produced
    the four installers and publish-release.ps1 has copied them into

        release\<version>\<Protocol>\<arch>\

    this script puts an annotated git tag on the commit that was packaged, so
    the shipped binaries and the source they came from can always be matched.

    The tag name is derived from sdk_version.ini - the same single source of
    truth the build, the installers, the bindings and the manuals read. Nothing
    is typed by hand, so a tag can never disagree with the .exe it describes.

        Binary 1.3.3 + ASCII 1.3.3   ->  v1.3.3
        Binary 1.3.4 + ASCII 1.3.3   ->  v1.3.4  and  v1.3.3-ascii

    The lowercase "v" follows the most recent tag in this repository (v1.3.1);
    older releases used "V". Use -Prefix to override.

    Before tagging, the script checks that the installers it is about to
    describe actually exist in release\<version>\..., so a half-finished
    packaging run cannot produce a tag that points at nothing.

    The publish step rewrites the READMEs, which leaves the working tree dirty
    whenever the version was bumped. -Commit stages exactly those four files
    (nothing else) and commits them, so the tag lands on a commit that really
    contains the release notes. Without -Commit a dirty tree is refused.

.PARAMETER Protocol
    Both (default), Binary or Ascii - which product version(s) to tag. With
    Both and identical versions only one tag is created.

.PARAMETER Prefix
    Tag prefix, default "v".

.PARAMETER AsciiSuffix
    Suffix appended to the ASCII tag when its version differs from the Binary
    one, default "-ascii".

.PARAMETER Message
    Tag annotation. Defaults to a one-line summary listing both versions.

.PARAMETER Commit
    Stage and commit the README files that sync-readme-version.ps1 rewrites
    (README.md, README.zh-CN.md, README.zh-TW.md, release\README.md), then tag.
    Only those paths are staged, so unrelated work in progress is left alone.

.PARAMETER AllowDirty
    Tag even though the working tree has uncommitted changes. The tag then
    does not reproduce the exact source that was built - use with care.

.PARAMETER Force
    Move an existing tag that points at a different commit. The old target is
    printed first so the move can be undone.

.PARAMETER Push
    Push the created tag(s) to origin afterwards.

.PARAMETER SkipVerify
    Do not require the installers to be present under release\<version>\...
    Useful when re-tagging an existing release.

.PARAMETER DryRun
    Print what would happen and exit without touching git.

.EXAMPLE
    .\tag-release.ps1
    Tags HEAD as v1.3.3 after checking both installers are published.

.EXAMPLE
    .\tag-release.ps1 -Commit -Push
    Release pipeline: commit the stamped READMEs, tag HEAD, push the tag.

.EXAMPLE
    .\tag-release.ps1 -Protocol Ascii -DryRun
#>
[CmdletBinding()]
param(
    [ValidateSet('Binary', 'Ascii', 'Both')]
    [string]$Protocol = 'Both',

    [string]$Prefix = 'v',

    [string]$AsciiSuffix = '-ascii',

    [string]$Message = '',

    [switch]$Commit,
    [switch]$AllowDirty,
    [switch]$Force,
    [switch]$Push,
    [switch]$SkipVerify,
    [switch]$DryRun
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
function Write-Warn([string]$T) { Write-Host "  [!!] $T" -ForegroundColor Yellow }
function Write-Err([string]$T)  { Write-Host "  [XX] $T" -ForegroundColor Red }

# ------------------------------------------------------------------ paths ---
$scriptDir  = Split-Path -Parent $MyInvocation.MyCommand.Path   # ...\Communication_API\installer
$srcDir     = Split-Path -Parent $scriptDir                     # ...\Communication_API
$repoDir    = Split-Path -Parent $srcDir                        # repo root
$releaseDir = Join-Path $repoDir 'release'

# ------------------------------------------------------------------- git ----
# git writes notices ("LF will be replaced by CRLF", ...) to stderr. With
# $ErrorActionPreference = 'Stop' a native command that touches stderr becomes
# a terminating NativeCommandError, which would abort the script on a harmless
# warning. Every git call therefore goes through Invoke-Git, which relaxes the
# preference for the duration of the call and reports the exit code instead of
# throwing.
if (-not (Get-Command git -ErrorAction SilentlyContinue)) {
    Write-Err 'git not found on PATH.'
    exit 1
}

function Invoke-Git {
    param(
        [Parameter(Mandatory = $true)][string[]]$Arguments,
        [switch]$ShowErrors          # let git's stderr reach the console
    )
    $prev = $ErrorActionPreference
    $ErrorActionPreference = 'Continue'
    try {
        if ($ShowErrors) {
            $out = @(& git @Arguments)
        }
        else {
            $out = @(& git @Arguments 2>$null)
        }
        $code = $LASTEXITCODE
    }
    finally {
        $ErrorActionPreference = $prev
    }
    [pscustomobject]@{ Code = $code; Out = $out }
}

# ------------------------------------------------------------- version ------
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

Push-Location $repoDir
try {
    # Fail early and clearly when this is not a work tree.
    if ((Invoke-Git @('rev-parse', '--is-inside-work-tree')).Code -ne 0) {
        Write-Err "not a git work tree: $repoDir"
        exit 1
    }

    $sdkVersion = Read-SdkVersion
    $binVer = $sdkVersion['binary']
    $ascVer = $sdkVersion['ascii']

    Write-Step 'TAG RELEASE'

    $wantBin = ($Protocol -eq 'Both' -or $Protocol -eq 'Binary')
    $wantAsc = ($Protocol -eq 'Both' -or $Protocol -eq 'Ascii')

    Write-Info "Binary version : $binVer"
    Write-Info "ASCII  version : $ascVer"
    if ($binVer -ne $ascVer) {
        Write-Warn 'Binary and ASCII versions differ - each protocol gets its own tag.'
    }

    # ------------------------------------------------------- tag name(s) -----
    # De-duplicated: identical versions under -Protocol Both yield one tag.
    $tagPlan = @()   # @{ Name; Flavour; Version }
    if ($wantBin) {
        $tagPlan += [pscustomobject]@{
            Name = "$Prefix$binVer"; Flavour = 'Binary'; Version = $binVer
        }
    }
    if ($wantAsc) {
        if ($ascVer -eq $binVer -and $wantBin) {
            $name = "$Prefix$ascVer"
        }
        else {
            $name = "$Prefix$ascVer$AsciiSuffix"
        }
        if (-not ($tagPlan | Where-Object { $_.Name -eq $name })) {
            $tagPlan += [pscustomobject]@{
                Name = $name; Flavour = 'ASCII'; Version = $ascVer
            }
        }
    }

    if ($tagPlan.Count -eq 0) {
        Write-Err 'no tag to create (check -Protocol)'
        exit 1
    }

    # ------------------------------------------------------- verify output ---
    if (-not $SkipVerify) {
        $missing = @()
        foreach ($t in $tagPlan) {
            foreach ($a in @('x64', 'x86')) {
                $exe = "Fatek_$($t.Flavour)_${a}_Setup_V$($t.Version).exe"
                $p   = Join-Path $releaseDir "$($t.Version)\$($t.Flavour)\$a\$exe"
                if (-not (Test-Path -LiteralPath $p)) {
                    $missing += "release\$($t.Version)\$($t.Flavour)\$a\$exe"
                }
            }
        }
        if ($missing.Count -gt 0) {
            Write-Err 'the installers this tag would describe are not published:'
            foreach ($m in $missing) { Write-Err "  $m" }
            Write-Err 'run "Package: rebuild ALL then package installers" first,'
            Write-Err 'or pass -SkipVerify if you are re-tagging an existing release.'
            exit 1
        }
        Write-Ok 'published installers found for every tag'
    }

    # --------------------------------------------------- commit READMEs -----
    # sync-readme-version.ps1 rewrites these four files; committing only them
    # keeps unrelated work out of the release commit.
    $readmePaths = @(
        'README.md'
        'README.zh-CN.md'
        'README.zh-TW.md'
        'release/README.md'
    )

    if ($Commit) {
        # status --porcelain reports modified, staged AND untracked paths,
        # unlike "git diff --quiet" which is blind to a README that does not
        # exist in the index yet.
        $dirtyReadmes = @()
        foreach ($rel in $readmePaths) {
            if (-not (Test-Path -LiteralPath (Join-Path $repoDir $rel))) { continue }
            if ((Invoke-Git @('status', '--porcelain', '--', $rel)).Out.Count -gt 0) {
                $dirtyReadmes += $rel
            }
        }

        $subject = "Release $($tagPlan[0].Name): stamp version into READMEs"

        if ($dirtyReadmes.Count -eq 0) {
            Write-Info 'READMEs already up to date - nothing to commit'
        }
        elseif ($DryRun) {
            Write-Info "[dry-run] git add -- $($dirtyReadmes -join ' ')"
            Write-Info "[dry-run] git commit -m `"$subject`""
        }
        else {
            Write-Info "staging: $($dirtyReadmes -join ', ')"
            $addArgs = @('add', '--') + $dirtyReadmes
            if ((Invoke-Git $addArgs -ShowErrors).Code -ne 0) {
                Write-Err 'git add failed'
                exit 1
            }
            $commitArgs = @('commit', '-m', $subject, '--') + $dirtyReadmes
            if ((Invoke-Git $commitArgs -ShowErrors).Code -ne 0) {
                Write-Err 'git commit failed'
                exit 1
            }
            Write-Ok "committed: $subject"
        }
    }

    # --------------------------------------------------------- dirty check ---
    $workDirty  = (Invoke-Git @('diff', '--quiet')).Code -ne 0
    $indexDirty = (Invoke-Git @('diff', '--cached', '--quiet')).Code -ne 0

    if (($workDirty -or $indexDirty) -and -not $AllowDirty) {
        Write-Err 'working tree has uncommitted changes - a tag here would not'
        Write-Err 'reproduce the source that was built.'
        Write-Host ''
        foreach ($l in (Invoke-Git @('status', '--short')).Out) { Write-Host "  $l" }
        Write-Host ''
        Write-Err 'commit them first, pass -Commit (READMEs only), or -AllowDirty.'
        exit 1
    }
    if ($workDirty -or $indexDirty) {
        Write-Warn 'tagging a dirty tree (-AllowDirty)'
    }

    # -------------------------------------------------------------- target ---
    $headSha = (Invoke-Git @('rev-parse', 'HEAD')).Out | Select-Object -First 1
    $headSub = (Invoke-Git @('log', '-1', '--pretty=format:%h %s')).Out | Select-Object -First 1
    $branch  = (Invoke-Git @('rev-parse', '--abbrev-ref', 'HEAD')).Out | Select-Object -First 1
    Write-Info "target commit  : $headSha"
    Write-Info "                 $headSub"
    Write-Info "branch         : $branch"

    # --------------------------------------------------------------- tags ----
    $created = @()
    $skipped = @()
    $failed  = @()

    foreach ($t in $tagPlan) {
        $name = $t.Name
        Write-Host ''
        Write-Info "tag: $name"

        $exists = (Invoke-Git @('rev-parse', '-q', '--verify', "refs/tags/$name")).Code -eq 0

        if ($exists) {
            $oldSha = (Invoke-Git @('rev-list', '-n', '1', $name)).Out | Select-Object -First 1
            if ($oldSha -eq $headSha) {
                Write-Ok 'already exists on this commit - nothing to do'
                $skipped += $name
                continue
            }
            if (-not $Force) {
                Write-Err "already exists on $oldSha - pass -Force to move it"
                $failed += $name
                continue
            }
            Write-Warn "moving from $oldSha to $headSha"
            if (-not $DryRun) {
                if ((Invoke-Git @('tag', '-d', $name) -ShowErrors).Code -ne 0) {
                    Write-Err 'git tag -d failed'
                    $failed += $name
                    continue
                }
            }
        }

        if ($Message -ne '') {
            $msg = $Message
        }
        else {
            $msg = "Release $name - Binary $binVer, ASCII $ascVer"
        }

        if ($DryRun) {
            Write-Info "[dry-run] git tag -a $name -m `"$msg`""
            $created += $name
            continue
        }

        if ((Invoke-Git @('tag', '-a', $name, '-m', $msg) -ShowErrors).Code -ne 0) {
            Write-Err "git tag -a $name failed"
            $failed += $name
            continue
        }
        Write-Ok "created annotated tag $name"
        $created += $name
    }

    # --------------------------------------------------------------- push ----
    if ($Push -and $created.Count -gt 0) {
        foreach ($name in $created) {
            if ($DryRun) { Write-Info "[dry-run] git push origin $name"; continue }
            Write-Info "pushing $name to origin"
            if ((Invoke-Git @('push', 'origin', $name) -ShowErrors).Code -ne 0) {
                Write-Err "git push failed for $name"
                $failed += $name
            }
        }
    }

    # ------------------------------------------------------------- summary ---
    Write-Step 'SUMMARY'
    if ($created.Count) { foreach ($n in $created) { Write-Ok "created  $n" } }
    if ($skipped.Count) { foreach ($n in $skipped) { Write-Ok "exists   $n" } }
    if ($failed.Count)  { foreach ($n in $failed)  { Write-Err "failed   $n" } }

    if ($DryRun) { Write-Info '(dry run - no changes were made)' }

    if ($failed.Count -gt 0) { exit 1 }
    if ($created.Count -eq 0 -and $skipped.Count -eq 0) { exit 1 }
    exit 0
}
finally {
    Pop-Location
}
