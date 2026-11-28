# Shelf Life

A local split-screen co-op stealth comedy prototype in **Unreal Engine 5.8 (C++)**.
Two toys, **Pip** (a bouncy wind-up mushroom) and **Tock** (a small clockwork robot), sneak through a giant
after-hours toy shop called the Clock Gallery. The shop's "Watchwork" guards (a sweeping Lensling camera, sensor
pucks, tremor mats) are on watch, and the toys must take the winding key and escape.

The prototype was built with an AI-assisted pipeline: **Claude Code** for the C++ gameplay, editor Python
and Blender Python; **Blender** for procedurally scripted props, environment kit and characters; and
**ElevenLabs** for voice, SFX and music. See [`Docs/`](Docs/) for the design and [`.claude/`](.claude/) for the
agent workflow.

## Repository map

| Path | What |
|---|---|
| `ShelfLife/` | The Unreal project (`ShelfLife.uproject`, `Source/`, `Plugins/`, `Config/`, `Content/`) |
| `ShelfLife/Plugins/GameCore/` | Reusable gameplay layer with no Shelf Life dependency: FX, screen effects, retargeted visuals, time lock / rewind, editor pipeline helpers |
| `ShelfLife/Source/ShelfLife/` | The game module: characters, Watchwork AI, puzzle devices, co-op director, HUD |
| `ShelfLife/Source/ShelfLifeDev/` | Automation (smoke test, demo autopilot, split-screen test), excluded from Shipping |
| `ShelfLife/Scripts/` | `Run-SmokeTest.ps1`: runs the smoke test and diffs it against a baseline |
| `ShelfLifeArt/Blender/Scripts/` | Blender Python that builds every prop, the environment kit and both characters (`build_all.py`) |
| `ShelfLifeArt/Unreal/` | Editor Python pipeline: imports, materials, FX, UI, audio, level build (`run_pipeline.py`) |
| `ShelfLifeArt/Audio/` | Script, manifest and WAVs for the ElevenLabs VO, SFX and music |
| `ShelfLifeArt/Icons`, `Previews/` | Rendered HUD icons and asset review sheets |
| `Docs/` | Design docs 00–09 (vision, art, characters, level, AI, mechanics, FTUE, tooling, procedural, Blender), the playtest backlog (10), code architecture (11) and the C++ review (12) |

## Set up the Game Animation Sample content

Pip moves with Epic's motion-matched **Game Animation Sample** character, retargeted to Pip's skeleton. Epic's
license doesn't allow redistributing that content, so it isn't in this repository (see `.gitignore`). To run:

1. Get the free **Game Animation Sample** project for UE 5.8 from Fab and create a project from it.
2. Copy these folders from its `Content/` into `ShelfLife/Content/`: `Characters`, `Blueprints`, `Levels`,
   `IsolatedExamples`, `MetaHumans`, `Movies`, `Input`, `Widgets`, `Misc`, and `Audio/Ambient`, `Audio/Foley`,
   `Audio/Mix`, `Audio/DefaultAttenuation.uasset`.
3. Remove the sample's sprint mapping (sneak uses Shift):
   `UnrealEditor.exe ShelfLife/ShelfLife.uproject -ExecutePythonScript="<repo>/ShelfLifeArt/Unreal/tools/remove_sprint.py"`.

Pip's dodge plays driver clips from `Content/MechanicsLab/Animation/UEFN` when present; without them the dodge
still works, just without its animation.

Large binary files (`.uasset`, `.umap`, `.blend`, `.fbx`, images, audio) are stored with **Git LFS**: run
`git lfs install` before cloning.

## Build and run

Requirements: Unreal Engine 5.8, Visual Studio 2022 or later with the C++ game workload, and Blender 5.3 (only to rebuild art).

```powershell
# Close the editor first: Live Coding blocks command-line builds.
& "C:\Program Files\Epic Games\UE_5.8\Engine\Build\BatchFiles\Build.bat" ShelfLifeEditor Win64 Development -Project="$PWD\ShelfLife\ShelfLife.uproject" -WaitMutex
# Then open ShelfLife/ShelfLife.uproject. The startup and default map is /Game/Maps/L_ClockGallery.
```

The start menu offers **1 player** (Tab switches between Pip and Tock) or **2 players** (split screen; player 2
uses a gamepad or IJKL on the shared keyboard). Press **H** in game for the controls panel.

### Automated checks

```powershell
./ShelfLife/Scripts/Run-SmokeTest.ps1        # every mechanic in order; diffs 43 checks against the saved baseline
```

Command-line switches on the game or editor executable (handled by the `ShelfLifeDev` module):

| Switch | Does |
|---|---|
| `-ShelfLifeSmoke` | Scripted smoke test through the level; screenshots go to `ShelfLife/Saved/Smoke/` |
| `-ShelfLifeDemo` | Autopilot playthrough used to record the demo video (`ShelfLifeArt/Unreal/record_demo.ps1`) |
| `-ShelfLifeSplitTest` | Split-screen render captures to `ShelfLife/Saved/Demo/split_*.png` |

## Rebuilding the art

```powershell
blender --background --factory-startup --python ShelfLifeArt/Blender/Scripts/build_all.py -- ShelfLifeArt
UnrealEditor.exe ShelfLife/ShelfLife.uproject -ExecutePythonScript="<repo>/ShelfLifeArt/Unreal/run_pipeline.py" -ShelfLifeQuit -unattended
```

Every script is safe to re-run. See [`ShelfLifeArt/Unreal/README.md`](ShelfLifeArt/Unreal/README.md) for the step list.

## Third-party content

Pip's locomotion uses Epic's **Game Animation Sample** character (`Content/Characters`, `Content/Blueprints`),
retargeted to Pip's skeleton. Some gameplay mechanics (time distortion, chain/rope) were adapted from the author's
earlier *GameMechanics* project.
