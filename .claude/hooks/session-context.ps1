# SessionStart hook: a few lines of live project state for Claude's context (stdout is added to the session).
$ErrorActionPreference = "SilentlyContinue"
$root = $env:CLAUDE_PROJECT_DIR
$lines = @("Shelf Life session context:")
if (Get-Process -Name UnrealEditor) {
    $lines += "- UnrealEditor.exe is running: builds and pipeline runs must wait until it is closed."
}
$backlog = Join-Path $root "Docs\10_Playtest_Feedback_Backlog.md"
$open = Select-String -Path $backlog -Pattern "^## Round .*collected, not started" | ForEach-Object { $_.Line.TrimStart('#', ' ') }
if ($open) { $lines += "- Playtest rounds logged but not started: " + ($open -join "; ") }
$baseline = Join-Path $root "ShelfLife\Saved\Backups\smoke_baseline\Smoke.log"
if (Test-Path $baseline) {
    $lines += "- Smoke baseline from " + (Get-Item $baseline).LastWriteTime.ToString("yyyy-MM-dd HH:mm") + " (ShelfLife/Scripts/Run-SmokeTest.ps1)."
} else {
    $lines += "- No smoke baseline yet: run ShelfLife/Scripts/Run-SmokeTest.ps1 -SaveBaseline on a known-good build."
}
$lines -join "`n"
exit 0
