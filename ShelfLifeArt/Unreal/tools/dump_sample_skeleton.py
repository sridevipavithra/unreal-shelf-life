"""
List the Game Animation Sample's skeletal meshes and export the mannequin(s) to
FBX so Blender can record the exact bone hierarchy (Docs/09 §6 step 1).

  UnrealEditor.exe <uproject> -ExecutePythonScript="<this file>" -ShelfLifeQuit -unattended

Writes <scratch>/sample_skeletons.json and <scratch>/<mesh>.fbx, where <scratch>
is the folder given by the env var SHELFLIFE_OUT (default: Saved/ShelfLifeDump).
"""

import json
import os

import unreal

OUT = os.environ.get("SHELFLIFE_OUT") or os.path.join(unreal.Paths.project_saved_dir(), "ShelfLifeDump")
os.makedirs(OUT, exist_ok=True)


def main():
    reg = unreal.AssetRegistryHelpers.get_asset_registry()
    found = reg.get_assets_by_class(unreal.TopLevelAssetPath("/Script/Engine", "SkeletalMesh"), True)
    rows = []
    for ad in found:
        path = str(ad.package_name)
        if not path.startswith("/Game/"):
            continue
        rows.append(path)
    report = {"skeletal_meshes": sorted(rows), "exported": [], "player_characters": []}
    # Which mesh does the sample's playable character actually use?
    bps = reg.get_assets_by_class(unreal.TopLevelAssetPath("/Script/Engine", "Blueprint"), True)
    picks = []
    for ad in bps:
        path = str(ad.package_name)
        if path.startswith("/Game/Blueprints/") and "Character" in path.split("/")[-1]:
            try:
                cls = unreal.load_object(None, f"{path}.{path.split('/')[-1]}_C")
                cdo = unreal.get_default_object(cls)
                comp = cdo.get_editor_property("mesh")
                skm = comp.get_editor_property("skeletal_mesh_asset") if comp else None
                if skm:
                    report["player_characters"].append({"blueprint": path, "mesh": skm.get_path_name()})
                    picks.append(skm.get_path_name().split(".")[0])
            except Exception as exc:  # not a Character blueprint
                report["player_characters"].append({"blueprint": path, "error": str(exc)[:120]})
    picks += [p for p in rows if p.endswith("SKM_UEFN_Mannequin")]
    for path in sorted(set(picks))[:4]:
        mesh = unreal.EditorAssetLibrary.load_asset(path)
        skel = mesh.get_editor_property("skeleton")
        task = unreal.AssetExportTask()
        task.object = mesh
        task.filename = os.path.join(OUT, path.split("/")[-1] + ".fbx")
        task.automated = True
        task.prompt = False
        task.replace_identical = True
        ok = unreal.Exporter.run_asset_export_task(task)
        bb = mesh.get_bounds()
        report["exported"].append({
            "mesh": path, "skeleton": skel.get_path_name() if skel else None, "fbx": task.filename,
            "ok": bool(ok), "bounds_extent_cm": [bb.box_extent.x, bb.box_extent.y, bb.box_extent.z],
            "bounds_origin_cm": [bb.origin.x, bb.origin.y, bb.origin.z],
        })
    with open(os.path.join(OUT, "sample_skeletons.json"), "w") as f:
        json.dump(report, f, indent=2)
    unreal.log(f"[ShelfLife] dumped {len(rows)} skeletal meshes, exported {len(report['exported'])} -> {OUT}")


try:
    main()
finally:
    if "-shelflifequit" in unreal.SystemLibrary.get_command_line().lower():
        unreal.SystemLibrary.quit_editor()
