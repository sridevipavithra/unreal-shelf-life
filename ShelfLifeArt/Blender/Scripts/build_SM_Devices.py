"""
Shelf Life — Watchwork devices and puzzle pieces for the Clock Gallery (Docs/03, 04).
Enchanted shop hardware, not humanoid guards: brass, porcelain, painted wood and
a small magical indicator each. World scale (4x). Front = -Y.

Moving parts are separate meshes whose ORIGIN IS THE PIVOT, so Unreal can swing
or turn them (AShelfLifeSwingingProp / gameplay code):
  SM_Device_Lensling_Head  pivot at the swivel knuckle (sweeps yaw)
  SM_Device_Crank_Dial     pivot at the dial centre (turns about Z)
"""

import math
import sys
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parent))

from shelflife_kit import (  # noqa: E402
    Asset, RX, RY, RZ, T, add_box, add_cylinder, add_cylinder_front, add_ellipsoid, add_lathe,
    add_ring, add_rod, add_star, new_bm, root_from_argv,
)

ROOT = root_from_argv(__file__)
results = []


def asset(name, build, folder="Props/Watchwork", **finish):
    a = Asset(name, folder, ROOT)
    parts = {}

    def P(mat, fn):
        fn(parts.setdefault(mat, new_bm()))
    build(P)
    for mat, bm in parts.items():
        a.part(f"{name.split('_', 1)[1]}_{mat}", bm, mat)
    results.append((name, a.finish(**finish)))


def B(x0, x1, y0, y1, z0, z1, bevel=0.02, seg=2):
    return lambda bm: add_box(bm, (x1 - x0, y1 - y0, z1 - z0), ((x0 + x1) / 2, (y0 + y1) / 2, (z0 + z1) / 2),
                              bevel=bevel, segments=seg)


LENS_ARM = 0.7  # mount knuckle distance from the wall (head pivot = (0, -LENS_ARM, 0) in mount space)


def lensling_mount(P):
    """Wall bracket; origin = back centre on the wall. Head attaches at (0, -0.7, 0)."""
    P("brass", lambda bm: add_cylinder_front(bm, 0.3, 0.08, (0, -0.04, 0), segs=32, bevel=0.02))
    P("walnut", lambda bm: add_cylinder_front(bm, 0.2, 0.06, (0, -0.1, 0), segs=24, bevel=0.015))
    P("brass", lambda bm: add_rod(bm, (0, -0.1, 0), (0, -LENS_ARM + 0.08, 0), 0.06, segs=16))
    P("brass", lambda bm: add_ellipsoid(bm, (0.2, 0.2, 0.2), (0, -LENS_ARM, 0), 16, 8))


def lensling_head(P):
    """Porcelain camera 'eye' on a swivel. Origin = pivot; looks along -Y."""
    P("cream", lambda bm: add_ellipsoid(bm, (0.55, 0.85, 0.5), (0, -0.42, 0.05), 32, 16))
    P("brass", lambda bm: add_ring(bm, 0.27, 0.25, 0.03, matrix=T(0, -0.42, 0.05) @ RX(90), segs=40, tube_segs=8))
    P("brass", lambda bm: add_cylinder_front(bm, 0.2, 0.14, (0, -0.84, 0.05), segs=40, bevel=0.02))   # lens barrel
    P("ink", lambda bm: add_cylinder_front(bm, 0.16, 0.04, (0, -0.92, 0.05), segs=40))
    P("berry", lambda bm: add_ring(bm, 0.11, 0.11, 0.025, matrix=T(0, -0.93, 0.05) @ RX(90), segs=32, tube_segs=8))  # iris
    P("mint", lambda bm: add_ellipsoid(bm, (0.08, 0.04, 0.08), (0, -0.94, 0.05), 16, 8))             # pupil glow
    P("brass", lambda bm: add_box(bm, (0.46, 0.3, 0.05), (0, -0.82, 0.28), bevel=0.02, segments=2, matrix=RX(-12)))  # eyelid hood
    P("brass", lambda bm: add_ellipsoid(bm, (0.16, 0.16, 0.16), (0, 0, 0), 12, 6))                   # swivel


def crank_base(P):
    """Floor pedestal for the clock-face crank, 1.0 m. Dial sits on top (pivot at Z 1.0)."""
    P("walnut", lambda bm: add_lathe(bm, [(0, 0), (0.42, 0), (0.42, 0.08), (0.3, 0.14), (0.24, 0.85), (0.34, 0.92),
                                          (0.36, 1.0), (0, 1.0)], segs=8, matrix=RZ(22.5)))
    P("brass", lambda bm: add_ring(bm, 0.255, 0.255, 0.025, matrix=T(0, 0, 0.5) @ RZ(22.5), segs=8, tube_segs=6))


def crank_dial(P):
    """Turnable clock face (pivot = centre, at the pedestal top). Red painted hand
    points to +Y-front (-Y) at rest; a crank handle on the rim."""
    P("brass", lambda bm: add_cylinder(bm, 0.36, 0.06, (0, 0, 0.03), segs=48, bevel=0.015))
    P("cream", lambda bm: add_cylinder(bm, 0.31, 0.02, (0, 0, 0.065), segs=48))
    P("ink", lambda bm: [add_box(bm, (0.025, 0.06 if h % 3 else 0.09, 0.012),
                                 (0.25 * math.sin(math.radians(h * 30)), -0.25 * math.cos(math.radians(h * 30)), 0.078),
                                 matrix=RZ(-h * 30)) for h in range(12)])
    P("toyred", lambda bm: (add_box(bm, (0.04, 0.24, 0.015), (0, -0.12, 0.085), bevel=0.005, segments=1),
                            add_lathe(bm, [(0, 0), (0.05, 0), (0, 0.001)], segs=3, matrix=T(0, -0.26, 0.085) @ RX(90))))
    P("gold", lambda bm: add_cylinder(bm, 0.04, 0.03, (0, 0, 0.09), segs=16))
    P("brass", lambda bm: add_rod(bm, (0.33, 0, 0.06), (0.33, 0, 0.3), 0.025, segs=10))   # crank handle
    P("berry", lambda bm: add_ellipsoid(bm, (0.08, 0.08, 0.12), (0.33, 0, 0.34), 12, 6))


def loading_shutter(P):
    """Roller shutter filling the 3.2 x 8 m doorway; origin bottom centre."""
    for i in range(16):
        z = 0.25 + i * 0.47
        P("ink" if i % 2 else "teal", B(-1.6, 1.6, -0.08, 0.08, z - 0.22, z + 0.22, 0.04))
    P("brass", B(-1.62, 1.62, -0.12, 0.12, 0, 0.18, 0.03))            # bottom bar
    P("walnut", B(-1.75, 1.75, -0.35, 0.25, 7.6, 8.3, 0.06))         # roller housing
    P("brass", lambda bm: [add_cylinder_front(bm, 0.08, 0.05, (x, -0.14, 0.1), segs=16) for x in (-1.2, 1.2)])


def shutter_handle(P):
    """Release handle post, 1.2 m. Both players pull one at the same time."""
    P("brass", lambda bm: add_cylinder(bm, 0.25, 0.08, (0, 0, 0.04), segs=24, bevel=0.015))
    P("walnut", lambda bm: add_cylinder(bm, 0.08, 1.0, (0, 0, 0.55), segs=16))
    P("brass", lambda bm: add_ring(bm, 0.09, 0.09, 0.02, matrix=T(0, 0, 0.9), segs=16, tube_segs=6))
    P("brass", lambda bm: add_rod(bm, (0, 0, 1.0), (0, -0.4, 1.15), 0.035, segs=10))   # lever arm
    P("berry", lambda bm: add_ellipsoid(bm, (0.16, 0.2, 0.16), (0, -0.46, 1.17), 14, 7))  # grip


def winding_key(P):
    """The shared winding key (objective), upright, 0.6 m. Gold with a mint gem."""
    P("gold", lambda bm: add_rod(bm, (0, 0, 0.0), (0, 0, 0.32), 0.035, segs=14))
    P("gold", lambda bm: add_box(bm, (0.1, 0.05, 0.06), (0.03, 0, 0.04), bevel=0.01, segments=1))   # bit
    P("gold", lambda bm: add_cylinder(bm, 0.06, 0.04, (0, 0, 0.33), segs=16))
    for sx in (-1, 1):
        P("gold", lambda bm, sx=sx: add_ring(bm, 0.11, 0.09, 0.03, matrix=T(sx * 0.11, 0, 0.45) @ RX(90),
                                             segs=28, tube_segs=8))
    P("mint", lambda bm: add_ellipsoid(bm, (0.07, 0.05, 0.07), (0, -0.01, 0.44), 14, 7))


def cabinet_alarm(P):
    """Alarm bell on the key cabinet: brass bell with a berry warning light."""
    P("brass", lambda bm: add_lathe(bm, [(0, 0), (0.18, 0), (0.17, 0.05), (0.12, 0.18), (0.06, 0.26), (0, 0.27)], segs=28))
    P("berry", lambda bm: add_ellipsoid(bm, (0.1, 0.1, 0.1), (0, 0, 0.3), 12, 6))
    P("brass", lambda bm: add_ring(bm, 0.05, 0.05, 0.012, matrix=T(0, 0, 0.36) @ RX(90), segs=12, tube_segs=6))


def tremor_mat(P):
    """Vibration-sensing mat, 1.4 m, with a brass indicator that ticks faster."""
    P("ink", B(-0.7, 0.7, -0.7, 0.7, 0, 0.05, 0.02))
    for i in range(5):
        x = -0.5 + i * 0.25
        P("brass", B(x - 0.02, x + 0.02, -0.6, 0.6, 0.05, 0.065, 0.005, 1))
    P("brass", lambda bm: add_cylinder(bm, 0.14, 0.12, (0.55, 0.55, 0.11), segs=20, bevel=0.01))
    P("cream", lambda bm: add_cylinder(bm, 0.11, 0.02, (0.55, 0.55, 0.18), segs=20))
    P("toyred", lambda bm: add_box(bm, (0.015, 0.09, 0.01), (0.55, 0.51, 0.195)))


asset("SM_Device_Lensling_Mount", lensling_mount, on_floor=False)
asset("SM_Device_Lensling_Head", lensling_head, on_floor=False)
asset("SM_Device_Crank_Base", crank_base)
asset("SM_Device_Crank_Dial", crank_dial)
asset("SM_Device_LoadingShutter", loading_shutter)
asset("SM_Device_ShutterHandle", shutter_handle)
asset("SM_Item_WindingKey", winding_key)
asset("SM_Device_CabinetAlarm", cabinet_alarm)
asset("SM_Device_TremorMat", tremor_mat)

print("[Devices] " + ", ".join(f"{n}:{'PASS' if ok else 'FAIL'}" for n, ok in results))
