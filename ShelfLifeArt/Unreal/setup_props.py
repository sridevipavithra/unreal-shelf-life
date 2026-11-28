"""
Shelf Life — bring the Blender props into Unreal and set them up. Safe to re-run.

  1. Master material /Game/Art/Materials/M_ShelfLife_Master + MI_* per palette
     material (values read from the Blender kit — single source of truth).
  2. Imports each prop FBX (replacing existing assets), assigns the MI_*s.
  3. One simple collision primitive per prop (see Props_Record.md).
  4. Deletes the placeholder M_* materials the importer created, if unreferenced.
  5. Places all props side by side in /Game/Maps/L_ImportTest (reuses actors).

Run with the editor CLOSED (launches the editor, runs, then quits):
  UnrealEditor.exe <ShelfLife.uproject> -ExecutePythonScript="<path>/setup_props.py"
      -ShelfLifeQuit -unattended
Or inside the editor: Tools > Execute Python Script.  (run_pipeline.py runs everything.)
"""

import os
import sys

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))

import unreal  # noqa: E402
from shelflife_unreal import (  # noqa: E402
    FBX_DIR, assign_static_materials, build_instances, build_master,
    delete_orphan_import_materials, eal, import_fbx, log, run_and_maybe_quit, sub, warn,
)

LEVEL = "/Game/Maps/L_ImportTest"

# asset name -> (content folder, collision shape). Devices/items aren't lined up in L_ImportTest.
WATCHWORK = "/Game/Art/Props/Watchwork"
DEVICES = [
    ("SM_Device_Lensling_Mount", WATCHWORK, "BOX"),
    ("SM_Device_Lensling_Head", WATCHWORK, "BOX"),
    ("SM_Device_Crank_Base", WATCHWORK, "BOX"),
    ("SM_Device_Crank_Dial", WATCHWORK, "BOX"),
    ("SM_Device_LoadingShutter", WATCHWORK, "BOX"),
    ("SM_Device_ShutterHandle", WATCHWORK, "BOX"),
    ("SM_Item_WindingKey", WATCHWORK, "BOX"),
    ("SM_Device_CabinetAlarm", WATCHWORK, "BOX"),
    ("SM_Device_TremorMat", WATCHWORK, "BOX"),
    ("SM_Item_WindUpMouse", WATCHWORK, "BOX"),
    ("SM_Device_SensorPuck_Body", WATCHWORK, "CAPSULE"),
    ("SM_Device_SensorPuck_Eye", WATCHWORK, "BOX"),
    ("SM_FX_VisionCone", "/Game/Art/FX", "NONE"),
]
PROPS = [
    ("SM_Clock_Mantel_A", "/Game/Art/Props/ClockGallery", "BOX"),
    ("SM_Stool_Wood_A", "/Game/Art/Props/Shared", "BOX"),
    ("SM_Vase_Teal_A", "/Game/Art/Props/Shared", "CAPSULE"),
    ("SM_Lamp_Table_A", "/Game/Art/Props/Shared", "CAPSULE"),
    ("SM_MusicBox_A", "/Game/Art/Props/Shared", "BOX"),
    ("SM_Book_Stack_A", "/Game/Art/Props/Shared", "BOX"),
]


def set_collision(mesh, shape):
    s = sub(unreal.StaticMeshEditorSubsystem)
    s.remove_collisions(mesh)
    if shape == "NONE":
        return
    enum = getattr(unreal, "ScriptCollisionShapeType", None) or unreal.ScriptingCollisionShapeType
    s.add_simple_collisions(mesh, getattr(enum, shape))


def place_in_level(meshes):
    level_sub = sub(unreal.LevelEditorSubsystem)
    actor_sub = sub(unreal.EditorActorSubsystem)
    if not eal.does_asset_exist(LEVEL):
        warn(f"{LEVEL} not found; skipping placement")
        return
    level_sub.load_level(LEVEL)
    existing = {}
    for a in actor_sub.get_all_level_actors():
        if isinstance(a, unreal.StaticMeshActor):
            m = a.static_mesh_component.get_editor_property("static_mesh")
            if m:
                existing.setdefault(m.get_name(), a)
            elif a.get_actor_label().startswith("SM_"):
                actor_sub.destroy_actor(a)  # mesh was deleted (fresh re-import)
    clock = existing.get("SM_Clock_Mantel_A")
    origin = clock.get_actor_location() if clock else unreal.Vector(0, 0, 0)
    gap, y = 20.0, None
    for name, mesh in meshes:
        width = mesh.get_bounding_box().max.y - mesh.get_bounding_box().min.y
        y = 0.0 if y is None else y + width / 2
        loc = unreal.Vector(origin.x, origin.y + y, origin.z)
        actor = existing.get(name)
        if actor is None:
            actor = actor_sub.spawn_actor_from_object(mesh, loc, unreal.Rotator(0, 0, 0))
            log(f"placed {name}")
        elif name != "SM_Clock_Mantel_A":
            actor.set_actor_location(loc, False, False)
        actor.set_actor_label(name)
        y += width / 2 + gap
    level_sub.save_current_level()
    log(f"saved {LEVEL}")


def main():
    instances = build_instances(build_master())
    # One-time migration: the first clock was imported by hand with different
    # import settings (it faced +X; script imports face +Y). Re-import it fresh.
    scene_import = "/Game/Art/Props/ClockGallery/SceneImport_SM_Clock_Mantel_A"
    if eal.does_asset_exist(scene_import):
        eal.delete_asset(scene_import)
        eal.delete_asset("/Game/Art/Props/ClockGallery/SM_Clock_Mantel_A")
        log("clock: removed hand-import settings, re-importing fresh")
    meshes = []
    for name, folder, shape in PROPS + DEVICES:
        import_fbx(os.path.join(FBX_DIR, "Props", f"{name}.fbx"), folder)
        mesh = eal.load_asset(f"{folder}/{name}")
        if not isinstance(mesh, unreal.StaticMesh):
            raise RuntimeError(f"{name}: import did not produce a StaticMesh ({mesh})")
        assign_static_materials(mesh, instances)
        set_collision(mesh, shape)
        eal.save_loaded_asset(mesh)
        bb = mesh.get_bounding_box()
        size = bb.max - bb.min
        log(f"{name}: {size.x:.1f} x {size.y:.1f} x {size.z:.1f} cm, min Z {bb.min.z:.2f}, collision {shape}")
        meshes.append((name, mesh))
    delete_orphan_import_materials({f for _, f, _ in PROPS + DEVICES}, instances)
    place_in_level(meshes[:len(PROPS)])
    log("props DONE")
    return dict(meshes)


if __name__ == "__main__":
    run_and_maybe_quit(main)
