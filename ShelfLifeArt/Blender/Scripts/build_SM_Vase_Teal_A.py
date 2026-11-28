"""
SM_Vase_Teal_A — teal vase. Docs/09 §5: 0.32 m tall; floor/table disguise;
silhouette = broad belly, narrow neck, two leaves.

Memorable feature: two broad painted leaves fanning out of the narrow neck.
Magic accent: one small enchanted-mint bud between the leaves.
Palette note: there is no foliage green in the palette (mint is glow-only), so
the leaves use deep ink blue — a dark, readable silhouette in amber and moonlight.
"""

import sys
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parent))

from mathutils import Matrix  # noqa: E402
from shelflife_kit import (  # noqa: E402
    Asset, RY, RZ, T, add_ellipsoid, add_lathe, add_leaf, add_ring, new_bm, root_from_argv,
)

asset = Asset("SM_Vase_Teal_A", "Props/Shared", root_from_argv(__file__))

# Teal ceramic body: one lathe profile, outside up and over the lip, then down
# inside the mouth so the opening reads as hollow.
bm = new_bm()
add_lathe(bm, [
    (0.000, 0.000), (0.050, 0.000), (0.054, 0.006), (0.052, 0.016),   # foot
    (0.068, 0.040), (0.088, 0.075), (0.096, 0.110), (0.092, 0.145),   # broad belly
    (0.074, 0.180), (0.046, 0.205), (0.034, 0.222),                   # shoulder -> neck
    (0.033, 0.238), (0.042, 0.252), (0.050, 0.258), (0.049, 0.264),   # flared lip
    (0.040, 0.264), (0.030, 0.250), (0.024, 0.232), (0.000, 0.228),   # inside the mouth
], segs=40, cap_open_ends=False)
asset.part("Vase_Body_Teal", bm, "teal")

# Cream glaze band around the belly and a brass foot ring (shared trim language)
bm = new_bm()
add_ring(bm, 0.0955, 0.0955, 0.008, matrix=T(0, 0, 0.112), segs=48, tube_segs=10)
asset.part("Vase_Band_Cream", bm, "cream")

bm = new_bm()
add_ring(bm, 0.0525, 0.0525, 0.005, matrix=T(0, 0, 0.010), segs=40, tube_segs=8)
asset.part("Vase_Foot_Brass", bm, "brass")

# Two pointed leaves arching out of the neck, broad faces toward the front (-Y)
# so they read in the front view; the right one is shorter and turned for depth.
# Mirror matrix (scale X -1) makes the left leaf curl outward to the left.
MIRROR_X = Matrix.Diagonal((-1, 1, 1, 1))
bm = new_bm()
add_leaf(bm, 0.145, 0.058, curl=0.050, matrix=T(-0.012, 0.0, 0.232) @ MIRROR_X @ RY(38))
add_leaf(bm, 0.125, 0.052, curl=0.045, matrix=T(0.012, 0.004, 0.232) @ RZ(-20) @ RY(42))
asset.part("Vase_Leaves_Ink", bm, "ink")

# Enchanted mint bud between the leaves
bm = new_bm()
add_ellipsoid(bm, (0.024, 0.024, 0.032), (0.0, -0.004, 0.262), segs=16, rings=8)
asset.part("Vase_Bud_Mint", bm, "mint")

asset.finish(fit={"z": 1.20})  # real ~30 cm x WORLD_SCALE
