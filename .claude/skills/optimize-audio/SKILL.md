---
name: optimize-audio
description: Audit and optimise Shelf Life's audio - loudness consistency between voice lines, peaks, dead silence before cues, format, sounds the code plays that don't exist, and voice takes nothing plays. Use when audio sounds uneven, a cue feels late, before a build ships, or after a batch of new audio.
argument-hint: "[report | fix]"
---

# /optimize-audio

Players notice uneven voice levels and late sound cues long before they notice a frame drop. This makes audio
measurable.

## 1. Measure

```bash
python ShelfLifeArt/Audio/audio_report.py          # needs ffmpeg/ffprobe on PATH; ~15 s for the whole project
```

Per file, against the targets at the top of the script:

| Group | Loudness | True peak | Silence before the sound | Format |
|---|---|---|---|---|
| VO | -18 LUFS +/- 2 (sits on top of the mix) | <= -1 dBTP | <= 0.15 s (lip-sync and subtitle timing) | 48 kHz mono |
| SFX | judged by peak (short sounds) | <= -1 dBTP | <= 0.05 s (feedback must land on the action) | 48 kHz mono |
| Music | -20 LUFS +/- 2 (under the voice) | <= -1 dBTP | <= 0.5 s | 48 kHz stereo |

Across the project: sounds the C++ plays (`SFX_` / `MUS_` / `AMB_` names) that don't exist, voice takes no
`LOCTEXT` key can play, and sounds nothing references by name.

## 2. Decide (report to the user before changing anything)

- **Loudness spread between voice lines** is the biggest player-facing issue: a line 10 dB quieter than the one before
  reads as a mistake. Normalise it.
- **Silence before an SFX** delays feedback on a button press: trim it.
- **Missing sounds** the code plays → add them to `AUDIO_SCRIPT.md` and generate them (`audio-vo` skill), or remove
  the call.
- **Orphaned voice takes** (superseded by a rewrite) → ask: archive them outside the repo, or delete. They cost
  repo size and confuse the next writer. Never delete generated audio without asking: it cost credits.

## 3. Fix

```bash
python ShelfLifeArt/Audio/audio_report.py --fix    # fixed copies in ShelfLifeArt/Audio/_optimized/, originals untouched
```

Listen to a few fixed files (or compare loudness with a second report run on `_optimized`). With the user's OK,
replace the originals, run the `audio` step of the `unreal-pipeline` skill, and play a scene with several lines in a
row (the intro, or the demo autopilot run from `/playtest`) to confirm the levels now match.

## In Unreal

- Music and ambience loops: streaming on, a compression quality that keeps the loop seam clean.
- Voice and SFX: one shared attenuation (GameCore's `SoundLibrary`), so split screen keeps each player's world audible.
- Keep the mix in code obvious: voice ducks music (the music component lowers the sneak loop under cutscenes).
