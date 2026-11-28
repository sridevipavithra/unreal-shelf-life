# Unreal pipeline scripts

Editor Python scripts that bring the Blender output into `ShelfLife/` and build the maps.
All are **safe to re-run**. Run them with the editor **closed**: each one launches the
editor, runs, then quits.

```
UnrealEditor.exe ShelfLife/ShelfLife.uproject -ExecutePythonScript="<repo>/ShelfLifeArt/Unreal/run_pipeline.py" -ShelfLifeQuit -unattended
```

(Or open the editor and use *Tools → Execute Python Script* without `-ShelfLifeQuit`.)

| Script | Does |
|---|---|
| `run_pipeline.py` | All of the below in one session; logs `[ShelfLife] STEP … ok/FAILED` |
| `setup_props.py` | Master material + palette `MI_*`, imports prop FBX, materials, simple collision, places them in `L_ImportTest` |
| `setup_characters.py` | Imports `SK_Pip`/`SK_Tock` (+ skeleton, physics asset, `A_*` clips), materials, scale test in `L_ImportTest` |
| `build_clock_gallery.py` | Rebuilds `/Game/Maps/L_ClockGallery_Graybox` from Docs/03 |
| `tools/dump_sample_skeleton.py` | Exports the sample's mannequin(s) to FBX for the skeleton record |
| `shelflife_unreal.py` | Shared helpers (palette read from the Blender kit, import, materials) |

Typical loop: change a Blender script → `build_all.py` in Blender → `run_pipeline.py` in Unreal.

## Clock Gallery graybox (`L_ClockGallery_Graybox`)

Built from the coordinate table in `Docs/03`. It uses metres from the south-west corner, X = east, Y = north
(1 m = 100 Unreal units). Grey = architecture. Palette colours mark gameplay:
brass = devices/mechanisms, berry = Lensling camera and shutter handles, mint = winding key,
ink stripe = exposed main aisle, teal pad = safe Tock placement. Floating labels name each
element (editor only, hidden in game). Outliner folders: `Graybox/*`, `Dressing/Props`, `Lighting`, `Gameplay`.

Includes: 24 × 18 × 6 m shell, loading bay + shutter with two separated handles and key slot,
office alcove (door at (21,14), high window from the shelf side), office corridor with hatch
at (6,14) and a 1 m low divider, key cabinet with alarm sensor, Lensling at (12,17,4.7),
pendulum brake (15,12,3) on a beam, clock-face crank (10,13), main aisle, cover islands A/B,
repair-bench route, 1.1 m upper clock shelf with climb crate and safe Tock pad, start shelf
with two PlayerStarts, prop dressing, amber point lights + cool moonlight, NavMeshBoundsVolume.

**Interpretations to review** (Docs/03 left these open):
- **Loading shutter.** It sits at y = 2 as specified, so it's an interior wall with a 3 m opening and a loading bay (exit zone) behind it.
- **Repair-bench route** ("X 2–6"). This is a 0.75 m bench along x 2–3, with the floor route at x 3–6 hidden from the aisle camera by 1.4 m shelving at x 6.
- **Office corridor.** It runs y 14–18. It's a tall wall with the hatch west of x = 7, then the 1 m low divider east of x = 7, so the camera still sees over it.
- **Upper clock shelf.** It's a solid 5 × 8 m block at 1.1 m. Pip reaches it via a 0.55 m crate.

## v0.4 — playable Clock Gallery (C++ gameplay + FX)

Pipeline steps now: props → environment → characters → **retarget** (IK_Pip + RTG_UEFN_to_Pip, from the
sample's Echo retargeter) → **fx** (`setup_fx.py`, materials in /Game/Art/FX) → graybox → dressed level.
Run a subset with `"-ShelfLifeSteps=fx,clock_gallery_dressed"` (quote it in PowerShell: the comma).

**Play:** open `/Game/Maps/L_ClockGallery` and press Play. `AShelfLifeCoopDirector` (in the level) turns the
Game Animation Sample character into Pip (motion-matched locomotion retargeted onto SK_Pip), spawns Tock,
builds input + HUD. Solo: **Tab** swaps Pip/Tock. **F2 / Start** adds player 2 (split screen, gamepad) as Tock.

| | Pip | Tock |
|---|---|---|
| E / X | use, pick up / put down Tock | chain: hook, hold, release (brake, Lensling housing) |
| X / Y | stomp (in the air) | brace |
| V / B | dodge | — |
| G / D-pad up | wind-up mouse decoy | — |
| Q / LB, R / RB | time lock, rewind (shared meter) | same |

Ported from GameMechanics (TimeDistortion plugin) and re-themed: FX system (particles/rings/screen),
time lock, rewind, gravity zones, stomp, dodge (8 dodge clips copied to /Game/MechanicsLab/Animation/UEFN),
decoy (now Pip's wind-up mouse), retarget bridge. C++: `ShelfLifeFX`, `ShelfLifeGameplay` (Watchwork,
Lensling, tremor mat, brake, crank, cabinet, key, shutter), `ShelfLifeToys` (Pip abilities, Tock, rewind,
time powers), `ShelfLifeCoop` (director, input, HUD, smoke test).

**Smoke test** (editor closed): `UnrealEditor.exe ShelfLife.uproject /Game/Maps/L_ClockGallery -game -windowed
-ResX=1600 -ResY=900 -ShelfLifeSmoke` — scripted carry / time lock / rewind / stomp / decoy / dodge / full
puzzle / escape / gravity, screenshots in `ShelfLife/Saved/Smoke/`, then quits.

Sockets: the v0.4 re-import is clean (bones moved), so re-add the 6 sockets; `tools/print_socket_offsets.py`
prints exact values. Carry works without them (falls back to Pip's capsule).

### v0.4b
- Toys drawn at `ToyScale` 0.6 (CoopDirector), Pip slower (`PipSpeedScale` 0.42), director-driven follow camera (`PipCameraDistance`).
- **Sensor puck** (`AShelfLifeSensorPuck`, Docs/04 mobile guard): patrols the main aisle, hears decoys/stomps/mat,
  investigates, searches; floor gaze ring. Rigid device (body + periscope eye), animated in code — no skeleton.
  Uses the navmesh when present, otherwise steers with sweep feelers.
- Lensling 1.8x, volumetric beam, floor gaze spot. Suspicion is shared in the Watchwork (any device can catch).
- Gravity wall: south wall under the plate shelf, marked with pulsing plum rings.
- Split screen: F2 / Start. P1 = keyboard+mouse (Pip). P2 = first gamepad, or shared keyboard IJKL / arrows /
  U chain / O brace / Y time lock / H rewind (Tock). `bOffsetPlayerGamepadIds`, vertical split.

### v0.4c — story, FTUE, icons, guards
- Storybook intro (8 lines, E/X continue, H skip) and in-game Pip/Tock banter that teaches each mechanic the
  first time it matters (AShelfLifeCoopDirector::BuildStory / TickStory). Dialogue queue: UShelfLifeWatchwork::Say.
- Icons rendered in Blender (`Blender/Scripts/render_icons.py` -> `ShelfLifeArt/Icons`), imported by `setup_ui.py`
  to /Game/Art/UI/Icons; world markers (AShelfLifeMarker) replace text labels; alert bubbles over devices.
- 3 sensor pucks with periscope ray cones (SM_FX_VisionCone + M_FX_VisionCone); Lensling searchlight cone.
- Controls moved off F1/F2 (those are UE's debug wireframe/unlit view modes): H help, P split screen,
  P2 shared keyboard rewind = N.
- Startup + game default map: L_ClockGallery.
