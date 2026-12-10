#Requires -Version 5.1
<#
.SYNOPSIS
  Regression tests for pae_round.ps1 inside the AvatarForge_PAE monorepo.

.DESCRIPTION
  Uses a stub git command and real tracked files. No real repository is modified.
  Verifies root-relative staged paths and Workspace-relative commit whitelists.
#>
[CmdletBinding()]
param()
$ErrorActionPreference = 'Stop'
$ScriptDir = Split-Path -Parent $MyInvocation.MyCommand.Path
$Round = Join-Path $ScriptDir 'pae_round.ps1'
$Workspace = [IO.Path]::GetFullPath((Join-Path $ScriptDir '..\..\..\..'))
$RepoRoot = [IO.Path]::GetFullPath((Join-Path $Workspace '..\..'))
$TestRoot = Join-Path $env:TEMP ("pae-round-monorepo-tests-" + [guid]::NewGuid().ToString('N'))
New-Item -ItemType Directory -Path $TestRoot | Out-Null

function git {
    param([Parameter(ValueFromRemainingArguments = $true)][string[]]$NativeArgs)
    $global:LASTEXITCODE = 0
    $command = $NativeArgs[2]
    switch ($command) {
        'branch' { Write-Output 'master'; return }
        'diff' { Write-Output $env:PAE_ROUND_TEST_STAGED_PATH; return }
        'check-attr' {
            $path = $NativeArgs[-1]
            $expected = Join-Path $env:PAE_ROUND_TEST_REPO_ROOT ($env:PAE_ROUND_TEST_STAGED_PATH -replace '/','\')
            $isExactAbsolute = [IO.Path]::IsPathRooted($path) -and [string]::Equals(
                [IO.Path]::GetFullPath($path), [IO.Path]::GetFullPath($expected),
                [StringComparison]::OrdinalIgnoreCase)
            if (-not $isExactAbsolute) { $global:LASTEXITCODE = 4; return }
            if (-not (Test-Path -LiteralPath $path)) { $global:LASTEXITCODE = 2; return }
            $state = if ($env:PAE_ROUND_TEST_TEXT_UNSET) { 'unset' } else { 'set' }
            Write-Output "$env:PAE_ROUND_TEST_STAGED_PATH`: text: $state"
            return
        }
        'rev-parse' {
            if ($NativeArgs[3] -eq '--show-toplevel') { Write-Output $env:PAE_ROUND_TEST_REPO_ROOT; return }
            if ($NativeArgs[3] -eq '--show-prefix') { Write-Output $env:PAE_ROUND_TEST_PREFIX; return }
            Write-Output 'stubblob'
            return
        }
        'hash-object' {
            if ($env:PAE_ROUND_TEST_TEXT_UNSET -and $NativeArgs[3] -ne '--no-filters') {
                $global:LASTEXITCODE = 3
                return
            }
            if (-not (Test-Path -LiteralPath $NativeArgs[-1])) { $global:LASTEXITCODE = 2; return }
            Write-Output 'stubblob'
            return
        }
        'commit' { Write-Output 'stub commit accepted'; return }
        'log' { Write-Output '0000000 Harness 169535939+Vin535LFJ@users.noreply.github.com'; return }
    }
}

function Run-Round {
    param([string[]]$Arguments)
    $named = @{}
    for ($i = 0; $i -lt $Arguments.Count; $i++) {
        $token = $Arguments[$i]
        if ($token.StartsWith('-')) {
            $key = $token.TrimStart('-')
            if (($i + 1) -lt $Arguments.Count -and -not $Arguments[$i + 1].StartsWith('-')) {
                $named[$key] = $Arguments[$i + 1]
                $i++
            } else {
                $named[$key] = $true
            }
        }
    }
    $output = @(& $Round @named *>&1 | ForEach-Object { "$_" })
    return [pscustomobject]@{ Code = $LASTEXITCODE; Text = $output }
}

$results = @()
function Record-Case {
    param([string]$Name, [int]$Expected, [int]$Actual, [string[]]$Output)
    $ok = $Expected -eq $Actual
    $script:results += [pscustomobject]@{ Name = $Name; Ok = $ok }
    Write-Output ("[{0}] {1}: expected={2} actual={3}" -f $(if ($ok) { 'PASS' } else { 'FAIL' }), $Name, $Expected, $Actual)
    if (-not $ok) { $Output | ForEach-Object { Write-Output "  $_" } }
}

$oldStaged = $env:PAE_ROUND_TEST_STAGED_PATH
$oldRoot = $env:PAE_ROUND_TEST_REPO_ROOT
$oldPrefix = $env:PAE_ROUND_TEST_PREFIX
$oldTextUnset = $env:PAE_ROUND_TEST_TEXT_UNSET
try {
    $env:PAE_ROUND_TEST_REPO_ROOT = $RepoRoot
    $env:PAE_ROUND_TEST_PREFIX = 'repos/ProceduralAvatarEngine/'
    $msg = Join-Path $TestRoot 'message.txt'
    'stub monorepo test' | Out-File -LiteralPath $msg -Encoding ascii

    $env:PAE_ROUND_TEST_STAGED_PATH = 'repos/ProceduralAvatarEngine/.agents/skills/pae-project-development/scripts/pae_round.ps1'
    $r = Run-Round @('-Stage','verify-staged','-Workspace',$Workspace,'-OutDir',(Join-Path $TestRoot 'verify'))
    Record-Case 'root-relative staged bytes resolve from Git root' 0 $r.Code $r.Text

    $env:PAE_ROUND_TEST_TEXT_UNSET = '1'
    $r = Run-Round @('-Stage','verify-staged','-Workspace',$Workspace,'-OutDir',(Join-Path $TestRoot 'verify-no-filters'))
    Record-Case '-text staged bytes use absolute attr path and --no-filters' 0 $r.Code $r.Text
    $env:PAE_ROUND_TEST_TEXT_UNSET = ''

    $r = Run-Round @('-Stage','commit','-Workspace',$Workspace,'-OutDir',(Join-Path $TestRoot 'commit-allowed'),'-Branch','master','-AllowWrite','-MessageFile',$msg,'-AllowedPaths','.agents/')
    Record-Case 'Workspace-relative whitelist accepts PAE staged path' 0 $r.Code $r.Text

    $env:PAE_ROUND_TEST_STAGED_PATH = 'repos/AvatarForge/README.md'
    $r = Run-Round @('-Stage','commit','-Workspace',$Workspace,'-OutDir',(Join-Path $TestRoot 'commit-rejected'),'-Branch','master','-AllowWrite','-MessageFile',$msg,'-AllowedPaths','.agents/')
    Record-Case 'outside-Workspace staged path remains rejected' 1 $r.Code $r.Text
} finally {
    $env:PAE_ROUND_TEST_STAGED_PATH = $oldStaged
    $env:PAE_ROUND_TEST_REPO_ROOT = $oldRoot
    $env:PAE_ROUND_TEST_PREFIX = $oldPrefix
    $env:PAE_ROUND_TEST_TEXT_UNSET = $oldTextUnset
}

$failed = @($results | Where-Object { -not $_.Ok }).Count
Write-Output "monorepo tests: $($results.Count - $failed)/$($results.Count) PASS"
Write-Output "artifacts: $TestRoot"
if ($failed -gt 0) { exit 1 }
