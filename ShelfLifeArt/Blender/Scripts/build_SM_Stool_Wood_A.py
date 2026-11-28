"""
SM_Stool_Wood_A — round wooden stool. Docs/09 §5: 0.42 m tall; cover / climb aid;
silhouette = round padded seat, four chunky legs.

Memorable feature: plump teal cushion ringed with brass upholstery tacks, on four
chunky splayed walnut legs with brass feet. The cushion top is kept broad and
nearly flat so Pip can stand on it (climb aid).
Magic accent: a small enchanted-mint star on the front of the seat rim.
"""

import math
import sys
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parent))

from shelflife_kit import (  # noqa: E402
    Asset, T, add_cylinder, add_ellipsoid, add_lathe, add_rod, add_star, new_bm,
    root_from_argv,
)

asset = Asset("SM_Stool_Wood_A", "Props/Shared", root_from_argv(__file__))

SEAT_Z0, SEAT_Z1 = 0.325, 0.362
LEG_TOP_R, LEG_FOOT_R, FOOT_H = 0.105, 0.140, 0.016
leg_angles = [math.radians(45 + 90 * i) for i in range(4)]


def leg_point(ang, r, z):
    return (r * math.cos(ang), r * math.sin(ang), z)


# Walnut: seat disc + four chunky tapered legs + stretcher rails
bm = new_bm()
add_lathe(bm, [(0, SEAT_Z0), (0.150, SEAT_Z0), (0.160, SEAT_Z0 + 0.010),
               (0.160, SEAT_Z1 - 0.010), (0.152, SEAT_Z1), (0, SEAT_Z1)], segs=48)
for ang in leg_angles:
    add_rod(bm, leg_point(ang, LEG_FOOT_R, FOOT_H), leg_point(ang, LEG_TOP_R, SEAT_Z0 + 0.005),
            0.019, radius_end=0.025, segs=16)
RAIL_Z = 0.13
rail_r = LEG_FOOT_R + (LEG_TOP_R - LEG_FOOT_R) * (RAIL_Z - FOOT_H) / (SEAT_Z0 - FOOT_H)
for a0, a1 in zip(leg_angles, leg_angles[1:] + leg_angles[:1]):
    add_rod(bm, leg_point(a0, rail_r, RAIL_Z), leg_point(a1, rail_r, RAIL_Z), 0.010, segs=12)
asset.part("Stool_Frame_Walnut", bm, "walnut")

# Brass feet caps
bm = new_bm()
for ang in leg_angles:
    x, y, _ = leg_point(ang, LEG_FOOT_R, 0)
    add_cylinder(bm, 0.020, FOOT_H + 0.004, (x, y, (FOOT_H + 0.004) / 2), segs=16, bevel=0.002)
asset.part("Stool_Feet_Brass", bm, "brass")

# Plump teal cushion, top at 0.42 m
bm = new_bm()
add_lathe(bm, [(0, SEAT_Z1 - 0.002), (0.146, SEAT_Z1 - 0.002), (0.153, 0.374),
               (0.149, 0.392), (0.132, 0.408), (0.090, 0.417), (0, 0.420)], segs=48)
asset.part("Stool_Cushion_Teal", bm, "teal")

# Brass upholstery tacks around the cushion edge
bm = new_bm()
for i in range(16):
    a = 2 * math.pi * i / 16
    add_ellipsoid(bm, (0.012, 0.012, 0.012), (0.152 * math.cos(a), 0.152 * math.sin(a), 0.372),
                  segs=10, rings=6)
asset.part("Stool_Tacks_Brass", bm, "brass")

# Enchanted mint star on the front of the seat rim (front = -Y)
bm = new_bm()
add_star(bm, 0.015, 0.0065, 0.006, matrix=T(0, -0.1605, (SEAT_Z0 + SEAT_Z1) / 2))
asset.part("Stool_Rune_Mint", bm, "mint", smooth=False)

asset.finish(fit={"z": 1.80})  # real ~45 cm x WORLD_SCALE
