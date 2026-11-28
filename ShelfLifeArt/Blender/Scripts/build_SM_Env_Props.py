"""
Shelf Life environment props, set 2 — shop and toy-room clutter at WORLD_SCALE
(real size x 4). Same style rules as the kit: chunky soft shapes, palette
materials, front = -Y, origin bottom-centre (wall-hung pieces: back-centre).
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


def asset(name, build, folder="Dressing", **finish):
    a = Asset(name, f"Environment/{folder}", ROOT)
    parts = {}

    def P(mat, fn):
        fn(parts.setdefault(mat, new_bm()))
    build(P)
    for mat, bm in parts.items():
        a.part(f"{name[7:]}_{mat}", bm, mat)
    results.append((name, a.finish(**finish)))


def B(x0, x1, y0, y1, z0, z1, bevel=0.02, seg=2):
    return lambda bm: add_box(bm, (x1 - x0, y1 - y0, z1 - z0), ((x0 + x1) / 2, (y0 + y1) / 2, (z0 + z1) / 2),
                              bevel=bevel, segments=seg)


# ------------------------------------------------------------------ tableware & curios
def teacup(P):  # real 8 cm -> 0.32 m, with saucer
    P("cream", lambda bm: add_lathe(bm, [(0, 0), (0.2, 0), (0.22, 0.02), (0.2, 0.035), (0, 0.03)], segs=40))
    P("cream", lambda bm: add_lathe(bm, [(0, 0.03), (0.07, 0.03), (0.1, 0.06), (0.15, 0.18), (0.16, 0.27),
                                         (0.145, 0.27), (0.135, 0.2), (0, 0.19)], segs=40, cap_open_ends=False))
    P("berry", lambda bm: add_ring(bm, 0.152, 0.152, 0.01, matrix=T(0, 0, 0.23), segs=40, tube_segs=6))
    P("cream", lambda bm: add_ring(bm, 0.05, 0.045, 0.014, matrix=T(0.18, 0, 0.17) @ RX(90), segs=20, tube_segs=6))
    P("gold", lambda bm: add_ring(bm, 0.16, 0.16, 0.006, matrix=T(0, 0, 0.27), segs=40, tube_segs=6))


def teapot(P):  # real 20 cm -> 0.8 m
    P("teal", lambda bm: add_lathe(bm, [(0, 0), (0.2, 0), (0.3, 0.12), (0.34, 0.3), (0.3, 0.48), (0.2, 0.56),
                                        (0.15, 0.58), (0, 0.58)], segs=40))
    P("gold", lambda bm: add_ring(bm, 0.33, 0.33, 0.018, matrix=T(0, 0, 0.3), segs=40, tube_segs=6))
    P("cream", lambda bm: add_lathe(bm, [(0, 0.57), (0.17, 0.57), (0.14, 0.63), (0.05, 0.66), (0, 0.7)], segs=32))
    P("gold", lambda bm: add_ellipsoid(bm, (0.07, 0.07, 0.07), (0, 0, 0.72), 12, 6))
    P("teal", lambda bm: add_rod(bm, (0.28, 0, 0.25), (0.5, 0, 0.5), 0.05, radius_end=0.025, segs=14))  # spout
    P("teal", lambda bm: add_ring(bm, 0.12, 0.15, 0.03, matrix=T(-0.34, 0, 0.32) @ RX(90), segs=24, tube_segs=8))


def candlestick(P):  # real 25 cm -> 1.0 m, glowing flame
    P("brass", lambda bm: add_lathe(bm, [(0, 0), (0.18, 0), (0.18, 0.04), (0.06, 0.1), (0.04, 0.5), (0.07, 0.58),
                                         (0.1, 0.62), (0, 0.62)], segs=32))
    P("cream", lambda bm: add_cylinder(bm, 0.045, 0.3, (0, 0, 0.77), segs=20))
    P("fairy", lambda bm: add_lathe(bm, [(0, 0.93), (0.03, 0.96), (0.025, 1.0), (0, 1.04)], segs=16))


def hourglass(P):  # real 20 cm -> 0.8 m
    for z in (0.0, 0.72):
        P("walnut", lambda bm, z=z: add_cylinder(bm, 0.24, 0.08, (0, 0, z + 0.04), segs=32, bevel=0.015))
    for a in range(3):
        ang = math.radians(90 + a * 120)
        P("walnut", lambda bm, ang=ang: add_rod(bm, (0.19 * math.cos(ang), 0.19 * math.sin(ang), 0.08),
                                                (0.19 * math.cos(ang), 0.19 * math.sin(ang), 0.72), 0.02, segs=10))
    P("glass", lambda bm: add_lathe(bm, [(0, 0.08), (0.14, 0.08), (0.15, 0.2), (0.03, 0.4), (0.15, 0.6),
                                         (0.14, 0.72), (0, 0.72)], segs=32))
    P("cream", lambda bm: add_lathe(bm, [(0, 0.085), (0.135, 0.085), (0.1, 0.17), (0, 0.22)], segs=24))  # sand
    P("cream", lambda bm: add_lathe(bm, [(0, 0.42), (0.06, 0.48), (0.11, 0.56), (0, 0.56)], segs=24))


def globe(P):  # desk globe, real 40 cm -> 1.6 m
    P("walnut", lambda bm: add_lathe(bm, [(0, 0), (0.35, 0), (0.33, 0.06), (0.1, 0.12), (0.06, 0.5), (0, 0.5)], segs=32))
    P("teal", lambda bm: add_ellipsoid(bm, (0.9, 0.9, 0.9), matrix=T(0, 0, 1.05) @ RY(23), segs=40, rings=20))
    for (lat, lon, sx, sz) in ((20, 30, 0.35, 0.3), (-15, 110, 0.25, 0.35), (40, 200, 0.4, 0.2), (-30, 250, 0.2, 0.2)):
        la, lo = math.radians(lat), math.radians(lon)
        d = (math.cos(la) * math.cos(lo), math.cos(la) * math.sin(lo), math.sin(la))
        P("cream", lambda bm, d=d, sx=sx, sz=sz: add_ellipsoid(
            bm, (sx, 0.06, sz), matrix=T(0, 0, 1.05) @ RY(23) @ T(d[0] * 0.43, d[1] * 0.43, d[2] * 0.43)
            @ RZ(math.degrees(math.atan2(d[1], d[0])) + 90), segs=16, rings=8))
    P("brass", lambda bm: add_ring(bm, 0.5, 0.5, 0.02, matrix=T(0, 0, 1.05) @ RY(23) @ RX(90), segs=48, tube_segs=6))


def gramophone(P):  # real 50 cm -> 2.0 m
    P("walnut", B(-0.45, 0.45, -0.4, 0.4, 0, 0.5, 0.04))
    P("gold", B(-0.47, 0.47, -0.42, 0.42, 0.46, 0.5, 0.01, 1))
    P("ink", lambda bm: add_cylinder(bm, 0.36, 0.03, (0, 0, 0.52), segs=40))
    P("berry", lambda bm: add_cylinder(bm, 0.1, 0.035, (0, 0, 0.52), segs=24))
    P("brass", lambda bm: add_rod(bm, (0.3, 0.25, 0.5), (0.25, 0.25, 0.9), 0.035, segs=12))
    P("brass", lambda bm: add_rod(bm, (0.25, 0.25, 0.9), (0.1, 0.05, 1.1), 0.04, radius_end=0.06, segs=12))
    horn = [(0.06, 0.0), (0.09, 0.15), (0.15, 0.35), (0.28, 0.55), (0.5, 0.7), (0.62, 0.74), (0.58, 0.7)]
    P("brass", lambda bm: add_lathe(bm, horn, segs=12, matrix=T(0.1, 0.05, 1.1) @ RY(-25) @ RX(-35), cap_open_ends=False))


def drum(P):  # toy drum, real 25 cm -> 1.0 m
    P("berry", lambda bm: add_cylinder(bm, 0.5, 0.75, (0, 0, 0.425), segs=40))
    for z in (0.045, 0.8):
        P("gold", lambda bm, z=z: add_ring(bm, 0.51, 0.51, 0.045, matrix=T(0, 0, z), segs=40, tube_segs=8))
    P("cream", lambda bm: add_cylinder(bm, 0.47, 0.02, (0, 0, 0.82), segs=40))
    pts = [(0.505 * math.cos(math.pi * i / 6), 0.505 * math.sin(math.pi * i / 6), 0.15 if i % 2 else 0.75) for i in range(13)]
    P("cream", lambda bm: [add_rod(bm, a, b, 0.012, segs=6) for a, b in zip(pts, pts[1:])])
    for sx in (1, -1):
        P("walnut", lambda bm, sx=sx: add_rod(bm, (0.15 * sx, -0.2, 0.86), (0.45 * sx, -0.6, 0.83), 0.025, segs=10))
        P("berry", lambda bm, sx=sx: add_ellipsoid(bm, (0.08, 0.08, 0.08), (0.15 * sx, -0.2, 0.86), 10, 5))


def train(P):  # toy train engine, real 25 cm -> 1.0 m long along X
    P("toyred", B(-0.5, 0.2, -0.2, 0.2, 0.15, 0.45, 0.05))
    P("toyred", B(-0.5, -0.12, -0.22, 0.22, 0.45, 0.85, 0.05))   # cab
    P("ink", B(-0.55, -0.07, -0.25, 0.25, 0.85, 0.92, 0.03))       # cab roof
    P("plum", lambda bm: add_cylinder(bm, 0.17, 0.5, segs=28, bevel=0.02, matrix=T(0.2, 0, 0.45) @ RY(90)))  # boiler
    P("ink", lambda bm: add_cylinder(bm, 0.06, 0.25, (0.3, 0, 0.72), segs=16, radius_top=0.09))           # chimney
    P("gold", lambda bm: add_ellipsoid(bm, (0.12, 0.12, 0.1), (0.05, 0, 0.64), 12, 6))                     # dome
    for x in (-0.35, -0.05, 0.3):
        for y in (-0.21, 0.21):
            P("ink", lambda bm, x=x, y=y: add_cylinder(bm, 0.12, 0.05, segs=20, matrix=T(x, y, 0.12) @ RX(90)))
            P("gold", lambda bm, x=x, y=y: add_cylinder(bm, 0.04, 0.06, segs=12, matrix=T(x, y, 0.12) @ RX(90)))
    P("gold", B(0.42, 0.55, -0.18, 0.18, 0.08, 0.2, 0.02))         # cow-catcher


def track(P):  # toy track straight, 4 m along X
    P("walnut", B(-2.0, 2.0, -0.32, 0.32, 0.0, 0.06, 0.02))
    for i in range(10):
        x = -1.8 + i * 0.4
        P("oak", B(x - 0.08, x + 0.08, -0.4, 0.4, 0.04, 0.1, 0.015))
    for y in (-0.22, 0.22):
        P("brass", B(-2.0, 2.0, y - 0.03, y + 0.03, 0.1, 0.16, 0.01))


def spinning_top(P):  # real 8 cm -> 0.32 m
    P("plum", lambda bm: add_lathe(bm, [(0, 0), (0.06, 0.05), (0.16, 0.14), (0.15, 0.2), (0.05, 0.24), (0, 0.24)], segs=32))
    P("gold", lambda bm: add_ring(bm, 0.158, 0.158, 0.014, matrix=T(0, 0, 0.16), segs=32, tube_segs=6))
    P("walnut", lambda bm: add_rod(bm, (0, 0, 0.24), (0, 0, 0.34), 0.02, segs=10))


def crate(P):  # wooden crate, real 40 cm -> 1.6 m (climbable platform)
    s, h = 1.6, 1.2
    P("walnut", B(-s / 2 + 0.05, s / 2 - 0.05, -s / 2 + 0.05, s / 2 - 0.05, 0, h - 0.02, 0.02, 1))
    for z in (0.08, 0.45, 0.82, 1.12):
        P("oak", B(-s / 2, s / 2, -s / 2, s / 2, z - 0.07, z + 0.07, 0.03))
    for x in (-s / 2, s / 2):
        for y in (-s / 2, s / 2):
            P("oak", B(x - 0.1 if x > 0 else x, x if x > 0 else x + 0.1, y - 0.1 if y > 0 else y, y if y > 0 else y + 0.1,
                       0, h, 0.03))


def book_row(P):  # a row of books to fill a 3.6 m shelf, ~0.9-1.3 m tall
    x = -1.75
    mats = ("berry", "teal", "ink", "plum", "walnut", "gold", "teal", "berry", "ink", "plum")
    i = 0
    while x < 1.65:
        w = 0.16 + 0.08 * ((i * 7) % 4)
        h = 0.9 + 0.1 * ((i * 5) % 5)
        lean = 0
        m = RY(lean)
        P(mats[i % len(mats)], lambda bm, x=x, w=w, h=h, m=m: add_box(bm, (w, 0.7, h), (x + w / 2, 0, h / 2),
                                                                       bevel=0.02, segments=2, matrix=m))
        P("gold", lambda bm, x=x, w=w, h=h, m=m: add_box(bm, (w + 0.004, 0.02, 0.05), (x + w / 2, -0.35, h * 0.8),
                                                          bevel=0.005, segments=1, matrix=m))
        x += w + 0.015
        i += 1


def jar(P):  # glass jar of marbles, real 15 cm -> 0.6 m
    P("glass", lambda bm: add_lathe(bm, [(0, 0), (0.22, 0), (0.24, 0.05), (0.24, 0.48), (0.18, 0.54), (0.18, 0.58),
                                         (0, 0.58)], segs=32))
    P("brass", lambda bm: add_cylinder(bm, 0.2, 0.06, (0, 0, 0.6), segs=32, bevel=0.01))
    cols = ("berry", "teal", "gold", "plum", "mint")
    k = 0
    for z in (0.07, 0.17, 0.27):
        for a in range(6):
            ang = math.radians(a * 60 + z * 300)
            r = 0.13
            P(cols[k % 5], lambda bm, ang=ang, z=z, r=r: add_ellipsoid(bm, (0.09, 0.09, 0.09),
                                                                       (r * math.cos(ang), r * math.sin(ang), z), 10, 5))
            k += 1


def lantern(P):  # standing lantern, real 30 cm -> 1.2 m, warm glow
    P("brass", B(-0.28, 0.28, -0.28, 0.28, 0, 0.1, 0.02))
    for x in (-0.24, 0.24):
        for y in (-0.24, 0.24):
            P("brass", lambda bm, x=x, y=y: add_rod(bm, (x, y, 0.1), (x, y, 0.8), 0.025, segs=8))
    P("fairy", lambda bm: add_ellipsoid(bm, (0.26, 0.26, 0.38), (0, 0, 0.42), 20, 10))
    P("glass", B(-0.23, 0.23, -0.23, 0.23, 0.1, 0.8, 0.0, 1))
    P("brass", lambda bm: add_lathe(bm, [(0.32, 0.8), (0.3, 0.86), (0.05, 1.05), (0, 1.06)], segs=4,
                                     matrix=RZ(45)))
    P("brass", lambda bm: add_ring(bm, 0.08, 0.08, 0.018, matrix=T(0, 0, 1.13) @ RX(90), segs=16, tube_segs=6))


def picture_frame(P):  # wall picture 2.4 x 1.8 m: moonlit night; origin back-centre on the wall
    P("gold", B(-1.2, 1.2, -0.12, 0, -0.9, 0.9, 0.04))
    P("nightsky", B(-1.02, 1.02, -0.14, -0.1, -0.72, 0.72, 0.0, 1))
    P("cream", lambda bm: add_cylinder_front(bm, 0.22, 0.02, (0.5, -0.15, 0.3), segs=32))   # moon
    P("walnut", lambda bm: add_ellipsoid(bm, (1.5, 0.03, 0.36), (-0.2, -0.13, -0.54), 24, 8))   # hills
    P("gold", lambda bm: [add_star(bm, 0.05, 0.02, 0.01, matrix=T(x, -0.15, z)) for x, z in
                          ((-0.6, 0.45), (-0.2, 0.55), (0.1, 0.3), (-0.75, 0.1))])


def cuckoo_clock(P):  # wall cuckoo clock, real 40 cm -> 1.6 m; origin back-centre
    P("walnut", B(-0.45, 0.45, -0.35, 0, -0.5, 0.45, 0.03))
    for sx in (-1, 1):  # roof
        P("berry", lambda bm, sx=sx: add_box(bm, (0.62, 0.45, 0.06), (sx * 0.25, -0.18, 0.62), bevel=0.02,
                                              segments=2, matrix=RY(-sx * 35)))
    P("cream", lambda bm: add_cylinder_front(bm, 0.25, 0.03, (0, -0.37, 0.0), segs=40))
    P("ink", lambda bm: [add_box(bm, (0.025, 0.01, 0.06), (0.19 * math.sin(math.radians(h * 30)), -0.39,
                                                           0.19 * math.cos(math.radians(h * 30))), matrix=RY(h * 30))
                         for h in range(12)])
    P("brass", lambda bm: (add_box(bm, (0.025, 0.01, 0.18), (0.05, -0.4, 0.06), matrix=RY(30)),
                           add_box(bm, (0.03, 0.01, 0.12), (-0.04, -0.4, 0.03), matrix=RY(-60))))
    P("ink", B(-0.1, 0.1, -0.36, -0.33, 0.28, 0.42, 0.01, 1))       # cuckoo door
    P("leaf", lambda bm: [add_leaf(bm, 0.3, 0.12, 0.03, matrix=T(x, -0.36, -0.42) @ RY(a)) for x, a in
                          ((-0.3, -30), (0.3, 30), (0.0, 0))])
    for x in (-0.15, 0.15):  # pine-cone weights on chains
        P("brass", lambda bm, x=x: add_rod(bm, (x, -0.15, -0.5), (x, -0.15, -1.5), 0.008, segs=6))
        P("brass", lambda bm, x=x: add_ellipsoid(bm, (0.1, 0.1, 0.26), (x, -0.15, -1.62), 10, 6))


def plant(P):  # potted plant, real 40 cm -> 1.6 m
    P("berry", lambda bm: add_lathe(bm, [(0, 0), (0.28, 0), (0.36, 0.5), (0.4, 0.55), (0.4, 0.62), (0, 0.6)], segs=32))
    P("walnut", lambda bm: add_cylinder(bm, 0.34, 0.03, (0, 0, 0.6), segs=32))
    for i in range(9):
        a = i * 40
        tilt = 25 + (i % 3) * 12
        ln = 0.7 + 0.15 * (i % 3)
        P("leaf", lambda bm, a=a, tilt=tilt, ln=ln: add_leaf(bm, ln, 0.28, 0.03, curl=0.12,
                                                              matrix=T(0, 0, 0.58) @ RZ(a) @ RX(-tilt)))


def cushion(P):  # floor cushion, real 40 cm -> 1.6 m (soft landing)
    P("plum", lambda bm: add_ellipsoid(bm, (1.6, 1.6, 0.42), (0, 0, 0.21), 32, 12))
    P("gold", lambda bm: add_ellipsoid(bm, (0.16, 0.16, 0.1), (0, 0, 0.42), 12, 6))
    for x in (-0.72, 0.72):
        for y in (-0.72, 0.72):
            P("gold", lambda bm, x=x, y=y: add_lathe(bm, [(0, 0.22), (0.05, 0.2), (0.07, 0.08), (0, 0.06)], segs=10,
                                                     matrix=T(x * 0.75, y * 0.75, 0)))


def bunting(P):  # 8 m flag garland, origin left anchor; hangs ~0.7 m
    n = 14
    pts = [(8.0 * i / n, 0.0, -0.7 * (1 - (2 * i / n - 1) ** 2)) for i in range(n + 1)]
    P("cream", lambda bm: [add_rod(bm, a, b, 0.012, segs=6) for a, b in zip(pts, pts[1:])])
    cols = ("berry", "gold", "teal", "plum")
    for i in range(n):
        x = (pts[i][0] + pts[i + 1][0]) / 2
        z = (pts[i][2] + pts[i + 1][2]) / 2
        P(cols[i % 4], lambda bm, x=x, z=z: add_leaf(bm, 0.42, 0.36, 0.012, matrix=T(x, 0, z) @ RX(180)))


def ladder(P):  # library ladder, real 2.2 m -> 8.8 m, leaning back (+Y); origin at the feet
    from mathutils import Vector
    lean = RX(14)
    for x in (-0.55, 0.55):
        P("walnut", lambda bm, x=x: add_rod(bm, tuple(lean @ Vector((x, 0, 0.0))), tuple(lean @ Vector((x, 0, 8.9))),
                                              0.07, segs=12))
    for i in range(1, 12):
        z = i * 0.72
        P("oak", lambda bm, z=z: add_rod(bm, tuple(lean @ Vector((-0.55, 0, z))), tuple(lean @ Vector((0.55, 0, z))),
                                         0.045, segs=10))


def runner(P):  # long rug runner 3 x 12 m along Y
    P("berry", B(-1.5, 1.5, -6, 6, 0, 0.04, 0.02))
    P("gold", B(-1.35, 1.35, -5.85, 5.85, 0.04, 0.05, 0.005, 1))
    P("plum", B(-1.25, 1.25, -5.75, 5.75, 0.05, 0.06, 0.005, 1))
    for i in range(6):
        y = -4.5 + i * 1.8
        P("gold", lambda bm, y=y: add_box(bm, (0.5, 0.5, 0.012), (0, y, 0.065), matrix=RZ(45)))


asset("SM_Env_Teacup_A", teacup)
asset("SM_Env_Teapot_A", teapot)
asset("SM_Env_Candlestick_A", candlestick)
asset("SM_Env_Hourglass_A", hourglass)
asset("SM_Env_Globe_A", globe)
asset("SM_Env_Gramophone_A", gramophone)
asset("SM_Env_ToyDrum_A", drum)
asset("SM_Env_ToyTrain_A", train)
asset("SM_Env_TrainTrack_A", track)
asset("SM_Env_SpinningTop_A", spinning_top)
asset("SM_Env_Crate_A", crate)
asset("SM_Env_BookRow_A", book_row)
asset("SM_Env_Jar_Marbles_A", jar)
asset("SM_Env_Lantern_A", lantern)
asset("SM_Env_PictureFrame_A", picture_frame, on_floor=False)
asset("SM_Env_CuckooClock_A", cuckoo_clock, on_floor=False)
asset("SM_Env_PottedPlant_A", plant)
asset("SM_Env_FloorCushion_A", cushion)
asset("SM_Env_Bunting_8m", bunting, on_floor=False)
asset("SM_Env_Rug_Runner_A", runner)
asset("SM_Env_LibraryLadder_A", ladder, on_floor=False)  # leaning: feet touch, not flat

print("[EnvProps] " + ", ".join(f"{n}:{'PASS' if ok else 'FAIL'}" for n, ok in results))
