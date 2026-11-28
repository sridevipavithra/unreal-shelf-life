"""
Shelf Life environment kit — Bellwether's antique shop at WORLD_SCALE (4x real),
so Pip (~0.75 m) and Tock (~0.85 m) are small in a huge, cosy world.

Style (art direction v0.3): chunky soft-bevelled shapes, warm wood, panelled
walls, moonlit windows, fairy lights, giant furniture, toy-box clutter.
Modular grid: 4 m. Walls 4 m wide x 11 m tall (real 2.75 m ceiling x 4).
Conventions: front/room side = -Y, origin bottom-centre unless noted.

Builds one .blend + FBX per piece (Blender/Environment/..., Exports/FBX/Environment/).
"""

import math
import sys
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parent))

from shelflife_kit import (  # noqa: E402
    Asset, RX, RY, RZ, T, add_box, add_cylinder, add_cylinder_front, add_ellipsoid, add_leaf,
    add_ring, add_rod, new_bm, root_from_argv,
)

ROOT = root_from_argv(__file__)
WALL_H, WALL_T = 11.0, 0.3
results = []


def asset(name, folder, build, **finish):
    a = Asset(name, f"Environment/{folder}", ROOT)
    parts = {}

    def P(mat, fn):
        bm = parts.setdefault(mat, new_bm())
        fn(bm)
    build(P)
    for mat, bm in parts.items():
        a.part(f"{name[7:]}_{mat}", bm, mat)
    results.append((name, a.finish(**finish)))


def B(x0, x1, y0, y1, z0, z1, bevel=0.03, seg=2):
    """Box from min/max corners (closure for P)."""
    return lambda bm: add_box(bm, (x1 - x0, y1 - y0, z1 - z0),
                              ((x0 + x1) / 2, (y0 + y1) / 2, (z0 + z1) / 2), bevel=bevel, segments=seg)


# ------------------------------------------------------------------ walls
def wall_trims(P, x0=-2.0, x1=2.0, wainscot=True):
    P("walnut", B(x0, x1, -0.14, 0.0, 0.0, 0.5, 0.03))              # baseboard
    if wainscot:
        P("walnut", B(x0, x1, -0.08, 0.0, 0.5, 3.6, 0.02))          # wainscot
    P("oak", B(x0, x1, -0.17, 0.0, 3.6, 3.78, 0.04))                # chair rail
    P("brass", B(x0, x1, -0.06, 0.0, 8.0, 8.1, 0.015))              # picture rail
    P("walnut", B(x0, x1, -0.3, 0.0, 10.6, 11.0, 0.06))             # crown


def panels(P, xs):
    for cx in xs:
        P("oak", B(cx - 0.75, cx + 0.75, -0.13, -0.08, 0.95, 3.15, 0.03))


def wall(P):
    P("teal", B(-2, 2, 0, WALL_T, 0, WALL_H, 0.01, 1))
    wall_trims(P)
    panels(P, (-0.95, 0.95))


def wall_window(P):
    ox0, ox1, oz0, oz1 = -1.3, 1.3, 3.9, 9.1
    for args in ((-2, ox0, 0, WALL_H), (ox1, 2, 0, WALL_H), (ox0, ox1, 0, oz0), (ox0, ox1, oz1, WALL_H)):
        P("teal", B(args[0], args[1], 0, WALL_T, args[2], args[3], 0.01, 1))
    wall_trims(P)
    panels(P, (-0.95, 0.95))
    P("nightsky", B(ox0, ox1, 0.14, 0.18, oz0, oz1, 0.0, 1))       # moonlit glass (glows)
    fr = 0.16  # window frame + mullions
    for a in ((ox0 - fr, ox0, oz0, oz1), (ox1, ox1 + fr, oz0, oz1), (-0.07, 0.07, oz0, oz1)):
        P("walnut", B(a[0], a[1], -0.1, 0.2, a[2], a[3], 0.03))
    P("walnut", B(ox0 - fr, ox1 + fr, -0.1, 0.2, oz1, oz1 + fr, 0.03))   # head
    P("walnut", B(ox0, ox1, -0.1, 0.2, 6.43, 6.57, 0.03))               # transom
    P("oak", B(ox0 - 0.35, ox1 + 0.35, -0.45, 0.15, oz0 - 0.18, oz0, 0.04))   # deep sill: a ledge to stand on
    P("brass", lambda bm: add_rod(bm, (-1.95, -0.35, 9.55), (1.95, -0.35, 9.55), 0.05, segs=12))  # curtain rod
    for side in (-1, 1):  # plum curtains: three soft folds each side + gold tieback
        for i in range(3):
            x = side * (1.25 + i * 0.22)
            P("plum", lambda bm, x=x: add_ellipsoid(bm, (0.3, 0.22, 6.0), (x, -0.32, 6.55), 12, 10))
        P("gold", lambda bm, side=side: add_ring(bm, 0.42, 0.2, 0.04, matrix=T(side * 1.47, -0.32, 5.3), segs=20, tube_segs=6))


def wall_doorway(P):
    ox0, ox1, oz1 = -1.6, 1.6, 8.0
    for args in ((-2, ox0, 0, WALL_H), (ox1, 2, 0, WALL_H), (ox0, ox1, oz1, WALL_H)):
        P("teal", B(args[0], args[1], 0, WALL_T, args[2], args[3], 0.01, 1))
    for x0, x1 in ((-2, ox0), (ox1, 2)):
        wall_trims(P, x0, x1)
    P("oak", B(ox0, ox1, -0.17, 0.0, 10.6, 11.0, 0.04))
    P("walnut", B(ox0, ox1, -0.3, 0.0, 10.6, 11.0, 0.06))
    for x0, x1 in ((ox0 - 0.28, ox0), (ox1, ox1 + 0.28)):  # chunky door casing
        P("walnut", B(x0, x1, -0.16, WALL_T + 0.04, 0.0, oz1 + 0.28, 0.05))
    P("walnut", B(ox0 - 0.28, ox1 + 0.28, -0.16, WALL_T + 0.04, oz1, oz1 + 0.4, 0.05))
    P("brass", B(-0.3, 0.3, -0.22, -0.14, oz1 + 0.05, oz1 + 0.35, 0.03))  # keystone


def pillar(P):
    P("walnut", B(-0.45, 0.45, -0.45, 0.45, 0.0, 11.0, 0.06))
    P("oak", B(-0.58, 0.58, -0.58, 0.58, 0.0, 0.7, 0.06))
    P("oak", B(-0.58, 0.58, -0.58, 0.58, 10.4, 11.0, 0.06))
    P("brass", B(-0.5, 0.5, -0.5, 0.5, 3.6, 3.78, 0.02))


def floor_tile(P):
    P("walnut", B(-2, 2, -2, 2, -0.14, -0.04, 0.0, 1))   # dark base shows through the gaps
    for i in range(8):
        x0 = -2 + i * 0.5
        joint = (-1.3, 0.4, -0.6, 1.1, -0.2, 0.9, -1.0, 0.2)[i]
        for y0, y1, k in ((-2, joint, 0), (joint, 2, 1)):
            mat = "walnut" if (i * 2 + k) % 5 == 0 else "oak"
            dz = ((i * 7 + k * 3) % 5 - 2) * 0.002
            P(mat, B(x0 + 0.01, x0 + 0.49, y0 + 0.01, y1 - 0.01, -0.1, dz, 0.02))


def ceiling_tile(P):
    P("ink", B(-2, 2, -2, 2, 0.0, 0.3, 0.0, 1))


def ceiling_beam(P):  # hangs from its origin (top centre) down 0.8 m, 8 m along X
    P("walnut", B(-4, 4, -0.3, 0.3, -0.8, 0.0, 0.06))
    for x in (-3.6, 3.6):
        P("brass", B(x - 0.15, x + 0.15, -0.33, 0.33, -0.85, 0.0, 0.03))


# ------------------------------------------------------------------ furniture
def shelf_unit(P):
    """Shop shelving 4 x 1.6 x 8.8 m. First shelf at 1.1 m (Docs/03 upper clock shelf)."""
    for x in (-1.9, 1.9):
        P("walnut", B(x - 0.1, x + 0.1, -0.8, 0.8, 0.0, 8.8, 0.04))
    P("teal", B(-1.8, 1.8, 0.65, 0.75, 0.15, 8.6, 0.01, 1))
    for z in (0.15, 1.1, 3.0, 4.9, 6.8):
        P("oak", B(-1.8, 1.8, -0.75, 0.65, z - 0.15, z, 0.03))
        P("brass", B(-1.8, 1.8, -0.8, -0.75, z - 0.12, z - 0.03, 0.01))
    P("walnut", B(-2.1, 2.1, -0.9, 0.85, 8.6, 8.85, 0.06))


def display_cabinet(P):
    """Glass display cabinet 2 x 1 x 3.45 m (the winding-key cabinet)."""
    P("walnut", B(-1.0, 1.0, -0.5, 0.5, 0.0, 1.0, 0.05))
    P("brass", B(-0.18, 0.18, -0.54, -0.5, 0.55, 0.85, 0.02))        # lock plate
    for x in (-0.94, 0.94):
        for y in (-0.44, 0.44):
            P("walnut", B(x - 0.06, x + 0.06, y - 0.06, y + 0.06, 1.0, 3.2, 0.02))
    P("walnut", B(-1.05, 1.05, -0.55, 0.55, 3.2, 3.45, 0.05))
    P("glass", B(-0.88, 0.88, -0.45, -0.43, 1.0, 3.2, 0.0, 1))
    P("glass", B(-0.88, 0.88, 0.43, 0.45, 1.0, 3.2, 0.0, 1))
    for x in (-0.95, 0.95):
        P("glass", B(x - 0.01, x + 0.01, -0.38, 0.38, 1.0, 3.2, 0.0, 1))
    P("berry", B(-0.35, 0.35, -0.25, 0.25, 1.0, 1.3, 0.05))           # velvet pedestal


def workbench(P):
    """Giant repair bench 8 x 2.4 x 3.6 m: the low concealed route runs UNDER it."""
    P("oak", B(-4, 4, -1.2, 1.2, 3.3, 3.6, 0.06))
    for x in (-3.6, 3.6):
        for y in (-0.85, 0.85):
            P("walnut", B(x - 0.18, x + 0.18, y - 0.18, y + 0.18, 0.0, 3.3, 0.05))
    for y in (-1.05, 1.05):
        P("walnut", B(-3.5, 3.5, y - 0.06, y + 0.06, 2.9, 3.3, 0.03))
    P("walnut", B(-3.5, 3.5, 0.79, 0.91, 0.5, 0.75, 0.03))           # back stretcher only
    P("brass", B(-3.9, -3.2, -1.45, -1.2, 2.95, 3.55, 0.04))          # vise
    P("brass", lambda bm: add_rod(bm, (-3.55, -1.45, 3.1), (-3.55, -1.9, 3.1), 0.05, segs=10))


def rug(P):
    P("berry", lambda bm: add_cylinder(bm, 4.0, 0.05, (0, 0, 0.025), segs=64, bevel=0.02))
    P("gold", lambda bm: add_cylinder(bm, 3.75, 0.012, (0, 0, 0.056), segs=64))
    P("berry", lambda bm: add_cylinder(bm, 3.5, 0.014, (0, 0, 0.058), segs=64))
    P("plum", lambda bm: add_cylinder(bm, 2.4, 0.012, (0, 0, 0.068), segs=64))
    P("berry", lambda bm: add_cylinder(bm, 2.2, 0.012, (0, 0, 0.072), segs=64))
    P("gold", lambda bm: add_cylinder(bm, 0.8, 0.016, (0, 0, 0.066), segs=40))


def fairy_lights(P):
    """8 m catenary string, origin at the left anchor; hangs up to 1 m low."""
    n, span, sag = 40, 8.0, 1.0
    pts = [(span * i / n, 0.0, -sag * (1 - (2 * i / n - 1) ** 2)) for i in range(n + 1)]
    P("ink", lambda bm: [add_rod(bm, a, b, 0.012, segs=6) for a, b in zip(pts, pts[1:])])
    for i in range(1, n, 2):
        x, y, z = pts[i]
        P("gold", lambda bm, x=x, z=z: add_cylinder(bm, 0.035, 0.06, (x, 0, z - 0.05), segs=10))
        P("fairy", lambda bm, x=x, z=z: add_ellipsoid(bm, (0.12, 0.12, 0.16), (x, 0, z - 0.15), 12, 8))


def gift_box(paper, ribbon, w, h):
    def build(P):
        P(paper, B(-w / 2 + 0.02, w / 2 - 0.02, -w / 2 + 0.02, w / 2 - 0.02, 0, h - 0.15, 0.05))
        P(paper, B(-w / 2, w / 2, -w / 2, w / 2, h - 0.2, h, 0.05))   # lid
        P(ribbon, B(-0.09, 0.09, -w / 2 - 0.012, w / 2 + 0.012, 0, h + 0.012, 0.02))
        P(ribbon, B(-w / 2 - 0.012, w / 2 + 0.012, -0.09, 0.09, 0, h + 0.012, 0.02))
        for yaw in (35, 215):  # bow loops
            P(ribbon, lambda bm, yaw=yaw: add_ring(bm, 0.2, 0.11, 0.05,
                                                     matrix=T(0, 0, h + 0.1) @ RZ(yaw) @ T(0.17, 0, 0) @ RX(90),
                                                     segs=20, tube_segs=6))
        P(ribbon, lambda bm: add_ellipsoid(bm, (0.14, 0.14, 0.1), (0, 0, h + 0.05), 12, 6))
    return build


def toy_block(P):
    s = 0.8
    P("cream", B(-s / 2, s / 2, -s / 2, s / 2, 0, s, 0.08, 3))
    faces = [("berry", (0, -s / 2 - 0.02, s / 2), (0.5, 0.04, 0.5)), ("teal", (0, s / 2 + 0.02, s / 2), (0.5, 0.04, 0.5)),
             ("gold", (-s / 2 - 0.02, 0, s / 2), (0.04, 0.5, 0.5)), ("plum", (s / 2 + 0.02, 0, s / 2), (0.04, 0.5, 0.5)),
             ("berry", (0, 0, s + 0.02), (0.5, 0.5, 0.04))]
    for mat, c, size in faces:
        P(mat, lambda bm, c=c, size=size: add_box(bm, size, c, bevel=0.015, segments=2))


def wall_clock(P):
    """Round wall clock, 2.4 m. Origin at the back centre on the wall; faces -Y."""
    P("walnut", lambda bm: add_cylinder_front(bm, 1.2, 0.3, (0, -0.15, 0), segs=64, bevel=0.06))
    P("cream", lambda bm: add_cylinder_front(bm, 1.04, 0.04, (0, -0.31, 0), segs=64))
    P("ink", lambda bm: [add_box(bm, (0.08 if h % 3 else 0.12, 0.03, 0.22 if h % 3 else 0.32),
                                 (0.85 * math.sin(math.radians(h * 30)), -0.34, 0.85 * math.cos(math.radians(h * 30))),
                                 bevel=0.01, segments=1, matrix=RY(h * 30)) for h in range(12)])
    P("brass", lambda bm: (add_box(bm, (0.07, 0.03, 0.75), (0.34 * math.sin(1.05), -0.37, 0.34 * math.cos(1.05)),
                                   bevel=0.01, segments=1, matrix=RY(60)),
                           add_box(bm, (0.1, 0.03, 0.5), (0.22 * math.sin(-0.9), -0.36, 0.22 * math.cos(-0.9)),
                                   bevel=0.01, segments=1, matrix=RY(-52)),
                           add_cylinder_front(bm, 0.08, 0.06, (0, -0.37, 0), segs=20)))


def grandfather_clock(P):
    """Giant grandfather clock (real 2.1 m x 4 = 8.4 m). Open glass door shows the
    pendulum (separate asset SM_Env_GrandfatherClock_Pendulum, pivot at Z 5.6;
    its bob swings at ~3 m — the Docs/03 pendulum brake height)."""
    P("walnut", B(-1.1, 1.1, -0.65, 0.65, 0.0, 1.6, 0.08))
    P("oak", B(-1.2, 1.2, -0.72, 0.72, 0.0, 0.25, 0.05))
    P("walnut", B(-0.85, -0.6, -0.5, 0.5, 1.6, 5.8, 0.04))           # waist sides
    P("walnut", B(0.6, 0.85, -0.5, 0.5, 1.6, 5.8, 0.04))
    P("ink", B(-0.6, 0.6, 0.35, 0.5, 1.6, 5.8, 0.0, 1))               # dark interior back
    P("walnut", B(-0.6, 0.6, -0.5, 0.5, 1.6, 2.1, 0.03))              # waist bottom / top rails
    P("walnut", B(-0.6, 0.6, -0.5, 0.5, 5.4, 5.8, 0.03))
    door = T(0.6, -0.5, 0) @ RZ(100)                                  # door swung open outward (-Y)
    P("walnut", lambda bm: [add_box(bm, s, c, bevel=0.02, segments=1, matrix=door) for s, c in (
        ((0.1, 0.08, 3.3), (-0.05, -0.04, 3.75)), ((0.1, 0.08, 3.3), (-1.15, -0.04, 3.75)),
        ((1.2, 0.08, 0.1), (-0.6, -0.04, 2.15)), ((1.2, 0.08, 0.1), (-0.6, -0.04, 5.35)))])
    P("glass", lambda bm: add_box(bm, (1.0, 0.02, 3.1), (-0.6, -0.04, 3.75), matrix=door))
    P("walnut", B(-1.05, 1.05, -0.62, 0.62, 5.8, 7.7, 0.06))          # hood
    P("brass", lambda bm: add_cylinder_front(bm, 0.75, 0.08, (0, -0.64, 6.75), segs=48, bevel=0.02))
    P("cream", lambda bm: add_cylinder_front(bm, 0.66, 0.04, (0, -0.69, 6.75), segs=48))
    P("ink", lambda bm: [add_box(bm, (0.05, 0.02, 0.14), (0.52 * math.sin(math.radians(h * 30)), -0.715,
                                                          6.75 + 0.52 * math.cos(math.radians(h * 30))),
                                 matrix=RY(h * 30)) for h in range(12)])
    P("brass", lambda bm: (add_box(bm, (0.05, 0.02, 0.45), (0.17, -0.73, 6.9), matrix=RY(30)),
                           add_box(bm, (0.07, 0.02, 0.3), (-0.1, -0.725, 6.82), matrix=RY(-55))))
    P("walnut", lambda bm: add_ellipsoid(bm, (2.2, 1.3, 0.9), (0, 0, 7.7), 32, 12))  # bonnet arch
    P("gold", lambda bm: [add_ellipsoid(bm, (0.22, 0.22, 0.26), (x, 0, z), 12, 6)
                          for x, z in ((-0.9, 7.9), (0.9, 7.9), (0, 8.27))])


def pendulum(P):
    """Swinging pendulum; origin = pivot (top). Hangs 2.6 m."""
    P("gold", lambda bm: add_rod(bm, (0, 0, 0), (0, 0, -2.3), 0.035, segs=10))
    P("gold", lambda bm: add_cylinder_front(bm, 0.36, 0.08, (0, 0, -2.6), segs=40, bevel=0.02))
    P("brass", lambda bm: add_ring(bm, 0.36, 0.36, 0.03, matrix=T(0, -0.045, -2.6) @ RX(90), segs=40, tube_segs=6))


def cog(P):
    """Giant brass cog lying flat (bench dressing / platform), 1.6 m."""
    P("brass", lambda bm: add_cylinder(bm, 0.68, 0.25, (0, 0, 0.125), segs=40, bevel=0.02))
    P("brass", lambda bm: [add_box(bm, (0.2, 0.22, 0.25), (0.75 * math.cos(a), 0.75 * math.sin(a), 0.125),
                                   bevel=0.02, segments=1, matrix=RZ(math.degrees(a)))
                           for a in (2 * math.pi * i / 16 for i in range(16))])
    P("walnut", lambda bm: add_cylinder(bm, 0.2, 0.27, (0, 0, 0.135), segs=24))


# ------------------------------------------------------------------ build all
asset("SM_Env_Wall_A", "Architecture", wall)
asset("SM_Env_Wall_Window_A", "Architecture", wall_window)
asset("SM_Env_Wall_Doorway_A", "Architecture", wall_doorway)
asset("SM_Env_Pillar_A", "Architecture", pillar)
asset("SM_Env_Floor_Planks_A", "Architecture", floor_tile, on_floor=False)
asset("SM_Env_Ceiling_A", "Architecture", ceiling_tile)
asset("SM_Env_CeilingBeam_A", "Architecture", ceiling_beam, on_floor=False)
asset("SM_Env_ShelfUnit_A", "Furniture", shelf_unit)
asset("SM_Env_DisplayCabinet_A", "Furniture", display_cabinet)
asset("SM_Env_Workbench_A", "Furniture", workbench)
asset("SM_Env_GrandfatherClock_A", "Furniture", grandfather_clock)
asset("SM_Env_GrandfatherClock_Pendulum", "Furniture", pendulum, on_floor=False)
asset("SM_Env_WallClock_A", "Furniture", wall_clock, on_floor=False)
asset("SM_Env_Rug_Round_A", "Dressing", rug)
asset("SM_Env_FairyLights_8m", "Dressing", fairy_lights, on_floor=False)
asset("SM_Env_GiftBox_A", "Dressing", gift_box("plum", "gold", 1.4, 1.4))
asset("SM_Env_GiftBox_B", "Dressing", gift_box("teal", "berry", 1.0, 0.8))
asset("SM_Env_ToyBlock_A", "Dressing", toy_block)
asset("SM_Env_Cog_A", "Dressing", cog)

print("[EnvKit] " + ", ".join(f"{n}:{'PASS' if ok else 'FAIL'}" for n, ok in results))
