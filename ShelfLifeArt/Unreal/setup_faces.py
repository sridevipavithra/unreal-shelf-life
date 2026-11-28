"""
Shelf Life — painted faces + matte gradients for the toys (Blender/Scripts/painted_face.py makes the atlases).

M_Toy_Face (master): base colour = gradient over the mesh's pre-skinned local Z (BottomColor -> TopColor between
Z0 and Z1, cm), with the face atlas on top where UV0 lies inside 0..1 (EyeCell / MouthCell pick the cells, set at
runtime by AShelfLifeCoopDirector). Glow > 0 makes the face emissive (Tock's visor).

Instances (slot name -> MI):  SK_Pip   M_Mush_Body -> MI_Pip_Body (face + gradient), M_Mush_Cap -> MI_Pip_Cap,
                                       M_Mush_Gill -> MI_Pip_Gill
                              SK_Tock  M_Robot_Visor -> MI_Tock_Visor (glowing face on the dark visor)
"""

import json
import os

import unreal as u

from shelflife_unreal import MAT_DIR, eal, get_or_create, hex_to_linear, log, mel

ART = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
TEX_DIR = "/Game/Art/Characters/Faces"

BASE = r"""
float t = saturate((Pos.z - Z0) / max(Z1 - Z0, 0.01));
t = t * t * (3 - 2 * t);
float3 c = lerp(Bottom, Top, t);
float2 uv = UV;
if (UseFace > 0.5 && uv.x > 0 && uv.x < 1 && uv.y > 0 && uv.y < 1)
{
    float4 e = Texture2DSampleLevel(Tex, TexSampler, float2((floor(EyeCell + 0.5) + uv.x) / 5.0, 0.5 * uv.y), 0);
    float4 m = Texture2DSampleLevel(Tex, TexSampler, float2((floor(MouthCell + 0.5) + uv.x) / 5.0, 0.5 + 0.5 * uv.y), 0);
    float k = Glow > 0 ? 0.15 : 1.0;          // glowing faces barely tint the base; the emissive carries them
    c = lerp(c, e.rgb, e.a * k);
    c = lerp(c, m.rgb, m.a * k);
}
return c;
"""

EMISSIVE = r"""
float2 uv = UV;
if (Glow <= 0 || UseFace < 0.5 || uv.x <= 0 || uv.x >= 1 || uv.y <= 0 || uv.y >= 1) return float3(0, 0, 0);
float4 e = Texture2DSampleLevel(Tex, TexSampler, float2((floor(EyeCell + 0.5) + uv.x) / 5.0, 0.5 * uv.y), 0);
float4 m = Texture2DSampleLevel(Tex, TexSampler, float2((floor(MouthCell + 0.5) + uv.x) / 5.0, 0.5 + 0.5 * uv.y), 0);
return (e.rgb * e.a + m.rgb * m.a) * Glow;
"""


def import_atlas(name):
    png = os.path.join(ART, "Textures", "Characters", f"{name}.png")
    t = u.AssetImportTask()
    t.filename = png
    t.destination_path = TEX_DIR
    t.destination_name = name
    t.replace_existing = True
    t.automated = True
    t.save = False
    u.AssetToolsHelpers.get_asset_tools().import_asset_tasks([t])
    tex = u.load_asset(f"{TEX_DIR}/{name}")
    tex.set_editor_property("compression_settings", u.TextureCompressionSettings.TC_EDITOR_ICON)
    tex.set_editor_property("mip_gen_settings", u.TextureMipGenSettings.TMGS_NO_MIPMAPS)
    tex.set_editor_property("address_x", u.TextureAddress.TA_CLAMP)
    tex.set_editor_property("address_y", u.TextureAddress.TA_CLAMP)
    tex.set_editor_property("srgb", True)
    eal.save_loaded_asset(tex)
    return tex


def build_master(default_tex):
    path = f"{MAT_DIR}/M_Toy_Face"
    if eal.does_asset_exist(path):
        eal.delete_asset(path)
        u.SystemLibrary.collect_garbage()
    mat = u.AssetToolsHelpers.get_asset_tools().create_asset("M_Toy_Face", MAT_DIR, u.Material, u.MaterialFactoryNew())
    mat.set_editor_property("used_with_skeletal_mesh", True)
    y = [0]

    def node(cls, **props):
        n = mel.create_material_expression(mat, cls, -1200, y[0])
        y[0] += 120
        for k, v in props.items():
            n.set_editor_property(k, v)
        return n

    def scalar(name, v):
        return node(u.MaterialExpressionScalarParameter, parameter_name=name, default_value=v)

    def vec(name, rgb):
        return node(u.MaterialExpressionVectorParameter, parameter_name=name, default_value=u.LinearColor(*rgb, 1))

    ins = {
        "UV": node(u.MaterialExpressionTextureCoordinate),
        "Pos": None,   # pre-skinned position is vertex-shader only: routed through a vertex interpolator below
        "Tex": node(u.MaterialExpressionTextureObjectParameter, parameter_name="Face", texture=default_tex),
        "Bottom": vec("BottomColor", (0.8, 0.8, 0.8)), "Top": vec("TopColor", (1, 1, 1)),
        "Z0": scalar("Z0", 0.0), "Z1": scalar("Z1", 100.0),
        "EyeCell": scalar("EyeCell", 0.0), "MouthCell": scalar("MouthCell", 0.0),
        "UseFace": scalar("UseFace", 0.0), "Glow": scalar("Glow", 0.0),
    }

    pre = node(u.MaterialExpressionPreSkinnedPosition)
    vi = node(u.MaterialExpressionVertexInterpolator)
    mel.connect_material_expressions(pre, "", vi, "VS")
    ins["Pos"] = vi

    def custom(code, names):
        c = node(u.MaterialExpressionCustom, code=code, output_type=u.CustomMaterialOutputType.CMOT_FLOAT3)
        pins = []
        for n in names:
            p = u.CustomInput()
            p.set_editor_property("input_name", n)
            pins.append(p)
        c.set_editor_property("inputs", pins)
        for n in names:
            mel.connect_material_expressions(ins[n], "", c, n)
        return c

    base = custom(BASE, ["UV", "Pos", "Tex", "Bottom", "Top", "Z0", "Z1", "EyeCell", "MouthCell", "UseFace", "Glow"])
    emis = custom(EMISSIVE, ["UV", "Tex", "EyeCell", "MouthCell", "UseFace", "Glow"])
    mel.connect_material_property(base, "", u.MaterialProperty.MP_BASE_COLOR)
    mel.connect_material_property(emis, "", u.MaterialProperty.MP_EMISSIVE_COLOR)
    mel.connect_material_property(scalar("Roughness", 0.6), "", u.MaterialProperty.MP_ROUGHNESS)
    mel.connect_material_property(scalar("Specular", 0.25), "", u.MaterialProperty.MP_SPECULAR)
    mel.connect_material_property(scalar("Metallic", 0.0), "", u.MaterialProperty.MP_METALLIC)
    mel.recompile_material(mat)
    eal.save_loaded_asset(mat)
    return mat


def instance(master, name, *, tex, bottom, top, z0, z1, face, glow=0.0, rough=0.6, spec=0.25, metal=0.0):
    mi, _ = get_or_create(name, MAT_DIR, u.MaterialInstanceConstant, u.MaterialInstanceConstantFactoryNew())
    mel.set_material_instance_parent(mi, master)
    mel.set_material_instance_texture_parameter_value(mi, "Face", tex)
    mel.set_material_instance_vector_parameter_value(mi, "BottomColor", hex_to_linear(bottom))
    mel.set_material_instance_vector_parameter_value(mi, "TopColor", hex_to_linear(top))
    for k, v in (("Z0", z0), ("Z1", z1), ("UseFace", 1.0 if face else 0.0), ("Glow", glow), ("Roughness", rough),
                 ("Specular", spec), ("Metallic", metal)):
        mel.set_material_instance_scalar_parameter_value(mi, k, v)
    mel.update_material_instance(mi)
    eal.save_loaded_asset(mi)
    return mi


def face_instances():
    """{(mesh name, slot name): MI} for the toy faces / gradients."""
    pip_tex, tock_tex = import_atlas("T_Pip_Face"), import_atlas("T_Tock_Face")
    master = build_master(pip_tex)
    grads = json.load(open(os.path.join(ART, "Textures", "Characters", "SK_Pip.gradients.json")))
    out = {}
    for slot, key, mi_name, face, rough in (("M_Mush_Body", "mushbody", "MI_Pip_Body", True, 0.6),
                                            ("M_Mush_Cap", "mushcap", "MI_Pip_Cap", False, 0.55),
                                            ("M_Mush_Gill", "mushgill", "MI_Pip_Gill", False, 0.7)):
        z0, z1, bottom, top = grads[key]
        out[("SK_Pip", slot)] = instance(master, mi_name, tex=pip_tex, bottom=bottom, top=top, z0=z0, z1=z1,
                                         face=face, rough=rough)
    out[("SK_Tock", "M_Robot_Visor")] = instance(master, "MI_Tock_Visor", tex=tock_tex, bottom="#15181F", top="#15181F",
                                                 z0=0, z1=100, face=True, glow=6.0, rough=0.12, spec=0.6, metal=0.2)
    log("faces: M_Toy_Face + instances ready")
    return out


def assign(mesh, table):
    mats = list(mesh.get_editor_property("materials"))
    for sm in mats:
        mi = table.get((mesh.get_name(), str(sm.get_editor_property("material_slot_name"))))
        if mi:
            sm.set_editor_property("material_interface", mi)
    mesh.set_editor_property("materials", mats)
