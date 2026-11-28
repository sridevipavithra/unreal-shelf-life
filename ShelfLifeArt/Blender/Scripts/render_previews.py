"""
Render preview images of every exported prop: one 3/4 close-up per prop and a
lineup of all props side by side (front + 3/4), lit with the game's two moods:
warm amber lamp key + cool moonlight rim (Docs/01 "Lighting and readability").

    blender --background --factory-startup \
        --python ShelfLifeArt/Blender/Scripts/render_previews.py -- ShelfLifeArt

Writes PNGs to ShelfLifeArt/Previews/. Never modifies the asset .blend files.
"""

import math
import sys
from pathlib import Path

import bpy
from mathutils import Vector

argv = sys.argv[sys.argv.index("--") + 1:] if "--" in sys.argv else []
ROOT = Path(argv[0]).resolve() if argv else Path(__file__).resolve().parents[2]
OUT = ROOT / "Previews"
OUT.mkdir(parents=True, exist_ok=True)

# Lineup order (left -> right) — largest first reads as a "shop shelf" scale chart.
ASSETS = [
    ("SM_Clock_Mantel_A", "Props/ClockGallery"),
    ("SM_Stool_Wood_A", "Props/Shared"),
    ("SM_Vase_Teal_A", "Props/Shared"),
    ("SM_Lamp_Table_A", "Props/Shared"),
    ("SM_MusicBox_A", "Props/Shared"),
    ("SM_Book_Stack_A", "Props/Shared"),
]

bpy.ops.wm.read_factory_settings(use_empty=True)
scene = bpy.context.scene
scene.render.engine = "BLENDER_EEVEE"
scene.render.film_transparent = False
scene.view_settings.view_transform = "AgX"

world = bpy.data.worlds.new("Night")
scene.world = world
world.use_nodes = True
bg = world.node_tree.nodes["Background"]
bg.inputs[0].default_value = (0.035, 0.05, 0.075, 1)  # deep blue-green shop shadow
bg.inputs[1].default_value = 1.0

# Floor
bpy.ops.mesh.primitive_plane_add(size=20)
floor = bpy.context.active_object
fm = bpy.data.materials.new("Floor")
fm.use_nodes = True
fb = fm.node_tree.nodes["Principled BSDF"]
fb.inputs["Base Color"].default_value = (0.09, 0.075, 0.065, 1)
fb.inputs["Roughness"].default_value = 0.8
floor.data.materials.append(fm)

# Load each asset's export collection
groups = []
for name, folder in ASSETS:
    path = ROOT / "Blender" / folder / f"{name}.blend"
    if not path.exists():
        print(f"[preview] missing {path}, skipped")
        continue
    with bpy.data.libraries.load(str(path), link=False) as (src, dst):
        dst.collections = [c for c in src.collections if c == f"EXP_{name}"]
    col = dst.collections[0]
    scene.collection.children.link(col)
    objs = list(col.objects)
    pts = [o.matrix_world @ Vector(c) for o in objs for c in o.bound_box]
    size = Vector((max(p.x for p in pts) - min(p.x for p in pts),
                   max(p.y for p in pts) - min(p.y for p in pts),
                   max(p.z for p in pts)))
    groups.append((name, objs, size))

# Lay out side by side along X with a gap
GAP = 0.12
x = 0.0
for name, objs, size in groups:
    x += size.x / 2
    for o in objs:
        o.location.x = x
    x += size.x / 2 + GAP
total_w = x - GAP
for name, objs, size in groups:
    for o in objs:
        o.location.x -= total_w / 2


def light(name, kind, loc, energy, color, size=1.0, target=(0, 0, 0.3)):
    d = bpy.data.lights.new(name, kind)
    d.energy, d.color = energy, color
    if kind == "AREA":
        d.size = size
    o = bpy.data.objects.new(name, d)
    scene.collection.objects.link(o)
    o.location = loc
    o.rotation_euler = (Vector(target) - Vector(loc)).to_track_quat("-Z", "Y").to_euler()
    return o


light("AmberKey", "AREA", (-2.0, -2.6, 2.4), 900, (1.0, 0.72, 0.42), size=2.0)   # warm lamp pool
light("MoonRim", "AREA", (2.5, 2.5, 3.0), 700, (0.55, 0.7, 1.0), size=3.0)      # cool moonlight
light("Fill", "AREA", (2.5, -3.0, 1.2), 150, (0.8, 0.85, 1.0), size=3.0)

cam_data = bpy.data.cameras.new("Cam")
cam = bpy.data.objects.new("Cam", cam_data)
scene.collection.objects.link(cam)
scene.camera = cam


def shoot(path, target, dist, az_deg, el_deg, lens=50, res=(1600, 900)):
    scene.render.resolution_x, scene.render.resolution_y = res
    cam_data.lens = lens
    a, e = math.radians(az_deg), math.radians(el_deg)
    target = Vector(target)
    cam.location = target + Vector((math.sin(a) * math.cos(e), -math.cos(a) * math.cos(e), math.sin(e))) * dist
    cam.rotation_euler = (target - cam.location).to_track_quat("-Z", "Y").to_euler()
    scene.render.filepath = str(path)
    bpy.ops.render.render(write_still=True)


# Lineup: front and 3/4
tallest = max(s.z for _, _, s in groups)
shoot(OUT / "lineup_front.png", (0, 0, tallest * 0.45), total_w * 1.75, 0, 6, lens=50)
shoot(OUT / "lineup_threequarter.png", (0, 0, tallest * 0.40), total_w * 1.75, 28, 16, lens=50)
# Readability check (Docs/09 step 10): props small in frame, as at split-screen distance
shoot(OUT / "lineup_far.png", (0, 0, tallest * 0.45), total_w * 4.0, 0, 10, lens=50, res=(960, 540))

# Per-prop 3/4 close-ups (others hidden)
for name, objs, size in groups:
    for n2, o2, _ in groups:
        for o in o2:
            o.hide_render = n2 != name
    cx = objs[0].location.x
    h = max(size.z, size.x * 0.8)
    shoot(OUT / f"{name}_threequarter.png", (cx, 0, size.z * 0.48), h * 3.2, 32, 14, lens=60, res=(900, 1000))
print("[preview] done ->", OUT)


# ---------------------------------------------------------------------------
# Characters: lineup next to the clock (scale check, Docs/09 §6 step 3) and a
# pose sheet of the first-test clips. Character files are in a centimetre
# scene, so their armatures are scaled 0.01 here.
# ---------------------------------------------------------------------------
CHARACTERS = [("SK_Pip", "Characters/Pip"), ("SK_Tock", "Characters/Tock")]


def load_character(name, folder, x, action, frame_hint):
    path = ROOT / "Blender" / folder / f"{name}.blend"
    if not path.exists():
        return None
    with bpy.data.libraries.load(str(path), link=False) as (src, dst):
        dst.collections = [c for c in src.collections if c == f"EXP_{name}"]
        dst.actions = list(src.actions)
    col = dst.collections[0]
    scene.collection.children.link(col)
    arm = next(o for o in col.objects if o.type == "ARMATURE")
    arm.scale = (0.01, 0.01, 0.01)
    arm.location.x = x
    if action:
        act = next(a for a in bpy.data.actions if a.name.split(".")[0] == action)
        arm.animation_data_create().action = act
        act.use_fake_user = True
    return col


if all((ROOT / "Blender" / f / f"{n}.blend").exists() for n, f in CHARACTERS):
    for _, objs, _ in groups:
        for o in objs:
            o.hide_render = True
    clock = next((g for g in groups if g[0] == "SM_Clock_Mantel_A"), None)
    if clock:
        for o in clock[1]:
            o.hide_render = False
            o.location.x = -0.55
    cols = [load_character("SK_Pip", "Characters/Pip", 0.0, "A_Pip_Idle", 1),
            load_character("SK_Tock", "Characters/Tock", 0.45, "A_Tock_Idle", 1)]
    scene.frame_set(1)
    shoot(OUT / "characters_lineup.png", (-0.05, 0, 0.42), 3.2, 20, 8, lens=50, res=(1400, 1000))
    for c in cols:
        for o in c.objects:
            o.hide_render = True
    if clock:
        for o in clock[1]:
            o.hide_render = True
    # Pose sheet: Pip walk contact, Tock shuffle lurch, Tock carried aim
    poses = [load_character("SK_Pip", "Characters/Pip", -0.5, "A_Pip_Walk", 1),
             load_character("SK_Tock", "Characters/Tock", 0.0, "A_Tock_Shuffle", 1),
             load_character("SK_Tock", "Characters/Tock", 0.5, "A_Tock_CarriedAim", 1)]
    scene.frame_set(1)
    shoot(OUT / "characters_poses_front.png", (0, 0, 0.40), 3.4, 0, 6, lens=50, res=(1500, 900))
    shoot(OUT / "characters_poses_threequarter.png", (0, 0, 0.40), 3.4, 40, 12, lens=50, res=(1500, 900))
    print("[preview] characters done")
