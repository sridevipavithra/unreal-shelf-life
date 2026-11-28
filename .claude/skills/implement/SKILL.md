---
name: implement
description: Implement a Shelf Life feature or fix end to end - read the design, plan, build it in the right layer, verify with the build and smoke test, get a review, and report with evidence. Use for any feature, new class, cross-module change, rename, or a playtest fix round. For a one-file tweak use quick-implement.
argument-hint: "<feature or fix, e.g. 'tremor mat wakes the nearest puck'>"
---

# /implement

Turns a request into a verified change. Follow the steps in order; don't skip verification to save time.

## 1. Understand (no code yet)

- Find the design: the `Docs/` file for this area (03 level, 04 guards, 05 mechanics, 06 FTUE, 01/02 art).
- Find the code: `graphify query "<feature>"` from `ShelfLife/`, then read the lines it points to.
- If the request conflicts with a design doc or an earlier playtest decision ("playtest: ..." comments,
  `Docs/10`), stop and ask which wins.

## 2. Plan (three lines, shown to the user)

What changes · which files / classes (new ones in the right `Public/<Area>` + `Private/<Area>`) · how it will be
verified (which smoke checks and screenshots cover it, or what new check is needed).

Layer check: reusable without Shelf Life? → `GameCore` behind a hook or setting. Game rule? → `ShelfLife`.
Test or tool? → `ShelfLifeDev`. Content? → the Blender / Unreal pipeline scripts, never a hand edit.

## 3. Build it

- Follow `.claude/rules/unreal-cpp.md`. Tunables as `UPROPERTY(EditAnywhere)` with units, so a designer can tune
  without code.
- New or changed gameplay that the smoke test doesn't cover → add a `[Smoke]` check for it in
  `ShelfLifeDev/Private/ShelfLifeSmokeTestComponent.cpp`.
- Renamed / moved reflected types → `[CoreRedirects]` + the Python that spawns them.
- Content changes → batch them into one `unreal-pipeline` run.

## 4. Verify (the `build-and-smoke` skill)

1. `./ShelfLife/Scripts/Build-Editor.ps1` (add `-Strict` if files were added or code moved).
2. `./ShelfLife/Scripts/Run-SmokeTest.ps1`: identical, or differences you intended and can name.
3. Open the screenshots that show the change; compare with the baseline.
4. Feel-related change (camera, movement, pacing, guards) → also `/playtest` (autopilot run).

## 5. Review

Run the `ue-cpp-reviewer` agent on the changed files. Fix what it confirms; say what you chose not to fix and why.

## 6. Close

- Intended smoke changes → `Run-SmokeTest.ps1 -SaveBaseline`.
- Update the docs the change touches (design doc, `Docs/11_Architecture.md` for structure, `CLAUDE.md` for a new gotcha).
- Report: what changed, the evidence (build, smoke result, screenshots), anything not done, and what to try in the
  next playtest.
