"""
Shelf Life — dressed Clock Gallery: /Game/Maps/L_ClockGallery (rebuilt every run).

Docs/03 layout (metres from the south-west corner, X = east, Y = north) built from
the environment kit at world scale (4x): 11 m ceiling, giant furniture, toy clutter,
real device art and the playable Borrowed Gaze puzzle (C++ gameplay actors:
Lensling camera, pendulum brake, crank, key cabinet, winding key, shutter exit,
tremor mat, gravity zone, safe displays, co-op director). v0.4 review fixes:
ladder rests on one shelf unit, gifts gathered under a Christmas tree, shutter
doorway moved off the corner pillar, varied wall art (fewer clocks/frames, kept
clear of curtains), east windows no longer hidden behind shelves, and a cosy
lighting pass (post process, moonlight shafts, warm practicals).

FACING: script-imported assets face **+Y** in Unreal (Blender -Y). face("S") etc.
gives the yaw that turns an asset's front toward a compass direction (north = +Y).
"""

import math
import os
import sys

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))

import unreal  # noqa: E402

import json  # noqa: E402
import os  # noqa: E402

# ---- Designer edits survive rebuilds (playtest: "keep any level adjustments I make").
# Every build records where the SCRIPT put each actor (BUILT_SNAP). On the next build, any actor whose transform in
# the saved map differs from that record was moved by hand: its transform is stored in DESIGNER_FILE and re-applied
# after every rebuild from then on. Actors the designer ADDS go in an outliner folder starting with "Designer" -
# the rebuild leaves those alone. (Player starts are never rebuilt at all.)
_HERE = os.path.dirname(os.path.abspath(__file__))
BUILT_SNAP = os.path.join(_HERE, "clock_gallery_built_xforms.json")
DESIGNER_FILE = os.path.join(_HERE, "clock_gallery_designer_xforms.json")


def _xf(a):
    l, r, sc = a.get_actor_location(), a.get_actor_rotation(), a.get_actor_scale3d()
    return [l.x, l.y, l.z, r.pitch, r.yaw, r.roll, sc.x, sc.y, sc.z]


def _differs(p, q):
    if any(abs(p[i] - q[i]) > 1.0 for i in range(3)):
        return True
    if any(abs(((p[i] - q[i]) + 180.0) % 360.0 - 180.0) > 0.5 for i in range(3, 6)):
        return True
    return any(abs(p[i] - q[i]) > 0.005 for i in range(6, 9))


def _load(path):
    try:
        with open(path, encoding="utf-8") as fh:
            return json.load(fh)
    except Exception:
        return None


def _is_designer_folder(a):
    return str(a.get_folder_path()).startswith("Designer")
from shelflife_unreal import build_instances, build_master, eal, log, run_and_maybe_quit, sub  # noqa: E402

MAP = "/Game/Maps/L_ClockGallery"
ENV = "/Game/Art/Environment"
PROPS = "/Game/Art/Props"
WW = "/Game/Art/Props/Watchwork"
W, D, H = 24.0, 18.0, 11.0      # D is the LAYOUT depth (three 6 m lanes); the built shop is NEW_D deep
LANE_OLD, LANE_NEW = 6.0, 8.0   # playtest: lanes widened 6 m -> 8 m
NEW_D = 3 * LANE_NEW
RAW = False                     # True while placing things already in built (widened) coordinates


def Y(y):
    """Layout y (6 m lanes) -> built y (8 m lanes). Things near a lane wall keep their distance to that wall;
    things mid-lane spread out smoothly, so nothing ends up floating off a wall it was against."""
    if RAW:
        return y
    lane = min(int(y // LANE_OLD), 3)
    ly = y - lane * LANE_OLD
    t = min(max((ly / LANE_OLD - 0.25) / 0.5, 0.0), 1.0)
    return lane * LANE_NEW + ly + (LANE_NEW - LANE_OLD) * t * t * (3 - 2 * t)
FACE = {"N": 0.0, "E": -90.0, "S": 180.0, "W": 90.0}
A = None
MI = {}


def V(x, y, z):
    return unreal.Vector(x * 100.0, Y(y) * 100.0, z * 100.0)


def raw(on):
    global RAW
    RAW = on


def put(path, x, y, z=0.0, face="N", scale=(1, 1, 1), label=None, folder="Dressing", extra_yaw=0.0):
    if not eal.does_asset_exist(path):
        unreal.log_warning(f"[ShelfLife] missing {path}")
        return None
    yaw = (FACE[face] if isinstance(face, str) else face) + extra_yaw
    a = A.spawn_actor_from_object(eal.load_asset(path), V(x, y, z), unreal.Rotator(0, 0, yaw))
    if tuple(scale) != (1, 1, 1):
        a.set_actor_scale3d(unreal.Vector(*scale))
    a.set_actor_label(label or f"{path.split('/')[-1]}_{x:.0f}_{y:.0f}")
    a.set_folder_path(folder)
    return a


def env(name, *args, **kw):
    for cat in ("Architecture", "Furniture", "Dressing"):
        if eal.does_asset_exist(f"{ENV}/{cat}/{name}"):
            return put(f"{ENV}/{cat}/{name}", *args, **kw)
    unreal.log_warning(f"[ShelfLife] missing env asset {name}")


def swing(path, label, x, y, z, face, axis, amplitude, period, hold=0.0, folder="Gameplay"):
    """Spawn AShelfLifeSwingingProp (C++) with the mesh; falls back to a static mesh."""
    cls = unreal.load_class(None, "/Script/GameCore.SwingingPropActor")
    if cls is None or not eal.does_asset_exist(path):
        unreal.log_warning("[ShelfLife] ShelfLifeSwingingProp not compiled yet; placing a static mesh")
        return put(path, x, y, z, face, label=label, folder=folder)
    a = A.spawn_actor_from_class(cls, V(x, y, z), unreal.Rotator(0, 0, FACE[face]))
    a.get_editor_property("mesh").set_static_mesh(eal.load_asset(path))
    a.set_editor_property("axis", getattr(unreal.SwingAxis, axis))
    a.set_editor_property("amplitude_degrees", amplitude)
    a.set_editor_property("period_seconds", period)
    a.set_editor_property("end_hold_fraction", hold)
    a.set_actor_label(label)
    a.set_folder_path(folder)
    return a


def gp(cls_name, label, x, y, z=0.0, face="N", folder="Gameplay", **props):
    """Spawn a Shelf Life C++ gameplay actor and set UPROPERTYs by python name."""
    cls = unreal.load_class(None, f"/Script/ShelfLife.{cls_name}")
    if cls is None:
        unreal.log_warning(f"[ShelfLife] class {cls_name} missing (compile the C++ first)")
        return None
    yaw = FACE[face] if isinstance(face, str) else face
    a = A.spawn_actor_from_class(cls, V(x, y, z), unreal.Rotator(0, 0, yaw))
    a.set_actor_label(label)
    a.set_folder_path(folder)
    for k, v in props.items():
        a.set_editor_property(k, v)
    return a


def mesh_of(actor, comp, path, rel=None, scale=None):
    c = actor.get_editor_property(comp)
    c.set_static_mesh(eal.load_asset(path))
    if rel is not None:
        c.set_relative_location(unreal.Vector(*rel), False, False)
    if scale is not None:
        c.set_relative_scale3d(unreal.Vector(scale, scale, scale))
    return c


def physics_toy(actor):
    """Loose toys: simulate physics so stomps knock them; rewind/time lock can grab them."""
    if not actor:
        return
    c = actor.static_mesh_component
    c.set_mobility(unreal.ComponentMobility.MOVABLE)
    c.set_simulate_physics(True)
    actor.set_editor_property("tags", ["Rewindable", "TimeLockable"])


def post_process():
    """Cosy grade: warm, soft bloom, gentle vignette, held exposure range."""
    pp = A.spawn_actor_from_class(unreal.PostProcessVolume, V(12, 9, 5))
    pp.set_editor_property("unbound", True)
    pp.set_actor_label("PostProcess_Cosy")
    pp.set_folder_path("Lighting")
    st = pp.get_editor_property("settings")

    def setp(name, value):
        try:
            st.set_editor_property("override_" + name, True)
        except Exception:  # noqa: BLE001
            pass
        try:
            st.set_editor_property(name, value)
        except Exception as exc:  # noqa: BLE001
            unreal.log_warning(f"[ShelfLife] post process {name}: {exc}")

    setp("auto_exposure_method", unreal.AutoExposureMethod.AEM_HISTOGRAM)
    setp("auto_exposure_min_brightness", 0.5)
    setp("auto_exposure_max_brightness", 2.5)
    setp("auto_exposure_bias", 0.3)
    setp("auto_exposure_speed_up", 2.0)
    setp("auto_exposure_speed_down", 1.0)
    setp("bloom_intensity", 0.85)
    setp("bloom_threshold", 0.6)
    setp("vignette_intensity", 0.38)
    setp("white_temp", 5600.0)
    setp("color_saturation", unreal.Vector4(1.0, 1.0, 1.0, 1.08))
    setp("color_contrast", unreal.Vector4(1.0, 1.0, 1.0, 1.06))
    setp("color_gain_shadows", unreal.Vector4(1.0, 0.95, 1.05, 1.0))
    setp("color_gain_highlights", unreal.Vector4(1.05, 1.0, 0.92, 1.0))
    setp("ambient_occlusion_intensity", 0.6)
    setp("ambient_occlusion_radius", 120.0)
    setp("indirect_lighting_intensity", 1.25)
    setp("dynamic_global_illumination_method", unreal.DynamicGlobalIlluminationMethod.LUMEN)
    setp("reflection_method", unreal.ReflectionMethod.LUMEN)
    setp("lumen_scene_lighting_quality", 1.5)
    setp("local_exposure_highlight_contrast_scale", 0.8)
    setp("local_exposure_shadow_contrast_scale", 0.8)
    pp.set_editor_property("settings", st)


def game_mode():
    """Play with the Game Animation Sample game mode (its character drives Pip)."""
    gm = unreal.load_class(None, "/Game/Blueprints/GM_Sandbox.GM_Sandbox_C")
    world = sub(unreal.UnrealEditorSubsystem).get_editor_world()
    if gm and world:
        world.get_world_settings().set_editor_property("default_game_mode", gm)
        log("L_ClockGallery uses GM_Sandbox")


def prim(shape, label, x, y, z, sx, sy, sz, mat, folder="Gameplay"):
    a = put(f"/Engine/BasicShapes/{shape}", x, y, z, "N", (sx, sy, sz), label, folder)
    a.static_mesh_component.set_material(0, MI[mat])
    return a


def text(t, x, y, z, size=60):
    """v0.4c: text labels replaced by floating icon markers (marker()); kept as a no-op for old calls."""
    return None


def marker(icon, x, y, z, size=90.0):
    a = gp("ShelfLifeMarker", f"Marker_{icon}_{x:.0f}_{y:.0f}", x, y, z, "N", folder="Markers", icon=icon, size=size)
    return a


def _old_text(t, x, y, z, size=60):
    a = A.spawn_actor_from_class(unreal.TextRenderActor, V(x, y, z), unreal.Rotator(0, 0, 180))
    tr = a.text_render
    tr.set_editor_property("text", t)
    tr.set_editor_property("world_size", size)
    tr.set_editor_property("horizontal_alignment", unreal.HorizTextAligment.EHTA_CENTER)
    a.set_actor_hidden_in_game(True)
    a.set_actor_label("Label_" + t.split("\n")[0].replace(" ", "_")[:40])
    a.set_folder_path("Labels")


def light(cls, label, x, y, z, intensity, color, radius=None, yaw=0.0, pitch=0.0, size=None):
    a = A.spawn_actor_from_class(cls, V(x, y, z), unreal.Rotator(0, pitch, yaw))
    c = a.get_component_by_class(unreal.LightComponent)
    # Only key lights cast shadows: too many shadowed local lights overflow virtual shadow maps.
    if label.startswith(("Fairy_Glow_", "Sconce_", "Warm_Tree_High", "Warm_Corridor", "Warm_Office")):
        c.set_editor_property("cast_shadows", False)
    c.set_editor_property("intensity", intensity)
    c.set_light_color(unreal.LinearColor(*color, 1.0), True)
    if radius:
        c.set_editor_property("attenuation_radius", radius * 100)
    if size:
        c.set_editor_property("source_width", size[0] * 100)
        c.set_editor_property("source_height", size[1] * 100)
    a.set_actor_label(label)
    a.set_folder_path("Lighting")


def wall_run(kinds, axis, fixed, start, face, folder="Architecture/Walls", zscale=1.0):
    """kinds: [(module | None, length m)] placed end to end from `start` along axis."""
    pos = start
    for kind, length in kinds:
        c = pos + length / 2
        x, y = (c, fixed) if axis == "x" else (fixed, c)
        if kind:
            env(f"SM_Env_{kind}", x, y, 0, face, (length / 4.0, 1, zscale), folder=folder,
                label=f"{kind}_{x:.0f}_{y:.0f}")
        pos += length


def check_overlaps(margin=8.0):
    """Report floor-standing meshes whose footprints intersect each other or the walls (logged as OVERLAP)."""
    skip = ("Lighting", "Markers", "Architecture/Floor", "Architecture/Ceiling", "Architecture/Outside", "Dressing/Walls",
            "Dressing/Bunting")
    items, walls = [], []
    for a in A.get_all_level_actors():
        folder = str(a.get_folder_path())
        if folder.startswith(skip) or not a.get_components_by_class(unreal.StaticMeshComponent):
            continue
        if a.get_attach_parent_actor():
            continue
        box = None
        for c in a.get_components_by_class(unreal.StaticMeshComponent):
            if not c.get_editor_property("static_mesh") or c.get_collision_enabled() == unreal.CollisionEnabled.NO_COLLISION or not c.is_visible():
                continue
            o, e, _ = unreal.SystemLibrary.get_component_bounds(c)
            b = (o.x - e.x, o.x + e.x, o.y - e.y, o.y + e.y, o.z - e.z, o.z + e.z)
            box = b if box is None else (min(box[0], b[0]), max(box[1], b[1]), min(box[2], b[2]), max(box[3], b[3]),
                                         min(box[4], b[4]), max(box[5], b[5]))
        if box is None or box[1] - box[0] < 2 or box[3] - box[2] < 2:
            continue
        label = a.get_actor_label()
        if folder.startswith("Architecture"):
            walls.append((label, box))
        elif box[4] < 25 and e.z > 6 and "Rug" not in label and "Mat" not in label:
            items.append((label, box))

    def hit(a, b, m=margin):
        return (min(a[1], b[1]) - max(a[0], b[0]) > m and min(a[3], b[3]) - max(a[2], b[2]) > m
                and min(a[5], b[5]) - max(a[4], b[4]) > m)

    n = 0
    for i, (la, ba) in enumerate(items):
        for lb, bb in items[i + 1:]:
            if la.rsplit("_", 1)[0] == lb.rsplit("_", 1)[0] and la.startswith(("L1_", "L3_")):
                continue   # the cubes of one block stack
            if hit(ba, bb) and not (la.startswith("Key_Cabinet") and lb.startswith("Key_Cabinet")):
                n += 1
                unreal.log_warning(f"[ShelfLife] OVERLAP {la} <-> {lb}")
        if "Gate" in la or "Shutter" in la:
            continue
        for lw, bw in walls:
            if hit(ba, bw, 20.0):   # 20 cm allowance: things stand flush against the baseboard / trims
                n += 1
                unreal.log_warning(f"[ShelfLife] OVERLAP {la} <-> wall {lw}")
    log(f"overlap check: {n} overlaps")


def build():
    global A
    A = sub(unreal.EditorActorSubsystem)
    lvl = sub(unreal.LevelEditorSubsystem)
    pal = build_instances(build_master())
    MI.update({"walnut": pal["M_Wood_Walnut"], "brass": pal["M_Brass_Aged"], "berry": pal["M_Accent_Berry"],
               "mint": pal["M_Enchanted_Mint"], "ink": pal["M_Paint_InkBlue"], "cream": pal["M_Ceramic_Cream"],
               "gold": pal["M_Gold"], "teal": pal["M_Paint_Teal"], "nightsky": pal["M_Night_Window"]})

    # Reuse the map if it exists (deleting + recreating a map in one session can leave the name
    # reserved, and new_level then fails). Clear every actor except the level's own infrastructure.
    if eal.does_asset_exist(MAP):
        lvl.load_level(MAP)
        keep = (unreal.WorldSettings, unreal.Brush, unreal.PlayerStart)   # player starts are the designer's: never rebuilt
        for a in A.get_all_level_actors():
            if not isinstance(a, keep) and not _is_designer_folder(a):
                PRE_BUILD[a.get_actor_label()] = _xf(a)
        doomed = [a for a in A.get_all_level_actors() if not isinstance(a, keep) and not _is_designer_folder(a)]
        if doomed:
            A.destroy_actors(doomed)
    else:
        lvl.new_level(MAP)
    world = sub(unreal.UnrealEditorSubsystem).get_editor_world()
    if not world or world.get_outermost().get_name() != MAP:
        raise RuntimeError(f"refusing to build: current level is {world.get_outermost().get_name() if world else None}, not {MAP}")

    # ==================================================================================================
    # v1.0 LINEAR LAYOUT (playtest round 1/2): three lanes joined by gates, so there is one way forward.
    #   Lane 1  y 0-6   "Display aisle"  start (west) -> pick up Tock -> slip past a puck -> Gate 1 (east)
    #   Lane 2  y 6-12  "Clock hall"     enter east under the Lensling's range -> chain the pendulum brake from the
    #                                    doorway -> crank + key cabinet in the pendulum's shadow -> Gate 2 (west)
    #   Lane 3  y 12-18 "Loading run"    tremor mat between toy-block stacks -> puck patrol with hiding stacks ->
    #                                    loading shutter on the east wall
    # ==================================================================================================

    # ------------------------------------------------------------ shell
    raw(True)   # ---- built (24 x 24 m) coordinates
    for ix in range(6):
        for iy in range(6):
            env("SM_Env_Floor_Planks_A", 2 + 4 * ix, 2 + 4 * iy, 0, folder="Architecture/Floor")
            env("SM_Env_Ceiling_A", 2 + 4 * ix, 2 + 4 * iy, H, folder="Architecture/Ceiling")
    for x in (4, 8, 12, 16, 20):
        for y in (6.0, 18.0):
            env("SM_Env_CeilingBeam_A", x, y, H, -90, (12 / 8, 1, 1), folder="Architecture/Ceiling")
    wall_run([("Wall_A", 4), ("Wall_A", 4), ("Wall_Window_A", 4), ("Wall_A", 4), ("Wall_A", 4), ("Wall_A", 4)],
             "y", 0, 0, "E")                                                              # west wall
    wall_run([("Wall_Window_A", 4), ("Wall_A", 4), ("Wall_A", 4), ("Wall_A", 4), ("Wall_A", 2),
              ("Wall_Doorway_A", 4), ("Wall_A", 2)], "y", W, 0, "W")                      # east wall: shutter y 18-22
    raw(False)  # ---- layout coordinates from here (V/Y widen the lanes)
    for x, y in ((0, 0), (W, 0), (0, D), (W, D), (12, D), (12, 0), (20, 6), (4, 12)):
        env("SM_Env_Pillar_A", x, y, 0, folder="Architecture/Pillars")
    wall_run([("Wall_A", 4), ("Wall_Window_A", 4), ("Wall_A", 4), ("Wall_A", 4),
              ("Wall_Window_A", 4), ("Wall_A", 4)], "x", D, 0, "S")                       # north wall
    wall_run([("Wall_A", 4), ("Wall_A", 4), ("Wall_Window_A", 4), ("Wall_A", 4),
              ("Wall_A", 4), ("Wall_A", 4)], "x", 0, 0, "N")                              # south wall
    # Lane partitions: low display dividers (4.2 m, finished on both sides, walnut cap) instead of 11 m walls, so
    # the shop reads as one big room with a high ceiling - far too tall for a 0.86 m toy to get over, and the
    # Lensling's sightline (from 4.7 m, 3 m back) cannot clear them either.
    PART_H = 4.2
    # The aisle/hall divider runs the full width now: its east end (where gate 1 was) is the glowing wall Pip walks
    # up and over with Tock aboard (playtest #29).
    for fy, x0, n in ((6.0, 0, 6), (12.0, 4, 5)):
        wall_run([("Wall_A", 4)] * n, "x", fy + 0.15, x0, "N", "Architecture/Lanes", PART_H / 11.0)
        wall_run([("Wall_A", 4)] * n, "x", fy - 0.15, x0, "S", "Architecture/Lanes", PART_H / 11.0)
        prim("Cube", f"Divider_Cap_{fy:.0f}", x0 + 2 * n, fy, PART_H, 4 * n + 0.1, 0.8, 0.14, "walnut", "Architecture/Lanes")

    def block(label, x, y, size=0.9, mat="cream", stack=1, folder="Gameplay/Cover"):
        """Toy-block cover (collides, blocks sight): `stack` cubes high."""
        for i in range(stack):
            s = size * (1.0 - 0.08 * i)
            prim("Cube", f"{label}_{i}", x, y, s / 2 + sum(size * (1.0 - 0.08 * k) for k in range(i)), s, s, s,
                 (mat, "berry", "teal", "cream")[i % 4] if i else mat, folder)

    def gate(label, x, y, opens):
        g = gp("ShelfLifeGate", label, x, y, 2.1, "N", folder="Gameplay/Gates", opens_when=opens)
        if g:
            mesh_of(g, "mesh", "/Engine/BasicShapes/Cube")
            g.get_editor_property("mesh").set_material(0, MI["walnut"])
            g.set_actor_scale3d(unreal.Vector(3.7, 0.3, 4.2))
        # brass bands so it reads as a door, not a wall
        for z in (1.0, 3.2):
            p = prim("Cube", f"{label}_Band_{z:.0f}", x, y, z, 3.72, 0.34, 0.12, "brass", "Gameplay/Gates")
            p.static_mesh_component.set_collision_enabled(unreal.CollisionEnabled.NO_COLLISION)
            p.static_mesh_component.set_mobility(unreal.ComponentMobility.MOVABLE)   # sinks with the gate
            p.attach_to_actor(g, "", unreal.AttachmentRule.KEEP_WORLD, unreal.AttachmentRule.KEEP_WORLD,
                              unreal.AttachmentRule.KEEP_WORLD, False)
        return g

    # ------------------------------------------------------------ LANE 1: display aisle (start)
    env("SM_Env_ShelfUnit_A", 2.6, 1.05, 0, "N", label="Start_Display_Shelf", folder="Lane1")   # clear of the wall trim
    put(f"{PROPS}/Shared/SM_MusicBox_A", 3.4, 1.1, 1.1, "N", folder="Lane1")
    put(f"{PROPS}/Shared/SM_Book_Stack_A", 1.7, 1.2, 1.1, "N", folder="Lane1")
    env("SM_Env_Jar_Marbles_A", 1.7, 1.1, 3.0, folder="Lane1")
    env("SM_Env_Teacup_A", 2.6, 1.1, 3.0, folder="Lane1")
    env("SM_Env_BookRow_A", 2.6, 1.2, 4.9, "N", folder="Lane1")
    env("SM_Env_Hourglass_A", 3.5, 1.1, 6.8, folder="Lane1")
    # tucked into the back (north-west) corner at 60% - full size it is 4.6 m wide and blocked the aisle
    raw(True)
    env("SM_Env_ChristmasTree_A", 1.9, 6.2, 0, "E", scale=(0.6, 0.6, 0.6), label="Christmas_Tree", folder="Lane1")
    for i, (gx, gy, kind, rot) in enumerate(((4.4, 6.9, "A", 35),)):   # beside the tree, not inside it
        env(f"SM_Env_GiftBox_{kind}", gx, gy, 0, rot, scale=(0.7, 0.7, 0.7), label=f"Gift_{i}", folder="Lane1")
    raw(False)
    env("SM_Env_Lantern_A", 5.2, 0.7, 0, folder="Lane1")   # beside the start shelf (was inside it)
    # Player starts: hand-placed by the designer in the editor (on the floor by the tree, facing down the aisle) -
    # kept here in built coordinates so a rebuild doesn't lose them. Spawns are snapped onto the floor at runtime.
    raw(True)
    have_starts = any(isinstance(a, unreal.PlayerStart) for a in A.get_all_level_actors())
    for i, (px, py) in enumerate(() if have_starts else ((3.35, 3.55), (3.45, 2.85))):
        ps = A.spawn_actor_from_class(unreal.PlayerStart, V(px, py, 0.6), unreal.Rotator(0, 0, 0))   # (roll, pitch, yaw): east
        ps.set_actor_label(f"PlayerStart_{'Pip' if i == 0 else 'Tock'}")
        if i == 1:
            ps.set_editor_property("player_start_tag", "Tock")
        ps.set_folder_path("Gameplay")
    raw(False)
    # puck crossing: it rolls north-south across the aisle; slip past behind it (or send it off with the decoy)
    block("L1_Cover_A", 9.2, 0.9, 1.0, "teal", 2)    # flush to the walls: no slot for the camera to wedge into
    block("L1_Cover_B", 9.4, 5.1, 1.0, "berry", 2)
    block("L1_Cover_C", 13.0, 3.0, 0.9, "cream", 1)
    env("SM_Env_Rug_Runner_A", 12, 3, 0, folder="Lane1")
    physics_toy(env("SM_Env_SpinningTop_A", 7.6, 1.2, 0.02, folder="Lane1"))
    physics_toy(env("SM_Env_ToyBlock_A", 15.5, 1.4, 0.01, 20, folder="Lane1"))
    env("SM_Env_TrainTrack_A", 16.0, 4.9, 0, folder="Lane1")
    env("SM_Env_ToyTrain_A", 15.0, 4.9, 0.16, folder="Lane1")
    env("SM_Env_PottedPlant_A", 22.8, 1.3, 0, folder="Lane1")
    env("SM_Env_ToyDrum_A", 19.0, 1.0, 0, folder="Lane1")
    env("SM_Env_WallArt_PlateShelf", 17.0, 0, 6.4, "N", folder="Dressing/Walls")

    # ------------------------------------------------------------ LANE 2: clock hall (Lensling + pendulum puzzle)
    lens = gp("ShelfLifeLenslingCamera", "Lensling_Camera", 0.35, 9.0, 4.7, "E", view_distance=2400.0)   # +50% (playtest)
    if lens:
        mesh_of(lens, "mesh", f"{WW}/SM_Device_Lensling_Mount")
        mesh_of(lens, "head", f"{WW}/SM_Device_Lensling_Head")
        lens.set_actor_scale3d(unreal.Vector(1.8, 1.8, 1.8))   # big enough to spot from the doorway
    env("SM_Env_GrandfatherClock_A", 13, 10.95, 0, "S", label="Grandfather_Clock", folder="Gameplay")
    pendulum = swing(f"{ENV}/Furniture/SM_Env_GrandfatherClock_Pendulum", "Pendulum", 13, 10.95, 5.6, "S", "PITCH", 9, 2.4)
    brake = gp("ShelfLifePendulumBrake", "Pendulum_Brake", 14.35, 10.25, 1.2,   # low: Tock chains it from 2 m
                "S", pendulum=pendulum,
               focus_offset=unreal.Vector(0, 0, 0))
    if brake:
        mesh_of(brake, "mesh", f"{ENV}/Dressing/SM_Env_Cog_A", rel=(0, 0, -8), scale=0.11)   # small: at toy height it filled the camera
        shadow = brake.get_editor_property("gaze_shadow")
        shadow.set_world_location(V(8.4, 9.0, 2.0), False, False)   # the stopped pendulum shades the west hall
        shadow.set_box_extent(unreal.Vector(820, 390, 260), True)   # 8 m lane: covers crank (south) to cabinet (north)
    crank = gp("ShelfLifeCrank", "Clock_Face_Crank", 9.5, 6.95, 0, "N")
    if crank:
        mesh_of(crank, "mesh", f"{WW}/SM_Device_Crank_Base")
        mesh_of(crank, "dial", f"{WW}/SM_Device_Crank_Dial", rel=(0, 0, 100))
    env("SM_Env_DisplayCabinet_A", 6.0, 10.95, 0, "S", label="Key_Cabinet", folder="Gameplay")
    key = gp("ShelfLifeWindingKey", "Winding_Key", 6.0, 10.95, 1.3, "S", locked=True)
    if key:
        mesh_of(key, "mesh", f"{WW}/SM_Item_WindingKey")
    cabinet = gp("ShelfLifeKeyCabinet", "Key_Cabinet_Latch", 6.0, 10.95, 0, "S",
                 focus_offset=unreal.Vector(0, 90, 120), use_range=260.0)
    if cabinet:
        mesh_of(cabinet, "mesh", f"{WW}/SM_Device_CabinetAlarm", rel=(0, 0, 345))
        cabinet.set_editor_property("crank", crank)
        cabinet.set_editor_property("brake", brake)
        cabinet.set_editor_property("key", key)
    env("SM_Env_Rug_Runner_A", 9, 9, 0, folder="Lane2")
    raw(True)   # one unit mid-wall, clear of Gate 1's doorway (built y 8) and the divider (built y 16)
    env("SM_Env_ShelfUnit_A", 23.0, 12.6, 0, "W", folder="Lane2", label="Shelf_East")
    env("SM_Env_BookRow_A", 22.85, 12.6, 3.0, "W", folder="Lane2")
    raw(False)
    put(f"{PROPS}/ClockGallery/SM_Clock_Mantel_A", 18.6, 10.9, 0, "S", label="Hall_Clock", folder="Lane2")
    env("SM_Env_Crate_A", 17.0, 7.5, 0, 15, folder="Lane2")
    env("SM_Env_Globe_A", 3.4, 7.0, 0, folder="Lane2")
    env("SM_Env_Gramophone_A", 11.0, 10.5, 0, "S", folder="Lane2")
    # (Gate 2 removed - playtest: grab the key and go straight on; the doorway stays open.)

    # ------------------------------------------------------------ LANE 3: loading run (mat, puck, shutter)
    # Tremor mat (built coords): laid across the mouth of the sentry corridor, scaled to its full 2.4 m width, so
    # nobody gets in without stepping on it (playtest: the old one could be walked round). Ends at x 12.8 - outside
    # the sentry's 5.5 m sight.
    raw(True)
    # Playtest: the mat sits close to the gate, stretched across the whole lane (no walking round it); the time spring
    # lies past it, so the order is gate -> mat -> spring -> sentry.
    # Three mats side by side across the lane at an even scale (playtest: one stretched mat warped its dial, and a
    # flattened one squashed the upright dial). The mat collides by its real surface (complex as simple), so feet
    # rest ON it - its old box collision covered the dial's height and made the toys float.
    mat_mesh = unreal.load_asset(f"{WW}/SM_Device_TremorMat")
    if mat_mesh:
        bs = mat_mesh.get_editor_property("body_setup")
        if bs and bs.get_editor_property("collision_trace_flag") != unreal.CollisionTraceFlag.CTF_USE_COMPLEX_AS_SIMPLE:
            bs.set_editor_property("collision_trace_flag", unreal.CollisionTraceFlag.CTF_USE_COMPLEX_AS_SIMPLE)
            unreal.EditorAssetLibrary.save_loaded_asset(mat_mesh, False)
    for k, my in enumerate((17.45, 20.0, 22.55)):
        mat = gp("ShelfLifeTremorMat", "Tremor_Mat" if k == 0 else f"Tremor_Mat_{k + 1}", 6.0, my, 0, "E")
        if mat:
            mesh_of(mat, "mesh", f"{WW}/SM_Device_TremorMat")
            mat.set_actor_scale3d(unreal.Vector(1.85, 1.85, 1.85))   # even scale: nothing skewed
    # The time spring: past the mat, well short of the sentry's sight - Tock walks into it and his time lock comes online.
    # Playtest: it was missed in the open lane - it now sits dead centre in the corridor mouth, the one spot
    # everyone must pass (and it flies to Tock from 4 m). 9.7 m from the sentry: outside its 8.25 m sight.
    spring = gp("ShelfLifeTimeSpring", "Time_Spring", 11.2, 20.0, 0, "N")
    # Laser trap across the corridor mouth, just past the spring: on 1 s / off 0.5 s - too quick to walk through,
    # so Tock time-locks it with the spring he just picked up (playtest idea).
    gp("ShelfLifeLaserTrap", "Laser_Trap", 12.3, 20.0, 0, "N", width=260.0)
    # Two levers (playtest): holding either one switches the beam off - Pip holds the near one while Tock crosses,
    # then Tock holds the far one while Pip crosses.
    for lab, lx in (("Laser_Lever_Near", 11.5), ("Laser_Lever_Far", 13.3)):
        gp("ShelfLifeLaserLever", lab, lx, 19.05, 0, "N")   # a small switch box (built in code); designer positions it
    if spring:
        mesh_of(spring, "mesh", f"{ENV}/Dressing/SM_Env_Hourglass_A")   # the hourglass (sized to ~45 cm at runtime)
    raw(False)
    # Sentry corridor (built coords): two rows of block stacks leave a 2.4 m lane lined up with the shutter; caps close
    # the pockets to the dividers, so the only way to the shutter is down the lane, past the sentry puck at its end.
    # No cover inside - Tock time-locks the sentry (Q) and you walk past it (playtest: decoy cut, time lock gets a job).
    raw(True)
    for row, ry in (("S", 18.3), ("N", 21.7)):
        for k in range(7):
            block(f"L3_Corr{row}_{k}", 12.5 + k, ry, 1.0, ("cream", "teal", "berry")[k % 3], 2)
    for cap, cy, cw in (("S", 17.05, 1.5), ("N", 22.75, 1.1)):
        prim("Cube", f"L3_CorrCap_{cap}", 12.5, cy, 0.96, 1.0, cw, 1.92, "teal", "Gameplay/Cover")
    raw(False)
    env("SM_Env_Rug_Runner_A", 16, 15.2, 0, folder="Lane3")
    env("SM_Env_PottedPlant_A", 1.3, 16.5, 0, folder="Lane3")
    env("SM_Env_Crate_A", 4.0, 16.8, 0, folder="Lane3")
    env("SM_Env_ToyBlock_A", 4.0, 16.8, 1.2, 25, folder="Lane3")
    env("SM_Env_PottedPlant_A", 22.6, 16.8, 0, folder="Lane3")
    shutter = gp("ShelfLifeShutter", "Loading_Shutter", W + 0.15, 15.0, 0, "W",
                 focus_offset=unreal.Vector(195, 90, 95), use_range=260.0)
    handles = []
    raw(True)   # handles flank the 4 m doorway (built y 18-22)
    for hy, side in ((17.9, "South"), (22.1, "North")):
        h = gp("ShelfLifeShutterHandle", f"Shutter_Handle_{side}", W - 1.3, hy, 0, "W", shutter=shutter)
        if h:
            mesh_of(h, "mesh", f"{WW}/SM_Device_ShutterHandle")
            handles.append(h)
    raw(False)
    if shutter:
        mesh_of(shutter, "mesh", f"{WW}/SM_Device_LoadingShutter")
        shutter.get_editor_property("key_slot").set_relative_location(unreal.Vector(195, 90, 95), False, False)
        shutter.set_editor_property("handles", handles)
    bd = prim("Cube", "Outside_Night_Backdrop", W + 1.6, 15.0, 4.5, 0.1, 4.6, 9.0, "ink", folder="Architecture/Outside")
    bd.static_mesh_component.set_collision_enabled(unreal.CollisionEnabled.NO_COLLISION)
    # Puck 0 sleeps on a charging dock by the south wall until Pip is down from the shelf with Tock (its wake-up is
    # its introduction); then it crosses the aisle. Puck 1 is the sentry at the end of the loading-run corridor.
    raw(True)
    dock = prim("Cylinder", "Puck_Dock", 11.0, 0.8, 0.03, 0.95, 0.95, 0.06, "brass", "Gameplay")
    dock.static_mesh_component.set_collision_enabled(unreal.CollisionEnabled.NO_COLLISION)
    pucks = (
        (11.0, 0.8, "N", [(11.0, 1.3), (11.0, 6.7)], dict(start_asleep=True)),   # lane 1: crosses the aisle
        (21.5, 20.0, 180.0, [(21.5, 20.0)], dict(sentry=True)),   # lane 3: sentry past the corridor end; 8.25 m sight stops short of the mat
        (7.9, 23.0, -150.0, [(7.9, 23.0)], dict(start_asleep=True, wake_on_mat=True)),   # naps just past the tremor mat
    )
    dock2 = prim("Cylinder", "Puck_Dock_Mat", 7.9, 23.0, 0.03, 0.95, 0.95, 0.06, "brass", "Gameplay")
    dock2.static_mesh_component.set_collision_enabled(unreal.CollisionEnabled.NO_COLLISION)
    for i, (x, y, face, route, props) in enumerate(pucks):
        puck = gp("ShelfLifeSensorPuck", f"Sensor_Puck_{i}", x, y, 0, face, patrol=[V(px, py, 0) for px, py in route], **props)
        if puck:
            mesh_of(puck, "body", f"{WW}/SM_Device_SensorPuck_Body")
            mesh_of(puck, "eye", f"{WW}/SM_Device_SensorPuck_Eye")
            puck.set_actor_scale3d(unreal.Vector(0.55, 0.55, 0.55))
    raw(False)

    # ------------------------------------------------------------ walls: art (clear of windows / the shutter)
    env("SM_Env_WallArt_Wreath", 0, 2.6, 6.8, "E", folder="Dressing/Walls")
    env("SM_Env_WallArt_Corkboard", 0, 4.6, 6.3, "E", folder="Dressing/Walls")
    env("SM_Env_WallArt_Tapestry", 0, 15.6, 9.2, "E", folder="Dressing/Walls")
    env("SM_Env_WallArt_Pennant", 2.0, D, 8.2, "S", folder="Dressing/Walls")
    env("SM_Env_WallArt_Mirror", 9.4, D, 6.6, "S", folder="Dressing/Walls")
    env("SM_Env_WallClock_A", 14.4, D, 7.2, "S", folder="Dressing/Walls")
    env("SM_Env_CuckooClock_A", 21.5, D, 7.4, "S", folder="Dressing/Walls")
    env("SM_Env_PictureFrame_A", W, 9.0, 6.4, "W", folder="Dressing/Walls")
    env("SM_Env_WallArt_Kite", 5.6, 0, 7.6, "N", folder="Dressing/Walls")
    env("SM_Env_WallArt_Pennant", 22.0, 0, 8.0, "N", folder="Dressing/Walls")
    sconces = ((0, 14.75, "E"), (21.6, 0, "N"), (W, 10.0, "W"), (2.0, 0, "N"))
    for sx, sy, f in sconces:
        env("SM_Env_WallSconce_A", sx, sy, 5.0, f, folder="Dressing/Walls")
    for y in (3.0, 9.0, 15.0):
        for x0 in (0.2, 8.0, 15.8):
            env("SM_Env_FairyLights_8m", x0, y, 10.2, folder="Lighting/FairyLights")
    for y in (4.8, 10.8, 16.8):
        for x0 in (0.2, 8.0, 15.8):
            env("SM_Env_Bunting_8m", x0, y, 10.5, folder="Dressing/Bunting")

    # ------------------------------------------------------------ lighting (cosy pass, per lane)
    for x in (4, 12, 20):
        for y in (3.0, 9.0, 15.0):
            light(unreal.PointLight, f"Fairy_Glow_{x}_{y:.0f}", x, y, 8.8, 45.0, (1.0, 0.66, 0.36), radius=12)
    for x in (6, 18):
        light(unreal.RectLight, f"Moon_N_{x}", x, D - 0.6, 7.0, 30.0, (0.55, 0.68, 1.0), yaw=-90, pitch=-30, size=(2.6, 5.0))
    light(unreal.RectLight, "Moon_E_2", W - 0.6, 2, 7.0, 30.0, (0.55, 0.68, 1.0), yaw=180, pitch=-30, size=(2.6, 5.0))
    light(unreal.RectLight, "Moon_W_10", 0.6, 10, 7.0, 30.0, (0.55, 0.68, 1.0), yaw=0, pitch=-30, size=(2.6, 5.0))
    light(unreal.RectLight, "Moon_S_10", 10, 0.6, 7.0, 30.0, (0.55, 0.68, 1.0), yaw=90, pitch=-30, size=(2.6, 5.0))
    warm = {"Office": (21.5, 15.0, 5.0, 45), "Lantern_Start": (4.4, 1.2, 1.6, 35), "Corridor": (8.0, 15.5, 4.0, 30),
            "Hall_Door": (21.5, 8.0, 4.0, 35), "Cabinet": (6.0, 10.2, 3.5, 30),
            "Tree_Low": (1.9, 4.5, 2.5, 70), "Tree_High": (1.9, 4.5, 5.0, 45)}
    for name, (x, y, z, lm) in warm.items():
        light(unreal.PointLight, f"Warm_{name}", x, y, z, lm, (1.0, 0.68, 0.38), radius=8)
    for sx, sy, f in sconces:
        ox, oy = {"E": (0.6, 0), "W": (-0.6, 0), "N": (0, 0.6), "S": (0, -0.6)}[f]
        light(unreal.PointLight, f"Sconce_{sx:.0f}_{sy:.0f}", sx + ox, sy + oy, 5.5, 30.0, (1.0, 0.7, 0.42), radius=7)
    moon = A.spawn_actor_from_class(unreal.DirectionalLight, V(12, 9, 10), unreal.Rotator(0, -32, -55))
    mc = moon.get_component_by_class(unreal.DirectionalLightComponent)
    mc.set_editor_property("intensity", 1.2)
    mc.set_light_color(unreal.LinearColor(0.55, 0.66, 1.0, 1.0), True)
    mc.set_editor_property("volumetric_scattering_intensity", 3.0)
    moon.set_actor_label("Moonlight")
    moon.set_folder_path("Lighting")
    fog = A.spawn_actor_from_class(unreal.ExponentialHeightFog, V(12, 9, 0))
    fc = fog.get_component_by_class(unreal.ExponentialHeightFogComponent)
    fc.set_editor_property("fog_density", 0.012)
    fc.set_editor_property("fog_inscattering_luminance", unreal.LinearColor(0.12, 0.08, 0.06, 1.0))
    fc.set_editor_property("enable_volumetric_fog", True)
    fc.set_editor_property("volumetric_fog_scattering_distribution", 0.6)
    fc.set_editor_property("volumetric_fog_extinction_scale", 0.6)
    fog.set_actor_label("Fog")
    fog.set_folder_path("Lighting")
    post_process()

    # ------------------------------------------------------------ gameplay systems
    gp("ShelfLifeCoopDirector", "CoopDirector", 1.0, 1.0, 0.2)
    for x, y, z, label in ((2.6, 2.6, 0.1, "Safe_Start"), (21.5, 8.5, 0.1, "Safe_Hall"), (2.5, 15.5, 0.1, "Safe_Run")):
        gp("ShelfLifeSafeDisplay", f"SafeDisplay_{label}", x, y, z, "N")
    # The crossing wall (built coords): a 3 m wide honeycomb panel on the aisle face of the divider's east end.
    raw(True)
    # A flat walking surface over that section (GameMechanics walked on a flat block): the divider's trims and the
    # cap's 25 cm overhang were ledges in wall-space that snagged Pip and blocked the top. Stands 30 cm proud, flush
    # with the cap top; the honeycomb draws on it.
    prim("Cube", "Gravity_Wall_Panel", 22.0, 7.50, (PART_H + 0.07) / 2, 3.0, 0.10, PART_H + 0.07, "teal", "Gameplay")   # y 7.45-7.55 (trims end 7.55)
    zone = gp("ShelfLifeGravityZone", "Gravity_Crossing", 22.0, 7.05, PART_H / 2, "N", gravity_direction=unreal.Vector(0, 1, 0),
              crossing=True)
    if zone:
        zone.get_editor_property("bounds").set_box_extent(unreal.Vector(150, 40, PART_H * 50), True)   # y 6.65-7.45, in front of the panel
    raw(False)
    for icon, x, y, z, size in (("Mk_Brake", 14.35, 10.1, 2.4, 58), ("Mk_Crank", 9.5, 6.95, 2.3, 58),
                                ("Mk_Cabinet", 6.0, 10.1, 4.6, 65), ("Mk_Shutter", W - 1.0, 15.0, 8.9, 78),
                                ("Mk_Mat", 11.6, 15.0, 1.4, 52), ("Mk_Gravity", 22.0, 5.1, 2.4, 58)):
        marker(icon, x, y, z, size)
    game_mode()

    nav = A.spawn_actor_from_class(unreal.NavMeshBoundsVolume, V(12, 9, 2.0))
    nav.set_actor_scale3d(unreal.Vector(12.2, NEW_D / 2 + 0.2, 2.2))
    nav.set_actor_label("NavMeshBounds")
    nav.set_folder_path("Gameplay")

    apply_designer_edits()
    check_overlaps()
    lvl.save_current_level()
    log(f"built {MAP}")


PRE_BUILD = {}
SCRIPT_MOVED_SINCE_LAST_BUILD = {"Time_Spring", "Laser_Trap", "Laser_Lever_Near", "Laser_Lever_Far"}


def apply_designer_edits():
    """Find hand edits (map vs. what the script last built) and re-apply every stored one."""
    keep = (unreal.WorldSettings, unreal.Brush, unreal.PlayerStart)
    built = {a.get_actor_label(): _xf(a) for a in A.get_all_level_actors() if not isinstance(a, keep) and not _is_designer_folder(a)}
    snap = _load(BUILT_SNAP)
    # First run with this system: the script hasn't moved anything since the last build, so compare to this build.
    baseline = snap if snap is not None else built
    if snap is None:   # (actors the script itself moved since the last build are not hand edits)
        baseline = {k: v for k, v in baseline.items() if k not in SCRIPT_MOVED_SINCE_LAST_BUILD}
    edits = _load(DESIGNER_FILE) or {}
    found = []
    for label, t in PRE_BUILD.items():
        if label in baseline and label in built and _differs(t, baseline[label]) and (label not in edits or _differs(t, edits[label])):
            edits[label] = t
            found.append(label)
    applied = []
    for a in A.get_all_level_actors():
        t = edits.get(a.get_actor_label())
        if t and not isinstance(a, keep):
            a.set_actor_location_and_rotation(unreal.Vector(t[0], t[1], t[2]), unreal.Rotator(t[5], t[3], t[4]), False, False)
            a.set_actor_scale3d(unreal.Vector(t[6], t[7], t[8]))
            applied.append(a.get_actor_label())
    with open(BUILT_SNAP, "w", encoding="utf-8") as fh:
        json.dump(built, fh, indent=0)
    with open(DESIGNER_FILE, "w", encoding="utf-8") as fh:
        json.dump(edits, fh, indent=1, sort_keys=True)
    unreal.log(f"[ShelfLife] designer edits: new {sorted(found)}; applied {sorted(set(applied))}")


def main():
    build()
    log("dressed clock gallery DONE")


if __name__ == "__main__":
    run_and_maybe_quit(main)
