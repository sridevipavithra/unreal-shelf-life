<#
.SYNOPSIS
  Runs the Shelf Life smoke test (-ShelfLifeSmoke) in a standalone game window and compares it with a baseline.

.DESCRIPTION
  The game drives itself through every mechanic (carry, time lock, rewind, stomp, decoy, dodge, chain, puzzle,
  key, escape, gravity wall, lanes, split screen), logs one "[Smoke]" line per check and saves screenshots to
  Saved/Smoke. This script normalises the log (positions, rotations and numbers are masked, so only results are
  compared) and diffs it against a saved baseline. Exit code 0 = identical results, 1 = differences.

.EXAMPLE
  ./Run-SmokeTest.ps1                    # run and compare with Saved/Backups/smoke_baseline
  ./Run-SmokeTest.ps1 -SaveBaseline      # run and make this run the new baseline
#>
param(
    [string]$Engine = "C:\Program Files\Epic Games\UE_5.8\Engine",
    [string]$Baseline = "",
    [switch]$SaveBaseline
)

$ErrorActionPreference = "Stop"
$project = Resolve-Path (Join-Path $PSScriptRoot "..\ShelfLife.uproject")
$root = Split-Path $project
if (-not $Baseline) { $Baseline = Join-Path $root "Saved\Backups\smoke_baseline" }
$log = Join-Path $root "Saved\Logs\Smoke.log"

Remove-Item -Recurse -Force (Join-Path $root "Saved\Smoke") -ErrorAction SilentlyContinue
$editor = Join-Path $Engine "Binaries\Win64\UnrealEditor.exe"
$args = "`"$project`" /Game/Maps/L_ClockGallery -game -windowed -ResX=1280 -ResY=720 -ShelfLifeSmoke -unattended -nosound -log=Smoke.log"
# Start-Process -Wait: a plain launch returns before the game exits.
Start-Process -FilePath $editor -ArgumentList $args -Wait

function Get-SmokeResults([string]$Path) {
    Select-String -Path $Path -Pattern "\[Smoke\]" | ForEach-Object {
        ($_.Line -replace '^.*\[Smoke\] ', '') `
            -replace 'V\(X=[^)]*\)', 'V(..)' -replace 'R\(P=[^)]*\)', 'R(..)' `
            -replace '[A-Za-z]:[/\\][^ ]*[/\\]', '' -replace '[-0-9]+\.[0-9]+', '#'
    }
}

$now = @(Get-SmokeResults $log)
Write-Output "smoke checks logged: $($now.Count)"
if ($SaveBaseline) {
    Remove-Item -Recurse -Force $Baseline -ErrorAction SilentlyContinue
    Copy-Item -Recurse (Join-Path $root "Saved\Smoke") $Baseline
    Copy-Item $log (Join-Path $Baseline "Smoke.log")
    Write-Output "saved as baseline: $Baseline"
    exit 0
}
$before = @(Get-SmokeResults (Join-Path $Baseline "Smoke.log"))
$diff = Compare-Object $before $now
if ($diff) {
    Write-Output "DIFFERENCES vs baseline (<= baseline only, => this run only):"
    $diff | ForEach-Object { "  $($_.SideIndicator) $($_.InputObject)" }
    exit 1
}
Write-Output "identical to baseline ($($before.Count) checks)"
exit 0
