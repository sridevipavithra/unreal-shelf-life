"""
SM_Clock_Mantel_A — Enchanted Mantel Clock (Shelf Life, first prop). Docs/09 §3.
Verified in UE 5.8 (size, floor contact, dial faces +X).

    blender --background --factory-startup \
        --python ShelfLifeArt/Blender/Scripts/build_SM_Clock_Mantel_A.py -- ShelfLifeArt

Deviations from the spec table (fixes to make parts touch instead of float):
  * Body spans Z 0.15-0.73 (spec centre 0.45 left a ~1 cm gap above the trim).
  * Dial backplate starts inside the body face (spec values floated it 5 mm off).
  * Crown trim is a brass band hugging the crown/body seam; a front-facing
    torus at Y=-0.106 would float up to 4 cm off the curved crown.
  * Rune sits on the crown face at Z 0.79 (Z 0.72 straddled the seam band).
  * Hour marks use M_Paint_InkBlue (palette deep ink blue) for contrast on cream.
"""

import math
import sys
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parent))

import bmesh  # noqa: E402
from mathutils import Matrix, Vector  # noqa: E402
from shelflife_kit import (  # noqa: E402
    Asset, BEVEL_MED, BEVEL_WOOD, T, add_box, add_cylinder_front, add_ellipsoid,
    add_ring, add_star, new_bm, root_from_argv,
)

asset = Asset("SM_Clock_Mantel_A", "Props/ClockGallery", root_from_argv(__file__))

# Stepped walnut base: 0.52 x 0.24 x 0.12, Z 0.00-0.12
bm = new_bm()
add_box(bm, (0.52, 0.24, 0.12), (0, 0, 0.06), bevel=BEVEL_WOOD)
asset.part("Clock_Base_Walnut", bm, "walnut")

# Brass step trim: Z 0.1225-0.1575, sits on the base
bm = new_bm()
add_box(bm, (0.46, 0.21, 0.035), (0, -0.002, 0.14), bevel=BEVEL_MED, segments=2)
asset.part("Clock_Base_Trim", bm, "brass")

# Teal body: Z 0.15-0.73 (overlaps trim and crown so nothing floats)
bm = new_bm()
add_box(bm, (0.37, 0.19, 0.58), (0, 0, 0.44), bevel=BEVEL_WOOD)
asset.part("Clock_Body_Teal", bm, "teal")

# Rounded walnut crown: ellipsoid 0.41 x 0.21 x 0.30 centred Z 0.76 -> top 0.91,
# cut flat at the band line so it doesn't bulge out under the band.
bm = new_bm()
add_ellipsoid(bm, (0.41, 0.21, 0.30), (0, 0, 0.76), segs=40, rings=20)
cut = bmesh.ops.bisect_plane(
    bm, geom=bm.verts[:] + bm.edges[:] + bm.faces[:],
    plane_co=(0, 0, 0.725), plane_no=(0, 0, 1), clear_inner=True,
)
bmesh.ops.holes_fill(bm, edges=[e for e in cut["geom_cut"] if isinstance(e, bmesh.types.BMEdge)], sides=0)
asset.part("Clock_Crown_Walnut", bm, "walnut")

# Brass band where the crown meets the body (Z 0.73), hugging the crown surface
k = math.sqrt(1 - ((0.73 - 0.76) / 0.15) ** 2)
bm = new_bm()
add_ring(bm, 0.205 * k, 0.105 * k, 0.012, matrix=T(0, 0, 0.73))
asset.part("Clock_Crown_Trim", bm, "brass")

# Dial: brass backplate set into the body face (body front is Y = -0.095)
DIAL_Z = 0.52
bm = new_bm()
add_cylinder_front(bm, 0.148, 0.018, (0, -0.100, DIAL_Z), bevel=0.005)  # Y -0.109 .. -0.091
asset.part("Clock_Dial_Rim", bm, "brass")

bm = new_bm()
add_cylinder_front(bm, 0.132, 0.010, (0, -0.112, DIAL_Z), bevel=0.003)  # face at Y -0.117
asset.part("Clock_Dial_Cream", bm, "cream")
DIAL_FACE_Y = -0.117

# 12 raised hour marks (ink blue); quarter marks larger. One object.
bm = new_bm()
for h in range(12):
    theta = math.radians(h * 30)
    length, width = (0.030, 0.016) if h % 3 == 0 else (0.020, 0.010)
    r = 0.104
    add_box(bm, (width, 0.006, length),
            (r * math.sin(theta), DIAL_FACE_Y - 0.002, DIAL_Z + r * math.cos(theta)),
            bevel=0.002, segments=1, matrix=Matrix.Rotation(theta, 4, "Y"))
asset.part("Clock_Dial_Marks", bm, "ink")


def add_hand(bm, length, width, tail, theta_deg, y):
    """Hand pointing clockwise theta degrees from 12 o'clock, pivot at dial centre."""
    rot = Matrix.Rotation(math.radians(theta_deg), 4, "Y")
    offset = rot @ Vector((0, 0, (length - tail) / 2))
    add_box(bm, (width, 0.005, length + tail), (offset.x, y, DIAL_Z + offset.z),
            bevel=0.0015, segments=1, matrix=rot)


# Set to 10:10. Berry hour hand (short, wide), brass minute hand (long) + centre cap.
bm = new_bm()
add_hand(bm, 0.072, 0.018, 0.015, (10 + 10 / 60) * 30, DIAL_FACE_Y - 0.0045)
asset.part("Clock_Hand_Hour", bm, "berry", smooth=False)

bm = new_bm()
add_hand(bm, 0.108, 0.011, 0.020, 10 * 6, DIAL_FACE_Y - 0.0085)
add_cylinder_front(bm, 0.013, 0.010, (0, DIAL_FACE_Y - 0.008, DIAL_Z), segs=24, bevel=0.002)
asset.part("Clock_Hand_Minute", bm, "brass")

# Two brass bells on the crown shoulders: 0.105 x 0.105 x 0.09, top at Z 0.91
for side, x in (("L", -0.15), ("R", 0.15)):
    bm = new_bm()
    add_ellipsoid(bm, (0.105, 0.105, 0.09), (x, 0, 0.865), segs=32, rings=16)
    asset.part(f"Clock_Bell_{side}", bm, "brass")

# Enchanted mint rune: 5-point star, 0.07 wide, on the crown face above the dial.
bm = new_bm()
add_star(bm, 0.037, 0.016, 0.014, matrix=T(0, -0.106, 0.79))
asset.part("Clock_Rune", bm, "mint", smooth=False)

asset.finish(fit={"z": 1.40})  # real ~35 cm x WORLD_SCALE
