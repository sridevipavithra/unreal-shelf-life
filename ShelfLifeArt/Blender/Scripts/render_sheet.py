"""
Contact sheet: lay out every asset in the given Blender folders on a grid and
render one image (for quick review of a whole set).

    blender -b --factory-startup --python render_sheet.py -- ShelfLifeArt <out.png> <folder> [<folder> ...]
e.g. ... -- ShelfLifeArt sheet_props.png Environment/Dressing Props/Watchwork
"""

import math
import sys
from pathlib import Path

import bpy
from mathutils import Vector

argv = sys.argv[sys.argv.index("--") + 1:]
ROOT = Path(argv[0]).resolve()
OUT = ROOT / "Previews" / argv[1]
folders = argv[2:]

bpy.ops.wm.read_factory_settings(use_empty=True)
scene = bpy.context.scene
scene.render.engine = "BLENDER_EEVEE"
scene.view_settings.view_transform = "AgX"
scene.world = bpy.data.worlds.new("W")
scene.world.use_nodes = True
scene.world.node_tree.nodes["Background"].inputs[0].default_value = (0.05, 0.06, 0.09, 1)

groups = []
for f in folders:
    for p in sorted((ROOT / "Blender" / f).glob("*.blend")):
        name = p.stem
        flt = __import__("os").environ.get("SHEET_FILTER")
        if flt and not any(k in name for k in flt.split(",")):
            continue
        with bpy.data.libraries.load(str(p), link=False) as (src, dst):
            dst.collections = [c for c in src.collections if c == f"EXP_{name}"]
        if not dst.collections:
            continue
        col = dst.collections[0]
        scene.collection.children.link(col)
        objs = [o for o in col.objects if o.type == "MESH"]
        pts = [o.matrix_world @ Vector(c) for o in objs for c in o.bound_box]
        mn = Vector((min(q.x for q in pts), min(q.y for q in pts), min(q.z for q in pts)))
        mx = Vector((max(q.x for q in pts), max(q.y for q in pts), max(q.z for q in pts)))
        groups.append((name, objs, mn, mx))

# Grid layout, cell size from the largest footprint
cols = math.ceil(math.sqrt(len(groups) * 1.6))
cell = max(max(mx.x - mn.x, mx.y - mn.y) for _, _, mn, mx in groups) * 1.15
for i, (name, objs, mn, mx) in enumerate(groups):
    cx, cy = (i % cols) * cell, -(i // cols) * cell
    off = Vector((cx - (mn.x + mx.x) / 2, cy - (mn.y + mx.y) / 2, -mn.z))
    for o in objs:
        if o.parent is None:
            o.location += off
    t = bpy.data.curves.new(name, "FONT")
    t.body = name.replace("SM_Env_", "").replace("SM_Device_", "").replace("SM_Item_", "")
    t.size = cell * 0.07
    t.align_x = "CENTER"
    tob = bpy.data.objects.new(name + "_label", t)
    scene.collection.objects.link(tob)
    tob.location = (cx, cy - cell * 0.42, 0.01)

bpy.ops.mesh.primitive_plane_add(size=1)
floor = bpy.context.active_object
w, h = cols * cell, math.ceil(len(groups) / cols) * cell
floor.scale = (w * 1.5, h * 1.5, 1)
floor.location = (w / 2 - cell / 2, -h / 2 + cell / 2, 0)
key = bpy.data.lights.new("Sun", "SUN")
key.energy, key.color = 3.0, (1.0, 0.9, 0.8)
ko = bpy.data.objects.new("Sun", key)
scene.collection.objects.link(ko)
ko.rotation_euler = (math.radians(50), 0, math.radians(30))
cam_d = bpy.data.cameras.new("Cam")
cam_d.type = "ORTHO"
cam_d.ortho_scale = max(w, h * 1.6) * 1.05
cam = bpy.data.objects.new("Cam", cam_d)
scene.collection.objects.link(cam)
scene.camera = cam
center = Vector((w / 2 - cell / 2, -h / 2 + cell / 2, 0))
cam.location = center + Vector((0, -h * 1.2, h * 1.0))
cam.rotation_euler = (center - cam.location).to_track_quat("-Z", "Y").to_euler()
scene.render.resolution_x, scene.render.resolution_y = 1800, 1100
scene.render.filepath = str(OUT)
bpy.ops.render.render(write_still=True)
print(f"[sheet] {len(groups)} assets -> {OUT}")
