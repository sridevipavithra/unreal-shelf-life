# Audio status

Generated with ElevenLabs (voices and prompts in `AUDIO_SCRIPT.md`). Checked against the WAV files on disk, 2026-11-27.

- **In the project:** 69 VO lines (`VO/`), 27 SFX / ambience (`SFX/`), 2 music tracks (`Music/MUS_Sneak_Loop`, `MUS_Alert_Sting`).
- **Manifest:** `audio_manifest.tsv` lists every asset (key, group, file).
- **Still missing:** `SFX_Rewind`, `SFX_Crank_Turn`, `SFX_UI_PageTurn`, and the intro / win music (`MUS_Intro_Theme`, `MUS_Escape_Win`).
  The game skips missing sounds silently.

To add new audio: generate it, write a download manifest (`key<TAB>group<TAB>url`, one row per file), run
`bash fetch_audio.sh <manifest.tsv> <outdir> [mono|stereo]` (downloads and converts to 48 kHz WAV), then run the
`audio` step of `ShelfLifeArt/Unreal/run_pipeline.py`. Download URLs are signed and expire after a few hours, so
don't commit download manifests.
