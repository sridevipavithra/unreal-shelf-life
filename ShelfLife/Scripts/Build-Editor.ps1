<#
.SYNOPSIS
  Builds the ShelfLifeEditor target (game, GameCore and ShelfLifeDev modules).

.DESCRIPTION
  Refuses to start while UnrealEditor.exe is running: Live Coding, or a game launched from the editor binary,
  holds the module DLLs and the link step fails. -Strict builds every .cpp on its own (no unity batching, no
  precompiled headers), which catches headers a file only got by accident from its unity neighbours.

.EXAMPLE
  ./Build-Editor.ps1
  ./Build-Editor.ps1 -Strict
#>
param(
    [string]$Engine = "C:\Program Files\Epic Games\UE_5.8\Engine",
    [switch]$Strict
)

$ErrorActionPreference = "Stop"
if (Get-Process -Name UnrealEditor -ErrorAction SilentlyContinue) {
    Write-Error "UnrealEditor.exe is running (editor or a game/test instance). Close it, then build."
    exit 2
}
$project = Resolve-Path (Join-Path $PSScriptRoot "..\ShelfLife.uproject")
$extra = @()
if ($Strict) { $extra = @("-DisableUnity", "-NoPCH", "-NoSharedPCH") }
& (Join-Path $Engine "Build\BatchFiles\Build.bat") ShelfLifeEditor Win64 Development "-Project=$project" -WaitMutex @extra 2>&1 |
    Select-String -Pattern "error|warning C|Result:" | ForEach-Object { $_.Line }
exit $LASTEXITCODE
