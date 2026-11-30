#Requires -Version 5.1
<#
.SYNOPSIS
  Fail-closed test harness for pae_round.ps1 (PAE-ROUND-ORCHESTRATOR-HARDEN-01).

.DESCRIPTION
  Proves the orchestrator refuses to report success when a required check fails.
  Uses compiled stub executables (exit code controlled by sidecar files under
  STUB_DIR) and disposable git sandboxes. Records real inputs/outputs/exit codes
  for each case. Harness exits 0 only if EVERY case behaves as expected.

  Exit codes asserted: 0 = PASS, 1 = FAIL, 2 = BLOCKED.
#>
[CmdletBinding()]
param(
    [string]$SandboxRoot = (Join-Path $env:TEMP 'pae-round-harness'),
    [string]$Cxx = 'C:/cygwin64/bin/c++.exe'
)
$ErrorActionPreference = 'Continue'
$ScriptDir = Split-Path -Parent $MyInvocation.MyCommand.Path
$Round = Join-Path $ScriptDir 'pae_round.ps1'
$Report = Join-Path $SandboxRoot 'harness-report.txt'
if (Test-Path -LiteralPath $SandboxRoot) { Remove-Item -LiteralPath $SandboxRoot -Recurse -Force }
New-Item -ItemType Directory -Force -Path $SandboxRoot | Out-Null

$Results = @()
$CaseNum = 0

function Record {
    param([string]$Name, [int]$Expected, [int]$Actual, [string]$Detail, [string[]]$Output)
    $script:CaseNum++
    $verdict = if ($Expected -eq $Actual) { 'OK' } else { 'HARNESS-FAIL' }
    $line = "[{0}] case {1:D2} {2}: expected_exit={3} actual_exit={4} :: {5}" -f $verdict, $script:CaseNum, $Name, $Expected, $Actual, $Detail
    Write-Output $line
    $script:Results += $line
    $logf = Join-Path $SandboxRoot ("case-{0:D2}-{1}.log" -f $script:CaseNum, ($Name -replace '[^a-zA-Z0-9]','_'))
    $Output | Out-File -FilePath $logf -Encoding utf8
}

function Run-Round {
    param([string[]]$RoundArgs)
    # Convert named-token array to hashtable for correct named splatting
    # (array splatting binds positionally and mis-binds -Stage/-Workspace).
    $h = @{}
    for ($i = 0; $i -lt $RoundArgs.Count; $i++) {
        $tok = $RoundArgs[$i]
        if ($tok.StartsWith('-')) {
            $key = $tok.TrimStart('-')
            if (($i + 1) -lt $RoundArgs.Count -and -not $RoundArgs[$i + 1].StartsWith('-')) {
                $h[$key] = $RoundArgs[$i + 1]; $i++
            } else { $h[$key] = $true }
        }
    }
    $out = @(& $Round @h *>&1 | ForEach-Object { "$_" })
    $code = $LASTEXITCODE
    return [pscustomobject]@{ Code = $code; Text = $out }
}

# ---- compile stub ----------------------------------------------------------
$StubDir = Join-Path $SandboxRoot 'stub'
New-Item -ItemType Directory -Force -Path $StubDir | Out-Null
$StubCpp = Join-Path $StubDir 'stub.cpp'
@'
#include <cstdio>
#include <cstdlib>
#include <string>
int main(int argc, char** argv){
  std::string a0 = argv[0];
  size_t slash = a0.find_last_of("/\\");
  std::string base = (slash==std::string::npos)? a0 : a0.substr(slash+1);
  if (base.size()>4 && base.substr(base.size()-4)==".exe") base=base.substr(0,base.size()-4);
  const char* dir = getenv("STUB_DIR");
  int e=0;
  if (dir){
    std::string sc = std::string(dir)+"/"+base+".exit";
    FILE* f=fopen(sc.c_str(),"r");
    if(f){ if(fscanf(f,"%d",&e)!=1)e=0; fclose(f); }
  }
  printf("== stub %s exit=%d ==\n", base.c_str(), e);
  return e;
}
'@ | Out-File -FilePath $StubCpp -Encoding ascii
$StubExe = Join-Path $StubDir 'stub.exe'
& $Cxx -O2 $StubCpp -o $StubExe 2>&1 | Out-Null
if ($LASTEXITCODE -ne 0 -or -not (Test-Path $StubExe)) { throw "stub compile failed" }
$env:STUB_DIR = $StubDir

# ---- fake workspace (git repo + build structure) ---------------------------
$Ws = Join-Path $SandboxRoot 'ws'
$Hb = Join-Path $Ws 'tools\human-template-poc\host'
$Bd = Join-Path $Ws 'build-host\human-template-poc'
$Ct = Join-Path $Ws 'build-host-ws'
New-Item -ItemType Directory -Force -Path $Hb, (Join-Path $Hb 'src'), $Bd, $Ct | Out-Null
New-Item -ItemType Directory -Force -Path (Join-Path $Ws 'app\src\main\assets\human_template') | Out-Null
# stub build script (warning/exit controlled by sidecar)
@'
$w=0; $wf=Join-Path $env:STUB_DIR 'build.warn'; if(Test-Path $wf){$w=[int](Get-Content $wf -Raw)}
$e=0; $ef=Join-Path $env:STUB_DIR 'build.exit'; if(Test-Path $ef){$e=[int](Get-Content $ef -Raw)}
for($i=0;$i -lt $w;$i++){ Write-Output "stub warning: line $i" }
Write-Output "built: stub"
exit $e
'@ | Out-File -FilePath (Join-Path $Hb 'build.ps1') -Encoding ascii
'src' | Out-File -FilePath (Join-Path $Hb 'src\dummy.cpp') -Encoding ascii
# suite exes + ctest shadow
foreach ($n in 'pae_wp3_tests','pae_wp4_tests','pae_ht_tests','ctest') { Copy-Item $StubExe (Join-Path $Bd "$n.exe") -Force }
$env:PATH = "$Bd;$env:PATH"
# fake paht
$Paht = Join-Path $Ws 'app\src\main\assets\human_template\pae-human-base-mh-a8bc2d54.paht'
'PAHT-BASELINE-BYTES' | Out-File -FilePath $Paht -Encoding ascii -NoNewline
# production file (tracked)
'app' | Out-File -FilePath (Join-Path $Ws 'app\foo.cpp') -Encoding ascii
# git init
git -C $Ws init -q 2>&1 | Out-Null
git -C $Ws checkout -q -b poc-sm/shape-model-v2 2>&1 | Out-Null
git -C $Ws config user.email '169535939+Vin535LFJ@users.noreply.github.com'
git -C $Ws config user.name 'Harness'
git -C $Ws add -A 2>&1 | Out-Null
git -C $Ws commit -qm 'init' 2>&1 | Out-Null
$PahtHash = (Get-FileHash $Paht -Algorithm SHA256).Hash.ToLower()

function Reset-Sidecars {
    foreach ($n in 'pae_wp3_tests','pae_wp4_tests','pae_ht_tests','ctest') { '0' | Out-File (Join-Path $StubDir "$n.exit") -Encoding ascii -NoNewline }
    '0' | Out-File (Join-Path $StubDir 'build.warn') -Encoding ascii -NoNewline
    '0' | Out-File (Join-Path $StubDir 'build.exit') -Encoding ascii -NoNewline
}
function Clean-Production {
    git -C $Ws checkout -- app/foo.cpp 2>&1 | Out-Null
    git -C $Ws reset -q 2>&1 | Out-Null
    $uf = Join-Path $Ws 'app\newfile.cpp'
    if (Test-Path $uf) { Remove-Item $uf -Force }
}
$Out = Join-Path $SandboxRoot 'out'
$Branch = 'poc-sm/shape-model-v2'

# ---- N1: wp4 non-zero -> FAIL(1) -------------------------------------------
Reset-Sidecars; '1' | Out-File (Join-Path $StubDir 'pae_wp4_tests.exit') -Encoding ascii -NoNewline
$r = Run-Round @('-Stage','test','-Workspace',$Ws,'-OutDir',$Out,'-Branch',$Branch)
Record 'N1 wp4 nonzero -> FAIL' 1 $r.Code 'test suite wp4 exit=1 must fail round' $r.Text

# ---- N1b: wp3 non-zero -> FAIL(1) ------------------------------------------
Reset-Sidecars; '1' | Out-File (Join-Path $StubDir 'pae_wp3_tests.exit') -Encoding ascii -NoNewline
$r = Run-Round @('-Stage','test','-Workspace',$Ws,'-OutDir',$Out,'-Branch',$Branch)
Record 'N1b wp3 nonzero -> FAIL' 1 $r.Code 'test suite wp3 exit=1 must fail round' $r.Text

# ---- N1c: host non-zero -> FAIL(1) -----------------------------------------
Reset-Sidecars; '1' | Out-File (Join-Path $StubDir 'pae_ht_tests.exit') -Encoding ascii -NoNewline
$r = Run-Round @('-Stage','test','-Workspace',$Ws,'-OutDir',$Out,'-Branch',$Branch)
Record 'N1c host nonzero -> FAIL' 1 $r.Code 'test suite ht exit=1 must fail round' $r.Text

# ---- N0: build fail (non-zero exit) -> FAIL(1) ------------------------------
Reset-Sidecars; '1' | Out-File (Join-Path $StubDir 'build.exit') -Encoding ascii -NoNewline
$r = Run-Round @('-Stage','build','-Workspace',$Ws,'-OutDir',$Out)
Record 'N0 build fail -> FAIL' 1 $r.Code 'build exit=1 must fail' $r.Text

# ---- N2: required EXE missing -> BLOCKED(2) --------------------------------
Reset-Sidecars; Rename-Item (Join-Path $Bd 'pae_wp3_tests.exe') 'pae_wp3_tests.exe.bak'
$r = Run-Round @('-Stage','test','-Workspace',$Ws,'-OutDir',$Out,'-Branch',$Branch)
Record 'N2 EXE missing -> BLOCKED' 2 $r.Code 'missing required wp3 exe must block' $r.Text
Rename-Item (Join-Path $Bd 'pae_wp3_tests.exe.bak') 'pae_wp3_tests.exe'

# ---- N3a: ctest dir missing -> BLOCKED(2) ----------------------------------
Reset-Sidecars; Rename-Item $Ct 'build-host-ws.bak'
$r = Run-Round @('-Stage','test','-Workspace',$Ws,'-OutDir',$Out,'-Branch',$Branch)
Record 'N3a ctest dir missing -> BLOCKED' 2 $r.Code 'missing ctest dir must block' $r.Text
Rename-Item (Join-Path $Ws 'build-host-ws.bak') 'build-host-ws'

# ---- N3b: ctest non-zero -> FAIL(1) ----------------------------------------
Reset-Sidecars; '1' | Out-File (Join-Path $StubDir 'ctest.exit') -Encoding ascii -NoNewline
$r = Run-Round @('-Stage','test','-Workspace',$Ws,'-OutDir',$Out,'-Branch',$Branch)
Record 'N3b ctest nonzero -> FAIL' 1 $r.Code 'ctest exit=1 must fail round' $r.Text

# ---- N4: build warnings > 0 -> FAIL(1); positive MaxWarnings=5 -> PASS(0) ---
Reset-Sidecars; '2' | Out-File (Join-Path $StubDir 'build.warn') -Encoding ascii -NoNewline
$r = Run-Round @('-Stage','build','-Workspace',$Ws,'-OutDir',$Out,'-MaxWarnings','0')
Record 'N4 build warnings -> FAIL' 1 $r.Code '2 warnings > MaxWarnings 0 must fail' $r.Text
$r = Run-Round @('-Stage','build','-Workspace',$Ws,'-OutDir',$Out,'-MaxWarnings','5')
Record 'P4 build warnings allowed -> PASS' 0 $r.Code '2 warnings <= MaxWarnings 5 passes' $r.Text

# ---- N5: production change (unstaged/staged/untracked) -> FAIL(1) -----------
Reset-Sidecars; Clean-Production
'changed' | Out-File (Join-Path $Ws 'app\foo.cpp') -Encoding ascii   # unstaged tracked
$r = Run-Round @('-Stage','boundary','-Workspace',$Ws,'-OutDir',$Out,'-PahtExpected',$PahtHash)
Record 'N5a production unstaged -> FAIL' 1 $r.Code 'unstaged production change must fail' $r.Text
Clean-Production
'changed' | Out-File (Join-Path $Ws 'app\foo.cpp') -Encoding ascii; git -C $Ws add app/foo.cpp 2>&1 | Out-Null  # staged
$r = Run-Round @('-Stage','boundary','-Workspace',$Ws,'-OutDir',$Out,'-PahtExpected',$PahtHash)
Record 'N5b production staged -> FAIL' 1 $r.Code 'staged production change must fail' $r.Text
Clean-Production
'new' | Out-File (Join-Path $Ws 'app\newfile.cpp') -Encoding ascii   # untracked
$r = Run-Round @('-Stage','boundary','-Workspace',$Ws,'-OutDir',$Out,'-PahtExpected',$PahtHash)
Record 'N5c production untracked -> FAIL' 1 $r.Code 'untracked production change must fail' $r.Text
$r = Run-Round @('-Stage','boundary','-Workspace',$Ws,'-OutDir',$Out,'-PahtExpected',$PahtHash,'-AllowProductionChange')
Record 'P5 production allowed -> PASS' 0 $r.Code '-AllowProductionChange downgrades to pass' $r.Text
Clean-Production

# ---- N6: paht mismatch -> FAIL(1) ------------------------------------------
Reset-Sidecars
$r = Run-Round @('-Stage','boundary','-Workspace',$Ws,'-OutDir',$Out,'-PahtExpected','deadbeef')
Record 'N6 paht mismatch -> FAIL' 1 $r.Code 'paht current != expected must fail' $r.Text
$r = Run-Round @('-Stage','boundary','-Workspace',$Ws,'-OutDir',$Out,'-PahtExpected',$PahtHash)
Record 'P6 paht invariant -> PASS' 0 $r.Code 'paht current == expected passes' $r.Text

# ---- N7: branch mismatch -> commit BLOCKED(2) ------------------------------
Reset-Sidecars; git -C $Ws checkout -q -b other-branch 2>&1 | Out-Null
$msg = Join-Path $SandboxRoot 'msg.txt'; 'test commit' | Out-File $msg -Encoding ascii
'x' | Out-File (Join-Path $Ws 'app\foo.cpp') -Encoding ascii; git -C $Ws add app/foo.cpp 2>&1 | Out-Null
$r = Run-Round @('-Stage','commit','-Workspace',$Ws,'-OutDir',$Out,'-Branch',$Branch,'-AllowWrite','-MessageFile',$msg)
Record 'N7 branch mismatch -> BLOCKED' 2 $r.Code 'current branch != target must block commit' $r.Text
git -C $Ws checkout -q poc-sm/shape-model-v2 2>&1 | Out-Null; git -C $Ws reset -q 2>&1 | Out-Null; git -C $Ws checkout -- app/foo.cpp 2>&1 | Out-Null

# ---- N9: no -AllowWrite -> commit/push BLOCKED(2), HEAD unchanged ----------
Reset-Sidecars
$headBefore = (git -C $Ws rev-parse HEAD)
$r = Run-Round @('-Stage','commit','-Workspace',$Ws,'-OutDir',$Out,'-Branch',$Branch,'-MessageFile',$msg)
$headAfter = (git -C $Ws rev-parse HEAD)
Record 'N9a commit no AllowWrite -> BLOCKED' 2 $r.Code 'commit without -AllowWrite must block' $r.Text
if ($headBefore -ne $headAfter) { Record 'N9a HEAD unchanged check' 0 1 'HEAD changed without authorization!' @() }
$r = Run-Round @('-Stage','push','-Workspace',$Ws,'-OutDir',$Out,'-Branch',$Branch)
Record 'N9b push no AllowWrite -> BLOCKED' 2 $r.Code 'push without -AllowWrite must block' $r.Text

# ---- N10: staged bytes mismatch -> verify-staged FAIL(1) -------------------
Reset-Sidecars
'v1' | Out-File (Join-Path $Ws 'app\foo.cpp') -Encoding ascii; git -C $Ws add app/foo.cpp 2>&1 | Out-Null
'v2-modified-after-stage' | Out-File (Join-Path $Ws 'app\foo.cpp') -Encoding ascii
$r = Run-Round @('-Stage','verify-staged','-Workspace',$Ws,'-OutDir',$Out)
Record 'N10 staged bytes mismatch -> FAIL' 1 $r.Code 'staged != working tree must fail' $r.Text
git -C $Ws checkout -- app/foo.cpp 2>&1 | Out-Null; git -C $Ws reset -q 2>&1 | Out-Null
# positive: clean staged
'clean' | Out-File (Join-Path $Ws 'app\foo.cpp') -Encoding ascii; git -C $Ws add app/foo.cpp 2>&1 | Out-Null
$r = Run-Round @('-Stage','verify-staged','-Workspace',$Ws,'-OutDir',$Out)
Record 'P10 staged bytes clean -> PASS' 0 $r.Code 'staged == working tree passes' $r.Text
git -C $Ws reset -q 2>&1 | Out-Null; git -C $Ws checkout -- app/foo.cpp 2>&1 | Out-Null

# ---- N8: remote != local -> verify-remote FAIL(1); after push PASS(0) -------
Reset-Sidecars
$Origin = Join-Path $SandboxRoot 'origin.git'
$Rws = Join-Path $SandboxRoot 'remote-ws'
git init --bare -q $Origin 2>&1 | Out-Null
git clone -q $Origin $Rws 2>&1 | Out-Null
git -C $Rws checkout -q -b poc-sm/shape-model-v2 2>&1 | Out-Null
git -C $Rws config user.email '169535939+Vin535LFJ@users.noreply.github.com'; git -C $Rws config user.name 'Harness'
'f' | Out-File (Join-Path $Rws 'f.txt') -Encoding ascii; git -C $Rws add -A 2>&1 | Out-Null; git -C $Rws commit -qm 'c1' 2>&1 | Out-Null
$r = Run-Round @('-Stage','verify-remote','-Workspace',$Rws,'-OutDir',$Out,'-Branch',$Branch)
Record 'N8 remote != local -> FAIL' 1 $r.Code 'remote missing branch != local HEAD must fail' $r.Text
git -C $Rws push -q -u origin poc-sm/shape-model-v2 2>&1 | Out-Null
$r = Run-Round @('-Stage','verify-remote','-Workspace',$Rws,'-OutDir',$Out,'-Branch',$Branch)
Record 'P8 remote == local -> PASS' 0 $r.Code 'after push remote == local passes' $r.Text

# ---- N14: remote ahead -> verify-remote FAIL(1) -----------------------------
$Rws2 = Join-Path $SandboxRoot 'remote-ws2'
git clone -q $Origin $Rws2 2>&1 | Out-Null
git -C $Rws2 checkout -q -b poc-sm/shape-model-v2 origin/poc-sm/shape-model-v2 2>&1 | Out-Null
git -C $Rws2 config user.email '169535939+Vin535LFJ@users.noreply.github.com'; git -C $Rws2 config user.name 'Harness'
'f2' | Out-File (Join-Path $Rws2 'f2.txt') -Encoding ascii; git -C $Rws2 add -A 2>&1 | Out-Null; git -C $Rws2 commit -qm 'c2' 2>&1 | Out-Null
git -C $Rws2 push -q origin poc-sm/shape-model-v2 2>&1 | Out-Null   # origin now ahead of Rws
$r = Run-Round @('-Stage','verify-remote','-Workspace',$Rws,'-OutDir',$Out,'-Branch',$Branch)
Record 'N14 remote ahead -> FAIL' 1 $r.Code 'origin ahead of local HEAD must fail verify-remote' $r.Text

# ---- P1: all-pass round -> PASS(0) -----------------------------------------
Reset-Sidecars; Clean-Production
$r = Run-Round @('-Stage','round','-Workspace',$Ws,'-OutDir',$Out,'-Branch',$Branch)
Record 'P1 all-pass round -> PASS' 0 $r.Code 'clean build/test/boundary round passes' $r.Text

# ---- P2: commit positive (branch+AllowWrite+whitelist) -> PASS(0) -----------
Reset-Sidecars
'commit-me' | Out-File (Join-Path $Ws 'app\foo.cpp') -Encoding ascii; git -C $Ws add app/foo.cpp 2>&1 | Out-Null
$r = Run-Round @('-Stage','commit','-Workspace',$Ws,'-OutDir',$Out,'-Branch',$Branch,'-AllowWrite','-MessageFile',$msg,'-AllowedPaths','app/')
Record 'P2 commit authorized+whitelist -> PASS' 0 $r.Code 'authorized commit within whitelist passes' $r.Text
# whitelist negative: staged path outside whitelist
'outside' | Out-File (Join-Path $Ws 'tools\human-template-poc\host\src\dummy.cpp') -Encoding ascii
git -C $Ws add tools/human-template-poc/host/src/dummy.cpp 2>&1 | Out-Null
$r = Run-Round @('-Stage','commit','-Workspace',$Ws,'-OutDir',$Out,'-Branch',$Branch,'-AllowWrite','-MessageFile',$msg,'-AllowedPaths','app/')
Record 'N11 staged outside whitelist -> FAIL' 1 $r.Code 'staged path outside -AllowedPaths must fail' $r.Text
git -C $Ws reset -q 2>&1 | Out-Null; git -C $Ws checkout -- . 2>&1 | Out-Null

# ---- summary ---------------------------------------------------------------
$fails = @($Results | Where-Object { $_ -match '^\[HARNESS-FAIL\]' })
$summary = "harness: $($Results.Count) checks, $($fails.Count) unexpected"
Write-Output $summary
$Results += $summary
$Results | Out-File -FilePath $Report -Encoding utf8
Write-Output "report: $Report"
if ($fails.Count -gt 0) { exit 1 } else { exit 0 }