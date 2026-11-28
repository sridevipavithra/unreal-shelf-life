# PreToolUse hook (Bash / PowerShell): block an Unreal build while UnrealEditor.exe is running.
# Live Coding, or a game launched from the editor binary, holds the module DLLs, so the build would fail at link
# time after minutes of compiling. Exit code 2 blocks the tool call and shows stderr to Claude.
$ErrorActionPreference = "SilentlyContinue"
$payload = [Console]::In.ReadToEnd() | ConvertFrom-Json
$command = [string]$payload.tool_input.command
if ($command -notmatch 'Build\.bat|Build-Editor\.ps1|RunUBT') { exit 0 }
if (Get-Process -Name UnrealEditor) {
    [Console]::Error.WriteLine("Blocked: UnrealEditor.exe is running (editor, Live Coding or a game/test instance) and holds the module DLLs. Close it or wait for the run to finish, then build.")
    exit 2
}
exit 0
