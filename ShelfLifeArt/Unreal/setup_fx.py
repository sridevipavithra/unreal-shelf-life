"""
Shelf Life — effect materials in /Game/Art/FX, used by the C++ FX system (ShelfLifeFX.cpp).

Adapted from the GameMechanics "Mechanics Lab" generator (Plugins/TimeDistortion/Scripts/
create_fx_materials.py) and re-themed for the cosy clockwork toy shop:
  * M_FX_Particle  additive motes/sparks, per-instance colour (exposure independent)
  * M_FX_Confetti  lit chips: paper confetti, wood splinters (per-instance colour)
  * M_FX_Ring      Style 0 = gear ring (shockwaves, pulses); Style 1 = brass clock face with a ticking hand (time lock)
  * M_FX_Ghost     warm afterimage for dodge trails / rewind echoes
  * M_FX_Overlay   fresnel shell: focus highlight, time-lock gold
  * M_FX_Chain     Tock's brass chain (lit links + travelling glint)
  * M_PP_ShelfLife full-screen: stomp ripple, gravity swirl, warm sepia film for rewind,
                   brass/desaturated time lock, berry alert pulse, flashes
Re-running rebuilds them in place. Run through run_pipeline.py.
"""

import os
import sys

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))

import unreal as u  # noqa: E402
from shelflife_unreal import log, run_and_maybe_quit  # noqa: E402

ROOT = "/Game/Art/FX"
lib = u.MaterialEditingLibrary
tools = u.AssetToolsHelpers.get_asset_tools()
EAL = u.EditorAssetLibrary


def fresh(name):
    path = ROOT + "/" + name
    if EAL.does_asset_exist(path):
        if not EAL.delete_asset(path):
            raise RuntimeError("could not delete " + path)
        u.SystemLibrary.collect_garbage()
    m = tools.create_asset(name, ROOT, u.Material, u.MaterialFactoryNew())
    if not m:
        raise RuntimeError("could not create " + path)
    return m


class G:
    def __init__(self, m):
        self.m = m
        self.x = -1400
        self.y = 0

    def node(self, cls, **props):
        n = lib.create_material_expression(self.m, cls, self.x, self.y)
        self.y += 140
        for k, v in props.items():
            n.set_editor_property(k, v)
        return n

    def scalar(self, name, value):
        return self.node(u.MaterialExpressionScalarParameter, parameter_name=name, default_value=value)

    def vector(self, name, value):
        return self.node(u.MaterialExpressionVectorParameter, parameter_name=name, default_value=u.LinearColor(*value))

    def link(self, a, b, pin, out=""):
        if not lib.connect_material_expressions(a, out, b, pin):
            raise RuntimeError("link failed -> %s on %s" % (pin, b.get_name()))

    def custom(self, code, inputs, out_type=u.CustomMaterialOutputType.CMOT_FLOAT3):
        c = self.node(u.MaterialExpressionCustom, code=code, output_type=out_type)
        pins = []
        for name, _ in inputs:
            pin = u.CustomInput()
            pin.set_editor_property("input_name", name)
            pins.append(pin)
        c.set_editor_property("inputs", pins)
        for name, src in inputs:
            self.link(src, c, name)
        return c

    def exposure_safe(self, value):
        e = self.node(u.MaterialExpressionEyeAdaptationInverse)
        for pin in ("LightValue", "Light Value", "LightValueInput"):
            if lib.connect_material_expressions(value, "", e, pin):
                return e
        raise RuntimeError("EyeAdaptationInverse pin not found")


def finish(m):
    lib.recompile_material(m)
    EAL.save_loaded_asset(m)
    log("fx: built " + m.get_path_name())


def unlit(m, blend):
    m.set_editor_property("shading_model", u.MaterialShadingModel.MSM_UNLIT)
    m.set_editor_property("blend_mode", blend)
    m.set_editor_property("two_sided", True)


def usage(m, *flags):
    for f in flags:
        try:
            m.set_editor_property(f, True)
        except Exception as ex:  # noqa: BLE001
            log("fx: usage %s: %s" % (f, ex))


def build():
    # ---------------- particles (additive, per-instance RGB + intensity)
    m = fresh("M_FX_Particle")
    unlit(m, u.BlendMode.BLEND_ADDITIVE)
    g = G(m)
    color = g.node(u.MaterialExpressionPerInstanceCustomData3Vector, data_index=0)
    inten = g.node(u.MaterialExpressionPerInstanceCustomData, data_index=3, const_default_value=1.0)
    c = g.custom("float ndv = saturate(abs(dot(Parameters.WorldNormal, Parameters.CameraVector)));\n"
                 "return Color * Intensity * Glow * (0.2 + pow(ndv, Softness));",
                 [("Color", color), ("Intensity", inten), ("Softness", g.scalar("Softness", 1.4)), ("Glow", g.scalar("Glow", 0.85))])
    lib.connect_material_property(g.exposure_safe(c), "", u.MaterialProperty.MP_EMISSIVE_COLOR)
    usage(m, "used_with_instanced_static_meshes")
    finish(m)

    # ---------------- confetti / chips (lit, per-instance colour)
    m = fresh("M_FX_Confetti")
    m.set_editor_property("two_sided", True)
    g = G(m)
    color = g.node(u.MaterialExpressionPerInstanceCustomData3Vector, data_index=0)
    lib.connect_material_property(color, "", u.MaterialProperty.MP_BASE_COLOR)
    lib.connect_material_property(g.node(u.MaterialExpressionConstant, r=0.55), "", u.MaterialProperty.MP_ROUGHNESS)
    usage(m, "used_with_instanced_static_meshes")
    finish(m)

    # ---------------- ring: gear ring or brass clock face
    m = fresh("M_FX_Ring")
    unlit(m, u.BlendMode.BLEND_ADDITIVE)
    g = G(m)
    ins = [("UV", g.node(u.MaterialExpressionTextureCoordinate)), ("Tint", g.vector("Tint", (1.0, 0.8, 0.35, 1))),
           ("Intensity", g.scalar("Intensity", 6.0)), ("Radius", g.scalar("Radius", 0.8)), ("Thickness", g.scalar("Thickness", 0.06)),
           ("Fill", g.scalar("Fill", 0.1)), ("Fade", g.scalar("Fade", 1.0)), ("Style", g.scalar("Style", 0.0)),
           ("Hand", g.scalar("Hand", 0.0)), ("Time", g.node(u.MaterialExpressionTime))]
    code = r'''
float2 p = UV * 2 - 1; float d = length(p);
float ring = exp(-pow((d - Radius) / max(Thickness, 0.002), 2));
float a = atan2(p.y, p.x);
float teeth = 0.7 + 0.3 * step(0.5, frac(a / 6.28318 * 20 + Time * 0.3));          // gear teeth
float inner = saturate(1 - d / max(Radius, 0.01)) * Fill * (0.7 + 0.3 * sin(d * 30 - Time * 8));
float face = 0;
if (Style > 1.5)
{
    teeth = 1;            // soft plain ring: no gear teeth, no ripple fill
    inner = 0;
    ring = exp(-pow((d - Radius) / max(Thickness, 0.002), 2)) + 0.25 * exp(-pow((d - Radius * 0.85) / max(Thickness * 2.5, 0.002), 2));
}
else if (Style > 0.5)
{
    float f = frac(a / 6.28318 * 12 + 0.25);
    float ticks = smoothstep(0.07, 0.0, min(f, 1 - f)) * step(Radius * 0.74, d) * step(d, Radius * 0.9);
    float th = Hand * 6.28318;
    float2 h = float2(sin(th), -cos(th));
    float along = dot(p, h);
    float perp = abs(p.x * h.y - p.y * h.x);
    float hand = step(0, along) * step(along, Radius * 0.7) * smoothstep(0.035, 0.0, perp);
    float hub = smoothstep(0.07, 0.04, d);
    face = (ticks + hand * 1.4 + hub) * 1.6 + saturate(1 - d / max(Radius, 0.01)) * 0.12;
    teeth = 1;
}
return Tint * Intensity * 0.11 * (ring * teeth + inner + face) * Fade * step(d, 1);
'''
    c = g.custom(code, ins)
    lib.connect_material_property(g.exposure_safe(c), "", u.MaterialProperty.MP_EMISSIVE_COLOR)
    finish(m)

    # ---------------- ghost / afterimage (warm, soft)
    m = fresh("M_FX_Ghost")
    unlit(m, u.BlendMode.BLEND_ADDITIVE)
    g = G(m)
    c = g.custom("float ndv = saturate(abs(dot(Parameters.WorldNormal, Parameters.CameraVector)));\n"
                 "float rim = pow(1 - ndv, 2.0);\n"
                 "float twinkle = 0.85 + 0.15 * sin(WorldPos.z * 0.2 + Time * 9.0);\n"
                 "return Tint * Intensity * 0.2 * (rim + Core) * twinkle * Fade;",
                 [("Tint", g.vector("Tint", (1.0, 0.78, 0.45, 1))), ("Intensity", g.scalar("Intensity", 4.0)),
                  ("Fade", g.scalar("Fade", 1.0)), ("Core", g.scalar("Core", 0.15)),
                  ("WorldPos", g.node(u.MaterialExpressionWorldPosition)), ("Time", g.node(u.MaterialExpressionTime))])
    lib.connect_material_property(g.exposure_safe(c), "", u.MaterialProperty.MP_EMISSIVE_COLOR)
    usage(m, "used_with_skeletal_mesh", "used_with_morph_targets")
    finish(m)

    # ---------------- overlay (fresnel shell: focus highlight, time-lock gold)
    m = fresh("M_FX_Overlay")
    unlit(m, u.BlendMode.BLEND_ADDITIVE)
    g = G(m)
    c = g.custom("float ndv = saturate(abs(dot(Parameters.WorldNormal, Parameters.CameraVector)));\n"
                 "float rim = pow(1 - ndv, 2.5);\n"
                 "float bands = 0.5 + 0.5 * sin(WorldPos.z * 0.12 + Time * (3 + Charge * 8));\n"
                 "return Tint * Intensity * 0.16 * (rim * (1 + Charge * 2) + bands * 0.1 * (0.4 + Charge));",
                 [("Tint", g.vector("Tint", (0.35, 1.0, 0.75, 1))), ("Intensity", g.scalar("Intensity", 5.0)),
                  ("Charge", g.scalar("Charge", 0.0)), ("WorldPos", g.node(u.MaterialExpressionWorldPosition)),
                  ("Time", g.node(u.MaterialExpressionTime))])
    lib.connect_material_property(g.exposure_safe(c), "", u.MaterialProperty.MP_EMISSIVE_COLOR)
    usage(m, "used_with_skeletal_mesh", "used_with_static_lighting")
    finish(m)

    # ---------------- Tock's chain (lit brass links + a glint running along it)
    m = fresh("M_FX_Chain")
    m.set_editor_property("two_sided", True)
    g = G(m)
    uv = g.node(u.MaterialExpressionTextureCoordinate)
    length = g.scalar("Length", 300.0)
    base = g.custom("float link = frac(UV.y * Length / 7.0);\n"
                    "float edge = smoothstep(0.0, 0.15, link) * smoothstep(1.0, 0.85, link);\n"
                    "float side = step(0.5, frac(UV.y * Length / 14.0));\n"
                    "return lerp(float3(0.28, 0.16, 0.05), lerp(float3(0.95, 0.68, 0.28), float3(0.8, 0.55, 0.2), side), edge);",
                    [("UV", uv), ("Length", length)])
    lib.connect_material_property(base, "", u.MaterialProperty.MP_BASE_COLOR)
    lib.connect_material_property(g.node(u.MaterialExpressionConstant, r=0.9), "", u.MaterialProperty.MP_METALLIC)
    lib.connect_material_property(g.node(u.MaterialExpressionConstant, r=0.3), "", u.MaterialProperty.MP_ROUGHNESS)
    glint = g.custom("float s = frac(UV.y * 1.5 - Time * 1.2);\n"
                     "return float3(1.0, 0.8, 0.4) * pow(saturate(1 - abs(s - 0.5) * 6), 3) * 0.5;",
                     [("UV", uv), ("Time", g.node(u.MaterialExpressionTime))])
    lib.connect_material_property(g.exposure_safe(glint), "", u.MaterialProperty.MP_EMISSIVE_COLOR)
    finish(m)

    # ---------------- sensor ray (periscope / Lensling searchlight): soft cone that fades along its length
    m = fresh("M_FX_VisionCone")
    unlit(m, u.BlendMode.BLEND_ADDITIVE)
    g = G(m)
    lp = g.node(u.MaterialExpressionLocalPosition)
    fade = g.node(u.MaterialExpressionDepthFade, fade_distance_default=40.0)
    c = g.custom("float along = saturate(abs(Local.y) / 100.0);\n"
                 "float ndv = saturate(abs(dot(Parameters.WorldNormal, Parameters.CameraVector)));\n"
                 "float edge = pow(1 - ndv, 1.5);\n"
                 "float bands = 0.8 + 0.2 * sin(along * 30.0 - Time * 6.0);\n"
                 "return Tint * Intensity * 0.06 * pow(1 - along, 0.8) * (0.35 + edge) * bands * Depth;",
                 [("Local", lp), ("Tint", g.vector("Tint", (0.35, 1.0, 0.75, 1))), ("Intensity", g.scalar("Intensity", 4.0)),
                  ("Time", g.node(u.MaterialExpressionTime)), ("Depth", fade)])
    lib.connect_material_property(g.exposure_safe(c), "", u.MaterialProperty.MP_EMISSIVE_COLOR)
    finish(m)

    # ---------------- full-screen post process
    m = fresh("M_PP_ShelfLife")
    g = G(m)
    m.set_editor_property("material_domain", u.MaterialDomain.MD_POST_PROCESS)
    try:
        m.set_editor_property("blendable_location", u.BlendableLocation.BL_SCENE_COLOR_AFTER_TONEMAPPING)
    except Exception as ex:  # noqa: BLE001
        log("fx: blendable location: %s" % ex)
    ins = [("Scene", g.node(u.MaterialExpressionSceneTexture, scene_texture_id=u.SceneTextureId.PPI_POST_PROCESS_INPUT0)),
           ("Time", g.node(u.MaterialExpressionTime))]
    for name in ("Speed", "Gravity", "Shock", "ShockRadius", "Rewind", "TimeLock", "Alert", "Flash"):
        ins.append((name, g.scalar(name, 0.0)))
    ins.append(("ShockCenter", g.vector("ShockCenter", (0.5, 0.5, 0, 0))))
    ins.append(("Tint", g.vector("Tint", (1.0, 0.8, 0.45, 1))))
    ins.append(("FlashColor", g.vector("FlashColor", (1, 1, 1, 1))))
    code = r'''
float2 uv = GetViewportUV(Parameters);
float aspect = View.ViewSizeAndInvSize.x * View.ViewSizeAndInvSize.w;
float2 c = uv - 0.5; c.x *= aspect;
float r = length(c);
// gravity shift: a soft swirl that peaks mid-flip
float ang = Gravity * 2.0 * saturate(1 - r * 1.3);
float sn = sin(ang), cs = cos(ang);
float2 cc = float2(c.x * cs - c.y * sn, c.x * sn + c.y * cs);
float2 suv = float2(cc.x / aspect, cc.y) + 0.5;
// stomp ripple
float2 sc = uv - ShockCenter.xy; sc.x *= aspect; float sr = length(sc);
float ring = Shock * exp(-pow((sr - ShockRadius) / 0.05, 2));
suv -= (sr > 1e-4 ? sc / sr : float2(0, 0)) * float2(1 / aspect, 1) * ring * 0.03;
// rewind: a gentle film-gate wobble
suv.x += Rewind * 0.003 * sin(uv.y * 60 + Time * 14);
float blur = Speed * 0.04 * saturate(r * 1.5);
float3 col = 0;
const int N = 8;
[unroll] for (int i = 0; i < N; i++)
{
    float k = i / (float)(N - 1);
    float2 o = (suv - 0.5) * (1 - blur * k) + 0.5;
    col += SceneTextureLookup(ViewportUVToBufferUV(o), 14, true).rgb;
}
col /= N;
// warm ripple glow
col += ring * Tint.rgb * 0.25;
float edge = saturate(r * r * 1.4);
// rewind: warm sepia home-movie with flicker and film scratches
float lum = dot(col, float3(0.3, 0.59, 0.11));
float3 sepia = lum * float3(1.12, 0.9, 0.66);
float flicker = 0.94 + 0.06 * sin(Time * 47.0) * sin(Time * 13.0);
float scratch = step(0.995, frac(sin(floor(uv.x * 220 + floor(Time * 12) * 7.1) * 91.7) * 4373.1)) * 0.25;
col = lerp(col, (sepia + scratch) * flicker, saturate(Rewind));
col *= 1 - edge * saturate(Rewind * 0.5 + Speed * 0.5 + Gravity * 0.35);
// time lock: world drains to warm grey, a brass glow creeps in from the edges and a slow tick pulses
float3 grey = lum * float3(1.02, 0.97, 0.88);
float tick = 0.5 + 0.5 * step(0.5, frac(Time * 1.5));
col = lerp(col, grey, TimeLock * 0.55);
col += float3(1.0, 0.72, 0.3) * edge * TimeLock * (0.18 + 0.06 * tick);
// Watchwork alert: a berry pulse at the edges as suspicion rises
float pulse = 0.6 + 0.4 * sin(Time * (5 + Alert * 6));
col = lerp(col, col * float3(1.1, 0.55, 0.6) + float3(0.12, 0.0, 0.02), edge * Alert * 0.55 * pulse);
// flashes
col += FlashColor.rgb * Flash * (0.25 + 0.75 * saturate(r * 1.4));
return col + Scene.r * 0;
'''
    c = g.custom(code, ins)
    lib.connect_material_property(c, "", u.MaterialProperty.MP_EMISSIVE_COLOR)
    finish(m)


def build_honeycomb():
    # ---------------- gravity wall: mild pulsing honeycomb (additive). Cells per metre via CellsU/CellsV.
    m = fresh("M_FX_Honeycomb")
    unlit(m, u.BlendMode.BLEND_ADDITIVE)
    g = G(m)
    ins = [("UV", g.node(u.MaterialExpressionTextureCoordinate)), ("Tint", g.vector("Tint", (0.62, 0.36, 1.0, 1))),
           ("Intensity", g.scalar("Intensity", 0.55)), ("Depth", g.node(u.MaterialExpressionPixelDepth)), ("CellsU", g.scalar("CellsU", 8.0)), ("CellsV", g.scalar("CellsV", 8.0)),
           ("Time", g.node(u.MaterialExpressionTime))]
    code = r'''
float2 uv = UV * float2(CellsU, CellsV * 0.57735);
const float2 s = float2(1.0, 1.7320508);
float4 hc = floor(float4(uv, uv - float2(0.5, 1.0)) / s.xyxy) + 0.5;
float4 h = float4(uv - hc.xy * s, uv - (hc.zw + 0.5) * s);
bool first = dot(h.xy, h.xy) < dot(h.zw, h.zw);
float2 gv = first ? h.xy : h.zw;
float2 id = first ? hc.xy : hc.zw + 0.5;
float2 a = abs(gv);
float hexd = max(dot(a, s * 0.5), a.x);                       // 0 centre .. 0.5 edge
float edge = smoothstep(0.445, 0.495, hexd);
float rnd = frac(sin(dot(id, float2(12.9898, 78.233))) * 43758.5453);
float wave = 0.5 + 0.5 * sin(Time * 1.8 - (UV.x + UV.y) * 7.0 + rnd * 1.2);   // slow sweep across the wall
float shimmer = 0.85 + 0.15 * sin(Time * 3.0 + rnd * 6.28);
float fill = 0.05 * wave * shimmer;
float border = smoothstep(0.0, 0.12, UV.x) * smoothstep(1.0, 0.88, UV.x) * smoothstep(0.0, 0.12, UV.y) * smoothstep(1.0, 0.88, UV.y);
float nearFade = saturate((Depth - 120.0) / 500.0);            // subtle up close: never a cage over the camera
return Tint * Intensity * (edge * (0.3 + 0.7 * wave) * shimmer + fill) * border * nearFade;
'''
    c = g.custom(code, ins)
    lib.connect_material_property(g.exposure_safe(c), "", u.MaterialProperty.MP_EMISSIVE_COLOR)
    finish(m)


def build_rope():
    # ---------------- Tock's chain rope (ported from GameMechanics M_Rope): lit braid + an energy pulse along it
    m = fresh("M_Rope")
    m.set_editor_property("two_sided", True)
    g = G(m)
    uv = g.node(u.MaterialExpressionTextureCoordinate)
    glow = g.scalar("Energy", 0.0)
    tint = g.vector("Tint", (0.2, 0.75, 1.0, 1))
    t = g.node(u.MaterialExpressionTime)
    base = g.custom(BRAID, [("UV", uv)])
    lib.connect_material_property(base, "", u.MaterialProperty.MP_BASE_COLOR)
    lib.connect_material_property(g.node(u.MaterialExpressionConstant, r=0.55), "", u.MaterialProperty.MP_METALLIC)
    lib.connect_material_property(g.node(u.MaterialExpressionConstant, r=0.45), "", u.MaterialProperty.MP_ROUGHNESS)
    e = g.custom(PULSE, [("UV", uv), ("Energy", glow), ("Tint", tint), ("Time", t)])
    lib.connect_material_property(g.exposure_safe(e), "", u.MaterialProperty.MP_EMISSIVE_COLOR)
    finish(m)


BRAID = r"""
float braid = 0.5 + 0.5 * sin((UV.x * 6.2831 + UV.y * 60.0));
float3 dark = float3(0.16, 0.10, 0.05); float3 light = float3(0.78, 0.56, 0.26);
return lerp(dark, light, braid * braid);
"""
PULSE = r"""
float pulse = pow(0.5 + 0.5 * sin(UV.y * 25 - Time * 30), 8);
return Tint * Energy * 0.12 * (0.15 + pulse * 2);
"""


def main():
    build()
    build_honeycomb()
    build_rope()
    log("fx DONE")


if __name__ == "__main__":
    run_and_maybe_quit(main)
