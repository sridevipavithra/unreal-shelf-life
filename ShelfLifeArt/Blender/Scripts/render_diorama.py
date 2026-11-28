"""
Render a quick diorama — a corner of Bellwether's shop at world scale — from
the environment kit, props and characters, to check scale and mood together.

    blender --background --factory-startup --python ShelfLifeArt/Blender/Scripts/render_diorama.py -- ShelfLifeArt

Writes ShelfLifeArt/Previews/diorama_*.png. Read-only on the asset files.
"""

import math
import sys
from pathlib import Path

import bpy
from mathutils import Vector

argv = sys.argv[sys.argv.index("--") + 1:] if "--" in sys.argv else []
ROOT = Path(argv[0]).resolve() if argv else Path(__file__).resolve().parents[2]
OUT = ROOT / "Previews"
BL = ROOT / "Blender"

bpy.ops.wm.read_factory_settings(use_empty=True)
scene = bpy.context.scene
scene.render.engine = "BLENDER_EEVEE"
scene.view_settings.view_transform = "AgX"
scene.world = bpy.data.worlds.new("Night")
scene.world.use_nodes = True
bg = scene.world.node_tree.nodes["Background"]
bg.inputs[0].default_value = (0.02, 0.03, 0.06, 1)
bg.inputs[1].default_value = 1.0

_cache = {}


def place(name, folder, loc, yaw=0.0, scale=1.0, action=None):
    """Append a fresh copy of an asset's export collection and place it."""
    path = BL / folder / f"{name}.blend"
    if not path.exists():
        print(f"[diorama] missing {path}")
        return
    with bpy.data.libraries.load(str(path), link=False) as (src, dst):
        dst.collections = [c for c in src.collections if c == f"EXP_{name}"]
        if action:
            dst.actions = list(src.actions)
    col = dst.collections[0]
    scene.collection.children.link(col)
    for o in col.objects:
        if o.parent is None:
            o.location = loc
            o.rotation_euler = (0, 0, math.radians(yaw))
            o.scale = (scale, scale, scale)
        if o.type == "ARMATURE" and action:
            act = next(a for a in bpy.data.actions if a.name.split(".")[0] == action)
            o.animation_data_create().action = act


ENV = "Environment"
# floor 12 x 12 m (3 x 3 tiles), back wall at y = 6, left wall at x = -6
for ix in (-4, 0, 4):
    for iy in (-4, 0, 4):
        place("SM_Env_Floor_Planks_A", f"{ENV}/Architecture", (ix, iy, 0))
for x, kind in ((-4, "Wall_A"), (0, "Wall_Window_A"), (4, "Wall_A")):
    place(f"SM_Env_{kind}", f"{ENV}/Architecture", (x, 6, 0))
for y, kind in ((-4, "Wall_A"), (0, "Wall_Doorway_A"), (4, "Wall_A")):
    place(f"SM_Env_{kind}", f"{ENV}/Architecture", (-6, y, 0), yaw=90)
place("SM_Env_Pillar_A", f"{ENV}/Architecture", (-6, 6, 0))
for x in (-2, 2):
    place("SM_Env_CeilingBeam_A", f"{ENV}/Architecture", (x, 1, 11), yaw=90)

place("SM_Env_ShelfUnit_A", f"{ENV}/Furniture", (-5.0, 4.0, 0), yaw=90)
place("SM_Env_GrandfatherClock_A", f"{ENV}/Furniture", (3.6, 5.2, 0))
place("SM_Env_GrandfatherClock_Pendulum", f"{ENV}/Furniture", (3.6, 5.2, 5.6))
place("SM_Env_WallClock_A", f"{ENV}/Furniture", (-4.0, 6.0, 6.2))
place("SM_Env_Rug_Round_A", f"{ENV}/Dressing", (0.5, -0.5, 0))
place("SM_Env_FairyLights_8m", f"{ENV}/Dressing", (-5.5, 5.4, 9.6))
place("SM_Env_FairyLights_8m", f"{ENV}/Dressing", (-5.6, -3.5, 9.8), yaw=-40)
place("SM_Env_GiftBox_A", f"{ENV}/Dressing", (4.2, -0.6, 0), yaw=15)
place("SM_Env_GiftBox_B", f"{ENV}/Dressing", (4.6, 1.0, 0), yaw=-20)
place("SM_Env_ToyBlock_A", f"{ENV}/Dressing", (-1.8, -3.2, 0), yaw=25)
place("SM_Env_ToyBlock_A", f"{ENV}/Dressing", (-1.6, -3.1, 0.8), yaw=-10)
place("SM_Env_Cog_A", f"{ENV}/Dressing", (-2.2, 1.4, 0))

place("SM_Clock_Mantel_A", "Props/ClockGallery", (-5.0, 4.6, 1.1), yaw=90)
place("SM_Lamp_Table_A", "Props/Shared", (-5.0, 3.0, 3.0), yaw=90)
place("SM_Stool_Wood_A", "Props/Shared", (1.8, 2.4, 0))
place("SM_Vase_Teal_A", "Props/Shared", (-4.9, 2.9, 1.1), yaw=90)
place("SM_Book_Stack_A", "Props/Shared", (0.2, -2.4, 0.06), yaw=30)
place("SM_MusicBox_A", "Props/Shared", (-0.9, 0.4, 0.06), yaw=-25)

# Characters (cm scenes -> scale 0.01), on the rug facing the camera
place("SK_Pip", "Characters/Pip", (0.9, -2.6, 0.06), yaw=35, scale=0.01, action="A_Pip_Idle")
place("SK_Tock", "Characters/Tock", (1.9, -2.3, 0.06), yaw=30, scale=0.01, action="A_Tock_Idle")
scene.frame_set(16)


def light(kind, loc, energy, color, size=1.0, target=None):
    d = bpy.data.lights.new("L", kind)
    d.energy, d.color = energy, color
    if kind == "AREA":
        d.size = size
    o = bpy.data.objects.new("L", d)
    scene.collection.objects.link(o)
    o.location = loc
    if target:
        o.rotation_euler = (Vector(target) - Vector(loc)).to_track_quat("-Z", "Y").to_euler()


light("AREA", (0, 8.5, 6.5), 9000, (0.55, 0.68, 1.0), size=3.0, target=(0, 0, 0))     # moonlight through the window
for p in ((-3.5, 5.0, 8.7), (0.5, 5.0, 8.7), (-3.5, -1.0, 8.6), (-1.0, 0.5, 8.5)):
    light("POINT", p, 1600, (1.0, 0.72, 0.42))                                          # fairy-light glow
light("POINT", (1.0, -2.5, 3.0), 900, (1.0, 0.78, 0.55))                               # warm fill on the toys
light("AREA", (9, -9, 6), 1200, (0.75, 0.8, 1.0), size=6.0, target=(0, 0, 2))          # soft cool fill

cam_d = bpy.data.cameras.new("Cam")
cam = bpy.data.objects.new("Cam", cam_d)
scene.collection.objects.link(cam)
scene.camera = cam
scene.render.resolution_x, scene.render.resolution_y = 1600, 900


def shoot(fname, loc, target, lens):
    cam_d.lens = lens
    cam.location = loc
    cam.rotation_euler = (Vector(target) - Vector(loc)).to_track_quat("-Z", "Y").to_euler()
    scene.render.filepath = str(OUT / fname)
    bpy.ops.render.render(write_still=True)


shoot("diorama_wide.png", (8.5, -9.5, 4.2), (-1.0, 2.0, 3.0), 24)
shoot("diorama_toy_eye.png", (3.4, -5.2, 0.6), (0.6, 1.0, 1.5), 22)   # toy's-eye view
print("[diorama] done")
