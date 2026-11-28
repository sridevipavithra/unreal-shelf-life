"""
Shelf Life — audio. Imports ShelfLifeArt/Audio/{VO,SFX,Music}/*.wav (made by fetch_audio.sh from ElevenLabs
generations, see ShelfLifeArt/Audio/AUDIO_SCRIPT.md) as /Game/Audio/<folder>/<name> SoundWaves.
VO_<key>_<Speaker> is played by AShelfLifeCoopDirector when that line is spoken. Names ending in _Loop, AMB_*
and MUS_*_Loop are set to loop.
"""

import glob
import os
import sys

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))

import unreal as u  # noqa: E402
from shelflife_unreal import log, run_and_maybe_quit  # noqa: E402

AUDIO = os.path.join(os.path.dirname(os.path.dirname(os.path.abspath(__file__))), "Audio")
EAL = u.EditorAssetLibrary


def main():
    total = 0
    for folder in ("VO", "SFX", "Music"):
        dest = f"/Game/Audio/{folder}"
        tasks = []
        for wav in sorted(glob.glob(os.path.join(AUDIO, folder, "*.wav"))):
            t = u.AssetImportTask()
            t.filename = wav
            t.destination_path = dest
            t.destination_name = os.path.splitext(os.path.basename(wav))[0]
            t.replace_existing = True
            t.automated = True
            t.save = False
            tasks.append(t)
        if not tasks:
            continue
        u.AssetToolsHelpers.get_asset_tools().import_asset_tasks(tasks)
        for t in tasks:
            snd = u.load_asset(f"{dest}/{t.destination_name}")
            if not snd:
                u.log_warning(f"[ShelfLife] audio: failed {t.filename}")
                continue
            name = t.destination_name
            if name.endswith("_Loop") or name.startswith("AMB_"):
                snd.set_editor_property("looping", True)
            EAL.save_loaded_asset(snd)
            total += 1
    log(f"audio: imported {total} sounds")


if __name__ == "__main__":
    run_and_maybe_quit(main)
