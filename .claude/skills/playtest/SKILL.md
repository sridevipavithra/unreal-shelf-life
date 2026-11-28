---
name: playtest
description: Playtest Shelf Life - let Claude play the build itself (autopilot run, smoke screenshots, split-screen captures) and report what a player would feel, log a designer's or player's notes into the backlog, or fix a completed feedback round. Use when asked to playtest, check how the game feels, review a run, record feedback, or "fix it all".
argument-hint: "[run | log <notes> | fix]"
---

# /playtest

Three modes. With no argument, start with **run**.

## run: Claude plays the build

The game can play itself: `-ShelfLifeDemo` drives Pip through the whole level the way a player would (nav-mesh
walking, a following camera, real button presses) and saves every rendered frame at 30 fps.

1. Build, then record: `./ShelfLifeArt/Unreal/record_demo.ps1` (frames in `ShelfLife/Saved/Demo/frames`, video
   `ShelfLife_Demo.mp4`; the log is `ShelfLife/Saved/Logs/ShelfLife.log`).
2. Read the run's numbers from the log: `[Demo] step N` progress, `stuck - skipping ahead` (a place a player would get
   stuck too), `[Demo] done in <s> s, catches <n>` (how punishing the level is), `[DemoVO]` lines (when each voice line
   played).
3. Look at the run, not just the log. Open a frame every ~2 seconds (every 60th frame) plus the frames around each
   step change, stuck skip and catch. Also run `./ShelfLife/Scripts/Run-SmokeTest.ps1` and look at its screenshots, and
   `-ShelfLifeSplitTest` for player 2's view.
4. Judge it as a player, against `Docs/06` (FTUE) and the "camera first" priority:
   - **Camera:** is the toy visible, unblocked, framed with room to see the next guard?
   - **Readability:** can you tell what a guard knows (cone colour, shake, meter) before it catches you?
   - **Guidance:** is the next objective clear on screen within a few seconds of finishing one?
   - **Text:** do subtitles, prompts and objectives overlap or linger?
   - **Pacing:** dead time, repeated lines, a cutscene interrupting control?
   - **Fairness:** each catch — was the threat visible first?
5. Log findings as a new round in `Docs/10_Playtest_Feedback_Backlog.md`: `## Round N (autopilot) - collected, not
   started`, one numbered entry each, with the frame or screenshot name as evidence and the rule it implies. Mark
   what a human should confirm: the autopilot doesn't sneak or feel tension.

## log: a person's notes

Hand the raw notes, screenshots or video timestamps to the `playtest-triage` agent: it writes numbered entries
(what the player felt, where, the rule it implies, the suspected code) under `## Round N (<date>) - collected, not
started`. Don't fix anything yet: **work starts when the user says the round is complete** ("fix it all").

## fix: close a round

1. Group the round's entries by system (camera, guards, HUD, level, story). Camera first.
2. Each group → `/implement` (or `/quick-implement` for a value or a line of text). Prefer a designer-tunable value to
   a special case; keep the "playtest: ..." comment so the decision survives the next change.
3. Verify the round as a whole: smoke test, then **run** again and check every entry against what the player
   described, not just against the code.
4. Write `## Status after round N`: each entry done / done differently (why) / not done (why), the smoke result, and
   what to look at in the next session.
