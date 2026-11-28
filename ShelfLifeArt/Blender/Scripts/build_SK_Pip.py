"""
SK_Pip — Pip, the wind-up toy mushroom (v0.9; the v0.8 fox lives in archive/SK_PipFox_v08.py). ~0.72 m tall.

Classic toadstool: tomato-red dome cap with pure white spots, cream gills underneath, a pale cream bean
body with the face on it (round glossy eyes with big warm irises and sparkles, small open smile), short
stubby arms and legs, round feet. Toy identity: brass winding key on the back with the enchanted-mint gem.

Same bone NAMES as SK_Pip (mannequin-named biped + ear/tail bones) so retargeted locomotion, IK_Pip and the
game code keep working if this replaces the fox. The cap rides on `head`; Tock would sit on top of the cap
(Carry_Tock socket on the crown).

  blender --background --factory-startup --python build_SK_Pip.py -- <ShelfLifeArt>
"""

import math
import sys
from pathlib import Path

from mathutils import Vector

sys.path.insert(0, str(Path(__file__).resolve().parent))

from shelflife_character import Character, align_z_to, biped, walk_keys  # noqa: E402
from shelflife_kit import (  # noqa: E402
    RX, RY, T, add_ellipsoid, add_lathe, add_ring, add_rod, new_bm, root_from_argv,
)

ROOT = root_from_argv(__file__)
ch = Character("SK_Pip", "Characters/Pip", ROOT)
ch.sharp_angle = 180   # soft toy: smooth shading everywhere, no hard creases

# ---------------------------------------------------------------- skeleton (front = -Y), metres
biped(ch, hip_z=0.12, chest_z=0.33, neck_z=0.4, head_top=0.72,
      shoulder_x=0.105, shoulder_z=0.3, elbow=(0.155, 0.0, 0.255), wrist=(0.175, -0.01, 0.21),
      hand_end=(0.182, -0.016, 0.175), hip_x=0.055, knee_z=0.075, ankle_z=0.03, toe_y=-0.065)
ch.bone("ear_l", (0.12, 0.0, 0.5), (0.24, 0.0, 0.5), "head")      # cap-brim wobble helpers (no mesh of their own)
ch.bone("ear_r", (-0.12, 0.0, 0.5), (-0.24, 0.0, 0.5), "head")
ch.bone("tail_01", (0, 0.08, 0.16), (0, 0.12, 0.16), "pelvis")    # kept for skeleton compatibility (unused)
ch.bone("tail_02", (0, 0.12, 0.16), (0, 0.16, 0.16), "tail_01")


def P(bone, mat, fn):
    bm = new_bm()
    fn(bm)
    ch.part(bone, bm, mat)


def E(size, center, segs=32, rings=16):
    return lambda bm: add_ellipsoid(bm, size, center, segs, rings)


def rod_along(bm, bone, r0, r1=None, pad=0.0, frac=(0.0, 1.0)):
    h, t = ch.bone_dir(bone)
    d = t - h
    a, b = h + d * frac[0], h + d * frac[1]
    n = d.normalized()
    add_rod(bm, a - n * pad, b + n * pad, r0, radius_end=(r1 or r0), segs=20)


# ------------------------------------------------------------------- soft bean body (face lives on the head bone)
# One smooth bean (no seams); the face sits on it, the cap rides on the head bone and can wobble.
def bean_profile(n=56):
    """Pear-shaped bean (round belly, soft waist, gentle face bulge, rounded crown) as one continuous
    Catmull-Rom curve through the key radii, so the shading has no bands."""
    keys = [(0.0, 0.098), (0.07, 0.108), (0.118, 0.146), (0.132, 0.2), (0.127, 0.255), (0.114, 0.31), (0.113, 0.36),
            (0.115, 0.405), (0.104, 0.448), (0.072, 0.481), (0.0, 0.5)]
    pts = [Vector((r, z)) for r, z in keys]
    pts = [pts[0] * 2 - pts[1]] + pts + [pts[-1] * 2 - pts[-2]]
    out = []
    segs = len(keys) - 1
    for i in range(n + 1):
        u = i / n * segs
        k = min(int(u), segs - 1)
        t = u - k
        p0, p1, p2, p3 = pts[k], pts[k + 1], pts[k + 2], pts[k + 3]
        q = 0.5 * ((2 * p1) + (-p0 + p2) * t + (2 * p0 - 5 * p1 + 4 * p2 - p3) * t * t + (-p0 + 3 * p1 - 3 * p2 + p3) * t ** 3)
        out.append((max(q.x, 0.0), q.y))
    out[0], out[-1] = (0.0, keys[0][1]), (0.0, keys[-1][1])
    return out


P("spine_01", "mushbody", lambda bm: add_lathe(bm, bean_profile(), segs=96))
P("pelvis", "mushbody", E((0.2, 0.18, 0.1), (0, 0.0, 0.14), 32, 16))

# The face is PAINTED on (texture atlas, see mushroom_face.py) - no 3D eyes or mouth.

# ------------------------------------------------------------------- the cap
CAP_Z, CAP_R, CAP_H = 0.47, 0.28, 0.24     # rim height, rim radius, dome height
CAP_EXP = 0.75                               # <1 = fuller shoulders (classic toadstool dome)


def cap_rz(el):
    """Cap dome surface at elevation el (radians, 0 = rim, pi/2 = crown): (radius, height)."""
    c = max(math.cos(el), 0.0)
    return CAP_R * c ** CAP_EXP, CAP_Z + CAP_H * math.sin(el)


def cap_profile(n=40):
    out = [(CAP_R * 0.95, CAP_Z - 0.012)]   # rim lip curling under
    for i in range(n + 1):
        out.append(cap_rz(i / n * math.pi / 2))
    out[-1] = (0.0, CAP_Z + CAP_H)
    return out


P("head", "mushcap", lambda bm: add_lathe(bm, cap_profile(), segs=96))
P("head", "mushgill", lambda bm: add_lathe(bm, [(0.1, CAP_Z + 0.035), (CAP_R * 0.6, CAP_Z + 0.012), (CAP_R * 0.94, CAP_Z - 0.008)],
                                           segs=96, cap_open_ends=True))                           # gills (underside)
for i in range(24):                                                                                  # gill ridges
    a = i * math.tau / 24
    P("head", "mushgill", lambda bm, a=a: add_rod(bm, (0.11 * math.cos(a), 0.11 * math.sin(a), CAP_Z + 0.03),
                                                 (CAP_R * 0.92 * math.cos(a), CAP_R * 0.92 * math.sin(a), CAP_Z - 0.004), 0.006, segs=6))


def dome_point(az_deg, el_deg, lift=0.0):
    """Point and outward normal on the cap surface (same formula as the cap mesh), az 0 = front (-Y)."""
    az, el = math.radians(az_deg), math.radians(el_deg)
    r, z = cap_rz(el)
    r2, z2 = cap_rz(el + 0.01)
    tangent = Vector((r2 - r, z2 - z))                      # along the profile (radial, up)
    n2 = Vector((tangent.y, -tangent.x)).normalized()       # outward in the (radial, up) plane
    radial = Vector((math.sin(az), -math.cos(az), 0.0))
    p = radial * r + Vector((0, 0, z))
    n = (radial * n2.x + Vector((0, 0, n2.y))).normalized()
    return p + n * lift, n


# cream spots and blue-ringed spots, scattered over the dome
SPOTS = [(0, 40, 0.034, "ring"), (48, 28, 0.022, "dot"), (-50, 30, 0.028, "ring"), (95, 20, 0.02, "dot"),
         (-100, 18, 0.022, "dot"), (145, 32, 0.032, "ring"), (-150, 28, 0.022, "dot"), (180, 55, 0.02, "dot"),
         (28, 64, 0.02, "dot"), (-32, 66, 0.024, "ring"), (85, 56, 0.018, "dot"), (-90, 54, 0.026, "ring"),
         (5, 82, 0.022, "dot"), (125, 6, 0.018, "dot"), (-125, 8, 0.02, "ring"), (65, 42, 0.016, "dot")]
for az, el, r, kind in SPOTS:
    p, n = dome_point(az, el, 0.002)
    m = T(*p) @ align_z_to(n)
    size = r * 2 * (1.25 if kind == "ring" else 1.0)     # classic toadstool: pure white spots, a few larger ones
    P("head", "spotwhite", lambda bm, m=m, size=size: add_ellipsoid(bm, (size, size, 0.006), matrix=m, segs=32, rings=8))

# ------------------------------------------------------------------- stubby limbs (rounded capsules, overlapping joints)
def along(bone, frac=0.5):
    h, t = ch.bone_dir(bone)
    return T(*(h + (t - h) * frac)) @ align_z_to(t - h)


def limb(start, end, r0, r_mid, r1, n=40):
    """One seamless soft limb: a lathe from `start` to `end` with rounded ends; radius r0 -> r_mid -> r1."""
    start, end = Vector(start), Vector(end)
    length = (end - start).length
    prof = []
    for i in range(n + 1):
        z = -r0 + (length + r0 + r1) * i / n
        if z < 0:
            r = math.sqrt(max(r0 * r0 - z * z, 0.0))
        elif z > length:
            r = math.sqrt(max(r1 * r1 - (z - length) ** 2, 0.0))
        else:
            u = z / length
            r = r0 + (r_mid - r0) * min(u * 2, 1.0) if u < 0.5 else r_mid + (r1 - r_mid) * (u - 0.5) * 2
        prof.append((r, z))
    prof[0], prof[-1] = (0.0, -r0), (0.0, length + r1)
    return lambda bm: add_lathe(bm, prof, segs=40, matrix=T(*start) @ align_z_to(end - start))


for s, sx in (("l", 1), ("r", -1)):
    sh, _ = ch.bone_dir(f"upperarm_{s}")
    _, hand_end = ch.bone_dir(f"hand_{s}")
    P((f"upperarm_{s}", f"lowerarm_{s}", f"hand_{s}"), "mushbody",
      limb(sh, hand_end - (hand_end - sh).normalized() * 0.022, 0.029, 0.027, 0.033))       # arm ending in a soft mitten
    hip, _ = ch.bone_dir(f"thigh_{s}")
    _, ankle = ch.bone_dir(f"calf_{s}")
    P((f"thigh_{s}", f"calf_{s}"), "mushbody", limb(hip, ankle + Vector((0, 0, 0.012)), 0.04, 0.038, 0.036))
    P(f"foot_{s}", "mushbody", E((0.08, 0.108, 0.056), (0.055 * sx, -0.02, 0.028), 40, 20))


# ------------------------------------------------------------------- toy identity: brass winding key on the back
def key(bm):
    add_rod(bm, (0, 0.095, 0.28), (0, 0.15, 0.28), 0.009, segs=12)
    for sz in (-1, 1):
        add_ring(bm, 0.028, 0.022, 0.007, matrix=T(0, 0.162, 0.28 + sz * 0.026) @ RY(90), segs=24, tube_segs=8)


P("spine_01", "brass", key)
P("spine_01", "mint", E((0.018, 0.018, 0.018), (0, 0.162, 0.28), 12, 6))

# ------------------------------------------------------------------- sockets
ch.socket("Carry_Tock", "head", (0, 0, CAP_Z + CAP_H))          # Tock rides on top of the cap
ch.socket("Key", "spine_01", (0, 0.162, 0.28))
ch.socket("Disguise_Shell", "root", (0, 0, 0))

ch.build()

# Painted face (eye + mouth cells for blinking / lip-sync) and soft colour gradients.
import painted_face  # noqa: E402
face_png = Path(ROOT) / "Textures" / "Characters" / "T_Pip_Face.png"
face_png.parent.mkdir(parents=True, exist_ok=True)
# Soft matte head-to-body gradient (reference): cap deep red at the rim -> warm coral at the crown; body pale
# cream right under the cap fading to a soft coral-pink at the feet, so the cap colour "flows" down the body.
GRADIENTS = {"mushcap": (46.0, 71.0, "#C9262A", "#F2685A"),
             "mushbody": (2.0, 46.0, "#F2A497", "#FFF6E6"),
             "mushgill": (44.0, 50.0, "#F6D9C2", "#FFF1DE")}
painted_face.apply(ch, face_png, face_key="mushbody", patch=(0.0, 31.5, 16.0, 12.0), height_m=0.713, style="ink",
                   gradients=GRADIENTS, matte={"mushcap": 0.55, "mushbody": 0.6, "mushgill": 0.7})
(Path(ROOT) / "Textures" / "Characters" / "SK_Pip.gradients.json").write_text(__import__("json").dumps(GRADIENTS))

# ------------------------------------------------------------------- preview clips (game uses retargeted locomotion)
ch.action("A_Pip_Idle", 61, {
    1: {"spine_01": [("X", 0)], "head": [("Y", 0)], "upperarm_l": [("Y", -4)], "upperarm_r": [("Y", 4)], "loc:pelvis": (0, 0, 0)},
    16: {"spine_01": [("X", -2)], "head": [("Y", 1.5)], "upperarm_l": [("Y", -8)], "upperarm_r": [("Y", 8)], "loc:pelvis": (0, 0, -0.006)},
    31: {"spine_01": [("X", 1)], "head": [("Y", 0)], "upperarm_l": [("Y", -4)], "upperarm_r": [("Y", 4)], "loc:pelvis": (0, 0, 0)},
    46: {"spine_01": [("X", -2)], "head": [("Y", -1.5)], "upperarm_l": [("Y", -8)], "upperarm_r": [("Y", 8)], "loc:pelvis": (0, 0, -0.006)},
    61: {"spine_01": [("X", 0)], "head": [("Y", 0)], "upperarm_l": [("Y", -4)], "upperarm_r": [("Y", 4)], "loc:pelvis": (0, 0, 0)},
})
contact, passing = walk_keys(thigh=30, calf=40, arm=22, bob=0.012)


def bouncy(pose, s):
    pose = dict(pose)
    pose["spine_01"] = [("Z", 4 * s)]
    pose["head"] = [("Y", -5 * s)]          # cap sways against the step
    return pose


ch.action("A_Pip_Walk", 25, {1: bouncy(contact(1), 1), 7: bouncy(passing(1), 0), 13: bouncy(contact(-1), -1),
                             19: bouncy(passing(-1), 0), 25: bouncy(contact(1), 1)})

# Carrying Tock: Pip squashes down - wider body, flatter cap - arms up steadying Tock on the cap.
# (Bone-space scale: Y runs along the bone, so (wide, short, wide) on the upright spine/head bones.)
SQUASH = {"scale:spine_01": (1.22, 0.74, 1.22), "scale:head": (1.08, 0.8, 1.08),
          "upperarm_l": [("Y", -62)], "upperarm_r": [("Y", 62)], "lowerarm_l": [("Y", -40)], "lowerarm_r": [("Y", 40)]}


def squash(extra):
    pose = dict(SQUASH)
    for b, r in extra.items():
        pose[b] = (pose.get(b, []) + list(r)) if isinstance(r, list) else r
    return pose


ch.action("A_Pip_CarryIdle", 61, {
    1: squash({"scale:spine_01": (1.22, 0.74, 1.22)}),
    31: squash({"scale:spine_01": (1.25, 0.71, 1.25), "upperarm_l": [("Y", -4)], "upperarm_r": [("Y", 4)]}),
    61: squash({"scale:spine_01": (1.22, 0.74, 1.22)}),
})
c2, p2 = walk_keys(thigh=26, calf=34, arm=0, bob=0.01)


def carry_walk(pose):
    pose = {b: r for b, r in pose.items() if not b.startswith(("upperarm", "lowerarm"))}
    return squash(pose)


ch.action("A_Pip_CarryRun", 17, {1: carry_walk(c2(1)), 5: carry_walk(p2(1)), 9: carry_walk(c2(-1)), 13: carry_walk(p2(-1)),
                                  17: carry_walk(c2(1))})

# Talking: bounce, sway, cap nod, a little hand gesture (loops while a line plays; the mouth cells do the lip-sync)
ch.action("A_Pip_Talk", 31, {
    1: {"loc:pelvis": (0, 0, 0), "spine_01": [("Z", 0)], "head": [("X", 0)], "upperarm_r": [("Y", 0)], "lowerarm_r": [("X", 0)]},
    8: {"loc:pelvis": (0, 0, 0.008), "spine_01": [("Z", 4)], "head": [("X", -5)], "upperarm_r": [("Y", 25)], "lowerarm_r": [("X", -35)]},
    16: {"loc:pelvis": (0, 0, 0), "spine_01": [("Z", 0)], "head": [("X", 3)], "upperarm_r": [("Y", 10)], "lowerarm_r": [("X", -20)]},
    23: {"loc:pelvis": (0, 0, 0.008), "spine_01": [("Z", -4)], "head": [("X", -4)], "upperarm_r": [("Y", 30)], "lowerarm_r": [("X", -45)]},
    31: {"loc:pelvis": (0, 0, 0), "spine_01": [("Z", 0)], "head": [("X", 0)], "upperarm_r": [("Y", 0)], "lowerarm_r": [("X", 0)]},
})
# Happy: crouch, hop with both arms up, land with a cap bounce
ch.action("A_Pip_React_Happy", 25, {
    1: {"loc:pelvis": (0, 0, 0), "upperarm_l": [("Y", 0)], "upperarm_r": [("Y", 0)], "head": [("X", 0)]},
    5: {"loc:pelvis": (0, 0, -0.015), "upperarm_l": [("Y", -10)], "upperarm_r": [("Y", 10)], "head": [("X", 6)]},
    11: {"loc:pelvis": (0, 0, 0.06), "upperarm_l": [("Y", -75)], "upperarm_r": [("Y", 75)], "head": [("X", -8)]},
    17: {"loc:pelvis": (0, 0, -0.01), "upperarm_l": [("Y", -40)], "upperarm_r": [("Y", 40)], "head": [("X", 8)]},
    25: {"loc:pelvis": (0, 0, 0), "upperarm_l": [("Y", 0)], "upperarm_r": [("Y", 0)], "head": [("X", 0)]},
}, loop=False)
# Surprised: jolt back, arms flung out, settle
ch.action("A_Pip_React_Surprised", 21, {
    1: {"spine_01": [("X", 0)], "head": [("X", 0)], "upperarm_l": [("Y", 0)], "upperarm_r": [("Y", 0)], "loc:pelvis": (0, 0, 0)},
    4: {"spine_01": [("X", -12)], "head": [("X", -8)], "upperarm_l": [("Y", -55)], "upperarm_r": [("Y", 55)], "loc:pelvis": (0, 0, 0.02)},
    12: {"spine_01": [("X", -8)], "head": [("X", -5)], "upperarm_l": [("Y", -45)], "upperarm_r": [("Y", 45)], "loc:pelvis": (0, 0, 0.005)},
    21: {"spine_01": [("X", 0)], "head": [("X", 0)], "upperarm_l": [("Y", 0)], "upperarm_r": [("Y", 0)], "loc:pelvis": (0, 0, 0)},
}, loop=False)

# Pick up (0.5 s): Pip crouches, throws both arms up to catch Tock, and settles into the squashed carry pose.
ch.action("A_Pip_CarryReceive", 16, {
    1: {"loc:pelvis": (0, 0, 0), "spine_01": [("X", 0)], "head": [("X", 0)], "upperarm_l": [("Y", -4)], "upperarm_r": [("Y", 4)]},
    5: {"loc:pelvis": (0, 0, -0.03), "spine_01": [("X", 8)], "head": [("X", -10)], "upperarm_l": [("Y", -55)], "upperarm_r": [("Y", 55)],
        "scale:spine_01": (1.1, 0.88, 1.1)},
    10: {"loc:pelvis": (0, 0, -0.012), "spine_01": [("X", -4)], "head": [("X", -14)], "upperarm_l": [("Y", -80)], "upperarm_r": [("Y", 80)],
         "lowerarm_l": [("Y", -30)], "lowerarm_r": [("Y", 30)], "scale:spine_01": (1.05, 0.95, 1.05)},
    13: squash({"scale:spine_01": (1.3, 0.66, 1.3), "loc:pelvis": (0, 0, -0.02)}),   # the catch: he lands, Pip squishes
    16: squash({"scale:spine_01": (1.22, 0.74, 1.22), "loc:pelvis": (0, 0, 0)}),
}, loop=False)
# Put down (0.45 s): brace low, then push up with both arms as Tock hops off, and spring back to standing.
ch.action("A_Pip_CarryRelease", 14, {
    1: squash({"scale:spine_01": (1.22, 0.74, 1.22), "loc:pelvis": (0, 0, 0)}),
    4: squash({"scale:spine_01": (1.32, 0.64, 1.32), "loc:pelvis": (0, 0, -0.02), "spine_01": [("X", 10)]}),
    8: {"loc:pelvis": (0, 0, 0.02), "spine_01": [("X", -6)], "head": [("X", -10)], "scale:spine_01": (0.92, 1.12, 0.92),
        "upperarm_l": [("Y", -88)], "upperarm_r": [("Y", 88)], "lowerarm_l": [("Y", -10)], "lowerarm_r": [("Y", 10)]},
    11: {"loc:pelvis": (0, 0, -0.006), "spine_01": [("X", 2)], "head": [("X", 4)], "scale:spine_01": (1.04, 0.96, 1.04),
         "upperarm_l": [("Y", -30)], "upperarm_r": [("Y", 30)], "lowerarm_l": [("Y", 0)], "lowerarm_r": [("Y", 0)]},
    14: {"loc:pelvis": (0, 0, 0), "spine_01": [("X", 0)], "head": [("X", 0)], "scale:spine_01": (1, 1, 1),
         "upperarm_l": [("Y", -4)], "upperarm_r": [("Y", 4)], "lowerarm_l": [("Y", 0)], "lowerarm_r": [("Y", 0)]},
}, loop=False)

ch.finish(height=0.72)
