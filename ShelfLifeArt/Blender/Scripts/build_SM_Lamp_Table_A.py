"""
SM_Lamp_Table_A — table lamp. Docs/09 §5: 0.28 m tall; tabletop disguise; possible
light source; silhouette = wide shade, thin stem, round base.

Memorable feature: scalloped teal shade with a berry finial.
Magic accent: a small enchanted-mint bulb glowing under the shade (doubles as the
Unreal point-light position if the lamp becomes a light source).
"""

import math
import sys
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parent))

from shelflife_kit import (  # noqa: E402
    Asset, T, add_cylinder, add_ellipsoid, add_lathe, add_ring, add_rod, new_bm,
    root_from_argv,
)

asset = Asset("SM_Lamp_Table_A", "Props/Shared", root_from_argv(__file__))

# Round walnut base (soft domed puck), Z 0 - 0.03
bm = new_bm()
add_lathe(bm, [(0, 0), (0.068, 0), (0.072, 0.006), (0.071, 0.016), (0.060, 0.026),
               (0.030, 0.031), (0, 0.032)], segs=40)
asset.part("Lamp_Base_Walnut", bm, "walnut")

# Thin brass stem with a collar knob and bulb socket, Z 0.028 - 0.18
bm = new_bm()
add_rod(bm, (0, 0, 0.028), (0, 0, 0.165), 0.008, segs=16)
add_ellipsoid(bm, (0.030, 0.030, 0.022), (0, 0, 0.085), segs=20, rings=10)  # collar knob
add_cylinder(bm, 0.016, 0.024, (0, 0, 0.170), segs=20, bevel=0.002)          # bulb socket
add_rod(bm, (0, 0, 0.180), (0, 0, 0.262), 0.0035, segs=10)                   # finial rod
add_ring(bm, 0.060, 0.060, 0.004, matrix=T(0, 0, 0.255), segs=48, tube_segs=8)  # shade top rim
for a in range(3):  # shade spider arms from the rod to the top rim
    ang = math.radians(90 + a * 120)
    add_rod(bm, (0, 0, 0.255), (0.058 * math.cos(ang), 0.058 * math.sin(ang), 0.255), 0.0025, segs=8)
asset.part("Lamp_Stem_Brass", bm, "brass")

# Enchanted mint bulb under the shade
bm = new_bm()
add_ellipsoid(bm, (0.040, 0.040, 0.048), (0, 0, 0.203), segs=24, rings=12)
asset.part("Lamp_Bulb_Mint", bm, "mint")

# Teal fabric shade: open frustum shell (4 mm wall) with a scalloped lower edge.
SEGS, WALL = 64, 0.004
R_BOT, R_TOP, Z_BOT, Z_TOP = 0.110, 0.060, 0.150, 0.255
SCALLOPS, SCALLOP_DEPTH = 8, 0.010


def ring(r, z_fn):
    return [bm.verts.new((r * math.cos(2 * math.pi * i / SEGS), r * math.sin(2 * math.pi * i / SEGS),
                          z_fn(i))) for i in range(SEGS)]


def scallop(i):
    # lower edge dips between scallop points: |cos| bumps read clearly at distance
    return Z_BOT + SCALLOP_DEPTH * (1 - abs(math.cos(math.pi * SCALLOPS * i / SEGS)))


bm = new_bm()
out_bot = ring(R_BOT, scallop)
out_top = ring(R_TOP, lambda i: Z_TOP)
in_top = ring(R_TOP - WALL, lambda i: Z_TOP)
in_bot = ring(R_BOT - WALL, scallop)
loops = [out_bot, out_top, in_top, in_bot]
for a, b in zip(loops, loops[1:] + loops[:1]):
    for i in range(SEGS):
        i1 = (i + 1) % SEGS
        bm.faces.new((a[i], a[i1], b[i1], b[i]))
asset.part("Lamp_Shade_Teal", bm, "teal")

# Berry finial bead on top: the small focal accent. Top of the lamp = 0.28 m.
bm = new_bm()
add_ellipsoid(bm, (0.022, 0.022, 0.022), (0, 0, 0.269), segs=20, rings=10)
asset.part("Lamp_Finial_Berry", bm, "berry")

asset.finish(fit={"z": 1.92})  # real ~48 cm x WORLD_SCALE
