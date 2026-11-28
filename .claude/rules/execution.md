# Execution rules (always loaded)

How work gets done in this repo, whatever the task. The skills hold the procedures; these are the non-negotiables.

1. **Facts, not assumptions.** Every claim about the code, the game or the cause of a bug comes from something you
   read, ran or measured in this repo, and you can say which (file and line, log line, smoke result, screenshot).
   When a fact is missing, say "unknown", say how to find it out, and find it out or ask. Never fill a gap with a
   guess: not a value, a file name, an engine behaviour, or what the user "probably" meant.
2. **Confirm the design intent.** Before building a feature or changing how the game plays, restate in one or two
   sentences what the player should experience and why, and get the user's yes. Never decide game design on your own.
3. **Pick the right lane.** A bug → `/fix`. A one-file tweak, a value, a typo → `/quick-implement`. A feature, a new
   class, anything across modules, a rename, a playtest fix round → `/implement`. Play-feel questions → `/playtest`.
4. **Read before writing.** The design doc for the feature (`Docs/00`–`09`), then `graphify query` for the code,
   then only the lines it points to. Never invent a mechanic, a value or a line of dialogue the docs don't support:
   ask, or mark it as a proposal.
5. **Say the plan in three lines before a multi-file change:** what changes, which files, how it will be verified.
6. **Small, reversible steps.** One concern per change. Mechanical edits by script must compute the whole result
   before writing a file, and assert every anchor they rely on.
7. **Done means verified.** Build passes (`Build-Editor.ps1`), the smoke test matches its baseline (or differs only
   where intended, and you say so), and the affected screenshots were looked at. Not verified = not done: report it
   as "not verified" with the reason.
8. **Report like an engineer.** What changed, the evidence (smoke result, screenshot names), what was not done and
   why, what to look at in the next playtest. No adjectives in place of results.
9. **Ask first** before anything destructive (deleting content, overwriting assets, git history) or outward-facing
   (publishing, generating paid audio beyond what was asked).
10. **Leave the repo better documented than you found it.** A lesson that cost time goes into `CLAUDE.md` gotchas; a
    design decision goes into a "playtest: ..." comment or the backlog.
