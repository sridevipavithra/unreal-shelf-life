---
name: fix
description: Fix a Shelf Life bug from a description - reproduce it, find the root cause with evidence, propose the fix (or check the user's suggested fix against the facts), fix it, and prove it's gone. Use whenever the user reports something broken, wrong or unexpected in the game, the build, the tools or the content.
argument-hint: "<what's wrong> [how you think it should be fixed]"
---

# /fix

The user describes the bug, and may say how to fix it. Every step works from facts: what you read, ran or measured
in this repo (`.claude/rules/execution.md`, rule 1). A guess is labelled as a guess and then checked.

## 1. Get the facts

- Restate the bug in one line: what happens, what should happen, where.
- Gather evidence before theorising: the relevant log lines (`ShelfLife/Saved/Logs/`), the smoke result, screenshots
  or autopilot frames, and the code (`graphify query "<symptom>"`, then read those lines).
- Reproduce it the most reliable way you can: a smoke check, the autopilot (`/playtest run`), `-ShelfLifeSplitTest`,
  or exact steps. Can't reproduce it? Say so, say what you tried, and ask for what's missing (when, where, which
  player, a screenshot). Don't fix what you can't see.

## 2. Find the root cause

- Trace from the symptom to the line that causes it. Keep **observed** (log, capture, code you read) apart from
  **inferred**.
- Confirm the cause before fixing: a temporary log at the boundary, an A/B toggle, a capture (`visual-debugging`
  skill). The cause is confirmed when the evidence would look different if you were wrong.

## 3. Propose the fix

- **The user gave a fix:** check it against the facts first. If it treats a symptom, conflicts with the design or
  would break something else, say so with the evidence and suggest the alternative. Otherwise use their fix.
- **No fix given:** state the cause (with its evidence), the fix (files, what changes), its risk, and how you'll
  verify it. Then go ahead and make it.
- **The fix changes how the game plays** (a value players feel, a rule, a camera, an encounter)? Confirm the design
  intent with the user before changing it. A bug fix restores intended behaviour; it never quietly redesigns it.

## 4. Fix

The smallest change at the root cause, through the right lane: one or two files → `/quick-implement`'s steps; more →
`/implement`'s. No unrelated clean-ups in the same change.

## 5. Prove it's gone

- Reproduce again the same way: the bug no longer happens.
- `./ShelfLife/Scripts/Build-Editor.ps1`, then `./ShelfLife/Scripts/Run-SmokeTest.ps1`: identical to the baseline,
  or different only where the fix intended.
- If it can come back, add a `[Smoke]` check for it.
- Remove temporary logs.

## Report

Cause (with the evidence) · fix (files) · how it was verified · anything not verified and why.
