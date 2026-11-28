# How Shelf Life is built with Claude Code

Shelf Life was built by one engineer directing Claude Code (with Blender, Unreal and ElevenLabs as the tools it
drives). This folder is the working setup: the procedures, reviewers, guardrails and context that made the AI's
output **predictable enough to ship into a real Unreal project**. Everything here is used, not aspirational.

## What's in it

| Piece | File | Purpose |
|---|---|---|
| Project memory | [`../CLAUDE.md`](../CLAUDE.md) | What the project is, commands, rules, and the gotchas that each cost real time once |
| Execution rules | [`rules/execution.md`](rules/execution.md) | Always loaded: facts not assumptions, confirm the design intent, pick the right lane, plan in three lines, done means verified, report with evidence |
| Scoped rules | [`rules/unreal-cpp.md`](rules/unreal-cpp.md), [`rules/content-pipeline.md`](rules/content-pipeline.md) | Load only when Claude touches C++ or the art pipeline (`paths:` frontmatter) |
| Skills | [`skills/`](skills/) | Step-by-step procedures Claude loads on demand (below) |
| Subagents | [`agents/ue-cpp-reviewer.md`](agents/ue-cpp-reviewer.md), [`agents/playtest-triage.md`](agents/playtest-triage.md) | A reviewer that verifies with a build, a triager that turns playtest notes into backlog entries |
| Hooks | [`settings.json`](settings.json), [`hooks/`](hooks/) | Guardrails that run automatically, whatever the model decides |

### Skills

| Skill | When Claude uses it |
|---|---|
| [`/fix`](skills/fix/SKILL.md) | a bug, described in plain words (optionally with a suggested fix): reproduce → root cause with evidence → propose or check the fix → fix → prove it's gone |
| [`/implement`](skills/implement/SKILL.md) | any feature: design → confirm the intent with the user → plan → build in the right layer → build + smoke → reviewer agent → report |
| [`/quick-implement`](skills/quick-implement/SKILL.md) | a value, a line, a one-function change: one-line intent check, change, build, smoke if gameplay is touched, two-line report |
| [`/playtest`](skills/playtest/SKILL.md) | Claude plays the build (autopilot run, screenshots, split screen) and logs what a player would feel; logs human notes; fixes a round |
| [`/optimize-audio`](skills/optimize-audio/SKILL.md) | measures every sound (loudness, peaks, silence before cues, format) and cross-checks what the code plays against what exists; fixes into a review folder |
| [`/optimize-code`](skills/optimize-code/SKILL.md) | Unreal Insights trace of a scripted run, one hotspot at a time, before/after numbers, smoke test unchanged |
| `/code-review` (built in) + [`ue-cpp-reviewer`](agents/ue-cpp-reviewer.md) | Claude Code's review command, and an agent that applies this project's Unreal rules and verifies with a build |
| [`build-and-smoke`](skills/build-and-smoke/SKILL.md) | after any C++ change: build, 43-check smoke test against a baseline, compare screenshots |
| [`unreal-pipeline`](skills/unreal-pipeline/SKILL.md) | import art, rebuild the level from its layout tables |
| [`blender-asset`](skills/blender-asset/SKILL.md) | create or vary an asset in the scripted Blender kit, render it for review first |
| [`audio-vo`](skills/audio-vo/SKILL.md) | write in-character lines, generate voice / SFX / music with ElevenLabs, import |
| [`visual-debugging`](skills/visual-debugging/SKILL.md) | capture → compare → bisect when the bug is on screen, not in the code |

### Hooks

| Event | Hook | Why |
|---|---|---|
| SessionStart | `session-context.ps1` | tells Claude what is live right now: editor running, playtest rounds waiting, baseline age |
| PreToolUse (Bash / PowerShell) | `guard-build.ps1` | blocks a build while `UnrealEditor.exe` holds the DLLs (it would fail at link time after minutes of compiling) |
| PostToolUse (Edit / Write) | `refresh-graph.ps1` | re-indexes the code knowledge graph after a C++ edit, so the next query sees it |

### Retrieval: a knowledge graph, not file dumps

`graphify` indexes the C++ and the design docs into a graph (`ShelfLife/graphify-out/graph.json`). Claude queries it
first (`graphify query`, `path`, `explain`) and reads only the lines it points to. On an 11k-line codebase plus ten
design docs, that keeps answers grounded in the actual code and the context window small.

## The principles behind it

1. **Every AI change is verified by the game itself.** The smoke test drives every mechanic and diffs the result
   against a baseline; screenshots catch what logs don't. "Looks right" is not a result.
2. **Constrain the generation, don't fix the output.** Art comes from parameterised scripts on a shared kit and
   palette, levels from layout tables, audio from a script with fixed voices. A wrong asset is fixed in its
   generator, so variations stay consistent and reproducible.
3. **Encode lessons where the model will see them.** Each gotcha in `CLAUDE.md` is a bug that once cost hours
   (split-screen temporal AA, the Unreal Python rotator order, a tick cycle that spammed 100 warnings a second).
4. **Deterministic guardrails for deterministic rules.** "Don't build while the editor runs" is a hook, not a
   reminder.
5. **The designer stays in charge.** Playtest feedback is logged before any work starts, and fixed only when the
   round is complete. The reasons ("playtest: ...") stay in the code.

## How this maps to the work of a GenAI game engineer

| Responsibility | Where it shows here |
|---|---|
| Design-led engineering | `/playtest` skill + `Docs/10` backlog: rounds of playtest feedback (180+ numbered notes), logged first and fixed in verified batches; designer tunables exposed in the editor |
| Rapid gameplay iteration | the whole level is generated: `blender-asset` (scripted kit, variations) and `unreal-pipeline` (layout tables → level), with an autopilot that records a full playthrough |
| Core systems integration | `Docs/11_Architecture.md`: a reusable `GameCore` layer with extension points; the AI and narrative systems the in-game GenAI work plugs into |
| Guardrails & UX | hooks, scoped rules, a reviewer agent that must verify with a build, a smoke test as the acceptance gate |
| Technical troubleshooting | `visual-debugging` skill, worked from the split-screen temporal-AA bug; `Docs/12_Code_Review.md` |
