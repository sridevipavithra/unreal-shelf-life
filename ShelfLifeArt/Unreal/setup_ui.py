"""
Shelf Life — UI icons. Imports ShelfLifeArt/Icons/*.png (rendered by Blender/Scripts/render_icons.py) as
/Game/Art/UI/Icons/T_<name> (UI compression, no mips) and builds the billboard materials:
  M_UI_WorldIcon  world markers over puzzle pieces (depth-tested, distance fade via Opacity)
  M_UI_AlertIcon  device alert bubbles (?, !, search, frozen) - drawn on top so you see them through clutter
"""

import glob
import os
import sys

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))

import unreal as u  # noqa: E402
from shelflife_unreal import log, run_and_maybe_quit  # noqa: E402

ICONS = os.path.join(os.path.dirname(os.path.dirname(os.path.abspath(__file__))), "Icons")
DEST = "/Game/Art/UI/Icons"
EAL = u.EditorAssetLibrary
lib = u.MaterialEditingLibrary


def import_icons():
    tasks = []
    for png in sorted(glob.glob(os.path.join(ICONS, "*.png"))):
        t = u.AssetImportTask()
        t.filename = png
        t.destination_path = DEST
        t.destination_name = "T_" + os.path.splitext(os.path.basename(png))[0]
        t.replace_existing = True
        t.automated = True
        t.save = False
        tasks.append(t)
    u.AssetToolsHelpers.get_asset_tools().import_asset_tasks(tasks)
    n = 0
    for t in tasks:
        tex = u.load_asset(f"{DEST}/{t.destination_name}")
        if not tex:
            u.log_warning(f"[ShelfLife] ui: failed {t.filename}")
            continue
        tex.set_editor_property("compression_settings", u.TextureCompressionSettings.TC_EDITOR_ICON)
        tex.set_editor_property("mip_gen_settings", u.TextureMipGenSettings.TMGS_NO_MIPMAPS)
        tex.set_editor_property("lod_group", u.TextureGroup.TEXTUREGROUP_UI)
        tex.set_editor_property("srgb", True)
        EAL.save_loaded_asset(tex)
        n += 1
    log(f"ui: imported {n} icons")


def icon_material(name, on_top):
    path = f"/Game/Art/UI/{name}"
    if EAL.does_asset_exist(path):
        EAL.delete_asset(path)
        u.SystemLibrary.collect_garbage()
    m = u.AssetToolsHelpers.get_asset_tools().create_asset(name, "/Game/Art/UI", u.Material, u.MaterialFactoryNew())
    m.set_editor_property("shading_model", u.MaterialShadingModel.MSM_UNLIT)
    m.set_editor_property("blend_mode", u.BlendMode.BLEND_TRANSLUCENT)
    m.set_editor_property("two_sided", True)
    if on_top:
        m.set_editor_property("disable_depth_test", True)
    tex = lib.create_material_expression(m, u.MaterialExpressionTextureSampleParameter2D, -700, 0)
    tex.set_editor_property("parameter_name", "Icon")
    tex.set_editor_property("texture", u.load_asset(f"{DEST}/T_Al_Curious"))
    tex.set_editor_property("sampler_type", u.MaterialSamplerType.SAMPLERTYPE_COLOR)
    tint = lib.create_material_expression(m, u.MaterialExpressionVectorParameter, -700, 250)
    tint.set_editor_property("parameter_name", "Tint")
    tint.set_editor_property("default_value", u.LinearColor(1, 1, 1, 1))
    opa = lib.create_material_expression(m, u.MaterialExpressionScalarParameter, -700, 400)
    opa.set_editor_property("parameter_name", "Opacity")
    opa.set_editor_property("default_value", 1.0)
    glow = lib.create_material_expression(m, u.MaterialExpressionScalarParameter, -700, 500)
    glow.set_editor_property("parameter_name", "Glow")
    glow.set_editor_property("default_value", 1.0)
    mul = lib.create_material_expression(m, u.MaterialExpressionMultiply, -400, 50)
    lib.connect_material_expressions(tex, "RGB", mul, "A")
    lib.connect_material_expressions(tint, "", mul, "B")
    mul2 = lib.create_material_expression(m, u.MaterialExpressionMultiply, -250, 50)
    lib.connect_material_expressions(mul, "", mul2, "A")
    lib.connect_material_expressions(glow, "", mul2, "B")
    eye = lib.create_material_expression(m, u.MaterialExpressionEyeAdaptationInverse, -100, 50)
    for pin in ("LightValue", "Light Value", "LightValueInput"):
        if lib.connect_material_expressions(mul2, "", eye, pin):
            break
    lib.connect_material_property(eye, "", u.MaterialProperty.MP_EMISSIVE_COLOR)
    oa = lib.create_material_expression(m, u.MaterialExpressionMultiply, -400, 350)
    lib.connect_material_expressions(tex, "A", oa, "A")
    lib.connect_material_expressions(opa, "", oa, "B")
    lib.connect_material_property(oa, "", u.MaterialProperty.MP_OPACITY)
    lib.recompile_material(m)
    EAL.save_loaded_asset(m)
    log(f"ui: built {path}")


def main():
    import_icons()
    icon_material("M_UI_WorldIcon", False)
    icon_material("M_UI_AlertIcon", True)
    log("ui DONE")


if __name__ == "__main__":
    run_and_maybe_quit(main)
