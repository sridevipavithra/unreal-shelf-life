"""
Shelf Life UI / world icon set (256 px PNG, transparent) -> ShelfLifeArt/Icons/.

Style (v0.5, "seamless"): flat white glyphs, no badge or bubble behind them. Detail parts that used to be ink
are cut out (holdout) so they read as negative space; a soft baked drop shadow keeps them legible on bright
wood. The HUD draws thin outlined frames around ability icons; world alerts are tinted in the material.
Character portraits are still rendered from the real SK_Pip / SK_Tock files.

  blender --background --factory-startup --python render_icons.py -- ShelfLifeArt
"""

import math
import sys
from pathlib import Path

import bmesh
import bpy
from mathutils import Matrix, Vector

sys.path.insert(0, str(Path(__file__).resolve().parent))
from shelflife_kit import (  # noqa: E402
    PALETTE, RX, RY, RZ, T, add_box, add_cylinder, add_ellipsoid, add_ring, add_star, hex_to_linear,
)

ARGV = sys.argv[sys.argv.index("--") + 1:] if "--" in sys.argv else []
ROOT = Path(ARGV[0]).resolve() if ARGV else Path(__file__).resolve().parents[2]
OUT = ROOT / "Icons"
OUT.mkdir(parents=True, exist_ok=True)

COL = {k: hex_to_linear(v) for k, v in PALETTE.items()}
COL["white"] = (1.0, 0.96, 0.9)
COL["shadow"] = (0.02, 0.015, 0.03)
FRONT = RX(90)   # discs/rings face the camera (camera looks along +Y)


def reset():
    bpy.ops.wm.read_factory_settings(use_empty=True)
    sc = bpy.context.scene
    sc.render.engine = "BLENDER_EEVEE"
    sc.render.film_transparent = True
    sc.render.resolution_x = sc.render.resolution_y = 256
    sc.view_settings.view_transform = "Standard"
    sc.render.image_settings.file_format = "PNG"
    sc.render.image_settings.color_mode = "RGBA"
    cam = bpy.data.objects.new("Cam", bpy.data.cameras.new("Cam"))
    cam.data.type = "ORTHO"
    cam.data.ortho_scale = 2.5
    cam.location = (0, -10, 0)
    cam.rotation_euler = (math.radians(90), 0, 0)
    sc.collection.objects.link(cam)
    sc.camera = cam
    return sc


MATS = {}


CUTOUT = {"ink", "shadow"}


def mat(key):
    if key not in MATS:
        m = bpy.data.materials.new(key)
        m.use_nodes = True
        nt = m.node_tree
        nt.nodes.clear()
        o = nt.nodes.new("ShaderNodeOutputMaterial")
        if key in CUTOUT:
            h = nt.nodes.new("ShaderNodeHoldout")
            nt.links.new(h.outputs[0], o.inputs[0])
        else:
            e = nt.nodes.new("ShaderNodeEmission")
            e.inputs[0].default_value = (1.0, 1.0, 1.0, 1)
            nt.links.new(e.outputs[0], o.inputs[0])
        MATS[key] = m
    return MATS[key]


def _blur(a, r):
    """Separable box blur (3 passes ~ gaussian) on a 2D numpy array."""
    import numpy as np
    for _ in range(3):
        for axis in (0, 1):
            p = np.pad(a, [(r, r) if i == axis else (0, 0) for i in range(2)], mode="edge")
            c = np.cumsum(p, axis=axis, dtype=np.float64)
            c = np.insert(c, 0, 0, axis=axis)
            hi = np.take(c, range(2 * r + 1, c.shape[axis]), axis=axis)
            lo = np.take(c, range(0, c.shape[axis] - 2 * r - 1), axis=axis)
            a = (hi - lo) / (2 * r + 1)
    return a


def add_shadow(path, radius=5, offset=(3, -4), strength=0.6):
    """Composite the white glyph over a soft dark drop shadow (so it reads on any background)."""
    import numpy as np
    img = bpy.data.images.load(str(path))
    w, h = img.size
    px = np.array(img.pixels[:], dtype=np.float32).reshape(h, w, 4)
    a = px[..., 3].copy()
    sh = _blur(np.roll(np.roll(a, offset[1], axis=0), offset[0], axis=1), radius) * strength
    sh = np.clip(sh + _blur(a, 2) * 0.35, 0, 1)   # thin dark rim right at the edge too
    out_a = a + sh * (1 - a)
    rgb = px[..., :3] * a[..., None] / np.maximum(out_a[..., None], 1e-5)
    px[..., :3] = rgb
    px[..., 3] = out_a
    img.pixels[:] = px.ravel()
    img.filepath_raw = str(path)
    img.file_format = "PNG"
    img.save()
    bpy.data.images.remove(img)


def part(color, fn, y=0.0):
    bm = bmesh.new()
    fn(bm)
    me = bpy.data.meshes.new(color)
    bm.to_mesh(me)
    bm.free()
    ob = bpy.data.objects.new(color, me)
    ob.data.materials.append(mat(color))
    ob.location.y = y
    bpy.context.scene.collection.objects.link(ob)
    return ob


def badge(fill="ink", rim="brass"):
    part("shadow", lambda bm: add_cylinder(bm, 1.04, 0.05, matrix=T(0.04, 0, -0.05) @ FRONT, segs=64), y=0.4)
    part(fill, lambda bm: add_cylinder(bm, 0.98, 0.05, matrix=FRONT, segs=64), y=0.3)
    part(rim, lambda bm: add_ring(bm, 0.95, 0.95, 0.07, matrix=FRONT, segs=64, tube_segs=8), y=0.2)


def bubble(fill):
    """Speech bubble for device alerts (round body + little tail)."""
    part("shadow", lambda bm: add_cylinder(bm, 0.92, 0.05, matrix=T(0.05, 0, 0.12) @ FRONT, segs=64), y=0.4)
    part(fill, lambda bm: add_cylinder(bm, 0.86, 0.05, matrix=T(0, 0, 0.16) @ FRONT, segs=64), y=0.3)
    part(fill, lambda bm: add_cylinder(bm, 0.3, 0.05, segs=3, matrix=T(-0.25, 0, -0.72) @ FRONT @ RY(-15)), y=0.3)
    part("white", lambda bm: add_ring(bm, 0.86, 0.86, 0.05, matrix=T(0, 0, 0.16) @ FRONT, segs=64, tube_segs=8), y=0.2)


def disc(color, x, z, r, y=0.0):
    part(color, lambda bm: add_cylinder(bm, r, 0.05, matrix=T(x, 0, z) @ FRONT, segs=40), y=y)


def bar(color, x, z, w, h, rot=0.0, y=0.0):
    part(color, lambda bm: add_box(bm, (w, 0.05, h), (0, 0, 0), bevel=min(w, h) * 0.45, segments=3,
                                   matrix=T(x, 0, z) @ RY(rot)), y=y)


def arc(color, x, z, r, tube, a0, a1, y=0.0):
    part(color, lambda bm: add_ring(bm, r, r, tube, matrix=T(x, 0, z) @ FRONT, arc=(math.radians(a0), math.radians(a1)),
                                    segs=48, tube_segs=8), y=y)


def tri(color, x, z, r, rot, y=0.0):
    part(color, lambda bm: add_cylinder(bm, r, 0.05, segs=3, matrix=T(x, 0, z) @ FRONT @ RZ(rot)), y=y)


def star(color, x, z, r, y=0.0):
    part(color, lambda bm: add_star(bm, r, r * 0.45, 0.05, matrix=T(x, 0, z)), y=y)


def render(name, shadow=False):
    path = OUT / f"{name}.png"
    bpy.context.scene.render.filepath = str(path)
    bpy.ops.render.render(write_still=True)
    if shadow:
        add_shadow(path)
    print(f"[Icons] {name}")


# --------------------------------------------------------------------------- glyphs
def g_eye(accent="mint"):
    part("white", lambda bm: add_ellipsoid(bm, (1.25, 0.05, 0.72), (0, 0, 0), 48, 8))
    disc(accent, 0, 0, 0.3, y=-0.05)
    disc("ink", 0, 0, 0.14, y=-0.1)
    disc("white", 0.09, 0.09, 0.05, y=-0.15)


def g_question():
    arc("white", 0, 0.28, 0.3, 0.11, -70, 200)
    bar("white", 0.02, -0.12, 0.2, 0.32, y=0.0)
    disc("white", 0.02, -0.5, 0.12)


def g_exclaim():
    bar("white", 0, 0.18, 0.24, 0.8)
    disc("white", 0, -0.5, 0.13)


def g_magnifier():
    arc("white", -0.12, 0.12, 0.36, 0.1, 0, 360)
    bar("white", 0.3, -0.32, 0.18, 0.5, rot=45)


def g_clock(hand="toyred"):
    arc("white", 0, 0, 0.55, 0.09, 0, 360)
    for i in range(12):
        a = i * math.tau / 12
        disc("white", 0.42 * math.cos(a), 0.42 * math.sin(a), 0.035 if i % 3 else 0.06)
    bar(hand, 0, 0.14, 0.09, 0.32, y=-0.05)
    bar("white", 0.12, 0, 0.26, 0.09, y=-0.05)
    disc("brass", 0, 0, 0.07, y=-0.1)


def g_rewind():
    tri("white", -0.22, 0, 0.36, 90)
    tri("white", 0.22, 0, 0.36, 90)


def g_key():
    arc("gold", -0.42, 0.18, 0.2, 0.07, 0, 360)
    arc("gold", -0.42, -0.18, 0.2, 0.07, 0, 360)
    bar("gold", 0.08, 0, 0.8, 0.13)
    bar("gold", 0.38, -0.12, 0.1, 0.22)
    bar("gold", 0.22, -0.12, 0.1, 0.18)
    disc("mint", -0.42, 0, 0.08, y=-0.05)


def g_pendulum():
    bar("white", 0, 0.2, 0.08, 0.75)
    disc("brass", 0, -0.32, 0.26)
    disc("white", 0, 0.6, 0.09)


def g_crank():
    arc("white", 0, 0, 0.5, 0.08, 0, 360)
    bar("toyred", 0.12, 0.12, 0.08, 0.4, rot=-45, y=-0.05)
    tri("gold", 0.0, 0.72, 0.16, 180)
    disc("brass", 0, 0, 0.07, y=-0.1)


def g_lock():
    arc("white", 0, 0.18, 0.28, 0.08, 0, 180)
    bar("white", -0.28, 0.12, 0.1, 0.16)
    bar("white", 0.28, 0.12, 0.1, 0.16)
    bar("gold", 0, -0.25, 0.8, 0.6)
    disc("ink", 0, -0.2, 0.09, y=-0.05)
    bar("ink", 0, -0.36, 0.06, 0.18, y=-0.05)


def g_door():
    bar("white", 0, -0.08, 0.7, 0.95)
    for i in range(4):
        bar("ink", 0, 0.25 - i * 0.2, 0.6, 0.05, y=-0.05)
    tri("gold", 0, 0.7, 0.22, 180)


def g_waves():
    for i, r in enumerate((0.25, 0.45, 0.65)):
        arc("white" if i != 1 else "berry", 0, -0.35, r, 0.07, 30, 150)
    disc("white", 0, -0.35, 0.08)


def g_gravity():
    arc("plum", 0, 0, 0.55, 0.07, 20, 340)
    bar("white", 0, -0.05, 0.16, 0.65)
    tri("white", 0, 0.35, 0.26, 180)


def g_heart():
    disc("berry", -0.2, 0.12, 0.27)
    disc("berry", 0.2, 0.12, 0.27)
    tri("berry", 0, -0.12, 0.5, 0)


def g_stomp():
    bar("white", 0, 0.25, 0.18, 0.5)
    tri("white", 0, -0.12, 0.3, 0)
    for x in (-0.55, 0.55):
        bar("gold", x, -0.45, 0.28, 0.08)
    bar("gold", 0, -0.55, 0.5, 0.08)


def g_dodge():
    for i, z in enumerate((0.25, 0.0, -0.25)):
        bar("white" if i != 1 else "mint", -0.15 + i * 0.1, z, 0.7 - i * 0.12, 0.1)
    tri("white", 0.45, 0, 0.22, -90)


def g_mouse():
    part("shortsgrey", lambda bm: add_ellipsoid(bm, (1.0, 0.05, 0.62), (0, 0, -0.1), 40, 8))
    disc("shortsgrey", 0.3, 0.25, 0.2)
    disc("blush", 0.3, 0.25, 0.12, y=-0.05)
    disc("ink", 0.38, -0.05, 0.05, y=-0.05)
    disc("blush", 0.52, -0.12, 0.06, y=-0.05)
    arc("blush", -0.55, -0.2, 0.2, 0.04, 90, 270)
    bar("brass", -0.3, 0.32, 0.06, 0.25)


def g_sparkle():
    star("gold", 0, 0, 0.55)
    star("white", 0.45, 0.45, 0.16, y=-0.05)


def g_chain():
    part("brass", lambda bm: add_ring(bm, 0.3, 0.18, 0.07, matrix=T(-0.22, 0, 0.12) @ FRONT @ RY(35), segs=32, tube_segs=8))
    part("gold", lambda bm: add_ring(bm, 0.3, 0.18, 0.07, matrix=T(0.22, 0, -0.12) @ FRONT @ RY(35), segs=32, tube_segs=8))


def g_brace():
    arc("white", 0, -0.1, 0.42, 0.08, 200, 340)
    bar("white", 0, 0.08, 0.12, 0.8)
    bar("white", 0, 0.32, 0.45, 0.1)
    disc("white", 0, 0.55, 0.1)


def g_stars():
    for x, z, r in ((-0.3, 0.1, 0.25), (0.3, 0.15, 0.2), (0, -0.3, 0.22)):
        star("gold", x, z, r)


def g_hourglass():
    bar("brass", 0, 0.58, 0.8, 0.1)
    bar("brass", 0, -0.58, 0.8, 0.1)
    tri("white", 0, 0.24, 0.36, 180)
    tri("gold", 0, -0.27, 0.34, 0)


def g_puck():
    part("cream", lambda bm: add_ellipsoid(bm, (1.2, 0.05, 0.7), (0, 0, -0.35), 40, 8))
    bar("brass", 0, -0.3, 1.25, 0.08, y=-0.05)
    bar("brass", 0, 0.12, 0.09, 0.4)
    disc("cream", 0, 0.42, 0.2)
    disc("mint", 0, 0.42, 0.11, y=-0.05)
    disc("ink", 0, 0.42, 0.05, y=-0.1)


ICONS = {
    # world markers (badges)
    "Mk_Lensling": ("ink", g_eye), "Mk_Puck": ("ink", g_puck), "Mk_Brake": ("ink", g_pendulum),
    "Mk_Crank": ("ink", g_crank), "Mk_Cabinet": ("ink", g_lock), "Mk_Key": ("ink", g_key),
    "Mk_Shutter": ("ink", g_door), "Mk_Mat": ("ink", g_waves), "Mk_Gravity": ("ink", g_gravity),
    "Mk_Safe": ("ink", g_heart), "Mk_Stage": ("ink", g_clock),
    # abilities / HUD
    "Ab_TimeLock": ("teal", lambda: g_clock("mint")), "Ab_Rewind": ("plum", g_rewind), "Ab_Decoy": ("teal", g_mouse),
    "Ab_Stomp": ("berry", g_stomp), "Ab_Dodge": ("teal", g_dodge), "Ab_Interact": ("plum", g_sparkle),
    "Ab_Chain": ("ink", g_chain), "Ab_Brace": ("ink", g_brace), "Hud_Meter": ("ink", g_hourglass),
    "Hud_Key": ("plum", g_key), "Hud_Caught": ("berry", g_stars),
}
ALERTS = {"Al_Curious": ("gold", g_question), "Al_Alarm": ("berry", g_exclaim), "Al_Search": ("gold", g_magnifier),
          "Al_Frozen": ("teal", lambda: g_clock("gold")), "Al_Calm": ("mint", g_eye)}


def portrait(name, folder, z, scale):
    reset()
    sc = bpy.context.scene
    sc.view_settings.view_transform = "AgX"
    path = ROOT / "Blender" / folder / f"{name}.blend"
    with bpy.data.libraries.load(str(path), link=False) as (src, dst):
        dst.collections = [c for c in src.collections if c == f"EXP_{name}"]
    col = dst.collections[0]
    sc.collection.children.link(col)
    for o in col.objects:
        if o.type == "ARMATURE":
            o.scale = (0.01, 0.01, 0.01)
            o.rotation_euler = (0, 0, math.radians(-22))   # three-quarter view
    cam = sc.camera
    cam.data.ortho_scale = scale
    cam.location = (0, -10, z)
    cam.rotation_euler = (math.radians(90), 0, 0)
    for loc, energy in (((-2, -4, 3), 4.0), ((3, -3, 1), 2.0), ((0, 3, 2), 3.0)):
        L = bpy.data.objects.new("L", bpy.data.lights.new("L", "SUN"))
        L.data.energy = energy
        L.location = loc
        L.rotation_euler = (Vector((0, 0, 0)) - Vector(loc)).to_track_quat("-Z", "Y").to_euler()
        sc.collection.objects.link(L)
    sc.world = bpy.data.worlds.new("W")
    sc.world.use_nodes = True
    sc.world.node_tree.nodes["Background"].inputs[1].default_value = 0.6
    render(f"Hud_{name.split('_')[1]}")


for name, (fill, glyph) in list(ICONS.items()) + list(ALERTS.items()):
    reset()
    MATS.clear()
    bpy.context.scene.camera.data.ortho_scale = 2.0   # no badge: the glyph fills the icon
    glyph()
    render(name, shadow=True)
portrait("SK_Pip", "Characters/Pip", 0.42, 0.86)
portrait("SK_Tock", "Characters/Tock", 0.62, 0.62)
print("[Icons] done")
