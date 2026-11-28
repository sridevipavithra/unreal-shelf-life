"""
SM_MusicBox_A — music box. Docs/09 §5: 0.22 m wide; decoy/audio source;
silhouette = square box, open lid, visible ballerina silhouette.

Memorable feature: lid propped open behind a little ballerina (berry tutu, arms
raised in a hoop) — readable against the cream lid lining from the front.
A brass butterfly winding key on the side echoes Pip and Tock's winding key.
Magic accent: a small enchanted-mint star on the lid lining above the dancer.
"""

import math
import sys
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parent))

from shelflife_kit import (  # noqa: E402
    Asset, RX, T, add_box, add_cylinder, add_ellipsoid, add_ring, add_rod, add_star,
    new_bm, root_from_argv,
)

asset = Asset("SM_MusicBox_A", "Props/Shared", root_from_argv(__file__))

W, D = 0.175, 0.145             # box footprint (key adds width on +X -> ~0.22 total)
FEET_H, BOX_TOP = 0.012, 0.100
HINGE_Y, LID_T, LID_OPEN = D / 2, 0.016, 105.0

# Walnut box body
bm = new_bm()
add_box(bm, (W, D, BOX_TOP - FEET_H), (0, 0, (BOX_TOP + FEET_H) / 2), bevel=0.008, segments=3)
asset.part("MusicBox_Body_Walnut", bm, "walnut")

# Brass: top trim band, front clasp, ball feet, winding key, dancer's pedestal
bm = new_bm()
add_box(bm, (W + 0.006, D + 0.006, 0.012), (0, 0, BOX_TOP - 0.008), bevel=0.002, segments=2)
add_box(bm, (0.022, 0.006, 0.020), (0, -D / 2 - 0.003, BOX_TOP - 0.014), bevel=0.002, segments=1)
for sx in (-1, 1):
    for sy in (-1, 1):
        add_ellipsoid(bm, (0.024, 0.024, 0.024), (sx * (W / 2 - 0.018), sy * (D / 2 - 0.018), 0.012),
                      segs=12, rings=6)
KEY_Z = 0.056
add_rod(bm, (W / 2 - 0.002, 0, KEY_Z), (W / 2 + 0.022, 0, KEY_Z), 0.005, segs=12)  # shaft
add_rod(bm, (W / 2 - 0.001, 0, KEY_Z), (W / 2 + 0.007, 0, KEY_Z), 0.009, segs=16)  # collar
for sz in (-1, 1):  # butterfly key lobes in the XZ plane
    add_ring(bm, 0.013, 0.016, 0.0045,
             matrix=T(W / 2 + 0.034, 0, KEY_Z + sz * 0.015) @ RX(90), segs=24, tube_segs=8)
add_cylinder(bm, 0.022, 0.008, (0, -0.012, BOX_TOP + 0.004), segs=24, bevel=0.002)
asset.part("MusicBox_Trim_Brass", bm, "brass")

# Lid, hinged at the back top edge and swung open LID_OPEN degrees.
# Built closed (extending toward -Y from the hinge), then rotated about X.
lid_m = T(0, HINGE_Y, BOX_TOP) @ RX(-LID_OPEN)
bm = new_bm()
add_box(bm, (W, D, LID_T), matrix=lid_m @ T(0, -D / 2, LID_T / 2), bevel=0.006, segments=2)
asset.part("MusicBox_Lid_Teal", bm, "teal")

# Cream linings: inside the box, and on the lid's inner face (faces the front when open)
bm = new_bm()
add_box(bm, (W - 0.024, D - 0.024, 0.004), (0, 0, BOX_TOP + 0.0005), bevel=0.001, segments=1)
add_box(bm, (W - 0.024, D - 0.024, 0.004), matrix=lid_m @ T(0, -D / 2, -0.0015),
        bevel=0.001, segments=1)
asset.part("MusicBox_Lining_Cream", bm, "cream")

# Ballerina silhouette (cream ceramic) with a berry tutu
DX, DY, DZ = 0.0, -0.012, BOX_TOP + 0.008
bm = new_bm()
add_rod(bm, (DX, DY, DZ), (DX, DY, DZ + 0.046), 0.0035, segs=10)                    # leg
add_cylinder(bm, 0.0075, 0.030, (DX, DY, DZ + 0.060), segs=14, radius_top=0.0105)  # torso
add_ellipsoid(bm, (0.022, 0.022, 0.024), (DX, DY, DZ + 0.087), segs=16, rings=8)   # head
add_ring(bm, 0.024, 0.024, 0.0032, matrix=T(DX, DY, DZ + 0.092) @ RX(90),          # arms hoop
         arc=(math.radians(-40), math.radians(220)), segs=28, tube_segs=8)
asset.part("MusicBox_Dancer_Cream", bm, "cream")

bm = new_bm()
add_cylinder(bm, 0.032, 0.012, (DX, DY, DZ + 0.046), segs=24, radius_top=0.008)   # tutu
asset.part("MusicBox_Tutu_Berry", bm, "berry")

# Enchanted mint star on the lid lining, up and to the right of the dancer
# (lid-local -Y is "up" once the lid is open; RX(90) turns the star to face -Z,
# the lid's inner face).
bm = new_bm()
add_star(bm, 0.017, 0.0075, 0.005, matrix=lid_m @ T(0.045, -0.115, -0.004) @ RX(90))
asset.part("MusicBox_Rune_Mint", bm, "mint", smooth=False)

asset.finish(fit={"x": 0.64})  # real ~16 cm wide x WORLD_SCALE
