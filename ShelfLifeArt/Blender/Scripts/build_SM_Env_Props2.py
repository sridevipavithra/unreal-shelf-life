"""
Shelf Life environment props, set 3 (review feedback v0.4):
  * a Christmas tree for the gift pile (ornaments, star, fairy-light garland, skirt)
  * varied wall art so walls aren't all clocks and frames: pennant, plate shelf,
    round mirror, kite, corkboard with drawings, tapestry banner, wall sconce
  * Pip's wind-up mouse decoy (Docs/05 "wind-up decoy")
WORLD_SCALE (real x 4). Front = -Y. Floor pieces: origin bottom-centre.
Wall pieces: origin back-centre (sits flush on the wall), on_floor=False.
"""

import math
import sys
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parent))

from shelflife_kit import (  # noqa: E402
    Asset, RX, RY, RZ, T, add_box, add_cylinder, add_cylinder_front, add_ellipsoid, add_lathe,
    add_leaf, add_ring, add_rod, add_star, new_bm, root_from_argv,
)

ROOT = root_from_argv(__file__)
results = []


def asset(name, build, folder="Environment/Dressing", **finish):
    a = Asset(name, folder, ROOT)
    parts = {}

    def P(mat, fn):
        fn(parts.setdefault(mat, new_bm()))
    build(P)
    for mat, bm in parts.items():
        a.part(f"{name.split('_', 2)[-1]}_{mat}", bm, mat)
    results.append((name, a.finish(**finish)))


# ------------------------------------------------------------------ Christmas tree (real 1.6 m -> 6.4 m)
def christmas_tree(P):
    P("walnut", lambda bm: add_cylinder(bm, 0.22, 0.9, (0, 0, 0.75), segs=20))                 # trunk
    P("berry", lambda bm: add_lathe(bm, [(0, 0), (0.75, 0), (0.85, 0.12), (0.7, 0.62), (0.62, 0.66), (0, 0.66)], segs=40))  # pot
    P("gold", lambda bm: add_ring(bm, 0.8, 0.8, 0.04, matrix=T(0, 0, 0.5), segs=48, tube_segs=8))
    P("plum", lambda bm: add_lathe(bm, [(0, 0.6), (2.2, 0.6), (2.25, 0.64), (2.1, 0.68), (0, 0.7)], segs=12))  # skirt (octagon-ish)
    tiers = [(1.1, 2.3, 1.75), (2.3, 1.9, 1.5), (3.35, 1.5, 1.3), (4.3, 1.1, 1.15), (5.1, 0.7, 0.95)]
    for z, r, h in tiers:  # stacked soft cones, slightly rounded rims
        P("pine", lambda bm, z=z, r=r, h=h: add_lathe(bm, [(0, z), (r * 0.94, z), (r, z + 0.1), (r * 0.55, z + h * 0.55),
                                                           (0.06, z + h), (0, z + h)], segs=40))
    # ornaments (baubles) spiralling down
    cols = ["berry", "gold", "mint", "plum", "cream"]
    for i in range(34):
        t = i / 34
        z = 1.35 + t * 4.1
        tier_r = 2.25 * (1 - (z - 1.1) / 5.3) + 0.25
        a = i * 2.4
        x, y = tier_r * 0.86 * math.cos(a), tier_r * 0.86 * math.sin(a)
        r = 0.16 - 0.06 * t
        P(cols[i % 5], lambda bm, x=x, y=y, z=z, r=r: add_ellipsoid(bm, (r * 2, r * 2, r * 2), (x, y, z), 16, 8))
        P("gold", lambda bm, x=x, y=y, z=z, r=r: add_cylinder(bm, r * 0.35, r * 0.4, (x, y, z + r * 1.05), segs=8))
    # fairy-light garland: spiral of glowing bulbs
    for i in range(90):
        t = i / 90
        z = 1.2 + t * 4.5
        rr = 2.3 * (1 - (z - 1.1) / 5.4) + 0.2
        a = t * 6 * math.pi * 2 / 2
        P("fairy", lambda bm, a=a, z=z, rr=rr: add_ellipsoid(bm, (0.09, 0.09, 0.12),
                                                             (rr * math.cos(a), rr * math.sin(a), z), 8, 4))
    P("gold", lambda bm: add_star(bm, 0.5, 0.22, 0.14, matrix=T(0, 0, 6.35) @ RX(90)))    # star topper (faces -Y)
    P("fairy", lambda bm: add_ellipsoid(bm, (0.16, 0.16, 0.16), (0, -0.09, 6.35), 12, 6))


# ------------------------------------------------------------------ wall art (origin back-centre)
def pennant(P):  # felt pennant on a little rod, 2.6 m long, hangs off the wall
    P("brass", lambda bm: add_rod(bm, (-1.4, -0.12, 0), (1.4, -0.12, 0), 0.05, segs=12))
    for sx in (1, -1):
        P("gold", lambda bm, sx=sx: add_ellipsoid(bm, (0.14, 0.14, 0.14), (sx * 1.45, -0.12, 0), 10, 5))
        P("leather", lambda bm, sx=sx: add_rod(bm, (sx * 1.1, -0.12, 0), (0, -0.02, 0.45), 0.012, segs=6))
    P("teal", lambda bm: add_leaf(bm, 2.0, 1.3, 0.04, matrix=T(0, -0.12, -0.06) @ RY(0) @ RX(180)))   # felt triangle
    P("gold", lambda bm: add_star(bm, 0.3, 0.13, 0.05, matrix=T(0, -0.17, -0.55) @ RX(90)))
    for i, c in enumerate(("berry", "cream", "mint")):
        P(c, lambda bm, i=i: add_ellipsoid(bm, (0.12, 0.05, 0.12), (-0.25 + i * 0.25, -0.16, -0.95), 10, 5))
    P("paper", lambda bm: [add_ellipsoid(bm, (0.08, 0.05, 0.16), (sx * 0.55 + dx, -0.18, -0.28), 8, 4)
                           for sx in (1, -1) for dx in (-0.12, 0.0, 0.12)])  # tassels along the top edge


def plate_shelf(P):  # small shelf with three decorative plates, 3.2 m wide
    P("oak", lambda bm: add_box(bm, (3.2, 0.5, 0.12), (0, -0.25, 0), bevel=0.03, segments=2))
    P("oak", lambda bm: add_box(bm, (3.2, 0.06, 0.12), (0, -0.48, 0.12), bevel=0.02, segments=1))       # lip
    for sx in (-1, 1):
        P("walnut", lambda bm, sx=sx: add_box(bm, (0.1, 0.4, 0.4), (sx * 1.3, -0.2, -0.24), bevel=0.02, segments=2))
    for i, (c, rim) in enumerate((("cream", "berry"), ("cream", "teal"), ("cream", "plum"))):
        x = -1.05 + i * 1.05
        P(c, lambda bm, x=x: add_cylinder(bm, 0.46, 0.05, segs=40, matrix=T(x, -0.16, 0.56) @ RX(-78)))
        P(rim, lambda bm, x=x: add_ring(bm, 0.4, 0.4, 0.03, matrix=T(x, -0.2, 0.57) @ RX(-78), segs=40, tube_segs=6))
        P(rim, lambda bm, x=x: add_star(bm, 0.14, 0.06, 0.03, matrix=T(x, -0.21, 0.58) @ RX(12)))


def mirror(P):  # round mirror, gold sunburst frame, 2.2 m
    P("mirror", lambda bm: add_cylinder_front(bm, 0.82, 0.06, (0, -0.06, 0), segs=56))
    P("gold", lambda bm: add_ring(bm, 0.86, 0.86, 0.07, matrix=T(0, -0.08, 0) @ RX(90), segs=56, tube_segs=10))
    for i in range(16):
        a = i * math.tau / 16
        L = 0.3 if i % 2 else 0.18
        P("gold", lambda bm, a=a, L=L: add_leaf(bm, L, 0.12, 0.03,
                                                matrix=T(math.cos(a) * 0.93, -0.05, math.sin(a) * 0.93) @ RY(90 - math.degrees(a))))


def kite(P):  # diamond kite with a ribbon tail of bows, ~2 m + tail
    P("berry", lambda bm: add_leaf(bm, 1.0, 1.1, 0.04, matrix=T(0, -0.06, 0)))
    P("gold", lambda bm: add_leaf(bm, 0.9, 1.1, 0.04, matrix=T(0, -0.06, 0) @ RX(180)))
    P("walnut", lambda bm: (add_rod(bm, (0, -0.1, -0.9), (0, -0.1, 1.0), 0.025, segs=6),
                            add_rod(bm, (-0.55, -0.1, 0.05), (0.55, -0.1, 0.05), 0.025, segs=6)))
    pts = [(0.25 * math.sin(i * 0.9), -0.1, -0.9 - i * 0.28) for i in range(7)]
    P("paper", lambda bm: [add_rod(bm, a, b, 0.012, segs=5) for a, b in zip(pts, pts[1:])])
    for i, p in enumerate(pts[1::2]):
        c = ("mint", "plum", "berry")[i % 3]
        P(c, lambda bm, p=p: [add_leaf(bm, 0.18, 0.14, 0.03, matrix=T(*p) @ RY(sx * 90)) for sx in (1, -1)])


def corkboard(P):  # corkboard of children's drawings, 2.8 x 2 m
    P("oak", lambda bm: add_box(bm, (2.8, 0.1, 2.0), (0, -0.05, 0), bevel=0.04, segments=2))
    P("leather", lambda bm: add_box(bm, (2.5, 0.06, 1.7), (0, -0.1, 0), bevel=0.01, segments=1))
    papers = [(-0.75, 0.35, 8, "paper"), (0.2, 0.45, -6, "cream"), (0.85, 0.2, 10, "paper"),
              (-0.6, -0.4, -9, "cream"), (0.35, -0.35, 5, "paper")]
    for x, z, rot, c in papers:
        P(c, lambda bm, x=x, z=z, rot=rot: add_box(bm, (0.62, 0.02, 0.48), (x, -0.14, z), matrix=RY(rot)))
        P("berry", lambda bm, x=x, z=z: add_ellipsoid(bm, (0.06, 0.05, 0.06), (x, -0.17, z + 0.2), 8, 4))   # pin
    # little "drawings": a sun, a star, a house, a fox face, a clock
    P("gold", lambda bm: add_ellipsoid(bm, (0.2, 0.02, 0.2), (-0.75, -0.16, 0.33), 16, 4))
    P("mint", lambda bm: add_star(bm, 0.16, 0.07, 0.02, matrix=T(0.2, -0.16, 0.42) @ RX(90)))
    P("teal", lambda bm: (add_box(bm, (0.24, 0.02, 0.16), (0.85, -0.16, 0.15)),
                          add_leaf(bm, 0.14, 0.3, 0.02, matrix=T(0.85, -0.16, 0.23) @ RX(90) @ RX(-90))))
    P("fox", lambda bm: add_ellipsoid(bm, (0.24, 0.02, 0.2), (-0.6, -0.16, -0.42), 16, 4))
    P("fox", lambda bm: [add_leaf(bm, 0.1, 0.08, 0.02, matrix=T(-0.6 + sx * 0.08, -0.16, -0.32) @ RX(90) @ RX(-90) @ RY(sx * 20))
                         for sx in (1, -1)])
    P("ink", lambda bm: add_ring(bm, 0.12, 0.12, 0.015, matrix=T(0.35, -0.16, -0.36) @ RX(90), segs=24, tube_segs=4))


def tapestry(P):  # hanging cloth banner on a brass rod, clockwork moon motif, 2.4 x 3.6 m
    P("brass", lambda bm: add_rod(bm, (-1.5, -0.15, 0), (1.5, -0.15, 0), 0.06, segs=12))
    for sx in (1, -1):
        P("gold", lambda bm, sx=sx: add_ellipsoid(bm, (0.16, 0.16, 0.16), (sx * 1.55, -0.15, 0), 10, 5))
    P("plum", lambda bm: add_box(bm, (2.4, 0.05, 3.3), (0, -0.12, -1.7), bevel=0.02, segments=1))
    P("gold", lambda bm: [add_ellipsoid(bm, (0.09, 0.06, 0.2), (-1.05 + i * 0.3, -0.13, -3.45), 8, 4) for i in range(8)])  # fringe
    P("gold", lambda bm: add_box(bm, (2.2, 0.03, 0.08), (0, -0.16, -0.25)))
    P("gold", lambda bm: add_box(bm, (2.2, 0.03, 0.08), (0, -0.16, -3.05)))
    P("cream", lambda bm: add_cylinder_front(bm, 0.62, 0.04, (0, -0.15, -1.6), segs=48))           # moon/clock disc
    P("plum", lambda bm: add_cylinder_front(bm, 0.5, 0.05, (0.26, -0.14, -1.45), segs=40))         # crescent cut
    P("gold", lambda bm: [add_star(bm, 0.12, 0.05, 0.02, matrix=T(x, -0.16, z) @ RX(90))
                          for x, z in ((-0.7, -0.75), (0.75, -0.95), (-0.6, -2.4), (0.65, -2.55), (0.0, -2.75))])


def sconce(P):  # wall lamp: brass arm + cream shade with a warm bulb
    P("brass", lambda bm: add_cylinder_front(bm, 0.22, 0.06, (0, -0.03, 0), segs=24))
    P("brass", lambda bm: add_rod(bm, (0, -0.05, 0), (0, -0.55, 0.3), 0.04, segs=10))
    P("brass", lambda bm: add_ring(bm, 0.12, 0.12, 0.025, matrix=T(0, -0.55, 0.3), segs=20, tube_segs=6))
    P("fairy", lambda bm: add_ellipsoid(bm, (0.2, 0.2, 0.24), (0, -0.55, 0.45), 12, 6))
    P("cream", lambda bm: add_lathe(bm, [(0.3, 0.4), (0.18, 0.75), (0.16, 0.75), (0.27, 0.42)], segs=32,
                                    center=(0, -0.55, 0), cap_open_ends=False))


def wreath(P):  # Christmas wreath, 1.8 m: pine clusters on a ring, berries, gold bells, red bow
    P("pine", lambda bm: add_ring(bm, 0.68, 0.68, 0.15, matrix=T(0, -0.12, 0) @ RX(90), segs=48, tube_segs=12))
    for i in range(36):
        a = i * math.tau / 36
        r = 0.66 + 0.06 * math.sin(i * 2.7)
        P("pine", lambda bm, a=a, r=r, i=i: add_leaf(bm, 0.34, 0.16, 0.05,
                                                     matrix=T(r * math.cos(a), -0.2 - 0.04 * (i % 2), r * math.sin(a))
                                                     @ RY(90 - math.degrees(a) + (i % 3 - 1) * 35)))
    for i in range(12):
        a = i * math.tau / 12 + 0.2
        P("berry", lambda bm, a=a: add_ellipsoid(bm, (0.09, 0.09, 0.09), (0.7 * math.cos(a), -0.29, 0.7 * math.sin(a)), 10, 5))
    for dx in (-0.12, 0.12):
        P("gold", lambda bm, dx=dx: add_lathe(bm, [(0, 0), (0.1, 0.02), (0.08, 0.12), (0.03, 0.17), (0, 0.18)], segs=20,
                                              center=(dx, -0.3, -0.95)))
    P("toyred", lambda bm: [add_leaf(bm, 0.36, 0.24, 0.05, matrix=T(0, -0.32, -0.66) @ RY(sx * 70)) for sx in (1, -1)])
    P("toyred", lambda bm: add_ellipsoid(bm, (0.16, 0.1, 0.14), (0, -0.34, -0.66), 12, 6))
    P("toyred", lambda bm: [add_leaf(bm, 0.4, 0.12, 0.04, matrix=T(sx * 0.08, -0.32, -0.72) @ RY(180 + sx * 20)) for sx in (1, -1)])


# ------------------------------------------------------------------ Pip's wind-up mouse decoy (real 6 cm -> 0.24 m... toy-scale 0.32 m)
def windup_mouse(P):
    P("shortsgrey", lambda bm: add_ellipsoid(bm, (0.2, 0.32, 0.17), (0, 0, 0.1), 24, 12))          # tin body (nose -Y)
    P("blush", lambda bm: add_ellipsoid(bm, (0.04, 0.04, 0.04), (0, -0.165, 0.095), 10, 5))        # nose
    for sx in (1, -1):
        P("shortsgrey", lambda bm, sx=sx: add_cylinder(bm, 0.06, 0.012, segs=20, matrix=T(sx * 0.06, -0.03, 0.2) @ RX(90)))   # ears
        P("blush", lambda bm, sx=sx: add_cylinder(bm, 0.04, 0.014, segs=20, matrix=T(sx * 0.06, -0.036, 0.2) @ RX(90)))
        P("visor", lambda bm, sx=sx: add_ellipsoid(bm, (0.022, 0.016, 0.026), (sx * 0.045, -0.12, 0.14), 8, 4))   # eyes
        P("walnut", lambda bm, sx=sx: add_cylinder(bm, 0.035, 0.02, segs=16, matrix=T(sx * 0.1, 0.05, 0.035) @ RY(90)))  # wheels
    P("brass", lambda bm: add_ring(bm, 0.1, 0.1, 0.006, matrix=T(0, 0, 0.11), segs=32, tube_segs=6))          # tin seam
    P("brass", lambda bm: add_rod(bm, (0, 0.14, 0.14), (0, 0.2, 0.17), 0.009, segs=8))                         # key shaft
    P("brass", lambda bm: [add_ring(bm, 0.03, 0.022, 0.007, matrix=T(0, 0.215, 0.18 + sz * 0.028) @ RY(90), segs=16, tube_segs=6)
                           for sz in (-1, 1)])
    pts = [(0.03 * math.sin(i * 0.9), 0.16 + i * 0.025, 0.05 + 0.012 * i) for i in range(8)]
    P("blush", lambda bm: [add_rod(bm, a, b, 0.008, segs=5) for a, b in zip(pts, pts[1:])])                   # tail


# ------------------------------------------------------------------ Watchwork sensor puck (patrolling guard, Docs/04)
# Real ~16 cm -> 0.64 m. Two rigid parts (no skeleton): the body rolls, the periscope eye turns.
def puck_body(P):  # origin bottom-centre, front -Y
    P("walnut", lambda bm: add_cylinder(bm, 0.32, 0.07, (0, 0, 0.06), segs=40, bevel=0.02))
    for sx in (1, -1):
        P("brass", lambda bm, sx=sx: add_cylinder(bm, 0.07, 0.04, segs=20, matrix=T(sx * 0.3, 0, 0.07) @ RY(90)))
    P("brass", lambda bm: add_ring(bm, 0.33, 0.33, 0.03, matrix=T(0, 0, 0.11), segs=48, tube_segs=8))
    P("cream", lambda bm: add_ellipsoid(bm, (0.62, 0.62, 0.4), (0, 0, 0.2), 40, 20))
    P("brass", lambda bm: add_ring(bm, 0.28, 0.28, 0.018, matrix=T(0, 0, 0.3), segs=48, tube_segs=6))
    P("brass", lambda bm: [add_cylinder(bm, 0.025, 0.02, segs=10, matrix=T(0.24 * math.cos(a), 0.24 * math.sin(a), 0.31))
                           for a in [i * math.tau / 8 for i in range(8)]])          # rivets
    P("berry", lambda bm: add_ellipsoid(bm, (0.06, 0.04, 0.05), (0, -0.3, 0.2), 10, 5))   # front tell lamp
    P("brass", lambda bm: add_cylinder(bm, 0.09, 0.03, (0, 0, 0.39), segs=24))             # eye collar


def puck_eye(P):  # origin at the turning pivot, front -Y
    P("brass", lambda bm: add_cylinder(bm, 0.04, 0.16, (0, 0, 0.08), segs=16))
    P("cream", lambda bm: add_ellipsoid(bm, (0.2, 0.22, 0.17), (0, 0, 0.22), 24, 12))
    P("brass", lambda bm: add_ring(bm, 0.065, 0.065, 0.014, matrix=T(0, -0.1, 0.22) @ RX(90), segs=24, tube_segs=6))
    P("mint", lambda bm: add_cylinder_front(bm, 0.055, 0.03, (0, -0.1, 0.22), segs=24))
    P("ink", lambda bm: add_cylinder_front(bm, 0.025, 0.035, (0, -0.105, 0.22), segs=16))
    P("brass", lambda bm: add_rod(bm, (0.05, 0.04, 0.3), (0.09, 0.07, 0.42), 0.008, segs=6))
    P("berry", lambda bm: add_ellipsoid(bm, (0.035, 0.035, 0.035), (0.09, 0.07, 0.43), 8, 4))


asset("SM_Env_ChristmasTree_A", christmas_tree)
asset("SM_Env_WallArt_Pennant", pennant, on_floor=False)
asset("SM_Env_WallArt_PlateShelf", plate_shelf, on_floor=False)
asset("SM_Env_WallArt_Mirror", mirror, on_floor=False)
asset("SM_Env_WallArt_Kite", kite, on_floor=False)
asset("SM_Env_WallArt_Corkboard", corkboard, on_floor=False)
asset("SM_Env_WallArt_Tapestry", tapestry, on_floor=False)
asset("SM_Env_WallSconce_A", sconce, on_floor=False)
asset("SM_Env_WallArt_Wreath", wreath, on_floor=False)
asset("SM_Device_SensorPuck_Body", puck_body, folder="Props/Watchwork")
asset("SM_Device_SensorPuck_Eye", puck_eye, folder="Props/Watchwork", on_floor=False)
asset("SM_Item_WindUpMouse", windup_mouse, folder="Props/Watchwork")

print("[EnvProps2] " + ", ".join(f"{n}:{'PASS' if ok else 'FAIL'}" for n, ok in results))
