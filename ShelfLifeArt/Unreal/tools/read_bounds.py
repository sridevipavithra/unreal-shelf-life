"""Log world bounds of actors whose label contains any of the given substrings (debug helper)."""
import os
import sys

sys.path.insert(0, os.path.dirname(os.path.dirname(os.path.abspath(__file__))))

import unreal  # noqa: E402
from shelflife_unreal import log, run_and_maybe_quit, sub  # noqa: E402

KEYS = ("Wall_A_22_6", "Wall_A_18_6", "Gravity_Wall_Panel", "Divider_Cap_6", "Gravity_Crossing")


def main():
    sub(unreal.LevelEditorSubsystem).load_level("/Game/Maps/L_ClockGallery")
    for a in sub(unreal.EditorActorSubsystem).get_all_level_actors():
        label = a.get_actor_label()
        if any(k in label for k in KEYS):
            o, e = a.get_actor_bounds(False)
            log(f"BOUNDS {label}: x {(o.x - e.x) / 100:.2f}..{(o.x + e.x) / 100:.2f}  y {(o.y - e.y) / 100:.2f}..{(o.y + e.y) / 100:.2f}"
                f"  z {(o.z - e.z) / 100:.2f}..{(o.z + e.z) / 100:.2f}  loc {a.get_actor_location()}")


if __name__ == "__main__":
    run_and_maybe_quit(main)
