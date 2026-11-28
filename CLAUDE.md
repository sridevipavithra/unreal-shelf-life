# Shelf Life — guide for Claude Code

Local split-screen co-op stealth comedy in **Unreal Engine 5.8 (C++)**. Two toys — Pip (a wind-up mushroom) and
Tock (a legless clockwork robot) — sneak through a giant toy shop at night past the "Watchwork" guards. Everything
is built from code: Blender Python makes the art, editor Python imports it and builds the level, C++ is the game.

## Where things are

| Path | What |
|---|---|
| `Docs/00`–`09` | Design (vision, art, characters, level, guard AI, mechanics, FTUE, tooling, procedural, Blender). **Read the relevant doc before building a feature or an asset.** |
| `Docs/10_Playtest_Feedback_Backlog.md` | Playtest rounds and status — the current to-do list |
| `Docs/11_Architecture.md`, `Docs/12_Code_Review.md` | Code layers and module map; the review and its known issues |
| `ShelfLife/Plugins/GameCore/` | Reusable runtime + editor modules. **Must not depend on ShelfLife.** |
| `ShelfLife/Source/ShelfLife/` | Game module (`Public/` + `Private/`, one class per file, 8 areas) |
| `ShelfLife/Source/ShelfLifeDev/` | Automation (smoke / demo / split test). DeveloperTool: never in Shipping |
| `ShelfLifeArt/Blender/Scripts/`, `ShelfLifeArt/Unreal/` | Art and level pipelines |

## Commands

```powershell
./ShelfLife/Scripts/Build-Editor.ps1            # build (refuses while UnrealEditor.exe runs); -Strict = no unity/PCH
./ShelfLife/Scripts/Run-SmokeTest.ps1           # 43 scripted checks + screenshots, diffed against the baseline
```

Work runs through skills (`.claude/skills/`): **`/fix`** (a bug: reproduce, root cause with evidence, fix, prove it),
**`/implement`** (features: confirm the design intent, plan, build, verify, review, report),
**`/quick-implement`** (one- or two-file tweaks, after a one-line intent check), **`/playtest`** (Claude plays the build; log or fix a feedback
round), **`/optimize-audio`** (loudness, late cues, missing / orphaned sounds), **`/optimize-code`** (measure,
fix one hotspot, prove it), plus `build-and-smoke`, `unreal-pipeline`, `blender-asset`, `audio-vo`, `visual-debugging`. Code review: Claude Code's
built-in `/code-review`, plus the `ue-cpp-reviewer` agent for Unreal rules. The non-negotiables are in
`.claude/rules/execution.md`.

## Rules

- **Facts, not assumptions.** Every claim about the code, the game or a bug's cause comes from something read, run
  or measured here. Unknown = find out or ask. Never guess a value, a file, an engine behaviour or what the user meant.
- **Confirm the design intent** with the user before building a feature or changing how the game plays.
- **Verify, don't assume.** After any C++ change: build, then run the smoke test. A changed `[Smoke]` line is a
  regression unless the change was intended — then say so and save a new baseline (`-SaveBaseline`).
- **Layering:** GameCore never includes ShelfLife headers; ShelfLife never includes ShelfLifeDev headers. Extend
  GameCore through its virtual hooks / interfaces / `UGameCoreSettings`, not by adding game knowledge to it.
- **Renaming or moving a UCLASS / USTRUCT / UENUM:** add a `[CoreRedirects]` entry in `Config/DefaultEngine.ini`
  and update the Python that spawns it by name (`ShelfLifeArt/Unreal/build_clock_gallery_dressed.py`).
- **Batch Unreal work into one editor run**; the editor must be closed for builds and pipeline runs.
- **Keep the docs' theme consistent** (palette, tone, names) — `Docs/01` and `Docs/02` are the source of truth.
- C++ style: `.claude/rules/unreal-cpp.md` (loaded automatically for Source/ and Plugins/).

## Codebase questions: use the knowledge graph first

`ShelfLife/graphify-out/graph.json` indexes the code and docs. Before the first grep or file read for a codebase
question, run `graphify query "<question>"` (or `graphify path "<A>" "<B>"`, `graphify explain "<concept>"`) from
`ShelfLife/`, then read only the lines it points to. A hook refreshes the graph after C++ edits.

## Gotchas (each cost real time once)

- **Split screen + temporal AA:** TSR/TAA leaves player 2's view frozen or garbage. The game switches to FXAA when
  player 2 joins. If a split-screen view looks stale, check anti-aliasing first.
- **F1 / F2 are Unreal debug view modes** (F2 = unlit). Never bind gameplay to them.
- **World scale is 4x real** (the toys are ~0.75 m in a giant shop): FX sizes need ~2–3x "human-scale" values.
- **Python `unreal.Rotator` takes (roll, pitch, yaw).**
- **Never delete and `new_level` the same map in one editor session** (it once built into the wrong map).
- **Quote comma arguments in PowerShell:** `-ShelfLifeSteps="environment,clock_gallery_dressed"`.
- **Launch the game with `Start-Process -Wait`** — a plain launch returns before the game exits.
- **Character re-import:** a clean re-import deletes the retargeter — run the `retarget` step in a separate session.
- **Blender 5.3:** call `view_layer.update()` after linking an object, before selecting or exporting it.
- The level build's `check_overlaps()` must report 0 overlaps.

## Working with the user

- Playtest feedback arrives in rounds and is logged in `Docs/10` first; work starts when the user says the round is
  complete ("fix it all"). Camera quality is the top priority.
- Pip's look: matte gradients, painted face, no blush. Tock's design is final — don't change it.
- Report outcomes plainly, with the smoke result. Ask before anything destructive or outward-facing.
