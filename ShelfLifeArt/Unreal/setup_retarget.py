"""
Shelf Life — retarget the Game Animation Sample's locomotion onto Pip.

  IK_Pip            IK Rig on SK_Pip. Retarget chains copied BY NAME from the sample's IK_UEFN_Mannequin
                    (Pip reuses mannequin bone names; chains whose end bone Pip lacks are shortened, e.g.
                    spine_01..spine_05 -> spine_01..spine_02; finger chains are skipped).
  RTG_UEFN_to_Pip   duplicated from the sample's working RTG_UEFN_to_Echo (keeps its op stack/settings),
                    target switched to IK_Pip, chains auto-mapped by name, target bones auto-aligned to
                    the source pose.

At runtime UShelfLifeRetargetAnimInstance (C++) runs one Retarget Pose From Mesh node with this asset:
the invisible motion-matched mannequin drives the visible Pip.
"""

import os
import re
import sys

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))

import unreal  # noqa: E402
from shelflife_unreal import eal, log, run_and_maybe_quit, warn  # noqa: E402

PIP = "/Game/Art/Characters/Pip/SK_Pip"
FOLDER = "/Game/Art/Characters/Pip"
SRC_RIG = "/Game/Characters/UEFN_Mannequin/Rigs/IK_UEFN_Mannequin"
SRC_RTG = "/Game/Characters/Echo/Rigs/RTG_UEFN_to_Echo"


def pip_bones(mesh):
    pose = unreal.AnimPoseExtensions.get_reference_pose(mesh.get_editor_property("skeleton"))
    return {str(b) for b in unreal.AnimPoseExtensions.get_bone_names(pose)}


def shorten(bone, have):
    """spine_05 -> spine_04 -> ... until Pip has it."""
    b = bone
    while b and b not in have:
        m = re.match(r"^(.*_)(\d+)(_[lr])?$", b)
        if not m or int(m.group(2)) <= 1:
            return None
        b = f"{m.group(1)}{int(m.group(2)) - 1:02d}{m.group(3) or ''}"
    return b


def build_rig(mesh):
    path = f"{FOLDER}/IK_Pip"
    if eal.does_asset_exist(path):
        eal.delete_asset(path)
    tools = unreal.AssetToolsHelpers.get_asset_tools()
    rig = tools.create_asset("IK_Pip", FOLDER, unreal.IKRigDefinition, unreal.IKRigDefinitionFactory())
    ctrl = unreal.IKRigController.get_controller(rig)
    ctrl.set_skeletal_mesh(mesh)
    ctrl.set_retarget_root("pelvis")
    have = pip_bones(mesh)
    src = unreal.IKRigController.get_controller(eal.load_asset(SRC_RIG))
    added = []
    for chain in src.get_retarget_chains():
        name = str(chain.get_editor_property("chain_name"))
        start = str(chain.get_editor_property("start_bone").get_editor_property("bone_name"))
        end = str(chain.get_editor_property("end_bone").get_editor_property("bone_name"))
        if start not in have:
            continue
        end = shorten(end, have)
        if not end:
            continue
        ctrl.add_retarget_chain(name, start, end, "")
        added.append(f"{name}({start}->{end})")
    # Pip's extra bones get their own chains so they keep their authored rest pose.
    for name, start, end in (("Tail", "tail_01", "tail_02"), ("LeftEar", "ear_l", "ear_l"), ("RightEar", "ear_r", "ear_r")):
        if start in have:
            ctrl.add_retarget_chain(name, start, end, "")
    eal.save_loaded_asset(rig)
    log(f"retarget: IK_Pip chains {', '.join(added)}")
    return rig


def build_retargeter(rig):
    path = f"{FOLDER}/RTG_UEFN_to_Pip"
    if eal.does_asset_exist(path):
        eal.delete_asset(path)
    rtg = eal.duplicate_asset(SRC_RTG, path)
    if not rtg:
        raise RuntimeError(f"could not duplicate {SRC_RTG}")
    rc = unreal.IKRetargeterController.get_controller(rtg)
    side = unreal.RetargetSourceOrTarget
    rc.set_ik_rig(side.TARGET, rig)
    try:
        rc.set_preview_mesh(side.TARGET, eal.load_asset(PIP))
    except Exception as exc:  # noqa: BLE001
        warn(f"retarget: preview mesh: {exc}")
    try:
        rc.auto_map_chains(unreal.AutoMapChainType.EXACT, True)
    except Exception as exc:  # noqa: BLE001
        warn(f"retarget: auto map: {exc}")
    try:
        rc.auto_align_all_bones(side.TARGET)
        log("retarget: target pose auto-aligned to the mannequin")
    except Exception as exc:  # noqa: BLE001
        warn(f"retarget: auto align: {exc}")
    eal.save_loaded_asset(rtg)
    log(f"retarget: {path} ready")


def main():
    mesh = eal.load_asset(PIP)
    if not mesh:
        raise RuntimeError(f"{PIP} missing (run the characters step first)")
    build_retargeter(build_rig(mesh))
    log("retarget DONE")


if __name__ == "__main__":
    run_and_maybe_quit(main)
