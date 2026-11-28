"""Shared Unreal helpers for the Shelf Life pipeline scripts (editor Python)."""

import ast
import os

import unreal

HERE = os.path.dirname(os.path.abspath(__file__))
ART = os.path.normpath(os.path.join(HERE, ".."))
KIT = os.path.join(ART, "Blender", "Scripts", "shelflife_kit.py")
FBX_DIR = os.path.join(ART, "Exports", "FBX")
MAT_DIR = "/Game/Art/Materials"
MASTER = "M_ShelfLife_Master"
MINT_EMISSIVE = 4.0

asset_tools = unreal.AssetToolsHelpers.get_asset_tools()
eal = unreal.EditorAssetLibrary
mel = unreal.MaterialEditingLibrary


def log(msg):
    unreal.log(f"[ShelfLife] {msg}")


def warn(msg):
    unreal.log_warning(f"[ShelfLife] {msg}")


def sub(cls):
    return unreal.get_editor_subsystem(cls)


# ---------------------------------------------------------------- palette
def read_kit():
    """PALETTE and MATERIAL_SPECS from the Blender kit (parsed, not executed)."""
    tree = ast.parse(open(KIT, encoding="utf-8").read())
    found = {}
    for node in tree.body:
        if isinstance(node, ast.Assign) and isinstance(node.targets[0], ast.Name):
            if node.targets[0].id in ("PALETTE", "MATERIAL_SPECS"):
                found[node.targets[0].id] = ast.literal_eval(node.value)
    return found["PALETTE"], found["MATERIAL_SPECS"]


def _lin(c):
    return c / 12.92 if c <= 0.04045 else ((c + 0.055) / 1.055) ** 2.4


def hex_to_linear(h):
    h = h.lstrip("#")
    r, g, b = (_lin(int(h[i:i + 2], 16) / 255.0) for i in (0, 2, 4))
    return unreal.LinearColor(r, g, b, 1.0)


# ---------------------------------------------------------------- materials
def get_or_create(name, folder, cls, factory):
    path = f"{folder}/{name}"
    if eal.does_asset_exist(path):
        return eal.load_asset(path), False
    return asset_tools.create_asset(name, folder, cls, factory), True


def build_master():
    mat, created = get_or_create(MASTER, MAT_DIR, unreal.Material, unreal.MaterialFactoryNew())
    if created:
        base = mel.create_material_expression(mat, unreal.MaterialExpressionVectorParameter, -600, -200)
        base.set_editor_property("parameter_name", "BaseColor")
        base.set_editor_property("default_value", unreal.LinearColor(0.5, 0.5, 0.5, 1))
        metal = mel.create_material_expression(mat, unreal.MaterialExpressionScalarParameter, -600, 50)
        metal.set_editor_property("parameter_name", "Metallic")
        rough = mel.create_material_expression(mat, unreal.MaterialExpressionScalarParameter, -600, 150)
        rough.set_editor_property("parameter_name", "Roughness")
        rough.set_editor_property("default_value", 0.55)
        emis = mel.create_material_expression(mat, unreal.MaterialExpressionScalarParameter, -600, 300)
        emis.set_editor_property("parameter_name", "EmissiveStrength")
        mult = mel.create_material_expression(mat, unreal.MaterialExpressionMultiply, -300, 250)
        mel.connect_material_expressions(base, "", mult, "A")
        mel.connect_material_expressions(emis, "", mult, "B")
        mel.connect_material_property(base, "", unreal.MaterialProperty.MP_BASE_COLOR)
        mel.connect_material_property(metal, "", unreal.MaterialProperty.MP_METALLIC)
        mel.connect_material_property(rough, "", unreal.MaterialProperty.MP_ROUGHNESS)
        mel.connect_material_property(mult, "", unreal.MaterialProperty.MP_EMISSIVE_COLOR)
        mel.recompile_material(mat)
        eal.save_loaded_asset(mat)
        log(f"created {MAT_DIR}/{MASTER}")
    # Usage flags (set every run; cheap when already on): Nanite meshes, FX cogs (instanced), characters.
    changed = False
    for flag in ("used_with_nanite", "used_with_instanced_static_meshes", "used_with_skeletal_mesh"):
        try:
            if not mat.get_editor_property(flag):
                mat.set_editor_property(flag, True)
                changed = True
        except Exception:  # noqa: BLE001
            pass
    if changed:
        mel.recompile_material(mat)
        eal.save_loaded_asset(mat)
        log("master material usage flags updated")
    return mat


def make_instance(master, mi_name, color, metallic=0.0, roughness=0.6, emissive=0.0):
    mi, _ = get_or_create(mi_name, MAT_DIR, unreal.MaterialInstanceConstant,
                          unreal.MaterialInstanceConstantFactoryNew())
    mel.set_material_instance_parent(mi, master)
    mel.set_material_instance_vector_parameter_value(mi, "BaseColor", color)
    mel.set_material_instance_scalar_parameter_value(mi, "Metallic", metallic)
    mel.set_material_instance_scalar_parameter_value(mi, "Roughness", roughness)
    mel.set_material_instance_scalar_parameter_value(mi, "EmissiveStrength", emissive)
    mel.update_material_instance(mi)
    eal.save_loaded_asset(mi)
    return mi


GLASS = "M_ShelfLife_Glass"
EMISSIVE_SCALE = 6.0  # kit emission strength -> Unreal EmissiveStrength (mint 0.6 -> 3.6)


def build_glass_master():
    """Translucent master for display glass (BaseColor, Opacity, Roughness)."""
    mat, created = get_or_create(GLASS, MAT_DIR, unreal.Material, unreal.MaterialFactoryNew())
    if created:
        mat.set_editor_property("blend_mode", unreal.BlendMode.BLEND_TRANSLUCENT)
        mat.set_editor_property("two_sided", True)
        base = mel.create_material_expression(mat, unreal.MaterialExpressionVectorParameter, -600, -200)
        base.set_editor_property("parameter_name", "BaseColor")
        op = mel.create_material_expression(mat, unreal.MaterialExpressionScalarParameter, -600, 50)
        op.set_editor_property("parameter_name", "Opacity")
        op.set_editor_property("default_value", 0.22)
        rough = mel.create_material_expression(mat, unreal.MaterialExpressionScalarParameter, -600, 150)
        rough.set_editor_property("parameter_name", "Roughness")
        rough.set_editor_property("default_value", 0.05)
        mel.connect_material_property(base, "", unreal.MaterialProperty.MP_BASE_COLOR)
        mel.connect_material_property(op, "", unreal.MaterialProperty.MP_OPACITY)
        mel.connect_material_property(rough, "", unreal.MaterialProperty.MP_ROUGHNESS)
        mel.recompile_material(mat)
        eal.save_loaded_asset(mat)
        log(f"created {MAT_DIR}/{GLASS}")
    return mat


def build_instances(master):
    """MI_* per palette material. Returns {blender material name: MI}."""
    palette, specs = read_kit()
    glass = build_glass_master()
    out = {}
    for _, (name, colour, metallic, roughness, emission) in specs.items():
        mi_name = "MI_" + (name[2:] if name.startswith("M_") else name)
        if name == "M_Glass":
            mi, _ = get_or_create(mi_name, MAT_DIR, unreal.MaterialInstanceConstant,
                                  unreal.MaterialInstanceConstantFactoryNew())
            mel.set_material_instance_parent(mi, glass)
            mel.set_material_instance_vector_parameter_value(mi, "BaseColor", hex_to_linear(palette[colour]))
            mel.update_material_instance(mi)
            eal.save_loaded_asset(mi)
            out[name] = mi
            continue
        out[name] = make_instance(master, mi_name, hex_to_linear(palette[colour]), metallic, roughness,
                                  emission * EMISSIVE_SCALE)
    log(f"material instances ready: {sorted(m.get_name() for m in out.values())}")
    return out


# ---------------------------------------------------------------- import
def import_fbx(fbx_path, folder):
    task = unreal.AssetImportTask()
    task.set_editor_property("filename", fbx_path)
    task.set_editor_property("destination_path", folder)
    task.set_editor_property("automated", True)
    task.set_editor_property("replace_existing", True)
    task.set_editor_property("save", True)
    asset_tools.import_asset_tasks([task])
    return [str(p) for p in task.get_editor_property("imported_object_paths")]


def assign_static_materials(mesh, instances):
    for i, sm in enumerate(mesh.get_editor_property("static_materials")):
        slot = str(sm.get_editor_property("material_slot_name"))
        cur = sm.get_editor_property("material_interface")
        key = slot if slot in instances else (cur.get_name() if cur else None)
        if key in instances:
            mesh.set_material(i, instances[key])
        else:
            warn(f"{mesh.get_name()}: no instance for slot '{slot}'")


def assign_skeletal_materials(mesh, instances):
    mats = list(mesh.get_editor_property("materials"))
    for sm in mats:
        slot = str(sm.get_editor_property("material_slot_name"))
        cur = sm.get_editor_property("material_interface")
        key = slot if slot in instances else (cur.get_name() if cur else None)
        if key in instances:
            sm.set_editor_property("material_interface", instances[key])
        else:
            warn(f"{mesh.get_name()}: no instance for slot '{slot}'")
    mesh.set_editor_property("materials", mats)


def delete_orphan_import_materials(folders, instances):
    """Delete placeholder M_* materials the importer created, if unreferenced."""
    for folder in folders:
        for path in eal.list_assets(folder, recursive=False):
            if path.split(".")[-1] in instances and not eal.find_package_referencers_for_asset(path):
                eal.delete_asset(path)
                log(f"deleted unused import placeholder {path}")


def run_and_maybe_quit(fn):
    """Run fn(); if launched with -ShelfLifeQuit, close the editor afterwards."""
    if sub(unreal.StaticMeshEditorSubsystem) is None:
        raise RuntimeError("Run inside the editor: UnrealEditor.exe <uproject> "
                           "-ExecutePythonScript=\"<script>\" -ShelfLifeQuit")
    try:
        fn()
    finally:
        if "-shelflifequit" in unreal.SystemLibrary.get_command_line().lower():
            unreal.SystemLibrary.quit_editor()
