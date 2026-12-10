#Requires -Version 5.1
<#
.SYNOPSIS
  PAE engineering-round orchestrator (mechanical stages, FAIL-CLOSED).

.DESCRIPTION
  Automates the deterministic, repeatable parts of a PAE round:
    baseline / build / test / boundary / recompress / verify-staged /
    commit / push / verify-remote / round (read-only core).

  FAIL-CLOSED CONTRACT (PAE-ROUND-ORCHESTRATOR-HARDEN-01):
    Exit codes: 0 = PASS, 1 = FAIL, 2 = BLOCKED (missing prerequisite / refused).
    A failure in ANY required check terminates the round with a non-zero exit;
    the script never reports "done" after a failed required check.
      - test suite non-zero exit          -> FAIL (1)
      - required test EXE missing         -> BLOCKED (2)
      - ctest dir missing / non-zero      -> BLOCKED (2) / FAIL (1)
      - build warnings > -MaxWarnings     -> FAIL (1)   (default 0)
      - production path change (staged /
        unstaged / untracked)             -> FAIL (1) unless -AllowProductionChange
      - .paht hash != baseline/expected   -> FAIL (1); no reference -> BLOCKED (2)
      - current branch != -Branch         -> BLOCKED (2) for commit/push
      - staged path outside -AllowedPaths -> FAIL (1)
      - staged bytes != working tree      -> FAIL (1)
      - remote SHA != local HEAD          -> FAIL (1) for verify-remote
      - commit/push without -AllowWrite   -> BLOCKED (2)

  GOVERNANCE (see SKILL.md): this script is a TOOL the agent invokes AFTER
  authorization. It does NOT decide authorization, single-variable discipline,
  test-standard lowering, or human visual gates. Those stay with the agent/owner.

  WRITE SAFETY:
    - commit / push REQUIRE -AllowWrite (else BLOCKED).
    - commit / push verify current branch == -Branch.
    - push is fast-forward only (never --force).
    - No reset / clean / stash / branch-delete / merge / rebase / file deletion.

.NOTES
  Negative/positive test harness: scripts/pae_round_tests.ps1 (proves fail-closed).
#>
[CmdletBinding()]
param(
    # scripts/ -> pae-project-development/ -> skills/ -> .agents/ -> PAE root.
    # Resolve from this script, not the caller's current directory or a machine-specific path.
    [string]$Workspace = [IO.Path]::GetFullPath((Join-Path $PSScriptRoot '..\..\..\..')),
    [string]$Assets = 'E:\AI-Tools\PAE-human-template-poc\assets\makehuman-a8bc2d54\makehuman-a8bc2d54ff0ac92e78ff71431b1023eda42bf482',
    [ValidateSet('baseline','build','test','boundary','recompress','verify-staged','commit','push','verify-remote','round')]
    [string]$Stage = 'baseline',
    [string]$OutDir = (Join-Path $env:TEMP 'pae-round'),
    [string]$Branch = 'master',   # 2026-11-30 单仓化：总目录为唯一仓库，主分支 master（原 poc-sm/shape-model-v2）
    [string]$MessageFile = '',
    [string]$ImageSrc = '',
    [string]$ImageDst = '',
    [int]$MaxWarnings = 0,
    [string]$PahtExpected = '',
    [string[]]$AllowedPaths = @(),
    [switch]$AllowProductionChange,
    [switch]$AllowWrite
)

# Fail-closed via explicit exit-code checks + throw (below), NOT via EAP=Stop:
# EAP=Stop would turn native-command stderr warnings (e.g. git LF/CRLF) into
# terminating errors and cause spurious failures. Every required check throws.
$ErrorActionPreference = 'Continue'
$env:CYGWIN = 'nodosfilewarning'
if (-not (Test-Path -LiteralPath $OutDir)) { New-Item -ItemType Directory -Force -Path $OutDir | Out-Null }

# ---- paths -----------------------------------------------------------------
$HostDir      = Join-Path $Workspace 'tools\human-template-poc\host'
$BuildScript  = Join-Path $HostDir 'build.ps1'
$BuildDir     = Join-Path $Workspace 'build-host\human-template-poc'
$CtestDir     = Join-Path $Workspace 'build-host-ws'
$RecompressPy = Join-Path $HostDir 'tools\recompress_png.py'
$PahtRel      = 'app/src/main/assets/human_template/pae-human-base-mh-a8bc2d54.paht'
$PahtAbs      = Join-Path $Workspace ($PahtRel -replace '/','\')
$DataDir      = Join-Path $Assets 'makehuman\data'
$ProductionPaths = @('app/','native/renderer/','native/runtime/','native/procedural/human_template/','app/src/main/cpp/')

# ---- helpers ---------------------------------------------------------------
function Invoke-Git {
    param([string[]]$GitArgs)
    $output = & git -C $Workspace @GitArgs 2>&1
    $code = $LASTEXITCODE
    return [pscustomobject]@{ Code = $code; Text = ($output | ForEach-Object { "$_" }) }
}

function Write-Log {
    param([string]$Name, [string[]]$Lines)
    $path = Join-Path $OutDir $Name
    $Lines | Out-File -FilePath $path -Encoding utf8
    Write-Output "  log: $path"
}

function Get-PahtHash {
    if (Test-Path -LiteralPath $PahtAbs) {
        return (Get-FileHash -LiteralPath $PahtAbs -Algorithm SHA256).Hash.ToLower()
    }
    return '(missing)'
}

function Assert-TargetBranch {
    $cur = (Invoke-Git @('branch','--show-current')).Text
    if ($cur -ne $Branch) { throw "BLOCKED: current branch '$cur' != target '$Branch'; commit/push refused" }
}

# ---- stages ----------------------------------------------------------------
function Show-Baseline {
    Write-Output '== BASELINE (read-only) =='
    $head = Invoke-Git @('rev-parse','HEAD')
    $br   = Invoke-Git @('branch','--show-current')
    $mail = Invoke-Git @('config','--local','user.email')
    $ab   = Invoke-Git @('rev-list','--left-right','--count',"origin/$Branch...HEAD")
    $st   = Invoke-Git @('status','--short','--untracked-files=no')
    $unt  = Invoke-Git @('ls-files','--others','--exclude-standard')
    $paht = Get-PahtHash
    Write-Output "  HEAD       : $($head.Text)"
    Write-Output "  branch     : $($br.Text)"
    Write-Output "  identity   : $($mail.Text)"
    Write-Output "  ahead/behind (remote...local): $($ab.Text)"
    Write-Output "  paht sha256: $paht"
    if ($st.Text) { Write-Output '  tracked changes (NOT auto-committed):'; $st.Text | ForEach-Object { Write-Output "    $_" } }
    else { Write-Output '  tracked    : clean' }
    if ($unt.Text) { Write-Output "  untracked  : $($unt.Text.Count) file(s) (preserved, not auto-committed)" }
    else { Write-Output '  untracked  : none' }
    $srcDir = Join-Path $HostDir 'src'
    if (Test-Path -LiteralPath $srcDir) {
        $recent = Get-ChildItem -LiteralPath $srcDir -File | Sort-Object LastWriteTime -Descending | Select-Object -First 3
        Write-Output '  recent host src writes (other-agent check):'
        $recent | ForEach-Object { Write-Output ("    {0}  {1}" -f $_.LastWriteTime.ToString('MM-dd HH:mm'), $_.Name) }
    }
    # persist paht baseline for boundary invariance check (same OutDir)
    $paht | Out-File -FilePath (Join-Path $OutDir 'paht-baseline.txt') -Encoding ascii -NoNewline
    Write-Log 'baseline.txt' @(
        "HEAD=$($head.Text)", "branch=$($br.Text)", "identity=$($mail.Text)",
        "ahead_behind=$($ab.Text)", "paht=$paht", "tracked=$($st.Text -join '; ')", "untracked=$($unt.Text.Count)"
    )
}

function Invoke-Build {
    Write-Output '== BUILD =='
    if (-not (Test-Path -LiteralPath $BuildScript)) { throw "BLOCKED: build script missing: $BuildScript" }
    $log = @(& $BuildScript -Assets $Assets *>&1 | ForEach-Object { "$_" })
    $code = $LASTEXITCODE
    $warn = @($log | Where-Object { $_ -match 'warning:' })
    $err  = @($log | Where-Object { $_ -match 'error:' })
    Write-Output "  build exit=$code  warnings=$($warn.Count)  errors=$($err.Count)  maxWarnings=$MaxWarnings"
    $err | Select-Object -First 10 | ForEach-Object { Write-Output "    $_" }
    Write-Log 'build.log' $log
    if ($code -ne 0) { throw "FAIL: build failed ($code)" }
    if ($warn.Count -gt $MaxWarnings) { throw "FAIL: build warnings $($warn.Count) > allowed $MaxWarnings" }
}

function Invoke-Tests {
    Write-Output '== TEST REGRESSION (fail-closed) =='
    $scratch = Join-Path $OutDir 'ht-scratch'
    New-Item -ItemType Directory -Force -Path $scratch | Out-Null
    $suites = @(
        @{ Name='wp3'; Exe=(Join-Path $BuildDir 'pae_wp3_tests.exe'); Args=@() },
        @{ Name='wp4'; Exe=(Join-Path $BuildDir 'pae_wp4_tests.exe'); Args=@() },
        @{ Name='ht';  Exe=(Join-Path $BuildDir 'pae_ht_tests.exe');  Args=@($DataDir, $Assets, $scratch) }
    )
    $summary = @()
    foreach ($suite in $suites) {
        if (-not (Test-Path -LiteralPath $suite.Exe)) {
            Write-Log 'tests-summary.txt' @("BLOCKED: $($suite.Name) EXE missing")
            throw "BLOCKED: required test EXE missing: $($suite.Exe)"
        }
        $out = @(& $suite.Exe @($suite.Args) 2>&1 | ForEach-Object { "$_" })
        $code = $LASTEXITCODE
        $last = ($out | Select-Object -Last 1)
        Write-Output "  $($suite.Name): exit=$code  $last"
        Write-Log "tests-$($suite.Name).log" $out
        $summary += "$($suite.Name) exit=$code :: $last"
        if ($code -ne 0) { Write-Log 'tests-summary.txt' $summary; throw "FAIL: test suite '$($suite.Name)' exit=$code" }
    }
    if (-not (Test-Path -LiteralPath $CtestDir)) {
        Write-Log 'tests-summary.txt' $summary
        throw "BLOCKED: ctest dir missing: $CtestDir"
    }
    $ct = @(& ctest --test-dir $CtestDir 2>&1 | ForEach-Object { "$_" })
    $ctcode = $LASTEXITCODE
    $ctline = ($ct | Where-Object { $_ -match 'tests passed|tests failed' } | Select-Object -Last 1)
    Write-Output "  ctest: exit=$ctcode  $ctline"
    Write-Log 'tests-ctest.log' $ct
    $summary += "ctest exit=$ctcode :: $ctline"
    Write-Log 'tests-summary.txt' $summary
    if ($ctcode -ne 0) { throw "FAIL: ctest exit=$ctcode" }
}

function Show-Boundary {
    Write-Output '== BOUNDARY (production zero-diff + paht invariance, fail-closed) =='
    # detect staged + unstaged + untracked changes under production paths
    $unstaged = (Invoke-Git (@('diff','--name-only','--') + $ProductionPaths)).Text
    $staged   = (Invoke-Git (@('diff','--cached','--name-only','--') + $ProductionPaths)).Text
    $untracked = (Invoke-Git (@('ls-files','--others','--exclude-standard','--') + $ProductionPaths)).Text
    $changes = @()
    if ($unstaged)  { $changes += ($unstaged | ForEach-Object { "unstaged: $_" }) }
    if ($staged)    { $changes += ($staged | ForEach-Object { "staged: $_" }) }
    if ($untracked) { $changes += ($untracked | ForEach-Object { "untracked: $_" }) }
    if ($changes.Count -gt 0) {
        Write-Output '  PRODUCTION PATH CHANGED:'
        $changes | ForEach-Object { Write-Output "    $_" }
        Write-Log 'boundary.txt' $changes
        if (-not $AllowProductionChange) { throw "FAIL: $($changes.Count) production-path change(s); -AllowProductionChange not set" }
        Write-Output '  (allowed via -AllowProductionChange)'
    } else { Write-Output '  production paths: zero diff (staged+unstaged+untracked)' }
    # paht invariance: compare against -PahtExpected or baseline file
    $current = Get-PahtHash
    $expected = $PahtExpected
    if (-not $expected) {
        $bf = Join-Path $OutDir 'paht-baseline.txt'
        if (Test-Path -LiteralPath $bf) { $expected = (Get-Content -LiteralPath $bf -Raw).Trim() }
    }
    if (-not $expected) { throw 'BLOCKED: no paht baseline; run baseline first (same OutDir) or pass -PahtExpected' }
    Write-Output "  paht current : $current"
    Write-Output "  paht expected: $expected"
    Write-Log 'boundary.txt' @("production_changes=$($changes.Count)", "paht_current=$current", "paht_expected=$expected")
    if ($current -ne $expected) { throw "FAIL: paht hash changed (current != expected)" }
    Write-Output '  paht: invariant'
}

function Invoke-Recompress {
    Write-Output '== RECOMPRESS EVIDENCE PNG (pixel round-trip) =='
    if (-not $ImageSrc -or -not $ImageDst) { throw 'BLOCKED: recompress requires -ImageSrc and -ImageDst' }
    $out = @(& py $RecompressPy $ImageSrc $ImageDst 2>&1 | ForEach-Object { "$_" })
    $code = $LASTEXITCODE
    $out | Select-Object -Last 3 | ForEach-Object { Write-Output "  $_" }
    Write-Log 'recompress.log' $out
    if ($code -ne 0) { throw "FAIL: recompress failed ($code)" }
}

function Test-StagedBytes {
    Write-Output '== VERIFY STAGED BYTES (check-attr aware) =='
    $staged = (Invoke-Git @('diff','--cached','--name-only')).Text
    if (-not $staged) { Write-Output '  nothing staged'; return }
    # git diff returns repository-root-relative paths even when -C names a PAE subdirectory.
    $rootResult = Invoke-Git @('rev-parse','--show-toplevel')
    if ($rootResult.Code -ne 0) { throw 'BLOCKED: cannot resolve Git repository root for staged verification' }
    $repoRoot = [string]($rootResult.Text | Select-Object -First 1)
    $bad = 0
    foreach ($rel in $staged) {
        $idx = (Invoke-Git @('rev-parse',":$rel")).Text
        $abs = Join-Path $repoRoot ($rel -replace '/','\')
        $attr = (Invoke-Git @('check-attr','text','--',$abs)).Text
        if ($attr -match 'text: unset') { $wt = (Invoke-Git @('hash-object','--no-filters',$abs)).Text }
        else { $wt = (Invoke-Git @('hash-object',$abs)).Text }
        if ($idx -ne $wt) { $bad++; Write-Output "  MISMATCH: $rel" }
    }
    Write-Output "  staged=$($staged.Count)  byte-mismatches=$bad"
    Write-Log 'verify-staged.txt' @("staged=$($staged.Count)", "mismatches=$bad")
    if ($bad -gt 0) { throw "FAIL: $bad staged file(s) differ from working tree" }
}

function Invoke-Commit {
    Write-Output '== COMMIT =='
    if (-not $AllowWrite) { throw 'BLOCKED: commit requires -AllowWrite (owner authorization)' }
    Assert-TargetBranch
    if (-not $MessageFile -or -not (Test-Path -LiteralPath $MessageFile)) { throw 'BLOCKED: commit requires existing -MessageFile' }
    $staged = (Invoke-Git @('diff','--cached','--name-only')).Text
    if (-not $staged) { throw 'BLOCKED: nothing staged; stage task-grouped paths first' }
    if ($AllowedPaths.Count -gt 0) {
        # -AllowedPaths are Workspace-relative; staged names are Git-root-relative.
        $prefixResult = Invoke-Git @('rev-parse','--show-prefix')
        if ($prefixResult.Code -ne 0) { throw 'BLOCKED: cannot resolve Workspace prefix for whitelist verification' }
        $prefix = ([string]($prefixResult.Text | Select-Object -First 1)) -replace '\\','/'
        foreach ($rel in $staged) {
            $workspaceRel = $rel -replace '\\','/'
            if ($prefix) {
                if ($workspaceRel.StartsWith($prefix, [StringComparison]::OrdinalIgnoreCase)) {
                    $workspaceRel = $workspaceRel.Substring($prefix.Length)
                } else {
                    $workspaceRel = ''
                }
            }
            $ok = $false
            foreach ($p in $AllowedPaths) { if ($workspaceRel -and $workspaceRel -like "$p*") { $ok = $true; break } }
            if (-not $ok) { throw "FAIL: staged path '$rel' outside -AllowedPaths whitelist" }
        }
        Write-Output "  whitelist: all $($staged.Count) staged path(s) within -AllowedPaths"
    }
    $res = Invoke-Git @('commit','-F',$MessageFile)
    $res.Text | Select-Object -First 2 | ForEach-Object { Write-Output "  $_" }
    if ($res.Code -ne 0) { throw "FAIL: commit failed ($($res.Code))" }
    $id = Invoke-Git @('log','-1','--format=%h %an <%ae> | %cn <%ce>')
    Write-Output "  identity: $($id.Text)"
    if ($id.Text -notmatch 'noreply\.github\.com') { throw 'FAIL: commit identity is not noreply' }
    Write-Log 'commit.txt' @($res.Text, "identity=$($id.Text)")
}

function Invoke-Push {
    Write-Output '== PUSH (fast-forward only) =='
    if (-not $AllowWrite) { throw 'BLOCKED: push requires -AllowWrite (owner authorization)' }
    Assert-TargetBranch
    $ok = $false; $attempt = 0; $out = @()
    foreach ($attempt in 1..4) {
        $res = Invoke-Git @('push','origin',$Branch)
        $out = $res.Text
        if ($res.Code -eq 0) { $ok = $true; break }
        Write-Output "  attempt $attempt failed:"; $out | Select-Object -First 2 | ForEach-Object { Write-Output "    $_" }
        Start-Sleep -Seconds 8
    }
    $out | ForEach-Object { Write-Output "  $_" }
    Write-Log 'push.txt' $out
    if (-not $ok) { throw "FAIL: push failed after $attempt attempts" }
}

function Show-RemoteVerify {
    Write-Output '== VERIFY REMOTE (ls-remote, fail-closed) =='
    $ok = $false; $attempt = 0; $remote = @()
    foreach ($attempt in 1..5) {
        $res = Invoke-Git @('ls-remote','origin')
        if ($res.Code -eq 0) { $ok = $true; $remote = $res.Text; break }
        Start-Sleep -Seconds 6
    }
    if (-not $ok) { throw "BLOCKED: ls-remote failed after $attempt attempts (network)" }
    $localHead = (Invoke-Git @('rev-parse','HEAD')).Text
    $remoteLine = ($remote | Where-Object { $_ -match "refs/heads/$Branch$" })
    $remoteSha = ($remoteLine -split '\s+')[0]
    $ab = (Invoke-Git @('rev-list','--left-right','--count',"origin/$Branch...HEAD")).Text
    Write-Output "  remote $Branch : $remoteSha"
    Write-Output "  local HEAD            : $localHead"
    Write-Output "  ahead/behind          : $ab"
    Write-Log 'verify-remote.txt' @("remote=$remoteSha", "local=$localHead", "ahead_behind=$ab")
    if ($remoteSha -ne $localHead) { throw "FAIL: remote SHA != local HEAD (not synchronized)" }
    Write-Output '  MATCH: remote == local'
}

# ---- dispatch (fail-closed exit codes) -------------------------------------
try {
    switch ($Stage) {
        'baseline'      { Show-Baseline }
        'build'         { Invoke-Build }
        'test'          { Invoke-Tests }
        'boundary'      { Show-Boundary }
        'recompress'    { Invoke-Recompress }
        'verify-staged' { Test-StagedBytes }
        'commit'        { Invoke-Commit }
        'push'          { Invoke-Push }
        'verify-remote' { Show-RemoteVerify }
        'round'         { Show-Baseline; Invoke-Build; Invoke-Tests; Show-Boundary }
    }
    Write-Output "stage '$Stage' PASS."
    exit 0
}
catch {
    $msg = $_.Exception.Message
    Write-Output "ROUND ERROR: $msg"
    Write-Log 'error.txt' @($msg)
    if ($msg -match '^BLOCKED') { exit 2 } else { exit 1 }
}