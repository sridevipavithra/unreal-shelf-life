---
name: audio-vo
description: Write, generate and import Shelf Life voice-over, sound effects and music with ElevenLabs, keeping lines short and in character. Use when dialogue changes, a new line or sound is needed, or audio is missing.
---

# Voice-over, SFX and music

The game plays `VO_<LOCTEXT key>_<Speaker>` automatically when a line with that key is spoken (subtitles show
without it), SFX by name from `/Game/Audio/SFX`, music from `/Game/Audio/Music`. Missing files are skipped silently,
so code can reference a sound before it exists.

## 1. Write the line

- Source of truth: `ShelfLifeArt/Audio/AUDIO_SCRIPT.md` (speaker, voice, line, delivery tag) and the `LOCTEXT` in
  C++. Keep them identical.
- Short and whimsical (playtest): one breath per line. Pip = bouncy, eager; Tock = dry, deadpan, kind;
  Narrator = cosy storybook.
- A line must never state something the game hasn't shown yet (it would describe the wrong moment).

## 2. Generate (ElevenLabs connector)

- Voices: Pip `iukn3a1vSSNFmdi5NZS4` (Paula Paw), Tock `NoiYxL9g25M4orC8Q0ls` (Vector), Narrator
  `ClJgKDmNG7k80szipMzi` (Jacob L.). Use the voice ids, never guesses.
- One take per line (`generations_count` 1); generations spend credits (free tier ~10k / month, ~1 credit per
  character for speech, ~100 per SFX, ~900 per minute of music). Never re-issue a generation call to retry.
- Poll the flow until done, then write a download manifest (`key<TAB>group<TAB>url`).

## 3. Import

```bash
bash ShelfLifeArt/Audio/fetch_audio.sh <download_manifest.tsv> ShelfLifeArt/Audio/VO mono   # SFX: SFX, music: Music stereo
```

Then the `audio` step of the `unreal-pipeline` skill. Download URLs are signed and expire within hours: don't
commit download manifests; add the new rows (key, group, file) to `audio_manifest.tsv` and update `PENDING.md`.

## 4. Check

Play the moment (or the demo autopilot, which logs `[DemoVO] <name> <frame>`): the line starts with its cutscene,
lip-sync moves (the face animator reads the voice envelope), and nothing overlaps the next line.
