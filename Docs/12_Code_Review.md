# 12 — C++ Review and Refactor (2026-11-27)

A review of the whole Shelf Life C++ codebase against Unreal's module rules and Epic's coding standard, and the
refactor that followed. Architecture after the refactor: [11_Architecture.md](11_Architecture.md).

## Starting point

* ~10.8k lines in **6 files** in one module: `ShelfLifeCoop.cpp` alone was 3,200 lines, holding the session, input,
  cameras, faces, music, narrative, cinematics, the Slate HUD, the smoke test and the split-screen test.
* Reusable systems (FX, time lock, rewind, retargeting) were welded to Shelf Life: hard-coded `/Game/...` paths,
  the game's palette, the game's subsystems.
* Editor-only code (`UShelfLifeEditorLibrary`) and test automation shipped inside the runtime game module.

## Method

1. Back up the sources, run the smoke test (`-ShelfLifeSmoke`: 43 checks across every mechanic, plus screenshots)
   and keep the result as a **baseline**.
2. Refactor in phases. After each: full build, smoke test, diff of the normalised `[Smoke]` log against the
   baseline (`Scripts/Run-SmokeTest.ps1`), and a visual check of the screenshots.
3. Mechanical moves were done by scripts that assert every anchor and count what they moved (e.g. 182 of 182
   function definitions in phase B), so nothing was retyped by hand.

| Phase | Change | Smoke result |
|---|---|---|
| A | `GameCore` plugin (runtime + editor modules) extracted; asset paths moved to `UGameCoreSettings`; `[CoreRedirects]` for every moved class | 43/43 identical |
| B | Game module split to `Public/` + `Private/`, one class per file, 8 areas; 4 classes renamed to the module convention | 43/43 identical (only the renamed `TockCharacter_0` object name differs) |
| C | Director decomposed: Slate HUD to `UI/`, `UShelfLifeInputConfig`, camera / face / music components, automation moved to the `ShelfLifeDev` module, implementation regrouped into 6 files | 43/43 identical; split-screen test and demo autopilot re-run from the new module |
| D | Standards pass and the fixes below | 43/43, with the one intended change (the corrected scale check now reads `ok`) |

**Final checks:** a non-unity, no-PCH build (`-DisableUnity -NoPCH -NoSharedPCH`) compiles every .cpp on its own.
It found 5 files that only compiled because the unity build happened to batch them with files that included what
they needed; all fixed. Log warnings per smoke run: **3,483 → 44**.

## Fixed

| Finding | Impact | Fix |
|---|---|---|
| **Tick-prerequisite cycle** in `UShelfLifePipAbilityComponent` (actor → movement → component → actor) | 3,312 of the run's ~3,500 log warnings: ~100 per second, every frame. The engine rejected the dependency each time, so it never did anything | Removed the impossible prerequisite; documented why the remaining one is enough (`ApplySpeedScale` already re-reads the sample's speeds each frame) |
| **~120 lines of dead camera code**: `UpdatePipCamera`'s fallback probe / crane / wall camera ran only when the spring arm was missing, and `Setup` always creates it | Misleading: two camera systems to read, one never runs | Deleted; the spring-arm path became `UShelfLifeCameraRigComponent` |
| **Smoke test false failure**: "tock scale after 3 extra carries … (GROWING)" | Every run reported a failure that wasn't real: it compared Tock's scale mid-hop with his settled riding scale | The check now compares with the expected riding size (rest scale × `RideScale`) |
| Dead time-lock clock-face ring (`Face`, never assigned since a playtest change) | Dead state in the time lock | Removed in the GameCore time-lock base |
| Duplicate "find the retargeted mesh" helper in `ShelfLifeGameplay.cpp` | Two copies of the same lookup | Uses `URetargetedVisualLibrary::GetVisual` |
| Editor-only library in the runtime module | Editor code in every game build | `GameCoreEditor` module (Editor type) |
| Smoke test, demo autopilot and split-screen test compiled into the game | Test code in Shipping | `ShelfLifeDev`, a DeveloperTool module, attached through `OnDirectorBeginPlay`; the game has no reference to it |
| Hard-coded asset paths in reusable code | Couldn't reuse FX / retargeting elsewhere | `UGameCoreSettings` + `DefaultGame.ini` |
| Ring style passed as `0 / 1 / 2` | Magic numbers | `ERingStyle` |
| Inline header bodies needing complete types (`Watchwork()`, `GetHoldFraction()`, `IsPip/IsTock`) | Headers forced heavy includes | Moved to .cpp; headers forward-declare |
| Inconsistent class names (`ATockCharacter`, `ALenslingCamera`, `UShelfLifeInteractor`, `UShelfLifePipAbilities`) | Convention drift | `ShelfLife` prefix, `Component` suffix, with redirects and Python updated |
| Outdated comments (player 2 joins with "F2", which is a debug view key; P2 rewind "H", actually N) | Wrong docs | Corrected |
| Exposed `UPROPERTY`s without `Category` | Uncategorised details panel | Categories added |

## Known and left as is

| Item | Why it stays (for now) |
|---|---|
| `MI_Glass` used on 5 Nanite meshes (lantern, marble jar, hourglass, grandfather clock, display cabinet), and `M_FX_VisionCone` lacks the Nanite usage flag | Content fix: disable Nanite on those meshes in `setup_env.py` / `setup_fx.py` and re-run the pipeline in the editor |
| Smoke check "chain while carried: NONE" | Reflects a playtest rule change (the chain from Pip's cap needs a target in the crosshair); the check should be rewritten to aim first |
| Smoke shot `01b_dialogue_hud` is mostly occluded by a nearby surface | The shot's fixed camera position predates the v1.1 level layout; re-frame the shot |
| `UShelfLifeWatchwork` exposes public fields (`bKeyTaken`, `Catches`, …) | It is the game's shared blackboard; accessors would add ceremony without protecting an invariant. Candidate for an event-driven API when the GenAI barks need change notifications |
| `AShelfLifeCoopDirector` is still ~3k lines, now across 6 files | Narrative and cinematics share most of their state (intro index, line queue, cutscene camera); the next extraction is a `UShelfLifeNarrativeComponent` behind a small interface |
| Automation reaches into the director via `friend` | Deliberate: test code gets full access without widening the game's public API; it never ships |
| 18 lambdas capture by reference (`[&]`) | All are local helpers called on the spot, never stored or deferred — the case Epic's standard allows |
