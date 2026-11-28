"""
Shelf Life — import the environment kit (SM_Env_*) into /Game/Art/Environment/<Category>.
Safe to re-run. Collision per piece:
  COMPLEX = use the render mesh as collision (walls with openings, shelves, bench,
            cabinet, grandfather clock — toys walk on/under/through them)
  BOX     = one simple box;  NONE = no collision (fairy lights, pendulum)
"""

import glob
import os
import sys

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))

import unreal  # noqa: E402
from shelflife_unreal import (  # noqa: E402
    FBX_DIR, assign_static_materials, build_instances, build_master,
    delete_orphan_import_materials, eal, import_fbx, log, run_and_maybe_quit, sub,
)

CATEGORY = {  # checked in order: Furniture first so WallClock isn't taken for a Wall
    "Furniture": ("ShelfUnit", "DisplayCabinet", "Workbench", "GrandfatherClock", "WallClock"),
    "Architecture": ("Wall", "Pillar", "Floor", "Ceiling"),
}
COMPLEX = ("Wall_Window", "Wall_Doorway", "ShelfUnit", "Workbench", "DisplayCabinet", "GrandfatherClock_A", "ChristmasTree")
NONE = ("FairyLights", "Pendulum", "Bunting", "LibraryLadder")


def category(name):
    stem = name[len("SM_Env_"):]
    for cat, keys in CATEGORY.items():
        if any(stem.startswith(k) for k in keys):
            return cat
    return "Dressing"


def set_collision(mesh, name):
    s = sub(unreal.StaticMeshEditorSubsystem)
    s.remove_collisions(mesh)
    body = mesh.get_editor_property("body_setup")
    if any(k in name for k in NONE):
        if body:
            body.set_editor_property("collision_trace_flag", unreal.CollisionTraceFlag.CTF_USE_SIMPLE_AS_COMPLEX)
        return "NONE"
    if any(k in name for k in COMPLEX):
        if body:
            body.set_editor_property("collision_trace_flag", unreal.CollisionTraceFlag.CTF_USE_COMPLEX_AS_SIMPLE)
        return "COMPLEX"
    enum = getattr(unreal, "ScriptCollisionShapeType", None) or unreal.ScriptingCollisionShapeType
    s.add_simple_collisions(mesh, enum.BOX)
    if body:
        body.set_editor_property("collision_trace_flag", unreal.CollisionTraceFlag.CTF_USE_DEFAULT)
    return "BOX"


def main():
    instances = build_instances(build_master())
    folders, done = set(), []
    failed = []
    for fbx in sorted(glob.glob(os.path.join(FBX_DIR, "Environment", "SM_Env_*.fbx"))):
        name = os.path.splitext(os.path.basename(fbx))[0]
        folder = f"/Game/Art/Environment/{category(name)}"
        folders.add(folder)
        for cat in list(CATEGORY) + ["Dressing"]:  # remove copies filed under the wrong category
            stale = f"/Game/Art/Environment/{cat}/{name}"
            if not stale.startswith(folder + "/") and eal.does_asset_exist(stale):
                eal.delete_asset(stale)
        import_fbx(fbx, folder)
        mesh = eal.load_asset(f"{folder}/{name}")
        if not isinstance(mesh, unreal.StaticMesh):  # keep going; report at the end
            unreal.log_error(f"[ShelfLife] {name}: import did not produce a StaticMesh")
            failed.append(name)
            continue
        assign_static_materials(mesh, instances)
        col = set_collision(mesh, name)
        eal.save_loaded_asset(mesh)
        bb = mesh.get_bounding_box()
        size = bb.max - bb.min
        done.append(f"{name} {size.x / 100:.1f}x{size.y / 100:.1f}x{size.z / 100:.1f}m {col}")
    delete_orphan_import_materials(folders, instances)
    log("environment: " + "; ".join(done))
    if failed:
        raise RuntimeError(f"environment pieces failed to import: {failed}")
    log("environment DONE")


if __name__ == "__main__":
    run_and_maybe_quit(main)
