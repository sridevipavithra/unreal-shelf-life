---
name: unreal-pipeline
description: Import Blender output into Unreal and rebuild the Clock Gallery level with the editor Python pipeline (props, environment, characters, retarget, FX, UI, audio, level build). Use when assets, materials, characters, the level layout or placed gameplay actors need to change, or when asked to "rebuild the level" / "re-import".
---

# Unreal content pipeline

Everything in `ShelfLife/Content/Art`, `Audio` and `Maps/L_ClockGallery` is produced by
`ShelfLifeArt/Unreal/*.py`. Change the script, re-run it — never hand-fix assets in the editor (the next run
overwrites them).

## Run

The editor must be **closed**. One editor launch runs the steps and quits:

```powershell
& "<Engine>/Binaries/Win64/UnrealEditor.exe" "<repo>/ShelfLife/ShelfLife.uproject" `
  -ExecutePythonScript="<repo>/ShelfLifeArt/Unreal/run_pipeline.py" -ShelfLifeQuit -unattended `
  -ShelfLifeSteps="environment,clock_gallery_dressed"     # optional subset; QUOTE the comma list in PowerShell
```

Each step logs `[ShelfLife] STEP <name> ok|FAILED`. Batch all the steps you need into **one** run.

| Step | Script | Does |
|---|---|---|
| `props` | `setup_props.py` | master material + palette instances, prop FBX import, collision |
| `environment` | `setup_env.py` | 19-piece environment kit + dressing props |
| `characters` | `setup_characters.py` | `SK_Pip` / `SK_Tock`, skeletons, clips, sockets (via `unreal.GameCoreEditorLibrary`) |
| `retarget` | `setup_retarget.py` | IK rig + retargeter from the sample mannequin to Pip |
| `fx` | `setup_fx.py` | FX materials (particles, rings, overlay, vision cone, screen effects) |
| `ui` | `setup_ui.py` | HUD icons and billboard materials |
| `audio` | `setup_audio.py` | imports `ShelfLifeArt/Audio/{VO,SFX,Music}` |
| `clock_gallery_graybox` / `clock_gallery_dressed` | `build_clock_gallery*.py` | builds the maps from the layout tables |

## Rules that cost time before

- A **clean character re-import** deletes the retargeter: run `retarget` in a **separate** editor session afterwards.
- Never delete and `new_level` the same map in one session.
- Python `unreal.Rotator(roll, pitch, yaw)` — not pitch-first.
- Script-imported assets face +Y in Unreal.
- The level script maps layout coordinates with `Y()`; use `raw(True)` for already-built coordinates.
- `check_overlaps()` runs on every level build and must report **0**.
- C++ actors are spawned by class name (`gp("ShelfLifeGate", ...)` → `/Script/ShelfLife.ShelfLifeGate`). If a C++
  class is renamed, update the name here too, and add a `[CoreRedirects]` entry for already-saved maps.

## After a run

1. Read the pipeline log for `FAILED` steps and warnings about missing assets.
2. Run the `build-and-smoke` skill: the smoke test catches broken placement (devices it can't find report `=0`
   on the `setup` line).
