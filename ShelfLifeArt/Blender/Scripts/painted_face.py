"""
Painted faces for the toys (no 3D face geometry) + soft matte colour gradients.

Face atlas (5 columns x 2 rows, each cell = the same face patch on the model):
  top row (eyes):     0 open | 1 half-closed | 2 blink | 3 happy ^ ^ | 4 surprised
  bottom row (mouth): 0 smile | 1 small open | 2 wide open | 3 "o" | 4 flat
In game the material picks one eye cell and one mouth cell (EyeCell / MouthCell scalar parameters): the mouth
follows the voice-over loudness, the eyes blink and react. Transparent outside the strokes.

STYLES:  "ink"  - dark eyes with white glints, faint rosy cheeks (Pip, painted on the body)
         "glow" - glowing cyan strokes on a dark visor (Tock), emissive

The face patch gets a front-projected UV0 ("UVMap"); every other loop gets (-1, -1) and is masked out.
Gradients are written to a colour attribute "Col" (Blender preview) - in Unreal the same gradient is
computed from the pre-skinned local Z (see Unreal/setup_characters.py), so nothing depends on vertex colours.
"""

import math

import bpy
import numpy as np

COLS, ROWS = 5, 2
CELL_W, CELL_H = 320, 240

STYLES = {
    "ink": {"ink": (0.07, 0.05, 0.05), "glint": (1.0, 1.0, 1.0), "tongue": (0.91, 0.44, 0.48),
            "cheek": (0.98, 0.6, 0.6), "w": 1.0},
    "glow": {"ink": (0.49, 0.96, 0.92), "glint": (0.85, 1.0, 1.0), "tongue": (0.49, 0.96, 0.92),
             "cheek": None, "w": 1.25},
}


def _cover(d):
    return np.clip(0.5 - d, 0.0, 1.0)


def _ellipse(xx, yy, cx, cy, rx, ry):
    k = np.sqrt(((xx - cx) / rx) ** 2 + ((yy - cy) / ry) ** 2)
    return (k - 1.0) * min(rx, ry)


def _arc(xx, yy, cx, cy, r, a0, a1, w):
    ang = np.arctan2(yy - cy, xx - cx)
    mid, half = (a0 + a1) / 2, (a1 - a0) / 2
    da = np.angle(np.exp(1j * (ang - mid)))
    inside = np.abs(da) <= half
    d_ring = np.abs(np.hypot(xx - cx, yy - cy) - r)
    ends = [(cx + r * math.cos(a), cy + r * math.sin(a)) for a in (a0, a1)]
    d_end = np.minimum(*[np.hypot(xx - ex, yy - ey) for ex, ey in ends])
    return np.where(inside, d_ring, d_end) - w / 2


def _layer(img, cov, rgb):
    a = cov[..., None]
    img[..., :3] = img[..., :3] * (1 - a) + np.array(rgb) * a
    img[..., 3] = np.maximum(img[..., 3], cov)


def _cell(col, row, st):
    img = np.zeros((CELL_H, CELL_W, 4), dtype=np.float32)
    yy, xx = np.mgrid[0:CELL_H, 0:CELL_W].astype(np.float32)
    yy = CELL_H - 1 - yy
    F = 1.9                                   # features drawn at design size, scaled up about the cell centre
    xx = CELL_W / 2 + (xx - CELL_W / 2) / F
    yy = CELL_H * 0.5 + (yy - CELL_H * 0.5) / F
    ink, glint, w = st["ink"], st["glint"], st["w"]
    eye_y, eye_dx, mouth_y = 0.6 * CELL_H, 52.0, 0.38 * CELL_H
    if row == 0:
        for sx in (-1, 1):
            cx = CELL_W / 2 + sx * eye_dx
            if col in (0, 4):
                s = 1.25 if col == 4 else 1.0
                _layer(img, _cover(_ellipse(xx, yy, cx, eye_y, 24 * s, 30 * s)), ink)
                _layer(img, _cover(_ellipse(xx, yy, cx - 8 * s, eye_y + 11 * s, 8 * s, 9 * s)), glint)
                _layer(img, _cover(_ellipse(xx, yy, cx + 9 * s, eye_y - 12 * s, 3.5 * s, 3.5 * s)), glint)
            elif col == 1:
                lid = eye_y + 4
                _layer(img, _cover(_ellipse(xx, yy, cx, eye_y, 24, 30)) * (yy < lid), ink)
                _layer(img, _cover(np.abs(yy - lid) - 3.0 * w) * (np.abs(xx - cx) < 27), ink)
                _layer(img, _cover(_ellipse(xx, yy, cx - 7, eye_y - 4, 6, 6)), glint)
            elif col == 2:
                _layer(img, _cover(_arc(xx, yy, cx, eye_y + 22, 26, math.radians(220), math.radians(320), 7 * w)), ink)
            elif col == 3:
                _layer(img, _cover(_arc(xx, yy, cx, eye_y - 14, 24, math.radians(35), math.radians(145), 7 * w)), ink)
    else:
        cx = CELL_W / 2
        if st["cheek"] is not None:
            for sx in (-1, 1):
                d = _ellipse(xx, yy, cx + sx * 78, mouth_y + 12, 15, 8)
                _layer(img, np.clip(-d / 10.0, 0, 1) * 0.4, st["cheek"])
        if col == 0:
            _layer(img, _cover(_arc(xx, yy, cx, mouth_y + 16, 22, math.radians(215), math.radians(325), 6 * w)), ink)
        elif col in (1, 2):
            mw, mh = (16, 10) if col == 1 else (22, 17)
            top = mouth_y + 6
            cov = _cover(_ellipse(xx, yy, cx, top, mw, mh * 1.6)) * (yy <= top)
            _layer(img, cov, ink)
            if st["cheek"] is not None:   # tongue only on the ink style (a glow mouth stays a clean shape)
                _layer(img, _cover(_ellipse(xx, yy, cx, top - mh * 1.25, mw * 0.55, mh * 0.45)) * (cov > 0.5), st["tongue"])
        elif col == 3:
            _layer(img, _cover(_ellipse(xx, yy, cx, mouth_y, 9, 11)), ink)
            if st["cheek"] is None:      # glow "o" as a ring
                _layer(img, _cover(_ellipse(xx, yy, cx, mouth_y, 5, 7)) * 1.0, (0.0, 0.0, 0.0))
                img[..., 3] = np.where(_cover(_ellipse(xx, yy, cx, mouth_y, 5, 7)) > 0.5, 0.0, img[..., 3])
        elif col == 4:
            _layer(img, _cover(_arc(xx, yy, cx, mouth_y - 60, 64, math.radians(80), math.radians(100), 5 * w)), ink)
    img[..., :3] = np.where(img[..., 3:4] > 0, img[..., :3], 0.0)
    return img


def build_atlas(path, style="ink", name="T_Face"):
    st = STYLES[style]
    atlas = np.zeros((ROWS * CELL_H, COLS * CELL_W, 4), dtype=np.float32)
    for row in range(ROWS):
        for col in range(COLS):
            y0 = (1 - row) * CELL_H
            atlas[y0:y0 + CELL_H, col * CELL_W:(col + 1) * CELL_W] = _cell(col, row, st)[::-1]
    img = bpy.data.images.new(name, COLS * CELL_W, ROWS * CELL_H, alpha=True)
    img.pixels[:] = atlas.ravel()
    img.filepath_raw = str(path)
    img.file_format = "PNG"
    img.save()
    return img


def _lerp(a, b, t):
    return tuple(a[i] + (b[i] - a[i]) * t for i in range(3))


def lin(hexc):
    from shelflife_kit import hex_to_linear
    return tuple(hex_to_linear(hexc)[:3])


def apply(ch, face_png, *, face_key, patch, height_m, style="ink", gradients=None, matte=None):
    """
    face_key  material key the face is painted on (its polygons facing front inside the patch)
    patch     (centre_x_cm, bottom_z_cm, width_cm, height_cm) of the face patch on the model
    gradients {material key: (z0_cm, z1_cm, bottom_hex, top_hex)} -> colour attribute + preview material
    matte     {material key: roughness}
    """
    mesh = ch.mesh_obj.data
    k = max(v.co.z for v in mesh.vertices) / (height_m * 100.0)     # mesh units per cm (measured)
    names = [m.name for m in mesh.materials]
    face_i = names.index(ch.mat[face_key].name)
    cx, z0, fw, fh = patch

    for old in list(mesh.uv_layers):          # primitives bring their own UVs: replace them (Unreal reads UV0)
        mesh.uv_layers.remove(old)
    uv = mesh.uv_layers.new(name="UVMap")
    for poly in mesh.polygons:
        cz = poly.center.z / k
        front = poly.material_index == face_i and poly.normal.y < -0.35 and z0 - 2 < cz < z0 + fh + 2
        for li in poly.loop_indices:
            co = mesh.vertices[mesh.loops[li].vertex_index].co / k
            uv.data[li].uv = ((co.x - cx) / fw + 0.5, (co.z - z0) / fh) if front else (-1.0, -1.0)

    gradients = gradients or {}
    grad_idx = {names.index(ch.mat[key].name): g for key, g in gradients.items()}
    col = mesh.color_attributes.new(name="Col", type="FLOAT_COLOR", domain="CORNER")
    for poly in mesh.polygons:
        g = grad_idx.get(poly.material_index)
        for li in poly.loop_indices:
            if g is None:
                col.data[li].color = (1, 1, 1, 1)
                continue
            gz0, gz1, bot, top = g
            z = mesh.vertices[mesh.loops[li].vertex_index].co.z / k
            t = min(max((z - gz0) / (gz1 - gz0), 0.0), 1.0)
            t = t * t * (3 - 2 * t)
            col.data[li].color = (*_lerp(lin(bot), lin(top), t), 1.0)

    img = build_atlas(face_png, style, name=face_png.stem)
    for key in set(gradients) | {face_key}:
        mat = ch.mat[key]
        nt = mat.node_tree
        bsdf = next(n for n in nt.nodes if n.type == "BSDF_PRINCIPLED")
        if matte and key in matte:
            bsdf.inputs["Roughness"].default_value = matte[key]
            if "Coat Weight" in bsdf.inputs:
                bsdf.inputs["Coat Weight"].default_value = 0.0
            if "Specular IOR Level" in bsdf.inputs:
                bsdf.inputs["Specular IOR Level"].default_value = 0.25
        base = None
        if key in gradients:
            vc = nt.nodes.new("ShaderNodeVertexColor")
            vc.layer_name = "Col"
            base = vc.outputs["Color"]
            nt.links.new(base, bsdf.inputs["Base Color"])
        if key == face_key:
            _face_nodes(nt, bsdf, img, base, emissive=style == "glow")


def _face_nodes(nt, bsdf, img, base, emissive):
    N, L = nt.nodes, nt.links

    def m(op, a, b=None):
        n = N.new("ShaderNodeMath")
        n.operation = op
        for i, x in enumerate((a, b)):
            if x is None:
                continue
            if isinstance(x, (int, float)):
                n.inputs[i].default_value = x
            else:
                L.new(x, n.inputs[i])
        return n.outputs[0]

    uvn = N.new("ShaderNodeUVMap")
    uvn.uv_map = "UVMap"
    sep = N.new("ShaderNodeSeparateXYZ")
    L.new(uvn.outputs["UV"], sep.inputs[0])
    u, v = sep.outputs["X"], sep.outputs["Y"]
    mask = m("MULTIPLY", m("MULTIPLY", m("GREATER_THAN", u, 0.0), m("LESS_THAN", u, 1.0)),
             m("MULTIPLY", m("GREATER_THAN", v, 0.0), m("LESS_THAN", v, 1.0)))
    if base is None:
        rgb = N.new("ShaderNodeRGB")
        rgb.outputs[0].default_value = tuple(bsdf.inputs["Base Color"].default_value)
        base = rgb.outputs[0]
    colour, glow = base, None
    for name, row_offset in (("EyeCell", 0.5), ("MouthCell", 0.0)):
        cell = N.new("ShaderNodeValue")
        cell.name = cell.label = name
        cell.outputs[0].default_value = 0.0
        comb = N.new("ShaderNodeCombineXYZ")
        L.new(m("DIVIDE", m("ADD", cell.outputs[0], u), float(COLS)), comb.inputs["X"])
        L.new(m("ADD", m("MULTIPLY", v, 0.5), row_offset), comb.inputs["Y"])
        tex = N.new("ShaderNodeTexImage")
        tex.image = img
        tex.extension = "CLIP"
        L.new(comb.outputs[0], tex.inputs["Vector"])
        alpha = m("MULTIPLY", tex.outputs["Alpha"], mask)
        mix = N.new("ShaderNodeMix")
        mix.data_type = "RGBA"
        L.new(alpha, mix.inputs["Factor"])
        L.new(colour, mix.inputs[6])
        L.new(tex.outputs["Color"], mix.inputs[7])
        colour = mix.outputs[2]
        glow = alpha if glow is None else m("MAXIMUM", glow, alpha)
    L.new(colour, bsdf.inputs["Base Color"])
    if emissive:
        L.new(colour, bsdf.inputs["Emission Color"])
        L.new(m("MULTIPLY", glow, 4.0), bsdf.inputs["Emission Strength"])
