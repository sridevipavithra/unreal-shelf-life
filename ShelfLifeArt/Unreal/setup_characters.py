"""
Shelf Life — import Pip and Tock into Unreal. Safe to re-run.

  * Imports SK_Pip / SK_Tock FBX (skeletal mesh + new skeleton + physics asset +
    one AnimSequence per clip) into /Game/Art/Characters/<Name>.
  * Renames the clips to A_* (e.g. A_Pip_Walk), assigns MI_* palette materials.
  * Adds the sockets from <fbx>.sockets.json (Carry_Tock, Key, Chain_Origin, ...).
  * Scale test in /Game/Maps/L_ImportTest (Docs/09 §6 step 3): Pip and Tock
    playing their idles next to the 92 cm clock and a 1 m cube.

Run via run_pipeline.py, or on its own like setup_props.py.
"""

import json
import os
import sys

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))

import unreal  # noqa: E402
from shelflife_unreal import (  # noqa: E402
    FBX_DIR, assign_skeletal_materials, build_instances, build_master,
    delete_orphan_import_materials, eal, import_fbx, log, run_and_maybe_quit, sub, warn,
)

CHARACTERS = {
    "SK_Pip": ("/Game/Art/Characters/Pip", ["A_Pip_Idle", "A_Pip_Walk", "A_Pip_CarryIdle", "A_Pip_CarryRun", "A_Pip_Talk",
                                         "A_Pip_React_Happy", "A_Pip_React_Surprised", "A_Pip_CarryReceive", "A_Pip_CarryRelease"]),
    "SK_Tock": ("/Game/Art/Characters/Tock", ["A_Tock_Idle", "A_Tock_Shuffle", "A_Tock_CarriedAim", "A_Tock_Ride", "A_Tock_Talk",
                                           "A_Tock_React_Happy", "A_Tock_React_Surprised", "A_Tock_HopOn", "A_Tock_HopOff"]),
}
TEST_LEVEL = "/Game/Maps/L_ImportTest"


def rename_clips(folder, clips):
    found = {}
    for path in eal.list_assets(folder, recursive=False):
        asset = eal.load_asset(path)
        if not isinstance(asset, unreal.AnimSequence):
            continue
        name = asset.get_name()
        clip = next((c for c in clips if c in name), None)
        if clip is None:
            continue
        target = f"{folder}/{clip}"
        if name != clip:
            if eal.does_asset_exist(target):
                eal.delete_asset(target)
            eal.rename_asset(path.split(".")[0], target)
        found[clip] = eal.load_asset(target)
    return found


def import_missing_clips(fbx, folder, mesh):
    """An in-place (Interchange) re-import refreshes existing clips but doesn't create new ones. Import the
    FBX's animations only, onto the existing skeleton, with the legacy FBX importer; rename_clips then names
    the new ones and duplicates of clips we already have are deleted (keeps references to the originals)."""
    unreal.SystemLibrary.execute_console_command(None, "Interchange.FeatureFlags.Import.FBX 0")
    try:
        ui = unreal.FbxImportUI()
        ui.set_editor_property("import_mesh", False)
        ui.set_editor_property("import_animations", True)
        ui.set_editor_property("import_materials", False)
        ui.set_editor_property("import_textures", False)
        ui.set_editor_property("skeleton", mesh.get_editor_property("skeleton"))
        ui.set_editor_property("mesh_type_to_import", unreal.FBXImportType.FBXIT_ANIMATION)
        ui.set_editor_property("original_import_type", unreal.FBXImportType.FBXIT_ANIMATION)
        ui.set_editor_property("automated_import_should_detect_type", False)
        ui.set_editor_property("import_as_skeletal", True)
        ad = ui.get_editor_property("anim_sequence_import_data")
        ad.set_editor_property("animation_length", unreal.FBXAnimationLengthImportType.FBXALIT_EXPORTED_TIME)
        ad.set_editor_property("import_bone_tracks", True)
        task = unreal.AssetImportTask()
        task.set_editor_property("filename", fbx)
        task.set_editor_property("destination_path", folder)
        task.set_editor_property("automated", True)
        task.set_editor_property("replace_existing", False)
        task.set_editor_property("save", True)
        task.set_editor_property("options", ui)
        unreal.AssetToolsHelpers.get_asset_tools().import_asset_tasks([task])
        log(f"{mesh.get_name()}: animation-only import {[str(p).split('/')[-1] for p in task.get_editor_property('imported_object_paths')]}")
    finally:
        unreal.SystemLibrary.execute_console_command(None, "Interchange.FeatureFlags.Import.FBX 1")
    # Drop re-imported copies of clips that already exist (the originals stay referenced by the game).
    for path in eal.list_assets(folder, recursive=False):
        asset = eal.load_asset(path)
        if isinstance(asset, unreal.AnimSequence) and "_Anim" in asset.get_name():
            existing = next((n for n in ("A_Pip_Idle", "A_Pip_Walk", "A_Tock_Idle", "A_Tock_Shuffle", "A_Tock_CarriedAim")
                             if n in asset.get_name() and eal.does_asset_exist(f"{folder}/{n}")), None)
            if existing:
                eal.delete_asset(path.split(".")[0])


def add_sockets(mesh, fbx):
    path = os.path.splitext(fbx)[0] + ".sockets.json"
    if not os.path.exists(path):
        return
    data = json.load(open(path))
    skel = mesh.get_editor_property("skeleton")
    pose = None
    try:
        pose = unreal.AnimPoseExtensions.get_reference_pose(skel)
    except Exception as exc:  # API differs between versions
        warn(f"reference pose unavailable ({exc}); sockets placed at bone origins")
    for name, s in data.items():
        if name.startswith("_"):
            continue
        rel = unreal.Vector(0, 0, 0)
        if pose is not None:
            try:
                bone_t = unreal.AnimPoseExtensions.get_ref_bone_pose(pose, s["bone"], unreal.AnimPoseSpaces.WORLD)
                rel = bone_t.inverse_transform_location(unreal.Vector(*s["ue_mesh_cm"]))
            except Exception as exc:
                warn(f"{name}: could not compute bone-space offset ({exc})")
        try:
            # Named sockets need C++ (Python can't set SocketName): UGameCoreEditorLibrary::AddMeshSocket.
            if not unreal.GameCoreEditorLibrary.add_mesh_socket(mesh, name, s["bone"], rel):
                raise RuntimeError("AddMeshSocket failed")
            log(f"{mesh.get_name()}: socket {name} on {s['bone']} at {rel}")
        except Exception as exc:
            warn(f"{mesh.get_name()}: could not add socket {name} ({exc}) — add it by hand: "
                 f"bone {s['bone']}, mesh-space {s['ue_mesh_cm']}")


def skeleton_changed(folder, name, fbx):
    try:
        new = json.load(open(os.path.splitext(fbx)[0] + ".sockets.json")).get("_bones")
        mesh = eal.load_asset(f"{folder}/{name}")
        skel = mesh.get_editor_property("skeleton") if mesh else None
        if not new or skel is None:
            return True
        pose = unreal.AnimPoseExtensions.get_reference_pose(skel)
        old = [str(b) for b in unreal.AnimPoseExtensions.get_bone_names(pose)]
        if sorted(old) != sorted(new):
            return True
        heads = json.load(open(os.path.splitext(fbx)[0] + ".sockets.json")).get("_bone_heads", {})
        for bone, want in heads.items():
            got = unreal.AnimPoseExtensions.get_bone_pose(pose, bone, unreal.AnimPoseSpaces.WORLD).translation
            if max(abs(got.x - want[0]), abs(got.y - want[1]), abs(got.z - want[2])) > 0.5:
                log(f"{name}: bone {bone} moved ({got.x:.1f},{got.y:.1f},{got.z:.1f}) -> {want}; clean re-import")
                return True
        return False
    except Exception as exc:
        warn(f"{name}: could not compare skeletons ({exc}); keeping existing assets")
        return False


def place_test(chars):
    level_sub = sub(unreal.LevelEditorSubsystem)
    actor_sub = sub(unreal.EditorActorSubsystem)
    if not eal.does_asset_exist(TEST_LEVEL):
        warn(f"{TEST_LEVEL} missing; skipping scale test placement")
        return
    level_sub.load_level(TEST_LEVEL)
    actors = actor_sub.get_all_level_actors()
    by_label = {a.get_actor_label(): a for a in actors}
    clock = next((a for a in actors if isinstance(a, unreal.StaticMeshActor)
                  and a.static_mesh_component.get_editor_property("static_mesh")
                  and a.static_mesh_component.get_editor_property("static_mesh").get_name() == "SM_Clock_Mantel_A"), None)
    o = clock.get_actor_location() if clock else unreal.Vector(0, 0, 0)
    spots = {"SK_Pip": unreal.Vector(o.x + 110, o.y + 40, o.z), "SK_Tock": unreal.Vector(o.x + 110, o.y + 120, o.z)}
    idles = {"SK_Pip": "A_Pip_Idle", "SK_Tock": "A_Tock_Idle"}
    for name, (mesh, clips) in chars.items():
        label = f"Test_{name}"
        actor = by_label.get(label)
        # meshes face +Y (UE mannequin convention); yaw -90 turns them to face +X like the props
        rot = unreal.Rotator(0, 0, 0)  # characters and props both face +Y
        if actor is not None:
            actor_sub.destroy_actor(actor)
        actor = actor_sub.spawn_actor_from_object(mesh, spots[name], rot)
        actor.set_actor_location_and_rotation(spots[name], rot, False, False)
        actor.set_actor_label(label)
        comp = actor.get_component_by_class(unreal.SkeletalMeshComponent)
        anim = clips.get(idles[name])
        if comp and anim:
            comp.set_animation_mode(unreal.AnimationMode.ANIMATION_SINGLE_NODE)
            comp.override_animation_data(anim, True, True, 0.0, 1.0)
    if "Test_Cube_1m" not in by_label:
        cube = actor_sub.spawn_actor_from_object(eal.load_asset("/Engine/BasicShapes/Cube"),
                                                 unreal.Vector(o.x + 110, o.y - 90, o.z + 50))
        cube.set_actor_label("Test_Cube_1m")
    level_sub.save_current_level()
    log(f"scale test placed in {TEST_LEVEL}")


def main():
    instances = build_instances(build_master())
    import setup_faces
    faces = setup_faces.face_instances()
    chars = {}
    for name, (folder, clips) in CHARACTERS.items():
        fbx = os.path.join(FBX_DIR, "Characters", f"{name}.fbx")
        # Clean re-import only when the bone list changed (e.g. Tock lost his legs);
        # otherwise re-import in place so hand-added sockets survive.
        clips_missing = eal.does_directory_exist(folder) and any(not eal.does_asset_exist(f"{folder}/{c}") for c in clips)
        if eal.does_directory_exist(folder) and (skeleton_changed(folder, name, fbx) or clips_missing):
            log(f"{name}: skeleton or clip list changed -> clean re-import (sockets restored from .sockets.json)")
            eal.delete_directory(folder)
        imported = import_fbx(fbx, folder)
        log(f"{name}: imported {[p.split('/')[-1] for p in imported]}")
        mesh = eal.load_asset(f"{folder}/{name}")
        if not isinstance(mesh, unreal.SkeletalMesh):
            raise RuntimeError(f"{name}: import did not produce a SkeletalMesh ({mesh})")
        assign_skeletal_materials(mesh, instances)
        setup_faces.assign(mesh, faces)
        add_sockets(mesh, fbx)
        eal.save_loaded_asset(mesh)
        anims = rename_clips(folder, clips)
        for c in clips:
            a = anims.get(c)
            if a:
                eal.save_loaded_asset(a)
                log(f"{name}: clip {c} length {a.get_play_length():.2f}s")
            else:
                warn(f"{name}: clip {c} not found after import")
        b = mesh.get_bounds()
        log(f"{name}: bounds {2 * b.box_extent.x:.1f} x {2 * b.box_extent.y:.1f} x {2 * b.box_extent.z:.1f} cm, "
            f"origin z {b.origin.z:.1f} (height ~{b.origin.z + b.box_extent.z:.1f})")
        chars[name] = (mesh, anims)
    delete_orphan_import_materials({f for f, _ in CHARACTERS.values()}, instances)
    place_test(chars)
    log("characters DONE")
    return chars


if __name__ == "__main__":
    run_and_maybe_quit(main)
