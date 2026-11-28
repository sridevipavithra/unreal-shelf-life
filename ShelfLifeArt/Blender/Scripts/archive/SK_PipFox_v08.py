"""
SK_Pip — Pip, the wind-up fox toy (art direction v0.8). ~0.76 m to the ear tips.

Stylised adventurer fox (user reference, v0.8): about three heads tall, slim body with real legs and arms,
pointed muzzle with a cream jaw and cheek tufts, big expressive eyes with brown irises, lashes and arched brows,
tall ears with cream insides. Outfit: open red coat with dark trim, cuffs and coat-tails, cream shirt, mustard
neckerchief, belt with gold buckle, brown shorts, hip pouch, cream gloves, dark buckled boots.
Toy identity: brass winding key on the back with an enchanted-mint gem. Bushy tail with a cream tip.

Locomotion in Unreal comes from the Game Animation Sample (retargeted from the UEFN mannequin via
IK_Pip / RTG_UEFN_to_Pip), so bones keep mannequin names. Idle/walk clips are preview fallbacks;
A_Pip_CarryIdle / A_Pip_CarryRun are the all-fours carry clips used in game.
Sockets: Carry_Tock (back), Key, Disguise_Shell.
"""

import sys
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parent))

from shelflife_character import Character, align_z_to, biped, walk_keys  # noqa: E402
from shelflife_kit import (  # noqa: E402
    RX, RY, RZ, T, add_box, add_ellipsoid, add_leaf, add_ring, add_rod, new_bm, root_from_argv,
)

S = 1.0  # designed directly at final size (metres)

ch = Character("SK_PipFox", "Characters/PipFox", root_from_argv(__file__))   # archived v0.8 fox (not built by build_all)


def v(*a):
    return tuple(S * x for x in a)


def M(x, y, z):
    return T(*v(x, y, z))


# ---------------------------------------------------------------- skeleton (front = -Y)
biped(ch, hip_z=0.27, chest_z=0.43, neck_z=0.47, head_top=0.66,
      shoulder_x=0.075, shoulder_z=0.42, elbow=v(0.115, 0.0, 0.345), wrist=v(0.14, -0.006, 0.275),
      hand_end=v(0.15, -0.012, 0.225), hip_x=0.045, knee_z=0.15, ankle_z=0.045, toe_y=-0.075)
ch.bone("ear_l", v(0.05, 0.0, 0.62), v(0.095, 0.006, 0.755), "head")
ch.bone("ear_r", v(-0.05, 0.0, 0.62), v(-0.095, 0.006, 0.755), "head")
ch.bone("tail_01", v(0, 0.05, 0.28), v(0, 0.13, 0.3), "pelvis")
ch.bone("tail_02", v(0, 0.13, 0.3), v(0, 0.22, 0.43), "tail_01")


def P(bone, mat, fn):
    bm = new_bm()
    fn(bm)
    ch.part(bone, bm, mat)


def E(size, center, segs=24, rings=12):
    return lambda bm: add_ellipsoid(bm, v(*size), v(*center), segs, rings)


def rod_along(bm, bone, r0, r1=None, pad=0.0, frac=(0.0, 1.0)):
    h, t = ch.bone_dir(bone)
    d = t - h
    a, b = h + d * frac[0], h + d * frac[1]
    n = d.normalized()
    add_rod(bm, a - n * pad * S, b + n * pad * S, r0 * S, radius_end=(r1 or r0) * S, segs=18)


def along(bone, frac=0.5):
    h, t = ch.bone_dir(bone)
    return T(*(h + (t - h) * frac)) @ align_z_to(t - h)


# ------------------------------------------------------------------- hips: shorts, belt, pouch, coat-tails
P("pelvis", "shortsbrown", E((0.17, 0.135, 0.12), (0, 0.005, 0.275), 32, 16))
P("pelvis", "leather", lambda bm: add_ring(bm, *v(0.088, 0.07, 0.011), matrix=M(0, 0.003, 0.318), segs=40, tube_segs=8))
P("pelvis", "gold", lambda bm: add_box(bm, v(0.032, 0.012, 0.026), v(0, -0.07, 0.318), bevel=0.004, segments=2))
P("pelvis", "coatdark", lambda bm: add_box(bm, v(0.016, 0.006, 0.012), v(0, -0.077, 0.318), bevel=0.002, segments=1))
P("pelvis", "leather", lambda bm: add_box(bm, v(0.038, 0.045, 0.055), v(0.09, -0.005, 0.29), bevel=0.01, segments=2))   # hip pouch
P("pelvis", "gold", lambda bm: add_ellipsoid(bm, v(0.01, 0.01, 0.01), v(0.109, -0.01, 0.302), 8, 4))
# coat-tails: back and two side panels hanging from the waist, flared a little
P("pelvis", "coatred", lambda bm: add_box(bm, v(0.15, 0.018, 0.13), v(0, 0.075, 0.25), bevel=0.008, segments=2,
                                           matrix=RX(-10)))
for sx in (1, -1):
    P("pelvis", "coatred", lambda bm, sx=sx: add_box(bm, v(0.018, 0.1, 0.12), v(sx * 0.088, 0.02, 0.255), bevel=0.008, segments=2,
                                                     matrix=RY(sx * 8)))
    P("pelvis", "coatdark", lambda bm, sx=sx: add_box(bm, v(0.02, 0.1, 0.012), v(sx * 0.09, 0.02, 0.192), bevel=0.004, segments=1))

# ------------------------------------------------------------------- torso: shirt, open coat, trim
P("spine_01", "cloth", E((0.15, 0.12, 0.16), (0, 0.0, 0.36), 32, 16))
P("spine_02", "coatred", E((0.175, 0.14, 0.15), (0, 0.006, 0.405), 32, 16))
P("spine_02", "cloth", E((0.07, 0.03, 0.08), (0, -0.064, 0.4), 20, 10))                 # shirt in the coat opening
for sx in (1, -1):
    P("spine_02", "coatred", lambda bm, sx=sx: add_leaf(bm, 0.085, 0.055, 0.012, matrix=M(sx * 0.042, -0.068, 0.462) @ RY(180 + sx * 30)))  # lapel
    P("spine_01", "coatred", lambda bm, sx=sx: add_box(bm, v(0.05, 0.11, 0.1), v(sx * 0.06, 0.012, 0.36), bevel=0.02, segments=3))        # coat sides
P("spine_01", "coatred", lambda bm: add_box(bm, v(0.13, 0.04, 0.1), v(0, 0.05, 0.36), bevel=0.018, segments=3))                           # coat back


def key(bm):  # brass winding key on the back
    add_rod(bm, v(0, 0.065, 0.39), v(0, 0.115, 0.39), 0.008, segs=12)
    for sz in (-1, 1):
        add_ring(bm, *v(0.026, 0.02, 0.006), matrix=M(0, 0.125, 0.39 + sz * 0.024) @ RY(90), segs=24, tube_segs=8)


P("spine_02", "brass", key)
P("spine_02", "mint", E((0.017, 0.017, 0.017), (0, 0.125, 0.39), 12, 6))

# Mustard neckerchief: snug band + a knot and two little tails at the front
P("neck_01", "mustard", lambda bm: add_ring(bm, *v(0.05, 0.045, 0.016), matrix=M(0, 0, 0.462), segs=32, tube_segs=10))
P("neck_01", "mustard", E((0.03, 0.022, 0.024), (0, -0.05, 0.452), 12, 6))
P("neck_01", "mustard", lambda bm: add_leaf(bm, 0.09, 0.08, 0.014, matrix=M(0, -0.072, 0.462) @ RY(180) @ RX(12)))
for sx, a in ((1, -24), (-1, 28)):
    P("neck_01", "mustard", lambda bm, sx=sx, a=a: add_leaf(bm, 0.05, 0.026, 0.009, matrix=M(sx * 0.012, -0.08, 0.455) @ RY(180 + a)))

# ------------------------------------------------------------------- head: soft, cute fox face
# Cute reads from: big glossy eyes set wide and a little low, large pupils with two highlights, a short round
# cream muzzle with a small button nose and a tiny cat mouth, soft cream cheeks, thin gentle brows. No blush.
P("head", "fox", E((0.2, 0.178, 0.18), (0, 0.0, 0.57), 56, 28))                     # cranium (smooth)
P("head", "fox", E((0.1, 0.11, 0.07), (0, -0.065, 0.548), 36, 18))                   # short nose bridge
P("head", "foxcream", E((0.105, 0.1, 0.068), (0, -0.07, 0.522), 40, 20))             # round cream muzzle
P("head", "foxcream", E((0.135, 0.09, 0.085), (0, -0.045, 0.52), 40, 20))              # cream lower face / cheeks
P("head", "visor", E((0.026, 0.018, 0.018), (0, -0.122, 0.55), 16, 8))               # small button nose
P("head", "foxcream", E((0.008, 0.004, 0.005), (0.004, -0.13, 0.556), 6, 3))         # nose shine
for sx in (1, -1):
    ex, ey, ez = sx * 0.05, -0.078, 0.582
    P("head", "foxcream", E((0.056, 0.024, 0.062), (ex, ey, ez), 24, 12))               # eye white, proud of the fur
    P("head", "iris", E((0.044, 0.014, 0.05), (ex, ey - 0.008, ez - 0.003), 20, 10))     # big warm iris
    P("head", "visor", E((0.03, 0.01, 0.036), (ex, ey - 0.013, ez - 0.004), 16, 8))      # big glossy pupil
    P("head", "foxcream", E((0.014, 0.006, 0.016), (ex - sx * 0.008, ey - 0.019, ez + 0.01), 10, 5))   # main highlight
    P("head", "foxcream", E((0.006, 0.004, 0.006), (ex + sx * 0.009, ey - 0.018, ez - 0.012), 8, 4))   # small highlight
    P("head", "coatdark", lambda bm, sx=sx: add_ring(bm, *v(0.03, 0.033, 0.0035), matrix=M(sx * 0.05, -0.086, 0.582) @ RX(90),
                                                     arc=(0.35, 2.8), segs=20, tube_segs=4))   # thin upper lash line
    P("head", "leather", lambda bm, sx=sx: add_ring(bm, *v(0.022, 0.01, 0.0035), matrix=M(sx * 0.045, -0.083, 0.632) @ RX(90) @ RY(sx * 8),
                                                    arc=(0.5, 2.6), segs=16, tube_segs=4))     # soft brow
# tiny cat mouth ("w"): two small arcs under the nose
P("head", "visor", lambda bm: [add_ring(bm, *v(0.009, 0.008, 0.0028), matrix=M(sx * 0.009, -0.123, 0.528) @ RX(90),
                                        arc=(3.4, 6.0), segs=12, tube_segs=4) for sx in (1, -1)])
P("head", "fox", lambda bm: [add_leaf(bm, 0.035, 0.022, 0.01, matrix=M(dx, -0.035, 0.655) @ RY(a)) for dx, a in ((-0.008, -24), (0.01, 20), (0.0, 0))])
for s, sx in (("l", 1), ("r", -1)):
    h, _ = ch.bone_dir(f"ear_{s}")
    tilt = RY(26 * sx)
    P(f"ear_{s}", "fox", lambda bm, h=h, tilt=tilt: add_leaf(bm, 0.12, 0.1, 0.03, matrix=T(*h) @ tilt))
    P(f"ear_{s}", "foxcream", lambda bm, h=h, tilt=tilt: add_leaf(bm, 0.085, 0.065, 0.01, matrix=T(*h) @ tilt @ M(0, -0.012, 0.012)))

# ------------------------------------------------------------------- arms (coat sleeves, cuffs, cream gloves)
for s, sx in (("l", 1), ("r", -1)):
    P(f"clavicle_{s}", "coatred", E((0.06, 0.07, 0.06), (0.072 * sx, 0.004, 0.418), 16, 8))   # shoulder
    P(f"upperarm_{s}", "coatred", lambda bm, s=s: rod_along(bm, f"upperarm_{s}", 0.03, 0.027, pad=0.008))
    P(f"lowerarm_{s}", "coatred", lambda bm, s=s: rod_along(bm, f"lowerarm_{s}", 0.027, 0.03, pad=0.006, frac=(0.0, 0.75)))
    P(f"lowerarm_{s}", "coatdark", lambda bm, s=s: rod_along(bm, f"lowerarm_{s}", 0.033, 0.034, frac=(0.62, 0.86)))   # cuff
    h, t = ch.bone_dir(f"hand_{s}")
    c = (h + t) / 2
    P(f"lowerarm_{s}", "foxcream", lambda bm, s=s: rod_along(bm, f"lowerarm_{s}", 0.019, 0.02, frac=(0.85, 1.0)))   # wrist
    P(f"hand_{s}", "foxcream", lambda bm, c=c: add_ellipsoid(bm, v(0.045, 0.038, 0.055), tuple(c), 16, 8))           # glove
    P(f"hand_{s}", "foxcream", lambda bm, c=c, sx=sx: add_ellipsoid(bm, v(0.018, 0.018, 0.026),
                                                                    (c.x - sx * 0.02, c.y - 0.018, c.z + 0.008), 10, 5))  # thumb

# ------------------------------------------------------------------- legs (fur, boots with cuffs and buckles)
for s, sx in (("l", 1), ("r", -1)):
    P(f"thigh_{s}", "shortsbrown", lambda bm, s=s: rod_along(bm, f"thigh_{s}", 0.04, 0.038, pad=0.01, frac=(0, 0.45)))
    P(f"thigh_{s}", "fox", lambda bm, s=s: rod_along(bm, f"thigh_{s}", 0.028, 0.026, frac=(0.4, 1.0)))
    P(f"calf_{s}", "fox", lambda bm, s=s: rod_along(bm, f"calf_{s}", 0.026, 0.024, pad=0.01, frac=(0.0, 0.5)))
    P(f"calf_{s}", "bootbrown", lambda bm, s=s: rod_along(bm, f"calf_{s}", 0.032, 0.034, frac=(0.45, 1.0), pad=0.004))   # boot shaft
    P(f"calf_{s}", "coatdark", lambda bm, s=s: rod_along(bm, f"calf_{s}", 0.037, 0.036, frac=(0.42, 0.52)))             # boot cuff
    P(f"foot_{s}", "bootbrown", E((0.06, 0.11, 0.05), (0.045 * sx, -0.03, 0.026), 18, 9))                                 # boot
    P(f"foot_{s}", "coatdark", lambda bm, sx=sx: add_box(bm, v(0.064, 0.11, 0.012), v(0.045 * sx, -0.03, 0.006), bevel=0.004, segments=2))  # sole
    P(f"foot_{s}", "gold", lambda bm, sx=sx: add_box(bm, v(0.02, 0.008, 0.014), v(0.045 * sx, -0.07, 0.042), bevel=0.002, segments=1))      # buckle
    P(f"foot_{s}", "leather", lambda bm, sx=sx: add_box(bm, v(0.064, 0.012, 0.01), v(0.045 * sx, -0.066, 0.042), bevel=0.002, segments=1))  # strap

# Bushy tail, cream tip
P("tail_01", "fox", lambda bm: add_ellipsoid(bm, v(0.07, 0.07, 0.11), matrix=along("tail_01")))
P("tail_02", "fox", lambda bm: add_ellipsoid(bm, v(0.11, 0.1, 0.17), matrix=along("tail_02", 0.45)))
P("tail_02", "foxcream", lambda bm: add_ellipsoid(bm, v(0.075, 0.07, 0.075), matrix=along("tail_02", 1.0)))

# ---------------------------------------------------------------- sockets
ch.socket("Carry_Tock", "spine_02", v(0, 0.085, 0.445))
ch.socket("Key", "spine_02", v(0, 0.125, 0.39))
ch.socket("Disguise_Shell", "root", (0, 0, 0))

ch.build()

ch.action("A_Pip_Idle", 61, {
    1: {"spine_01": [("X", 0)], "head": [("Y", 0)], "ear_l": [("Y", 0)], "ear_r": [("Y", 0)],
        "tail_01": [("Z", -8)], "tail_02": [("Z", -14)], "upperarm_l": [("Y", -4)], "upperarm_r": [("Y", 4)]},
    16: {"spine_01": [("X", -2)], "head": [("Y", 6)], "ear_l": [("Y", -14)], "ear_r": [("Y", 4)],
         "tail_01": [("Z", 0)], "tail_02": [("Z", 0)], "upperarm_l": [("Y", -7)], "upperarm_r": [("Y", 7)]},
    31: {"spine_01": [("X", 1)], "head": [("Y", 0)], "ear_l": [("Y", 0)], "ear_r": [("Y", 0)],
         "tail_01": [("Z", 8)], "tail_02": [("Z", 14)], "upperarm_l": [("Y", -4)], "upperarm_r": [("Y", 4)]},
    46: {"spine_01": [("X", -2)], "head": [("Y", -5)], "ear_l": [("Y", 3)], "ear_r": [("Y", 14)],
         "tail_01": [("Z", 0)], "tail_02": [("Z", 0)], "upperarm_l": [("Y", -7)], "upperarm_r": [("Y", 7)]},
    61: {"spine_01": [("X", 0)], "head": [("Y", 0)], "ear_l": [("Y", 0)], "ear_r": [("Y", 0)],
         "tail_01": [("Z", -8)], "tail_02": [("Z", -14)], "upperarm_l": [("Y", -4)], "upperarm_r": [("Y", 4)]},
})

contact, passing = walk_keys(thigh=30, calf=45, arm=26, bob=0.012)


def with_extras(pose, s):
    pose = dict(pose)
    pose["spine_01"] = [("Z", 5 * s)]
    pose["tail_01"] = [("Z", -10 * s)]
    pose["tail_02"] = [("Z", -18 * s)]
    pose["head"] = [("Z", -3 * s)]
    pose["ear_l"] = [("X", 6 * abs(s))]
    pose["ear_r"] = [("X", 6 * abs(s))]
    return pose


ch.action("A_Pip_Walk", 25, {
    1: with_extras(contact(1), 1), 7: with_extras(passing(1), 0),
    13: with_extras(contact(-1), -1), 19: with_extras(passing(-1), 0),
    25: with_extras(contact(1), 1),
})

# ---------------------------------------------------------------- carrying Tock: Pip drops onto all fours
# Body pitched ~72 deg forward from the lower spine (hips stay put), arms re-aimed straight down to the floor,
# head/neck tipped back up so Pip still looks ahead, legs crouched. Tock rides on the Carry_Tock socket
# (spine_02), which ends up on top of the now-horizontal back.
QUAD = {
    "loc:pelvis": (0, 0, -0.125),
    "spine_01": [("X", 72)],
    "neck_01": [("X", -36)], "head": [("X", -30)],
    "upperarm_l": [("X", -58)], "upperarm_r": [("X", -58)],
    "lowerarm_l": [("X", 4)], "lowerarm_r": [("X", 4)],
    "hand_l": [("X", -55)], "hand_r": [("X", -55)],
    "thigh_l": [("X", -78)], "thigh_r": [("X", -78)],
    "calf_l": [("X", 128)], "calf_r": [("X", 128)],
    "foot_l": [("X", -50)], "foot_r": [("X", -50)],
    "tail_01": [("X", 20)], "tail_02": [("X", 10)],
    "ear_l": [("X", 12)], "ear_r": [("X", 12)],
}


def quad(extra):
    """QUAD base pose plus extra rotations (appended per bone) / pelvis offset."""
    pose = {b: list(r) if not b.startswith("loc:") else r for b, r in QUAD.items()}
    for b, r in extra.items():
        if b.startswith("loc:"):
            base = QUAD.get(b, (0, 0, 0))
            pose[b] = tuple(base[i] + r[i] for i in range(3))
        else:
            pose[b] = pose.get(b, []) + list(r)
    return pose


ch.action("A_Pip_CarryIdle", 61, {
    1: quad({"spine_01": [("X", 0)], "head": [("Z", 0)], "tail_01": [("Z", -12)], "ear_l": [("Y", 0)]}),
    16: quad({"spine_01": [("X", -2)], "head": [("Z", 8)], "tail_01": [("Z", 0)], "ear_l": [("Y", -12)], "loc:pelvis": (0, 0, 0.004)}),
    31: quad({"spine_01": [("X", 0)], "head": [("Z", 0)], "tail_01": [("Z", 12)], "ear_l": [("Y", 0)]}),
    46: quad({"spine_01": [("X", -2)], "head": [("Z", -8)], "tail_01": [("Z", 0)], "ear_r": [("Y", 12)], "loc:pelvis": (0, 0, 0.004)}),
    61: quad({"spine_01": [("X", 0)], "head": [("Z", 0)], "tail_01": [("Z", -12)], "ear_l": [("Y", 0)]}),
})


def trot(s, lift):
    """Diagonal trot. s=+1: left arm + right leg reach forward. lift: mid-stride (passing) frame."""
    reach, legs = 14 * s, 14 * s
    if lift:
        return quad({"lowerarm_l": [("X", 35 if s > 0 else 0)], "lowerarm_r": [("X", 0 if s > 0 else 35)],
                     "calf_r": [("X", 30 if s > 0 else 0)], "calf_l": [("X", 0 if s > 0 else 30)],
                     "spine_01": [("Z", 3 * s)], "head": [("Z", -3 * s)], "tail_01": [("Z", -16 * s)], "tail_02": [("Z", -20 * s)],
                     "ear_l": [("X", 14)], "ear_r": [("X", 14)], "loc:pelvis": (0, 0, 0.018)})
    return quad({"upperarm_l": [("X", -reach)], "upperarm_r": [("X", reach)],
                 "thigh_r": [("X", -legs)], "thigh_l": [("X", legs)],
                 "spine_01": [("X", -3)], "tail_01": [("Z", 10 * s)], "loc:pelvis": (0, 0, 0)})


ch.action("A_Pip_CarryRun", 17, {1: trot(1, False), 5: trot(1, True), 9: trot(-1, False), 13: trot(-1, True), 17: trot(1, False)})

ch.finish(height=0.73)
