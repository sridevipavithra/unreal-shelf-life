"""
Run the whole Shelf Life Unreal pipeline in one editor session:
props -> environment -> characters -> retarget -> fx -> Clock Gallery (graybox + dressed). Each step is safe to re-run.

With the editor CLOSED:
  UnrealEditor.exe ShelfLife/ShelfLife.uproject
      -ExecutePythonScript="<repo>/ShelfLifeArt/Unreal/run_pipeline.py" -ShelfLifeQuit -unattended
Prints a summary line per step ([ShelfLife] STEP ok/FAILED) to the log.
"""

import os
import sys
import traceback

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))

import unreal  # noqa: E402
import build_clock_gallery  # noqa: E402
import build_clock_gallery_dressed  # noqa: E402
import setup_env  # noqa: E402
import setup_fx  # noqa: E402
import setup_ui  # noqa: E402
import setup_audio  # noqa: E402
import setup_retarget  # noqa: E402
import setup_characters  # noqa: E402
import setup_props  # noqa: E402
from shelflife_unreal import log, run_and_maybe_quit  # noqa: E402


def main():
    # Optional: -ShelfLifeSteps=environment,clock_gallery_dressed runs only those steps.
    cmd = unreal.SystemLibrary.get_command_line()
    only = None
    for tok in cmd.split():
        if tok.lower().startswith("-shelflifesteps="):
            only = set(tok.split("=", 1)[1].strip('"').split(","))
    results = []
    for name, step in (("props", setup_props.main), ("environment", setup_env.main),
                       ("characters", setup_characters.main), ("retarget", setup_retarget.main),
                       ("fx", setup_fx.main), ("ui", setup_ui.main), ("audio", setup_audio.main),
                       ("clock_gallery_graybox", build_clock_gallery.main),
                       ("clock_gallery_dressed", build_clock_gallery_dressed.main)):
        if only and name not in only:
            continue
        try:
            step()
            results.append((name, "ok"))
        except Exception:
            unreal.log_error(traceback.format_exc())
            results.append((name, "FAILED"))
    for name, status in results:
        log(f"STEP {name}: {status}")


run_and_maybe_quit(main)
