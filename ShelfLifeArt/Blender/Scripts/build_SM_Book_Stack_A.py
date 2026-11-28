"""
SM_Book_Stack_A — stack of three books. Docs/09 §5: 0.20 m tall; low cover;
movable later; silhouette = three offset thick books, cloth bookmark.

Memorable feature: three chunky offset books, coloured spines facing the front
(-Y) with brass spine bands; a berry cloth bookmark hangs out of the top book.
Magic accent: a small enchanted-mint star inlaid on the top cover.
"""

import sys
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parent))

from shelflife_kit import (  # noqa: E402
    Asset, FACE_UP, RX, RZ, T, add_box, add_star, new_bm, root_from_argv,
)

asset = Asset("SM_Book_Stack_A", "Props/Shared", root_from_argv(__file__))

BOARD, INSET = 0.007, 0.006
# (cover material, length X, depth Y, thickness Z, rotation Z deg, offset X, offset Y)
BOOKS = [
    ("walnut", 0.250, 0.175, 0.075, 0.0, 0.000, 0.000),
    ("ink", 0.225, 0.160, 0.066, 7.0, -0.008, 0.004),
    ("teal", 0.205, 0.150, 0.059, -5.0, 0.010, -0.002),
]

covers = {key: new_bm() for key, *_ in BOOKS}
pages, bands = new_bm(), new_bm()
z = 0.0
top_matrix = None
placed = {}
for key, L, D, H, rot, ox, oy in BOOKS:
    m = T(ox, oy, z + H / 2) @ RZ(rot)
    cb = covers[key]
    # boards + spine (spine on the front, -Y)
    add_box(cb, (L, D, BOARD), (0, 0, -H / 2 + BOARD / 2), bevel=0.002, segments=2)
    add_box(cb, (L, D, BOARD), (0, 0, H / 2 - BOARD / 2), bevel=0.002, segments=2)
    add_box(cb, (L, BOARD * 1.6, H), (0, -D / 2 + BOARD * 0.8, 0), bevel=0.003, segments=2)
    # cream page block, recessed on the three open edges
    add_box(pages, (L - 2 * INSET, D - BOARD - INSET, H - 2 * BOARD + 0.001),
            (0, (BOARD - INSET) / 2, 0), bevel=0.001, segments=1)
    # two brass bands across the spine
    for bx in (-L * 0.30, L * 0.30):
        add_box(bands, (0.010, 0.004, H * 0.92), (bx, -D / 2 - 0.0005, 0), bevel=0.001, segments=1)
    # move this book's new geometry (built around a local origin) into place.
    # (Track placed verts ourselves: bmesh.ops.bevel clears BMVert.tag.)
    for bmx in (cb, pages, bands):
        done = placed.setdefault(id(bmx), set())
        for v in bmx.verts:
            if v not in done:
                v.co = m @ v.co
                done.add(v)
    top_matrix, top_size = m, (L, D, H)
    z += H

for key, *_ in BOOKS:
    asset.part(f"Book_Cover_{key.capitalize()}", covers[key], key)
asset.part("Book_Pages_Cream", pages, "cream")
asset.part("Book_SpineBands_Brass", bands, "brass")

# Berry cloth bookmark: comes out of the top book's +X page edge and hangs down.
L, D, H = top_size
bm = new_bm()
add_box(bm, (0.020, 0.016, 0.003), (L / 2 - 0.004, 0.02, 0.0), bevel=0.0008, segments=1)
add_box(bm, (0.003, 0.016, 0.070), (L / 2 + 0.002, 0.02, -0.034), bevel=0.0008, segments=1)
for v in bm.verts:
    v.co = top_matrix @ v.co
asset.part("Book_Bookmark_Berry", bm, "berry")

# Enchanted mint star inlaid on the top cover
bm = new_bm()
add_star(bm, 0.026, 0.011, 0.006, matrix=top_matrix @ T(0.02, 0.01, H / 2) @ FACE_UP)
asset.part("Book_Rune_Mint", bm, "mint", smooth=False)

asset.finish(fit={"z": 0.52})  # real ~13 cm x WORLD_SCALE
