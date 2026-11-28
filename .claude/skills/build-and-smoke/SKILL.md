---
name: build-and-smoke
description: Build the Shelf Life C++ and prove the game still works - compile, run the 43-check smoke test, compare with the baseline and look at the screenshots. Use after any C++ change, before reporting a change as done, or when asked to verify, test or check the build.
---

# Build and smoke test

The smoke test is the project's regression suite: the game drives itself through every mechanic in order and
logs one `[Smoke]` line per check, with screenshots. A change is done when the build passes and the smoke result
matches the baseline (or differs only where the change meant it to).

## 1. Build

```powershell
./ShelfLife/Scripts/Build-Editor.ps1
```

- It refuses while `UnrealEditor.exe` runs (Live Coding or a game instance locks the DLLs). Close it, rerun.
- Errors are printed as `file(line,col): error ...`. Fix the first error first; later ones are often cascades.
- After moving code between files, also run `-Strict` (no unity build, no precompiled headers). It catches
  `.cpp` files that compile only because a unity neighbour included what they need.

## 2. Smoke test (~2 minutes)

```powershell
./ShelfLife/Scripts/Run-SmokeTest.ps1
```

Output: `identical to baseline (43 checks)`, or the differing lines (`<=` baseline only, `=>` this run only).
Positions and numbers are masked, so a diff is a change in **result**, not in float noise.

| Result | Meaning | Do |
|---|---|---|
| identical | behaviour preserved | report it |
| diff on a line you changed on purpose | intended change | say so, then `Run-SmokeTest.ps1 -SaveBaseline` |
| any other diff, `FAILED`, `TIMEOUT` | regression | investigate before anything else (`visual-debugging` skill) |

## 3. Look at the pictures

Screenshots: `ShelfLife/Saved/Smoke/*.png`; baseline: `ShelfLife/Saved/Backups/smoke_baseline/*.png`. Open the
pairs that cover what you touched (Read the PNGs). Cameras, HUD and FX regress visually before they regress in logs.

| Shot | Covers |
|---|---|
| `00_intro`, `00b_cutscene` | intro cutscene, letterbox, captions |
| `01_player_view`, `01b_dialogue_hud` | Pip's camera, HUD, subtitles |
| `04_carry`, `05_timelock`, `06_rewind`, `07_stomp`, `08_decoy`, `09_dodge` | abilities and their FX |
| `10_puzzle`, `11_escape` | brake / crank / cabinet / key / shutter |
| `12_gravity`, `13_lane*` | gravity wall, the three lanes |
| `15_split`, `16_split_nofx`, `17_split_nopp` | split screen, with and without effects |

## Other automation

```powershell
# Split screen (both views captured to Saved/Demo/split_*.png with camera diagnostics)
Start-Process "<Engine>/Binaries/Win64/UnrealEditor.exe" -ArgumentList '"<repo>/ShelfLife/ShelfLife.uproject" -game -windowed -ShelfLifeSplitTest -log=Split.log' -Wait
# Whole-level autopilot + video (needs ffmpeg)
./ShelfLifeArt/Unreal/record_demo.ps1
```

Always launch the game with `Start-Process -Wait`: a plain launch returns before the game exits.
