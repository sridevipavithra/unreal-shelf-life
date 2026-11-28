---
name: optimize-code
description: Find and fix real performance problems in Shelf Life's C++ - measure first with Unreal Insights and the smoke run, fix the top hotspot, prove the gain and that behaviour didn't change. Use when frame time is high, split screen stutters, or before a release; not for style clean-ups (that's the ue-cpp-reviewer agent).
argument-hint: "[area, e.g. 'split screen' or 'guards']"
---

# /optimize-code

Rule: **no optimisation without a measurement before and after.** A guess at a hotspot is a refactor with risk and
no proven benefit.

## 1. Measure

Record a trace of the same scripted run every time, so numbers compare:

```powershell
Start-Process "<Engine>/Binaries/Win64/UnrealEditor.exe" -ArgumentList '"<repo>/ShelfLife/ShelfLife.uproject" /Game/Maps/L_ClockGallery -game -windowed -ShelfLifeSmoke -trace=default -statnamedevents' -Wait
```

Open the `.utrace` (in `ShelfLife/Saved/Profiling/`) in Unreal Insights (`<Engine>/Binaries/Win64/UnrealInsights.exe`).
Look at the game-thread frame, sorted by inclusive time, during the play part of the run (not loading). Do the same
with `-ShelfLifeSplitTest` for two players: split screen doubles every per-view cost.

## 2. Usual suspects in this codebase (check these first)

| Pattern | Where it shows up | Fix |
|---|---|---|
| Iterating every actor each frame (`TActorIterator<AActor>`) | the time-lock target search, run every frame to mark what Tock would freeze (`TickChainGlow` → `FindLockTarget` → `GatherLockCandidates`) | cache a registry (devices already register with the Watchwork; lockables could too), or iterate the specific class |
| `FindComponentByClass` / `Cast` every tick | director, face animator, cameras | cache the pointer once (`TWeakObjectPtr`), refresh on possession change |
| Setting material parameters every frame when unchanged | the face animator's `MouthCell` (set every frame, on every material of both toys) | compare with the last value first (the eye cell already does) |
| String formatting in tick (`FString::Printf`, `ToString`) | logs, HUD text | only when the value changes; Slate attributes are polled, keep them cheap |
| Line traces / sweeps every frame per object | camera probe, interactor, guard sight | lower rate for far objects, share results across a frame |
| CPU particles with many instances | `AParticleBurstActor` | cap counts per burst; batch instance updates (already batched) |
| Logging in a per-frame path | anywhere | `Verbose` at most; never `Display` per frame (see the tick-cycle bug in `Docs/12`) |

## 3. Fix one hotspot at a time

Through `/implement`: the plan names the hotspot and its measured cost. Keep behaviour identical.

## 4. Prove it

- Same trace again: report the before / after for that scope (ms per frame, or calls per frame).
- `./ShelfLife/Scripts/Run-SmokeTest.ps1`: identical to the baseline. A faster build that behaves differently is a
  regression.
- Record the result in `Docs/12_Code_Review.md` (finding, measurement, fix).
