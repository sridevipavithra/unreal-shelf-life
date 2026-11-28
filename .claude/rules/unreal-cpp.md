---
paths:
  - "ShelfLife/Source/**"
  - "ShelfLife/Plugins/**"
---

# Unreal C++ rules for Shelf Life

Follow Epic's C++ coding standard. On top of it:

## Layout
- One class per file: `Public/<Area>/<Name>.h`, `Private/<Area>/<Name>.cpp`. Headers only this module uses go in
  `Private/`. Areas in the game module: Characters, Interaction, Puzzle, Watchwork, Time, Presentation, Coop, FX
  (+ `Private/UI` for Slate).
- Game classes are prefixed `ShelfLife` (`AShelfLifeGate`); components end in `Component`. GameCore classes have
  no game prefix (`ARingPulseActor`). GameCore must not mention Shelf Life, its assets or its palette.
- Development-only code (automation, debug tools) belongs in `ShelfLifeDev`, never behind `#if` in the game.

## Headers
- Forward-declare in headers; include in the .cpp. A header includes only its base class, value-type members and
  enums it uses. No inline bodies that need a complete type you only forward-declared.
- Every .cpp includes what it uses. Check with `./ShelfLife/Scripts/Build-Editor.ps1 -Strict` (no unity / PCH).
- `#pragma once`; the `.generated.h` include is last.

## Types and members
- `UPROPERTY` object pointers are `TObjectPtr<>`; non-owning references to actors are `TWeakObjectPtr<>`.
- Every exposed `UPROPERTY` has a `Category`; tunables are `EditAnywhere` with units in the comment and a
  `ClampMin` / `ClampMax` where it matters. No magic numbers in gameplay code: name them or make them tunable.
- Use enums, not ints or bools, for modes (`ERingStyle`, not `int32 Style`).
- Mark overrides `virtual ... override`. Prefer composition (components, subsystems) over growing an actor.
- Lambdas: explicit captures for anything stored or deferred; `[&]` only for helpers called on the spot.

## Logging
- `LogShelfLife` (game) / `LogGameCore` (plugin). `Warning` for real problems, `Log` for session events
  (setup, beats, catches), `Verbose` for traces. No per-frame logging at `Display` or above.
- Automation output uses bracketed tags parsed by tools: `[Smoke]` (Run-SmokeTest.ps1), `[DemoVO]` (record_demo.ps1).

## Comments
- Class comment: what problem the class solves. Member comment: units, ranges, why.
- Keep "playtest: ..." comments — they record design decisions so later changes don't undo them.
