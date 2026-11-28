---
name: implement
description: Implement a Shelf Life feature end to end - read the design, confirm the design intent with the user, plan, build it in the right layer, verify with the build and smoke test, get a review, and report with evidence. Use for any feature, new class, cross-module change, rename, or a playtest fix round. For a one-file tweak use quick-implement; for a bug use fix.
argument-hint: "<feature, e.g. 'tremor mat wakes the nearest puck'>"
---

# /implement

Turns a request into a verified change. Follow the steps in order; don't skip verification to save time. Work
from facts only (`.claude/rules/execution.md`, rule 1): what you read, ran or measured. Anything unknown gets found
out or asked, never assumed.

## 1. Understand (no code yet)

- Find the design: the `Docs/` file for this area (03 level, 04 guards, 05 mechanics, 06 FTUE, 01/02 art).
- Find the code: `graphify query "<feature>"` from `ShelfLife/`, then read the lines it points to.
- If the request conflicts with a design doc or an earlier playtest decision ("playtest: ..." comments,
  `Docs/10`), stop and ask which wins.

## 2. Confirm the design intent (always, before planning)

Restate the intent in one or two sentences and wait for the user's yes: what the player should experience, why it
matters, and how we'll know it works. For example: "The tremor mat should feel risky: running across it wakes the
nearest puck, which comes to look. Success = a player who runs gets investigated, one who sneaks doesn't. Right?"

- Name every open question instead of picking an answer (which puck? how fast? does sneaking fully cancel it?).
- Values the design docs don't give are proposals, marked as such, for the user to accept or change.
- No yes, no build.

## 3. Plan (three lines, shown to the user)

What changes · which files / classes (new ones in the right `Public/<Area>` + `Private/<Area>`) · how it will be
verified (which smoke checks and screenshots cover it, or what new check is needed).

Layer check: reusable without Shelf Life? → `GameCore` behind a hook or setting. Game rule? → `ShelfLife`.
Test or tool? → `ShelfLifeDev`. Content? → the Blender / Unreal pipeline scripts, never a hand edit.

## 4. Build it

- Follow `.claude/rules/unreal-cpp.md`. Tunables as `UPROPERTY(EditAnywhere)` with units, so a designer can tune
  without code.
- New or changed gameplay that the smoke test doesn't cover → add a `[Smoke]` check for it in
  `ShelfLifeDev/Private/ShelfLifeSmokeTestComponent.cpp`.
- Renamed / moved reflected types → `[CoreRedirects]` + the Python that spawns them.
- Content changes → batch them into one `unreal-pipeline` run.

## 5. Verify (the `build-and-smoke` skill)

1. `./ShelfLife/Scripts/Build-Editor.ps1` (add `-Strict` if files were added or code moved).
2. `./ShelfLife/Scripts/Run-SmokeTest.ps1`: identical, or differences you intended and can name.
3. Open the screenshots that show the change; compare with the baseline.
4. Feel-related change (camera, movement, pacing, guards) → also `/playtest` (autopilot run).

## 6. Review

Run the `ue-cpp-reviewer` agent on the changed files. Fix what it confirms; say what you chose not to fix and why.

## 7. Close

- Intended smoke changes → `Run-SmokeTest.ps1 -SaveBaseline`.
- Update the docs the change touches (design doc, `Docs/11_Architecture.md` for structure, `CLAUDE.md` for a new gotcha).
- Report: what changed, the evidence (build, smoke result, screenshots), anything not done, and what to try in the
  next playtest.
