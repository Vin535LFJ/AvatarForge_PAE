#Requires -Version 5.1
<#
.SYNOPSIS
  Regression tests for pae_round.ps1 workspace path resolution.

.DESCRIPTION
  Verifies that the default workspace follows the script's PAE checkout rather
  than the caller's current directory, and that an explicit -Workspace wins.
  A stub git command records the -C argument; no real repository is modified,
  no commit is created, and no test artifact is deleted.
#>
[CmdletBinding()]
param()
$ErrorActionPreference = 'Stop'

$ScriptDir = Split-Path -Parent $MyInvocation.MyCommand.Path
$Round = Join-Path $ScriptDir 'pae_round.ps1'
$ExpectedWorkspace = [IO.Path]::GetFullPath((Join-Path $ScriptDir '..\..\..\..'))
$TestRoot = Join-Path $env:TEMP ("pae-round-workspace-tests-" + [guid]::NewGuid().ToString('N'))
New-Item -ItemType Directory -Path $TestRoot | Out-Null

$GitStub = Join-Path $TestRoot 'git.cmd'
@'
@echo off
>>"%PAE_ROUND_TEST_GIT_LOG%" echo %*
if "%~3"=="rev-parse" if "%~4"=="HEAD" echo 0000000000000000000000000000000000000000
if "%~3"=="branch" echo master
if "%~3"=="config" echo 169535939+Vin535LFJ@users.noreply.github.com
if "%~3"=="rev-list" echo 0	0
exit /b 0
'@ | Out-File -LiteralPath $GitStub -Encoding ascii

function Assert-WorkspaceCase {
    param(
        [string]$Name,
        [string]$Location,
        [string]$Workspace
    )

    $caseDir = Join-Path $TestRoot $Name
    New-Item -ItemType Directory -Path $caseDir | Out-Null
    $log = Join-Path $caseDir 'git-args.log'
    $outDir = Join-Path $caseDir 'out'
    $env:PAE_ROUND_TEST_GIT_LOG = $log
    $roundArgs = @{ Stage = 'baseline'; OutDir = $outDir }
    if ($PSBoundParameters.ContainsKey('Workspace')) {
        $roundArgs.Workspace = $Workspace
        $expected = [IO.Path]::GetFullPath($Workspace)
    } else {
        $expected = $ExpectedWorkspace
    }

    Push-Location -LiteralPath $Location
    try {
        $output = @(& $Round @roundArgs *>&1 | ForEach-Object { "$_" })
        $code = $LASTEXITCODE
    } finally {
        Pop-Location
    }
    if ($code -ne 0) {
        throw "$Name exited $code`n$($output -join [Environment]::NewLine)"
    }

    $actual = @()
    foreach ($line in @(Get-Content -LiteralPath $log)) {
        if ($line -notmatch '^-C\s+(?:"([^"]+)"|(\S+))\s+') {
            throw "$Name produced an unexpected git invocation: $line"
        }
        $actual += $(if ($Matches[1]) { $Matches[1] } else { $Matches[2] })
    }
    if ($actual.Count -eq 0) { throw "$Name did not invoke git" }
    foreach ($path in $actual) {
        if (-not [string]::Equals([IO.Path]::GetFullPath($path), $expected, [StringComparison]::OrdinalIgnoreCase)) {
            throw "$Name expected workspace '$expected' but git received '$path'"
        }
    }
    Write-Output "[PASS] $Name -> $expected"
}

$oldPath = $env:PATH
try {
    $env:PATH = "$TestRoot;$env:PATH"
    Assert-WorkspaceCase -Name 'default-from-pae-root' -Location $ExpectedWorkspace
    Assert-WorkspaceCase -Name 'default-from-unrelated-cwd' -Location $TestRoot
    Assert-WorkspaceCase -Name 'explicit-workspace-with-spaces' -Location $TestRoot -Workspace (Join-Path $TestRoot 'explicit workspace')
} finally {
    $env:PATH = $oldPath
    Remove-Item Env:PAE_ROUND_TEST_GIT_LOG -ErrorAction SilentlyContinue
}

Write-Output 'workspace tests: 3/3 PASS'
Write-Output "artifacts: $TestRoot"
