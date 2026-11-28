---
name: quick-implement
description: Make a small, low-risk Shelf Life change fast - a tuning value, a text or comment fix, a one-function change, a log or prompt tweak - after a one-line check of the design intent, with just enough verification. Use when the change touches one or two files and no class, module or asset structure. Anything bigger goes to implement; a bug goes to fix.
argument-hint: "<small change, e.g. 'puck view distance 825 -> 900'>"
---

# /quick-implement

The fast lane, for changes where a full plan would cost more than the change. Fast never means guessing: work
from facts only (`.claude/rules/execution.md`, rule 1).

## Is it really small? (escalate to `/implement` on any "yes")

- More than two files, or a new class, file, component or module?
- A rename or move of a `UCLASS` / `USTRUCT` / `UENUM`, or a change to a public header other modules include?
- A change to a mechanic's rules (not just its numbers), or to content / the level layout?
- Unsure what else depends on it after one `graphify query`?

## Do it

1. Find the spot: `graphify query "<thing>"`, read only those lines. Note the current value and what uses it.
2. **Confirm the intent in one line, and wait for the yes.** Say what changes and what the player will notice. For
   example: "Puck view distance 825 to 900 cm, so pucks spot toys from a little further away and the lane gets
   harder. Right?" If the request didn't give a value, propose one, say it is a proposal, and say why.
   Text, comment and log-only changes with no player impact skip this step.
3. Make the change. A tuning value stays a `UPROPERTY` (designer-editable); if it was a hard-coded number, make it
   one while you're there, with its unit in the comment.
4. Build: `./ShelfLife/Scripts/Build-Editor.ps1`.
5. Gameplay touched (anything a player can see or feel) → `./ShelfLife/Scripts/Run-SmokeTest.ps1`. Text, comments,
   logs, editor-only code → the build is enough.

## Report in two lines

What changed (file, old → new) · how it was verified (build / smoke result), or "build only: no gameplay impact".
