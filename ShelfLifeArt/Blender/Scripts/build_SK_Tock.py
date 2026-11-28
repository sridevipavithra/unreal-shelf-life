"""
SK_Tock — Tock, the clockwork robot toy (art direction v0.3, Docs/02). ~0.85 m.
Glossy white shell with blue trim, dark visor face with glowing cyan eyes and
smile, blue headphones, a big clock in his belly (magenta rim, red hands), dark
jointed arms with white gloves, chain spool on the left forearm. No legs: he
WOBBLES on a rounded blue base. His damaged balance spring pokes out of the back
of the base — why he's slow and unsteady.

Sockets: Chain_Origin (spool), Brace_Point (right hand), Disguise_Shell.
Clips: A_Tock_Idle, A_Tock_Shuffle (the wobble-walk), A_Tock_CarriedAim, A_Tock_Ride.
"""

import math
import sys
from pathlib import Path

from mathutils import Vector

sys.path.insert(0, str(Path(__file__).resolve().parent))

from shelflife_character import Character, align_z_to  # noqa: E402
from shelflife_kit import (  # noqa: E402
    RX, RY, T, add_box, add_cylinder, add_cylinder_front, add_ellipsoid, add_ring, add_rod,
    new_bm, root_from_argv,
)

ROOT = root_from_argv(__file__)
ch = Character("SK_Tock", "Characters/Tock", ROOT)

# ---------------------------------------------------------------- skeleton (no legs)
ch.bone("root", (0, 0, 0), (0, 0, 0.08))
ch.bone("pelvis", (0, 0, 0.10), (0, 0, 0.20), "root")          # wobble pivot near the base
ch.bone("spine_01", (0, 0, 0.20), (0, 0, 0.34), "pelvis")
ch.bone("spine_02", (0, 0, 0.34), (0, 0, 0.46), "spine_01")
ch.bone("neck_01", (0, 0, 0.46), (0, 0, 0.50), "spine_02")
ch.bone("head", (0, 0, 0.50), (0, 0, 0.80), "neck_01")
ch.bone("clavicle_l", (0.05, 0, 0.40), (0.165, 0, 0.40), "spine_02")          # short stubby arms (v0.4)
ch.bone("upperarm_l", (0.165, 0, 0.40), (0.205, -0.01, 0.36), "clavicle_l")
ch.bone("lowerarm_l", (0.205, -0.01, 0.36), (0.24, -0.02, 0.325), "upperarm_l")
ch.bone("hand_l", (0.24, -0.02, 0.325), (0.265, -0.03, 0.30), "lowerarm_l")
ch.mirror_bones(["clavicle_l", "upperarm_l", "lowerarm_l", "hand_l"])


def P(bone, mat, fn):
    bm = new_bm()
    fn(bm)
    ch.part(bone, bm, mat)


def rod_along(bm, bone, r0, r1=None, pad=0.0):
    h, t = ch.bone_dir(bone)
    d = (t - h).normalized()
    add_rod(bm, h - d * pad, t + d * pad, r0, radius_end=r1, segs=14)


def cuff(bm, bone, r, tube, frac=0.0):
    h, t = ch.bone_dir(bone)
    add_ring(bm, r, r, tube, matrix=T(*(h + (t - h) * frac)) @ align_z_to(t - h), segs=20, tube_segs=6)


# ------------------------------------------------------------------- base + body
P("pelvis", "robotblue", lambda bm: add_ellipsoid(bm, (0.30, 0.28, 0.22), (0, 0, 0.11), 32, 16))  # rounded wobble base
P("pelvis", "robotblue", lambda bm: add_ring(bm, 0.152, 0.142, 0.018, matrix=T(0, 0, 0.2), segs=40, tube_segs=8))
# damaged balance spring poking out of the back of the base
pts = [(0.03 * math.cos(2 * math.pi * 3.5 * i / 42), 0.13 + 0.09 * i / 42, 0.1 + 0.03 * math.sin(2 * math.pi * 3.5 * i / 42))
       for i in range(43)]
P("pelvis", "brass", lambda bm: [add_rod(bm, a, b, 0.006, segs=6) for a, b in zip(pts, pts[1:])])

P("spine_01", "robotwhite", lambda bm: add_ellipsoid(bm, (0.34, 0.30, 0.32), (0, 0, 0.33), 40, 20))
# Belly clock: face plate set into the shell, magenta rim, blue ticks, red hands
P("spine_01", "visor", lambda bm: add_cylinder_front(bm, 0.115, 0.06, (0, -0.13, 0.32), segs=48, bevel=0.006))
P("spine_01", "clockrim", lambda bm: add_ring(bm, 0.115, 0.115, 0.018, matrix=T(0, -0.155, 0.32) @ RX(90), segs=48, tube_segs=10))
P("spine_01", "robotblue", lambda bm: [add_box(bm, (0.016, 0.008, 0.04), (0.085 * math.sin(a), -0.162, 0.32 + 0.085 * math.cos(a)),
                                               bevel=0.003, segments=1, matrix=RY(math.degrees(a)))
                                       for a in (0, math.pi / 2, math.pi, 3 * math.pi / 2)])
P("spine_01", "toyred", lambda bm: (add_box(bm, (0.012, 0.008, 0.085), (0, -0.166, 0.36), bevel=0.003, segments=1),
                                    add_box(bm, (0.014, 0.008, 0.06), (0.024, -0.166, 0.305), bevel=0.003, segments=1, matrix=RY(120)),
                                    add_cylinder_front(bm, 0.014, 0.012, (0, -0.168, 0.32), segs=16)))

# ------------------------------------------------------------------- head
P("neck_01", "visor", lambda bm: add_cylinder(bm, 0.06, 0.06, (0, 0, 0.485), segs=20))
P("head", "robotwhite", lambda bm: add_ellipsoid(bm, (0.36, 0.30, 0.28), (0, 0, 0.64), 40, 20))
P("head", "visor", lambda bm: add_ellipsoid(bm, (0.30, 0.12, 0.2), (0, -0.105, 0.635), 32, 16))
# Face: painted glowing cyan eyes + mouth on the visor (painted_face.py, "glow" style) - blinks, talks, reacts.
# headphones
for sx in (1, -1):
    P("head", "robotblue", lambda bm, sx=sx: add_cylinder(bm, 0.065, 0.05, segs=28, bevel=0.008,
                                                          matrix=T(sx * 0.19, 0, 0.64) @ RY(90)))
    P("head", "robotwhite", lambda bm, sx=sx: add_cylinder(bm, 0.04, 0.02, segs=20,
                                                           matrix=T(sx * 0.218, 0, 0.64) @ RY(90)))
P("head", "robotblue", lambda bm: add_ring(bm, 0.19, 0.19, 0.018, matrix=T(0, 0, 0.64) @ RX(90),
                                           arc=(0.0, math.pi), segs=32, tube_segs=8))

# ------------------------------------------------------------------- arms (short, segmented, claw grippers)
for s_, sx in (("l", 1), ("r", -1)):
    h, t = ch.bone_dir(f"clavicle_{s_}")
    P(f"clavicle_{s_}", "robotblue", lambda bm, t=t: add_ellipsoid(bm, (0.08, 0.08, 0.08), tuple(t), 18, 9))  # shoulder ball
    P(f"upperarm_{s_}", "robotwhite", lambda bm, s_=s_: rod_along(bm, f"upperarm_{s_}", 0.03, 0.028, pad=0.004))
    P(f"upperarm_{s_}", "robotblue", lambda bm, s_=s_: cuff(bm, f"upperarm_{s_}", 0.031, 0.009, frac=1.0))   # elbow ring
    P(f"lowerarm_{s_}", "robotwhite", lambda bm, s_=s_: rod_along(bm, f"lowerarm_{s_}", 0.028, 0.03, pad=0.004))
    P(f"lowerarm_{s_}", "robotblue", lambda bm, s_=s_: cuff(bm, f"lowerarm_{s_}", 0.034, 0.01, frac=0.95))   # wrist ring
    h, t = ch.bone_dir(f"hand_{s_}")
    d = (t - h).normalized()

    def claw(bm, h=h, t=t, d=d, sx=sx):
        palm = h + d * 0.012
        add_ellipsoid(bm, (0.05, 0.045, 0.04), tuple(palm), 14, 7)
        for side in (1, -1):  # two pincer fingers that curl toward each other
            base = palm + d * 0.012
            tip = base + d * 0.035
            off = (0, side * 0.016, 0)
            add_rod(bm, tuple(base + Vector(off)), tuple(tip + Vector((0, side * 0.006, 0))),
                    0.011, radius_end=0.008, segs=10)
    P(f"hand_{s_}", "robotwhite", claw)

# Chain spool on the left forearm (the chain itself is an Unreal spline)
h, t = ch.bone_dir("lowerarm_l")
c = (h + t) / 2
P("lowerarm_l", "brass", lambda bm: (add_cylinder(bm, 0.03, 0.04, segs=24, matrix=T(c.x + 0.035, c.y, c.z) @ RY(90)),
                                     add_ring(bm, 0.035, 0.035, 0.006, matrix=T(c.x + 0.015, c.y, c.z) @ RY(90), segs=24, tube_segs=6),
                                     add_ring(bm, 0.035, 0.035, 0.006, matrix=T(c.x + 0.055, c.y, c.z) @ RY(90), segs=24, tube_segs=6),
                                     add_ring(bm, 0.012, 0.012, 0.004, matrix=T(c.x + 0.035, c.y - 0.04, c.z), segs=12, tube_segs=6)))

# ---------------------------------------------------------------- sockets
ch.socket("Chain_Origin", "lowerarm_l", (c.x + 0.035, c.y - 0.04, c.z))
ch.socket("Brace_Point", "hand_r", (-0.275, -0.035, 0.295))
ch.socket("Disguise_Shell", "root", (0, 0, 0))

ch.build()

import painted_face  # noqa: E402
face_png = Path(ROOT) / "Textures" / "Characters" / "T_Tock_Face.png"
face_png.parent.mkdir(parents=True, exist_ok=True)
painted_face.apply(ch, face_png, face_key="visor", patch=(0.0, 54.6, 21.0, 15.75), height_m=0.848, style="glow")

# A_Tock_Idle: gentle bob, curious head tilts, arms floating (2 s loop)
ch.action("A_Tock_Idle", 61, {
    1: {"loc:pelvis": (0, 0, 0), "head": [("Y", 0)], "upperarm_l": [("Y", 0)], "upperarm_r": [("Y", 0)]},
    16: {"loc:pelvis": (0, 0, 0.008), "head": [("Y", 6), ("X", -3)], "upperarm_l": [("Y", -8)], "upperarm_r": [("Y", 8)]},
    31: {"loc:pelvis": (0, 0, 0), "head": [("Y", 0)], "upperarm_l": [("Y", 0)], "upperarm_r": [("Y", 0)]},
    46: {"loc:pelvis": (0, 0, 0.008), "head": [("Y", -6), ("X", -3)], "upperarm_l": [("Y", -8)], "upperarm_r": [("Y", 8)]},
    61: {"loc:pelvis": (0, 0, 0), "head": [("Y", 0)], "upperarm_l": [("Y", 0)], "upperarm_r": [("Y", 0)]},
})

# A_Tock_Shuffle: the wobble-walk — rock onto one side, tip forward, little hop,
# rock to the other side. Uneven (right side rocks further: the damaged spring).
# 1.6 s cycle, ~2x slower than Pip's walk.
ch.action("A_Tock_Shuffle", 49, {
    1: {"pelvis": [("Y", 0), ("X", 0)], "loc:pelvis": (0, 0, 0), "head": [("Y", 0)],
        "upperarm_l": [("Y", -10)], "upperarm_r": [("Y", 10)]},
    9: {"pelvis": [("Y", 9), ("X", -7)], "loc:pelvis": (0, 0, 0.012), "head": [("Y", -6)],
        "upperarm_l": [("Y", -30)], "upperarm_r": [("Y", 5)]},
    17: {"pelvis": [("Y", 4), ("X", -3)], "loc:pelvis": (0, 0, 0), "head": [("Y", -2)],
         "upperarm_l": [("Y", -15)], "upperarm_r": [("Y", 10)]},
    25: {"pelvis": [("Y", 0), ("X", 0)], "loc:pelvis": (0, 0, 0), "head": [("Y", 0)],
         "upperarm_l": [("Y", -10)], "upperarm_r": [("Y", 10)]},
    35: {"pelvis": [("Y", -14), ("X", -8)], "loc:pelvis": (0, 0, 0.016), "head": [("Y", 9)],
         "upperarm_l": [("Y", -5)], "upperarm_r": [("Y", 35)]},
    43: {"pelvis": [("Y", -5), ("X", -3)], "loc:pelvis": (0, 0, 0), "head": [("Y", 3)],
         "upperarm_l": [("Y", -10)], "upperarm_r": [("Y", 15)]},
    49: {"pelvis": [("Y", 0), ("X", 0)], "loc:pelvis": (0, 0, 0), "head": [("Y", 0)],
         "upperarm_l": [("Y", -10)], "upperarm_r": [("Y", 10)]},
})

# A_Tock_CarriedAim: tucked, spool arm aimed forward, right hand bracing on Pip
AIM = {"pelvis": [("X", 8)], "head": [("X", 6)], "upperarm_r": [("X", -40), ("Y", 15)], "lowerarm_r": [("X", -40)]}
ch.action("A_Tock_CarriedAim", 31, {
    1: {**AIM, "upperarm_l": [("X", -80), ("Y", 25)], "lowerarm_l": [("X", -10)]},
    16: {**AIM, "upperarm_l": [("X", -83), ("Y", 23)], "lowerarm_l": [("X", -7)], "head": [("X", 4)]},
    31: {**AIM, "upperarm_l": [("X", -80), ("Y", 25)], "lowerarm_l": [("X", -10)]},
})

# A_Tock_Ride: sitting on Pip's back, both hands holding on, bobbing with Pip's trot (17-frame cycle)
def ride(bob, sway):
    return {"pelvis": [("X", -6), ("Y", sway)], "spine_01": [("X", 10 + bob)], "head": [("X", -8 - bob), ("Y", -sway * .6)],
            "upperarm_l": [("X", -70), ("Y", 10)], "upperarm_r": [("X", -70), ("Y", -10)],
            "lowerarm_l": [("X", -30)], "lowerarm_r": [("X", -30)], "loc:pelvis": (0, 0, bob * 0.002)}


ch.action("A_Tock_Ride", 17, {1: ride(0, 3), 5: ride(4, 0), 9: ride(0, -3), 13: ride(4, 0), 17: ride(0, 3)})

# Talking: head bobs and tilts, little arm gestures, a wobble of the base
ch.action("A_Tock_Talk", 31, {
    1: {"pelvis": [("Y", 0)], "head": [("X", 0), ("Y", 0)], "upperarm_l": [("Y", 0)], "upperarm_r": [("Y", 0)], "loc:pelvis": (0, 0, 0)},
    8: {"pelvis": [("Y", 3)], "head": [("X", -6), ("Y", 5)], "upperarm_l": [("Y", -25)], "upperarm_r": [("Y", 10)], "loc:pelvis": (0, 0, 0.006)},
    16: {"pelvis": [("Y", 0)], "head": [("X", 3), ("Y", -2)], "upperarm_l": [("Y", -10)], "upperarm_r": [("Y", 25)], "loc:pelvis": (0, 0, 0)},
    23: {"pelvis": [("Y", -3)], "head": [("X", -5), ("Y", -5)], "upperarm_l": [("Y", -28)], "upperarm_r": [("Y", 8)], "loc:pelvis": (0, 0, 0.006)},
    31: {"pelvis": [("Y", 0)], "head": [("X", 0), ("Y", 0)], "upperarm_l": [("Y", 0)], "upperarm_r": [("Y", 0)], "loc:pelvis": (0, 0, 0)},
})
# Happy: bounce up with both arms raised, head tilt
ch.action("A_Tock_React_Happy", 25, {
    1: {"loc:pelvis": (0, 0, 0), "upperarm_l": [("Y", 0)], "upperarm_r": [("Y", 0)], "head": [("Y", 0)]},
    6: {"loc:pelvis": (0, 0, -0.012), "upperarm_l": [("Y", -10)], "upperarm_r": [("Y", 10)], "head": [("Y", 4)]},
    12: {"loc:pelvis": (0, 0, 0.05), "upperarm_l": [("Y", -80)], "upperarm_r": [("Y", 80)], "head": [("Y", -8)]},
    18: {"loc:pelvis": (0, 0, -0.008), "upperarm_l": [("Y", -45)], "upperarm_r": [("Y", 45)], "head": [("Y", 6)]},
    25: {"loc:pelvis": (0, 0, 0), "upperarm_l": [("Y", 0)], "upperarm_r": [("Y", 0)], "head": [("Y", 0)]},
}, loop=False)
# Surprised: rocks back on his base, arms flung out
ch.action("A_Tock_React_Surprised", 21, {
    1: {"pelvis": [("X", 0)], "head": [("X", 0)], "upperarm_l": [("Y", 0)], "upperarm_r": [("Y", 0)]},
    4: {"pelvis": [("X", -14)], "head": [("X", -8)], "upperarm_l": [("Y", -60)], "upperarm_r": [("Y", 60)]},
    12: {"pelvis": [("X", -8)], "head": [("X", -4)], "upperarm_l": [("Y", -45)], "upperarm_r": [("Y", 45)]},
    21: {"pelvis": [("X", 0)], "head": [("X", 0)], "upperarm_l": [("Y", 0)], "upperarm_r": [("Y", 0)]},
}, loop=False)

# Hop on (0.5 s): crouch on his base, arms swing back, spring with arms up, tuck, and settle into the ride pose.
ch.action("A_Tock_HopOn", 16, {
    1: {"loc:pelvis": (0, 0, 0), "pelvis": [("X", 0), ("Y", 0)], "spine_01": [("X", 0)], "head": [("X", 0), ("Y", 0)],
        "upperarm_l": [("X", 0), ("Y", 0)], "upperarm_r": [("X", 0), ("Y", 0)], "lowerarm_l": [("X", 0)], "lowerarm_r": [("X", 0)]},
    5: {"loc:pelvis": (0, 0, -0.025), "pelvis": [("X", 10), ("Y", 0)], "spine_01": [("X", 6)], "head": [("X", 8), ("Y", 0)],
        "upperarm_l": [("X", 35), ("Y", -10)], "upperarm_r": [("X", 35), ("Y", 10)], "lowerarm_l": [("X", 0)], "lowerarm_r": [("X", 0)]},
    9: {"loc:pelvis": (0, 0, 0.015), "pelvis": [("X", -6), ("Y", 0)], "spine_01": [("X", -4)], "head": [("X", -10), ("Y", 0)],
        "upperarm_l": [("X", 0), ("Y", -80)], "upperarm_r": [("X", 0), ("Y", 80)], "lowerarm_l": [("X", 0)], "lowerarm_r": [("X", 0)]},
    13: {"loc:pelvis": (0, 0, 0.004), "pelvis": [("X", -10), ("Y", 0)], "spine_01": [("X", 14)], "head": [("X", -6), ("Y", 0)],
         "upperarm_l": [("X", -75), ("Y", 15)], "upperarm_r": [("X", -75), ("Y", -15)], "lowerarm_l": [("X", -35)], "lowerarm_r": [("X", -35)]},
    16: ride(0, 3),
}, loop=False)
# Hop off (0.45 s): lean out from the cap, jump with arms flung up, land in a little crouch, stand.
ch.action("A_Tock_HopOff", 14, {
    1: ride(0, 0),
    4: {"loc:pelvis": (0, 0, 0), "pelvis": [("X", 14), ("Y", 0)], "spine_01": [("X", 12)], "head": [("X", 4), ("Y", 0)],
        "upperarm_l": [("X", -20), ("Y", -55)], "upperarm_r": [("X", -20), ("Y", 55)], "lowerarm_l": [("X", -10)], "lowerarm_r": [("X", -10)]},
    8: {"loc:pelvis": (0, 0, 0.012), "pelvis": [("X", -4), ("Y", 0)], "spine_01": [("X", -6)], "head": [("X", -10), ("Y", 0)],
        "upperarm_l": [("X", 0), ("Y", -85)], "upperarm_r": [("X", 0), ("Y", 85)], "lowerarm_l": [("X", 0)], "lowerarm_r": [("X", 0)]},
    11: {"loc:pelvis": (0, 0, -0.022), "pelvis": [("X", 8), ("Y", 0)], "spine_01": [("X", 6)], "head": [("X", 6), ("Y", 0)],
         "upperarm_l": [("X", 0), ("Y", -40)], "upperarm_r": [("X", 0), ("Y", 40)], "lowerarm_l": [("X", 0)], "lowerarm_r": [("X", 0)]},
    14: {"loc:pelvis": (0, 0, 0), "pelvis": [("X", 0), ("Y", 0)], "spine_01": [("X", 0)], "head": [("X", 0), ("Y", 0)],
         "upperarm_l": [("X", 0), ("Y", 0)], "upperarm_r": [("X", 0), ("Y", 0)], "lowerarm_l": [("X", 0)], "lowerarm_r": [("X", 0)]},
}, loop=False)

ch.finish(height=0.85)
