"""SM_FX_VisionCone: open cone for sensor rays. Apex at the origin, opens along Blender -Y (Unreal +Y),
length 1 m (100 Unreal units), end radius 1 m. Scaled per device in C++ (length, tan(half angle) * length)."""
import math
import sys
from pathlib import Path

import bmesh

sys.path.insert(0, str(Path(__file__).resolve().parent))
from shelflife_kit import Asset, root_from_argv  # noqa: E402

a = Asset("SM_FX_VisionCone", "Props/FX", root_from_argv(__file__))
bm = bmesh.new()
segs, rings = 40, 6
apex = bm.verts.new((0, 0, 0))
prev = None
for r in range(1, rings + 1):
    t = r / rings
    ring = [bm.verts.new((t * math.cos(i * math.tau / segs), -t, t * math.sin(i * math.tau / segs))) for i in range(segs)]
    for i in range(segs):
        j = (i + 1) % segs
        if prev is None:
            bm.faces.new((apex, ring[j], ring[i]))
        else:
            bm.faces.new((prev[i], prev[j], ring[j], ring[i]))
    prev = ring
a.part("VisionCone_glowcyan", bm, "glowcyan")
ok = a.finish(on_floor=False)
print("[FX] SM_FX_VisionCone", "PASS" if ok else "FAIL")
