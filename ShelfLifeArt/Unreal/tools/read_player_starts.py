"""Log the PlayerStart transforms saved in L_ClockGallery (so hand-placed starts survive a scripted rebuild).

    UnrealEditor.exe ShelfLife/ShelfLife.uproject -ExecutePythonScript="<repo>/ShelfLifeArt/Unreal/read_player_starts.py" -ShelfLifeQuit -unattended
"""

import os
import sys

sys.path.insert(0, os.path.dirname(os.path.dirname(os.path.abspath(__file__))))

import unreal  # noqa: E402
from shelflife_unreal import log, run_and_maybe_quit, sub  # noqa: E402


def main():
    sub(unreal.LevelEditorSubsystem).load_level("/Game/Maps/L_ClockGallery")
    for a in sub(unreal.EditorActorSubsystem).get_all_level_actors():
        if isinstance(a, unreal.PlayerStart):
            l, r = a.get_actor_location(), a.get_actor_rotation()
            log(f"START {a.get_actor_label()} tag={a.get_editor_property('player_start_tag')} "
                f"x={l.x / 100:.3f} y={l.y / 100:.3f} z={l.z / 100:.3f} yaw={r.yaw:.1f}")


if __name__ == "__main__":
    run_and_maybe_quit(main)
