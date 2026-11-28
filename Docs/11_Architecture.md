# 11 — Code Architecture

How the Shelf Life C++ is organised, and the rules that keep it that way. For what the game *is*, see 00–08.

## Layers

```mermaid
flowchart TD
    Dev["ShelfLifeDev<br/><i>DeveloperTool module — never in Shipping</i><br/>smoke test · demo autopilot · split-screen test"]
    Game["ShelfLife<br/><i>game module</i><br/>characters · Watchwork AI · puzzle devices · co-op director · HUD"]
    Core["GameCore plugin<br/><i>reusable runtime — knows nothing about Shelf Life</i><br/>FX · screen effects · retargeted visuals · time lock / rewind · props"]
    CoreEd["GameCoreEditor<br/><i>editor-only</i><br/>pipeline helpers for Python"]
    Engine["Unreal Engine 5.8 + Game Animation Sample content"]

    Dev --> Game --> Core --> Engine
    CoreEd --> Engine
```

**Dependencies only point down.** GameCore never includes a ShelfLife header; ShelfLife never includes a
ShelfLifeDev header. Lower layers expose *extension points* instead of knowing about higher ones:

| Extension point | Lower layer | Used by |
|---|---|---|
| `UTimeLockSubsystem` (abstract) + `OnLockStarted/Released/Tick`, `GatherLockCandidates` | GameCore | `UShelfLifeTimePowers` adds unlock rules, meter costs, Watchwork devices as targets, themed FX |
| `URewindComponent` + `OnRewindStarted/Finished/Step` | GameCore | `UShelfLifeRewindComponent` adds pose echoes and tape motes |
| `ITimeLockable` interface / `TimeLockable` tag | GameCore | `ASwingingPropActor` (pendulum), any placed prop |
| `UGameCoreSettings` (Project Settings › Game Core) | GameCore | `DefaultGame.ini` binds Shelf Life's materials, meshes, icon / sound folders, retargeter |
| `AShelfLifeCoopDirector::OnDirectorBeginPlay` | ShelfLife | `ShelfLifeDev` attaches automation components when its command-line switch is present |

## Modules

| Module | Type | Size | Contents |
|---|---|---|---|
| `Plugins/GameCore/Source/GameCore` | Runtime | ~2.4k lines, 37 files | `FX/` particle bursts, rings, afterimages, mesh overlays, screen-effects subsystem + camera modifier, vision cone, alert bubble, world icon marker · `Assets/` icon and sound libraries · `Animation/` retarget-pose anim instance, retargeted-visual library · `Time/` time lock, rewind, `ITimeLockable` · `Props/` swinging prop |
| `Plugins/GameCore/Source/GameCoreEditor` | Editor | 3 files | `UGameCoreEditorLibrary::AddMeshSocket` (Python can't name sockets) |
| `Source/ShelfLife` | Runtime (primary game module) | ~11k lines, 74 files | see below |
| `Source/ShelfLifeDev` | DeveloperTool | 7 files | `UShelfLifeSmokeTestComponent`, `UShelfLifeDemoAutopilotComponent`, `UShelfLifeSplitTestComponent` |

### ShelfLife module layout

Every module uses `Public/` (headers other modules may include) and `Private/` (implementation, plus headers only
this module uses), one class per file, grouped by area:

| Folder | Classes |
|---|---|
| `Characters/` | `UShelfLifePipAbilityComponent` (added at runtime to the sample character that drives Pip), `AShelfLifeTockCharacter`, `AShelfLifeWindUpDecoy` |
| `Interaction/` | `AShelfLifeInteractable` (abstract base: focus highlight, use / chain reach, held interactions), `UShelfLifeInteractorComponent` (finds the best target in reach or in the chain crosshair) |
| `Puzzle/` | brake, crank, winding key, key cabinet, shutter + handles, laser lever + trap, time spring, gates, gravity zone, safe display |
| `Watchwork/` | `UShelfLifeWatchwork` (world subsystem: clue ledger, suspicion, toy registry, spoken-line queue), the devices (`AShelfLifeLenslingCamera`, `AShelfLifeSensorPuck`, `AShelfLifeTremorMat`), shared types, stealth helpers |
| `Time/` | `UShelfLifeTimePowers`, `UShelfLifeRewindComponent` (GameCore subclasses) |
| `Presentation/` | `UShelfLifeCameraRigComponent`, `UShelfLifeFaceAnimatorComponent`, `UShelfLifeMusicComponent` |
| `Coop/` | `AShelfLifeCoopDirector` (session flow), `UShelfLifeInputConfig` (Enhanced Input built in code) |
| `FX/` | `FShelfLifeFX` themed presets; `ShelfLifeColors.h` palette |
| `Private/UI/` | `SShelfLifeHUD`, `SShelfLifeRadial`, HUD style (Slate, module-private) |

### The co-op director

`AShelfLifeCoopDirector` is the one actor that knows the whole session. Its implementation is split by
responsibility, and the parts with their own state are components:

| File / component | Responsibility |
|---|---|
| `ShelfLifeCoopDirector.cpp` | setup (Pip from the sample character, Tock, players), input routing, split screen, per-frame order |
| `…Play.cpp` | co-op rules: Tock riding Pip, the mushroom-cap jump, chain and time-lock targets |
| `…Objectives.cpp` | each toy's checklist, route progress, guide wisps |
| `…Narrative.cpp` | intro conversation, spoken-line queue, voice-over, subtitles |
| `…Cinematics.cpp` | intro cutscene and Watchwork tour, encounter beats, caught / game over / retry |
| `…HUD.cpp` | the read-only queries `SShelfLifeHUD` draws from |
| `UShelfLifeCameraRigComponent` | both toys' cameras and the detection shake |
| `UShelfLifeFaceAnimatorComponent` | painted faces: blinks, lip-sync from the voice envelope, reactions |
| `UShelfLifeMusicComponent` | score and room tone |

Per-frame order matters (cameras must run after both toys move), so the director ticks in `TG_PostUpdateWork`
with both toys as prerequisites, and drives its components explicitly instead of letting them tick on their own.

## Data and content

* **No hard-coded asset paths in GameCore.** `UGameCoreSettings` holds soft references; Shelf Life sets them in
  `Config/DefaultGame.ini` under `[/Script/GameCore.GameCoreSettings]`.
* **Renamed or moved classes keep old content loading** through `[CoreRedirects]` in `Config/DefaultEngine.ini`.
* **Content is generated, not hand-placed**: `ShelfLifeArt/Blender/Scripts` builds every mesh, and
  `ShelfLifeArt/Unreal/run_pipeline.py` imports them and builds the maps. C++ classes are spawned by name from the
  level script (`build_clock_gallery_dressed.py`), so a C++ rename also updates that script.

## Verification

* `Scripts/Run-SmokeTest.ps1` runs the game with `-ShelfLifeSmoke` (every mechanic in order, one `[Smoke]` line per
  check, screenshots to `Saved/Smoke`) and diffs the results against a baseline. Every refactor step in
  [12_Code_Review.md](12_Code_Review.md) was verified this way, plus a visual check of the screenshots.
* `-ShelfLifeSplitTest` captures both split-screen views with camera diagnostics; `-ShelfLifeDemo` plays the whole
  level on autopilot and records it.
* `ShelfLife/Scripts/Build-Editor.ps1 -Strict` builds without unity batching or precompiled headers, so every .cpp
  must include what it uses.

## Conventions

Epic's [C++ coding standard](https://dev.epicgames.com/documentation/en-us/unreal-engine/epic-cplusplus-coding-standard-for-unreal-engine):
type prefixes (`A`/`U`/`F`/`E`/`I`/`S`), `b` for booleans, `TObjectPtr` for UPROPERTY object pointers, forward
declarations in headers, private dependencies where possible. Project additions:

* Game classes carry the `ShelfLife` prefix; components end in `Component`. GameCore classes have no game prefix.
* Tunables are `UPROPERTY(EditAnywhere)` with units in the comment (cm, seconds, degrees).
* Comments say *why* — many record a playtest decision ("playtest: …") so a later change doesn't undo it.
