---
name: visual-debugging
description: Debug a Shelf Life problem that shows on screen or in play but not in the code - a wrong camera, a frozen or garbage view, missing FX, a toy stuck, a guard behaving oddly, a smoke-test diff. Use when the cause isn't obvious from reading code.
---

# Visual debugging: capture, compare, bisect

Rule: **don't reason about what the screen probably shows — make the game show you.** Most expensive bugs here
looked like logic bugs and weren't.

## Worked example: player 2's frozen view

Split screen: player 2's half froze (standalone) or showed garbage (PIE). The camera code looked right, and the
logs showed player 2's camera moving every frame. Reading more code didn't help. What found it:

1. **In-engine captures** of the exact state (`-ShelfLifeSplitTest`: both views saved to `Saved/Demo/split_*.png`
   with each view's location, view target and local-player viewport logged).
2. **A/B toggles** of one thing at a time with the same captures: post-process off, FX off, then anti-aliasing
   method. Only temporal AA (TSR / TAA) broke the second view; FXAA rendered both.
3. **Fix at the boundary:** switch to FXAA when player 2 joins (`r.AntiAliasingMethod 1`, set with console priority
   because the project setting outranks a game setting), and keep the capture test as the regression check.

## The method

1. **Reproduce deterministically.** Prefer the smoke test or a scripted run over manual play: same steps, same timing.
2. **Capture.** In-game screenshots (`FScreenshotRequest`) from the game's own renderer — never desktop captures.
   Log state at the boundary with a bracketed tag, e.g. `[Camera] cam <loc> pip <loc> viewtarget <name>`.
3. **Compare.** Against the smoke baseline screenshots, or A/B with one variable toggled (a cvar, a component
   visibility, an effect intensity).
4. **Bisect.** Halve the suspects: content vs code, render vs logic, this frame vs last frame (tick order:
   `TG_PostUpdateWork`, prerequisites).
5. **Fix, then keep the probe.** Turn the capture into a smoke check or a test switch if it can regress.
6. **Clean up.** Remove temporary logs or demote them to `Verbose`; per-frame logging at Display is not allowed.

## Usual suspects

| Symptom | Look at first |
|---|---|
| a split-screen view stale or garbage | anti-aliasing method (temporal AA) |
| camera inside a wall / toy | the spring arm probe (`UShelfLifeCameraRigComponent`), the smoke "camera->pip blockers" line |
| an effect invisible | `UGameCoreSettings` binding in `DefaultGame.ini`, the material's usage flags (Nanite) |
| a toy stuck on decor | nav-mesh cut vs collision mismatch, `check_overlaps()` in the level build |
| behaviour changes with frame rate | `DeltaSeconds` use, tick prerequisites, `CustomTimeDilation` (time lock) |
| thousands of identical warnings | a tick-prerequisite cycle (the engine rejects it every frame) |
