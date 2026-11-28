"""
Shelf Life shared Blender kit — one source of truth for every prop.

Keeps all assets in the same whimsical-fantasy language (Docs/01 and Docs/09):
  * the approved palette and the shared material family (identical names/values
    in every .blend, so Unreal material instances map 1:1),
  * the bevel / smoothing style (soft bevels, broad forms, no surface noise),
  * the scene setup (metric, origin = footprint centre on the floor, front = -Y),
  * the verified Unreal export (one combined mesh, transforms baked into the
    vertices — UE 5.8 Interchange ignores the FBX object scale otherwise).

Prop scripts do:   from shelflife_kit import Asset, ...
Geometry is built with bmesh (no editor-context operators), so it runs headless.
"""

import math
from pathlib import Path

import bmesh
import bpy
from mathutils import Matrix, Vector

# ===========================================================================
# Palette + material family (Docs/09 §1, Docs/01 "Visual and gameplay rules")
# ===========================================================================
PALETTE = {
    "teal": "#386F70",    # Bellwether teal — painted wood and fabric
    "ink": "#263B56",     # Deep ink blue — secondary paint, shadow accents
    "cream": "#F2DDB2",   # Warm cream — ceramic, clock faces, labels
    "brass": "#C58A3A",   # Aged brass — trim, keys, hinges
    "berry": "#B65358",   # Berry red — small focal accents
    "walnut": "#593B2D",  # Walnut — dark wood
    "mint": "#8DD6B0",    # Enchanted mint — tiny magical glow only
    # --- Extended palette (art direction v0.3: brighter, toy-scale world) ---
    "oak": "#A8723F",         # light plank wood (floors, shelves)
    "plum": "#6B4A9B",        # gift paper, curtains, secondary fabric
    "gold": "#E8B23A",        # ribbons, finials, bright trim
    "glass": "#BFE3EA",       # display glass (translucent in Unreal)
    "nightsky": "#3D5FA8",    # moonlit window panes (soft glow)
    "fairy": "#FFD27F",       # fairy-light bulbs (glow)
    "fox": "#EE840F",         # Pip: golden fox fur
    "foxcream": "#FFF3E2",    # Pip: muzzle, chest, tail tip
    "cloth": "#F6F1E7",       # Pip: gi
    "robotwhite": "#EEF2F7",  # Tock: glossy shell
    "robotblue": "#2F7FD9",   # Tock: glossy trim, headphones, base
    "visor": "#15181F",       # Tock: face visor, arm joints, clock face
    "glowcyan": "#7CF4EA",    # Tock: eyes and smile (glow)
    "clockrim": "#B54ECB",    # Tock: belly clock rim
    "toyred": "#E2332B",      # Tock: clock hands; Pip: scarf and tie; toy red accents
    "shirtblue": "#5B9BE0",   # Pip: shirt
    "shortsgrey": "#8C8F96",  # Pip: shorts
    "glovegrey": "#4E5258",   # Pip: gloves, ear tips
    "leather": "#7B4A28",     # Pip: belt and pouch; satchels, straps
    "leaf": "#5E9E57",        # plants
    "pine": "#2E6B4F",        # Christmas tree needles
    "blush": "#F4A0A6",       # Pip's cheeks, soft pink accents
    "paper": "#FBF4E4",       # drawings, labels, pennants
    "mirror": "#DCE8EE",      # mirror glass (high metallic)
    "coatred": "#B8402E",     # Pip v0.8: adventurer coat
    "coatdark": "#3B2620",    # Pip: coat trim, cuffs, brows
    "mustard": "#E8A93A",     # Pip: neckerchief (matte, unlike gold)
    "shortsbrown": "#5C3D2B", # Pip: shorts
    "bootbrown": "#3F2A20",   # Pip: boots
    "iris": "#6B3F22",        # Pip: warm brown eyes
    "mushcap": "#E8302A",     # Pip (mushroom): glossy orange-red cap
    "mushbody": "#F7ECD8",    # Pip (mushroom): warm yellow body
    "mushgill": "#F2E1C2",    # Pip (mushroom): cap underside / gills
    "spotblue": "#4AA8FF",    # Pip (mushroom): ringed cap spots (unused in the classic toadstool look)
    "spotwhite": "#FFFFFF",   # Pip (mushroom): pure white cap spots
    "tongue": "#E9707A",      # Pip (mushroom): little tongue in the open smile
}

# World scale: the shop is built at WORLD_SCALE x real size so the toys
# (Pip ~0.75 m, Tock ~0.85 m in engine) feel small in a huge world.
WORLD_SCALE = 4.0

# key: (material name, palette colour, metallic, roughness, emission strength)
MATERIAL_SPECS = {
    "walnut": ("M_Wood_Walnut", "walnut", 0.0, 0.55, 0.0),
    "teal": ("M_Paint_Teal", "teal", 0.0, 0.55, 0.0),
    "ink": ("M_Paint_InkBlue", "ink", 0.0, 0.55, 0.0),
    "brass": ("M_Brass_Aged", "brass", 0.65, 0.35, 0.0),
    "cream": ("M_Ceramic_Cream", "cream", 0.0, 0.7, 0.0),
    "berry": ("M_Accent_Berry", "berry", 0.0, 0.5, 0.0),
    # Subtle in Blender; made properly emissive in the Unreal material instance.
    "mint": ("M_Enchanted_Mint", "mint", 0.0, 0.5, 0.6),
    "oak": ("M_Wood_Oak", "oak", 0.0, 0.55, 0.0),
    "plum": ("M_Paint_Plum", "plum", 0.0, 0.5, 0.0),
    "gold": ("M_Gold", "gold", 0.85, 0.3, 0.0),
    "glass": ("M_Glass", "glass", 0.0, 0.05, 0.0),
    "nightsky": ("M_Night_Window", "nightsky", 0.0, 0.4, 0.5),
    "fairy": ("M_Fairy_Light", "fairy", 0.0, 0.4, 2.0),
    "fox": ("M_Fox_Orange", "fox", 0.0, 0.6, 0.0),
    "foxcream": ("M_Fox_Cream", "foxcream", 0.0, 0.7, 0.0),
    "cloth": ("M_Cloth_White", "cloth", 0.0, 0.8, 0.0),
    "robotwhite": ("M_Robot_White", "robotwhite", 0.0, 0.25, 0.0),
    "robotblue": ("M_Robot_Blue", "robotblue", 0.1, 0.3, 0.0),
    "visor": ("M_Robot_Visor", "visor", 0.2, 0.12, 0.0),
    "glowcyan": ("M_Glow_Cyan", "glowcyan", 0.0, 0.4, 1.5),
    "clockrim": ("M_Clock_Rim", "clockrim", 0.3, 0.3, 0.0),
    "toyred": ("M_Toy_Red", "toyred", 0.0, 0.4, 0.0),
    "shirtblue": ("M_Cloth_Blue", "shirtblue", 0.0, 0.8, 0.0),
    "shortsgrey": ("M_Cloth_Grey", "shortsgrey", 0.0, 0.85, 0.0),
    "glovegrey": ("M_Glove_Grey", "glovegrey", 0.0, 0.7, 0.0),
    "leather": ("M_Leather_Brown", "leather", 0.0, 0.6, 0.0),
    "leaf": ("M_Plant_Leaf", "leaf", 0.0, 0.6, 0.0),
    "pine": ("M_Plant_Pine", "pine", 0.0, 0.7, 0.0),
    "blush": ("M_Toy_Blush", "blush", 0.0, 0.6, 0.0),
    "paper": ("M_Paper", "paper", 0.0, 0.85, 0.0),
    "mirror": ("M_Mirror", "mirror", 1.0, 0.05, 0.0),
    "coatred": ("M_Cloth_CoatRed", "coatred", 0.0, 0.75, 0.0),
    "coatdark": ("M_Cloth_CoatDark", "coatdark", 0.0, 0.7, 0.0),
    "mustard": ("M_Cloth_Mustard", "mustard", 0.0, 0.8, 0.0),
    "shortsbrown": ("M_Cloth_ShortsBrown", "shortsbrown", 0.0, 0.85, 0.0),
    "bootbrown": ("M_Leather_Boot", "bootbrown", 0.0, 0.45, 0.0),
    "iris": ("M_Eye_Iris", "iris", 0.0, 0.2, 0.0),
    "mushcap": ("M_Mush_Cap", "mushcap", 0.0, 0.25, 0.0),
    "mushbody": ("M_Mush_Body", "mushbody", 0.0, 0.35, 0.0),
    "mushgill": ("M_Mush_Gill", "mushgill", 0.0, 0.7, 0.0),
    "spotblue": ("M_Mush_SpotBlue", "spotblue", 0.0, 0.3, 0.0),
    "spotwhite": ("M_Mush_SpotWhite", "spotwhite", 0.0, 0.4, 0.0),
    "tongue": ("M_Mush_Tongue", "tongue", 0.0, 0.4, 0.0),
}

# Style constants — use these instead of ad-hoc numbers so props match.
BEVEL_WOOD = 0.015    # large wooden / painted boxes
BEVEL_MED = 0.006     # mid-size trim, boards
BEVEL_FINE = 0.003    # brass details, small parts
AUTO_SMOOTH_DEG = 35.0


def srgb_to_linear(c):
    return c / 12.92 if c <= 0.04045 else ((c + 0.055) / 1.055) ** 2.4


def hex_to_linear(hex_str):
    h = hex_str.lstrip("#")
    return tuple(srgb_to_linear(int(h[i:i + 2], 16) / 255.0) for i in (0, 2, 4)) + (1.0,)


def make_materials():
    mats = {}
    for key, (name, colour, metallic, roughness, emission) in MATERIAL_SPECS.items():
        mat = bpy.data.materials.get(name) or bpy.data.materials.new(name)
        mat.use_nodes = True
        bsdf = next(n for n in mat.node_tree.nodes if n.type == "BSDF_PRINCIPLED")
        rgba = hex_to_linear(PALETTE[colour])
        bsdf.inputs["Base Color"].default_value = rgba
        bsdf.inputs["Metallic"].default_value = metallic
        bsdf.inputs["Roughness"].default_value = roughness
        if emission > 0:
            bsdf.inputs["Emission Color"].default_value = rgba
            bsdf.inputs["Emission Strength"].default_value = emission
        mat.diffuse_color = rgba  # solid-view colour
        mats[key] = mat
    return mats


# ===========================================================================
# bmesh geometry helpers. All take an optional `matrix` applied to the new
# verts (built around a local origin), and return the new verts.
# ===========================================================================
ROT_X90 = Matrix.Rotation(math.radians(90), 4, "X")  # +Z-axis primitive -> faces -Y


def new_bm():
    bm = bmesh.new()
    bm.loops.layers.uv.new("UVMap")
    return bm


def _new_verts(bm, before):
    return [v for v in bm.verts if v not in before]


def _place(bm, verts, matrix=None, center=None):
    if matrix is not None:
        bmesh.ops.transform(bm, matrix=matrix, verts=verts)
    if center is not None:
        bmesh.ops.translate(bm, vec=Vector(center), verts=verts)
    return verts


def bevel_sharp_edges(bm, geom_verts, width, segments, min_angle_deg=30.0):
    """Bevel only the hard edges among the given verts (keeps curved sides clean)."""
    vset = set(geom_verts)
    edges = [
        e for e in bm.edges
        if e.verts[0] in vset and e.verts[1] in vset
        and e.is_manifold and e.calc_face_angle(0.0) > math.radians(min_angle_deg)
    ]
    if edges:
        bmesh.ops.bevel(
            bm, geom=edges, offset=width, offset_type="OFFSET", segments=segments,
            profile=0.5, affect="EDGES", clamp_overlap=True,
        )


def add_box(bm, size, center=(0, 0, 0), bevel=0.0, segments=3, matrix=None):
    before = set(bm.verts)
    res = bmesh.ops.create_cube(bm, size=1.0, calc_uvs=True)
    bmesh.ops.scale(bm, vec=Vector(size), verts=res["verts"])
    if bevel > 0:
        bevel_sharp_edges(bm, res["verts"], bevel, segments)
    return _place(bm, _new_verts(bm, before), matrix, center)


def add_ellipsoid(bm, size, center=(0, 0, 0), segs=32, rings=16, matrix=None):
    before = set(bm.verts)
    res = bmesh.ops.create_uvsphere(bm, u_segments=segs, v_segments=rings, radius=0.5, calc_uvs=True)
    bmesh.ops.scale(bm, vec=Vector(size), verts=res["verts"])
    return _place(bm, _new_verts(bm, before), matrix, center)


def add_cylinder(bm, radius, depth, center=(0, 0, 0), segs=32, bevel=0.0,
                 radius_top=None, matrix=None):
    """Upright (Z-axis) cylinder or cone frustum, centred on `center`."""
    before = set(bm.verts)
    res = bmesh.ops.create_cone(
        bm, cap_ends=True, cap_tris=True, segments=segs, radius1=radius,
        radius2=radius if radius_top is None else radius_top, depth=depth, calc_uvs=True,
    )
    if bevel > 0:
        bevel_sharp_edges(bm, res["verts"], bevel, 2)
    return _place(bm, _new_verts(bm, before), matrix, center)


def add_cylinder_front(bm, radius, depth, center, segs=48, bevel=0.0):
    """Cylinder whose axis points along Y (cap faces -Y)."""
    return add_cylinder(bm, radius, depth, center, segs, bevel, matrix=ROT_X90)


def add_rod(bm, p0, p1, radius, radius_end=None, segs=16, bevel=0.0):
    """Cylinder (or taper) from point p0 to point p1."""
    p0, p1 = Vector(p0), Vector(p1)
    axis = p1 - p0
    rot = Vector((0, 0, 1)).rotation_difference(axis.normalized()).to_matrix().to_4x4()
    # create_cone: radius1 at -Z end, radius2 at +Z end
    return add_cylinder(bm, radius, axis.length, (p0 + p1) / 2, segs, bevel,
                        radius_top=radius_end, matrix=rot)


def add_lathe(bm, profile, segs=32, center=(0, 0, 0), matrix=None, cap_open_ends=True):
    """Surface of revolution around Z. profile = [(radius, z), ...] bottom -> top.
    A radius of 0 makes a pole. Open ends with radius > 0 are capped (n-gon,
    triangulated on finish) when cap_open_ends is True."""
    rings = []
    for r, z in profile:
        if r < 1e-6:
            rings.append([bm.verts.new((0, 0, z))])
        else:
            rings.append([bm.verts.new((r * math.cos(2 * math.pi * i / segs),
                                        r * math.sin(2 * math.pi * i / segs), z))
                          for i in range(segs)])
    for a, b in zip(rings, rings[1:]):
        if len(a) == 1 and len(b) == 1:
            continue
        if len(a) == 1:
            for i in range(segs):
                bm.faces.new((a[0], b[i], b[(i + 1) % segs]))
        elif len(b) == 1:
            for i in range(segs):
                bm.faces.new((a[(i + 1) % segs], a[i], b[0]))
        else:
            for i in range(segs):
                i1 = (i + 1) % segs
                bm.faces.new((a[i], a[i1], b[i1], b[i]))
    if cap_open_ends:
        if len(rings[0]) > 1:
            bm.faces.new(list(reversed(rings[0])))
        if len(rings[-1]) > 1:
            bm.faces.new(rings[-1])
    verts = [v for r in rings for v in r]
    return _place(bm, verts, matrix, center)


def add_ring(bm, rx, ry, tube_r, matrix=None, arc=None, segs=64, tube_segs=12):
    """Torus following an ellipse (rx, ry) in the local XY plane, round tube.
    arc=(a0, a1) in radians makes an open arc with capped ends."""
    closed = arc is None
    a0, a1 = (0.0, 2 * math.pi) if closed else arc
    n = segs if closed else segs + 1
    rings = []
    for i in range(n):
        t = a0 + (a1 - a0) * i / segs
        p = Vector((rx * math.cos(t), ry * math.sin(t), 0))
        nrm = Vector((math.cos(t) / rx, math.sin(t) / ry, 0)).normalized()
        rings.append([bm.verts.new(p + nrm * (tube_r * math.cos(2 * math.pi * j / tube_segs))
                                   + Vector((0, 0, tube_r * math.sin(2 * math.pi * j / tube_segs))))
                      for j in range(tube_segs)])
    for i in range(n if closed else n - 1):
        r0, r1 = rings[i], rings[(i + 1) % n]
        for j in range(tube_segs):
            j1 = (j + 1) % tube_segs
            bm.faces.new((r0[j], r1[j], r1[j1], r0[j1]))
    if not closed:
        bm.faces.new(list(reversed(rings[0])))
        bm.faces.new(rings[-1])
    verts = [v for r in rings for v in r]
    return _place(bm, verts, matrix)


def add_star(bm, outer_r, inner_r, thickness, matrix=None, points=5, dome=0.35):
    """Extruded star in the local XZ plane facing -Y, centred at the origin.
    Used for the enchanted-mint rune on every prop (the shared magic motif)."""
    outline = []
    for i in range(points * 2):
        a = math.pi / 2 + math.pi * i / points
        r = outer_r if i % 2 == 0 else inner_r
        outline.append((r * math.cos(a), r * math.sin(a)))
    half = thickness / 2
    front = [bm.verts.new((x, -half, z)) for x, z in outline]
    back = [bm.verts.new((x, half, z)) for x, z in outline]
    fc = bm.verts.new((0, -half - thickness * dome, 0))  # slight dome on the face
    bc = bm.verts.new((0, half, 0))
    n = len(outline)
    for i in range(n):
        i1 = (i + 1) % n
        bm.faces.new((fc, front[i1], front[i]))
        bm.faces.new((bc, back[i], back[i1]))
        bm.faces.new((front[i], front[i1], back[i1], back[i]))
    return _place(bm, front + back + [fc, bc], matrix)


# Convenience matrices -------------------------------------------------------
def T(x, y, z):
    return Matrix.Translation((x, y, z))


def RX(deg):
    return Matrix.Rotation(math.radians(deg), 4, "X")


def RY(deg):
    return Matrix.Rotation(math.radians(deg), 4, "Y")


def RZ(deg):
    return Matrix.Rotation(math.radians(deg), 4, "Z")


FACE_UP = RX(-90)  # star/front-facing (-Y) shapes -> facing +Z (lying on a top surface)


def add_leaf(bm, length, width, thickness=0.006, curl=0.0, matrix=None, stations=14):
    """Pointed leaf blade in the local XZ plane (broad face toward -Y), base at the
    origin, growing along +Z. Diamond cross-section gives a soft midrib.
    curl > 0 arches the blade toward +X (use the matrix to mirror/tilt)."""
    rings = []
    for i in range(stations + 1):
        t = i / stations
        s = max(math.sin(math.pi * min(t, 0.999)) ** 0.75, 0.02)  # pointed at both ends
        hw, ht = width / 2 * s, thickness / 2 * max(s, 0.15)
        cx, cz = curl * t * t, length * t
        rings.append([bm.verts.new((cx - hw, 0, cz)), bm.verts.new((cx, -ht, cz)),
                      bm.verts.new((cx + hw, 0, cz)), bm.verts.new((cx, ht, cz))])
    for a, b in zip(rings, rings[1:]):
        for j in range(4):
            j1 = (j + 1) % 4
            bm.faces.new((a[j], a[j1], b[j1], b[j]))
    bm.faces.new(list(reversed(rings[0])))
    bm.faces.new(rings[-1])
    return _place(bm, [v for r in rings for v in r], matrix)


# ===========================================================================
# Asset builder: scene setup -> parts -> report -> save .blend -> export FBX
# ===========================================================================
class Asset:
    """
    asset = Asset("SM_Lamp_Table_A", folder="Props/Shared", root=ROOT)
    asset.part("Lamp_Base", bm, "walnut")
    asset.finish(targets={"z": 0.28})
    """

    def __init__(self, name, folder, root):
        self.name = name
        self.root = Path(root).resolve()
        self.blend_path = self.root / "Blender" / folder / f"{name}.blend"
        kind = ("Characters" if name.startswith("SK_")
                else "Environment" if name.startswith("SM_Env_") else "Props")
        self.fbx_path = self.root / "Exports" / "FBX" / kind / f"{name}.fbx"

        bpy.ops.wm.read_factory_settings(use_empty=True)
        self.scene = bpy.context.scene
        us = self.scene.unit_settings
        us.system, us.scale_length, us.length_unit = "METRIC", 1.0, "METERS"
        self.exp_col = bpy.data.collections.new(f"EXP_{name}")
        self.ref_col = bpy.data.collections.new("REF_NonExport")
        self.scene.collection.children.link(self.exp_col)
        self.scene.collection.children.link(self.ref_col)
        self.mat = make_materials()

    def part(self, name, bm, mat_key, smooth=True, auto_smooth_deg=AUTO_SMOOTH_DEG):
        """Turn a bmesh into an object in the export collection, origin at world 0."""
        bmesh.ops.remove_doubles(bm, verts=bm.verts, dist=1e-6)
        ngons = [f for f in bm.faces if len(f.verts) > 4]
        if ngons:  # triangulate n-gons so the FBX carries tangents for every mesh
            bmesh.ops.triangulate(bm, faces=ngons)
        bmesh.ops.recalc_face_normals(bm, faces=bm.faces)
        mesh = bpy.data.meshes.new(name)
        bm.to_mesh(mesh)
        bm.free()
        mesh.materials.append(self.mat[mat_key])
        if smooth:
            mesh.shade_smooth()
            mesh.set_sharp_from_angle(angle=math.radians(auto_smooth_deg))
        else:
            mesh.shade_flat()
        obj = bpy.data.objects.new(name, mesh)
        self.exp_col.objects.link(obj)
        return obj

    def bounds(self):
        objs = list(self.exp_col.objects)
        pts = [o.matrix_world @ Vector(c) for o in objs for c in o.bound_box]
        mn = Vector((min(p.x for p in pts), min(p.y for p in pts), min(p.z for p in pts)))
        mx = Vector((max(p.x for p in pts), max(p.y for p in pts), max(p.z for p in pts)))
        return mn, mx

    def finish(self, targets=None, tol=0.02, fit=None, on_floor=True):
        """Report, check `targets` ({'x'|'y'|'z': metres}), save .blend, export FBX.
        fit={'z': 1.4} uniformly rescales the whole asset (about the origin) so that
        dimension hits the value — used to put props at world scale (WORLD_SCALE x
        real size) without re-authoring them. on_floor=False skips the Z=0 check
        (floor tiles, hanging pieces)."""
        objs = list(self.exp_col.objects)
        if fit:
            (axis, want), = fit.items()
            mn, mx = self.bounds()
            f = want / getattr(mx - mn, axis)
            for o in objs:
                o.data.transform(Matrix.Scale(f, 4))
            print(f"[{self.name}] scaled x{f:.3f} to world size")
            targets = dict(fit, **(targets or {}))
        mn, mx = self.bounds()
        dims = mx - mn
        tris = sum(sum(len(p.vertices) - 2 for p in o.data.polygons) for o in objs)
        tag = f"[{self.name}]"
        print(f"{tag} objects: {len(objs)}  triangles: {tris}")
        print(f"{tag} bounds min {tuple(round(v, 4) for v in mn)}  max {tuple(round(v, 4) for v in mx)}")
        print(f"{tag} size W x D x H = {dims.x:.3f} x {dims.y:.3f} x {dims.z:.3f} m")
        ok = abs(mn.z) < 1e-4 or not on_floor
        if not ok:
            print(f"{tag} FAIL: base is not on the floor (min Z = {mn.z:.4f})")
        for axis, want in (targets or {}).items():
            got = getattr(dims, axis)
            good = abs(got - want) <= tol
            ok &= good
            print(f"{tag} {axis.upper()} {got:.3f} vs target {want:.3f} (tol {tol}) {'ok' if good else 'OUT OF RANGE'}")
        print(f"{tag} bounds check: {'PASS' if ok else 'FAIL'}")

        self.blend_path.parent.mkdir(parents=True, exist_ok=True)
        self.fbx_path.parent.mkdir(parents=True, exist_ok=True)
        bpy.ops.wm.save_as_mainfile(filepath=str(self.blend_path))
        self._export_fbx(objs)
        print(f"{tag} saved {self.blend_path}")
        print(f"{tag} exported {self.fbx_path}")
        return ok

    def _export_fbx(self, objs):
        # The .blend keeps separate, editable parts. Unreal gets ONE combined mesh
        # with one material slot per material, so no importer option is needed.
        combined_mesh = bpy.data.meshes.new(self.name)
        slot_of = {}
        cbm = bmesh.new()
        for o in objs:
            before = set(cbm.faces)
            cbm.from_mesh(o.data)
            mat = o.data.materials[0]
            if mat.name not in slot_of:
                slot_of[mat.name] = len(combined_mesh.materials)
                combined_mesh.materials.append(mat)
            for f in cbm.faces:
                if f not in before:
                    f.material_index = slot_of[mat.name]
        cbm.to_mesh(combined_mesh)
        cbm.free()
        combined = bpy.data.objects.new(self.name, combined_mesh)
        self.scene.collection.objects.link(combined)
        # A just-linked object isn't in view_layer.objects until the layer is
        # refreshed — without this the selection (and the FBX) can come out empty.
        bpy.context.view_layer.update()
        if combined.name not in bpy.context.view_layer.objects:
            raise RuntimeError(f"{self.name}: export object missing from the view layer")
        for o in bpy.context.view_layer.objects:
            o.select_set(o is combined)
        bpy.context.view_layer.objects.active = combined
        bpy.ops.export_scene.fbx(
            filepath=str(self.fbx_path),
            use_selection=True,
            object_types={"MESH"},
            axis_forward="-X",
            axis_up="Z",
            apply_unit_scale=True,
            global_scale=1.0,
            apply_scale_options="FBX_SCALE_NONE",
            # Bake unit scale + axis conversion into the vertices (cm, no object
            # transform). Verified with SM_Clock_Mantel_A in UE 5.8: correct size,
            # dial faces +X. Without it Interchange imported 100x too small.
            bake_space_transform=True,
            use_mesh_modifiers=True,
            mesh_smooth_type="FACE",
            add_leaf_bones=False,
            use_tspace=True,
            path_mode="AUTO",
        )
        bpy.data.objects.remove(combined)
        bpy.data.meshes.remove(combined_mesh)


def root_from_argv(default_file):
    import sys
    argv = sys.argv[sys.argv.index("--") + 1:] if "--" in sys.argv else []
    return Path(argv[0]).resolve() if argv else Path(default_file).resolve().parents[2]
