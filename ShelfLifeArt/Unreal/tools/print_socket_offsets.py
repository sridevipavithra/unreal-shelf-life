"""
Prints the bone-relative Location/Rotation for every Pip/Tock socket, read from the
imported skeletons, so they can be typed into the Skeleton editor's socket Details.
Rotation makes the socket's axes line up with the mesh's own axes (character faces +Y).

Run inside the open editor: Output Log > Cmd dropdown > Python, then paste:
  exec(open(r"<repo>/ShelfLifeArt/Unreal/tools/print_socket_offsets.py").read())
"""
import json
import os

import unreal

# ShelfLifeArt/ (this file lives in ShelfLifeArt/Unreal/tools/)
HERE = os.path.abspath(os.path.join(os.path.dirname(os.path.abspath(__file__)), "..", ".."))
MESHES = {"SK_Pip": "/Game/Art/Characters/Pip/SK_Pip", "SK_Tock": "/Game/Art/Characters/Tock/SK_Tock"}

for name, path in MESHES.items():
    mesh = unreal.load_asset(path)
    if not mesh:
        unreal.log_warning(f"[Sockets] {path} not found")
        continue
    pose = unreal.AnimPoseExtensions.get_reference_pose(mesh.skeleton)
    socks = json.load(open(os.path.join(HERE, "Exports/FBX/Characters", f"{name}.sockets.json")))
    for sock, d in socks.items():
        if sock.startswith("_"):
            continue
        bone_t = unreal.AnimPoseExtensions.get_bone_pose(pose, d["bone"], unreal.AnimPoseSpaces.WORLD)
        loc = bone_t.inverse_transform_location(unreal.Vector(*d["ue_mesh_cm"]))
        rot = bone_t.inverse().rotation.rotator()
        unreal.log(f"[Sockets] {name}  {sock:15s} bone {d['bone']:11s} "
                   f"Location ({loc.x:.2f}, {loc.y:.2f}, {loc.z:.2f})  "
                   f"Rotation (Roll {rot.roll:.1f}, Pitch {rot.pitch:.1f}, Yaw {rot.yaw:.1f})")
