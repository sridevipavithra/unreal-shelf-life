# PostToolUse hook (Edit / Write): after a C++ edit, refresh the graphify knowledge graph in the
# background (AST-only, no API cost) so the next "graphify query" sees the change. Never blocks.
$ErrorActionPreference = "SilentlyContinue"
$payload = [Console]::In.ReadToEnd() | ConvertFrom-Json
$path = [string]$payload.tool_input.file_path
if ($path -notmatch '\.(h|cpp|cs)$' -or $path -notmatch '[\\/](Source|Plugins)[\\/]') { exit 0 }
$project = Join-Path $env:CLAUDE_PROJECT_DIR "ShelfLife"
if (-not (Get-Command graphify) -or -not (Test-Path $project)) { exit 0 }
Start-Process -FilePath "graphify" -ArgumentList "update", "." -WorkingDirectory $project -WindowStyle Hidden
exit 0
