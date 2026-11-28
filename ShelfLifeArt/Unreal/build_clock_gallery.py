"""
Shelf Life — Clock Gallery graybox (Docs/03_Level_Design_Clock_Gallery.md).
Creates /Game/Maps/L_ClockGallery_Graybox from scratch (rebuilt on every run).

Coordinates follow Docs/03 directly: metres, origin = south-west floor corner,
X = east, Y = north, Z = up (converted to cm). Room 24 x 18 x 6 m.

Colour code: neutral grey = architecture; palette colours = gameplay:
  brass   = Watchwork devices & mechanisms (camera mount, pendulum, crank, mat)
  berry   = Lensling camera head / alarm, shutter release handles
  mint    = objective (winding key), safe Tock placement marker
  ink     = main exposed aisle stripe; teal/cream/walnut = cover & furniture
Floating text labels name every element (visible in the editor; hidden in game).
Placeholder Shelf Life props dress the routes (clocks on the upper shelf, etc.).
"""

import os
import sys

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))

import unreal  # noqa: E402
from shelflife_unreal import (  # noqa: E402
    build_instances, build_master, eal, log, make_instance, run_and_maybe_quit, sub,
)

MAP = "/Game/Maps/L_ClockGallery_Graybox"
CUBE = "/Engine/BasicShapes/Cube"          # 100 cm, pivot at centre
CYL = "/Engine/BasicShapes/Cylinder"       # 100 cm diameter x 100 cm, pivot at centre
SPHERE = "/Engine/BasicShapes/Sphere"      # 100 cm diameter
WALL_H, INNER_H, T = 6.0, 3.0, 0.2

A = None   # actor subsystem
M = {}     # materials


def V(x, y, z):
    return unreal.Vector(x * 100.0, y * 100.0, z * 100.0)


def spawn_mesh(path, label, center, scale, mat, folder, yaw=0.0, pitch=0.0, roll=0.0):
    actor = A.spawn_actor_from_object(eal.load_asset(path), V(*center), unreal.Rotator(roll, pitch, yaw))
    actor.set_actor_scale3d(unreal.Vector(*scale))
    if mat is not None:
        actor.static_mesh_component.set_material(0, mat)
    actor.set_actor_label(label)
    actor.set_folder_path(folder)
    return actor


def box(label, x0, x1, y0, y1, z0, z1, mat, folder="Graybox/Architecture"):
    """Axis-aligned box from min/max corners in metres."""
    return spawn_mesh(CUBE, label, ((x0 + x1) / 2, (y0 + y1) / 2, (z0 + z1) / 2),
                      (x1 - x0, y1 - y0, z1 - z0), mat, folder)


def cyl(label, x, y, z0, z1, dia, mat, folder="Graybox/Gameplay"):
    return spawn_mesh(CYL, label, (x, y, (z0 + z1) / 2), (dia, dia, z1 - z0), mat, folder)


def sphere(label, x, y, z, dia, mat, folder="Graybox/Gameplay"):
    return spawn_mesh(SPHERE, label, (x, y, z), (dia, dia, dia), mat, folder)


def wall_x(label, y, x0, x1, h, gaps=(), mat=None, folder="Graybox/Architecture"):
    """Wall running east-west at y, with gaps [(gx0, gx1, gz0, gz1)] cut as openings."""
    mat = mat or M["wall"]
    cuts = sorted(gaps)
    x = x0
    for gx0, gx1, gz0, gz1 in cuts:
        if gx0 > x:
            box(label, x, gx0, y - T / 2, y + T / 2, 0, h, mat, folder)
        if gz0 > 0:
            box(label + "_Sill", gx0, gx1, y - T / 2, y + T / 2, 0, gz0, mat, folder)
        if gz1 < h:
            box(label + "_Lintel", gx0, gx1, y - T / 2, y + T / 2, gz1, h, mat, folder)
        x = gx1
    if x < x1:
        box(label, x, x1, y - T / 2, y + T / 2, 0, h, mat, folder)


def wall_y(label, x, y0, y1, h, gaps=(), mat=None, folder="Graybox/Architecture"):
    mat = mat or M["wall"]
    y = y0
    for gy0, gy1, gz0, gz1 in sorted(gaps):
        if gy0 > y:
            box(label, x - T / 2, x + T / 2, y, gy0, 0, h, mat, folder)
        if gz0 > 0:
            box(label + "_Sill", x - T / 2, x + T / 2, gy0, gy1, 0, gz0, mat, folder)
        if gz1 < h:
            box(label + "_Lintel", x - T / 2, x + T / 2, gy0, gy1, gz1, h, mat, folder)
        y = gy1
    if y < y1:
        box(label, x - T / 2, x + T / 2, y, y1, 0, h, mat, folder)


def label(text, x, y, z=2.4, size=34.0, color=(1, 1, 1)):
    a = A.spawn_actor_from_class(unreal.TextRenderActor, V(x, y, z), unreal.Rotator(0, 0, 180))
    tr = a.text_render
    tr.set_editor_property("text", text)
    tr.set_editor_property("world_size", size)
    tr.set_editor_property("horizontal_alignment", unreal.HorizTextAligment.EHTA_CENTER)
    tr.set_editor_property("text_render_color", unreal.Color(r=int(color[0] * 255), g=int(color[1] * 255),
                                                             b=int(color[2] * 255), a=255))
    a.set_actor_hidden_in_game(True)
    a.set_actor_label("Label_" + text.split("\n")[0].replace(" ", "_")[:40])
    a.set_folder_path("Graybox/Labels")


def prop(name, folder, x, y, z, yaw=0.0):
    path = f"{folder}/{name}"
    if not eal.does_asset_exist(path):
        return
    a = A.spawn_actor_from_object(eal.load_asset(path), V(x, y, z), unreal.Rotator(0, 0, yaw))
    a.set_actor_label(f"{name}_{x:.0f}_{y:.0f}")
    a.set_folder_path("Dressing/Props")


def light(label_text, x, y, z, intensity=30.0, radius=9.0, color=(1.0, 0.66, 0.35)):
    a = A.spawn_actor_from_class(unreal.PointLight, V(x, y, z))
    lc = a.get_component_by_class(unreal.PointLightComponent)
    lc.set_editor_property("intensity", intensity)
    lc.set_editor_property("attenuation_radius", radius * 100)
    lc.set_light_color(unreal.LinearColor(*color, 1.0), True)
    a.set_actor_label("Light_" + label_text)
    a.set_folder_path("Lighting")


def build():
    global A
    A = sub(unreal.EditorActorSubsystem)
    lvl = sub(unreal.LevelEditorSubsystem)

    master = build_master()
    pal = build_instances(master)
    M.update({
        "floor": make_instance(master, "MI_Graybox_Floor", unreal.LinearColor(0.32, 0.32, 0.33, 1), roughness=0.8),
        "wall": make_instance(master, "MI_Graybox_Wall", unreal.LinearColor(0.16, 0.17, 0.19, 1), roughness=0.9),
        "low": make_instance(master, "MI_Graybox_Low", unreal.LinearColor(0.50, 0.50, 0.52, 1), roughness=0.8),
        "walnut": pal["M_Wood_Walnut"], "teal": pal["M_Paint_Teal"], "ink": pal["M_Paint_InkBlue"],
        "brass": pal["M_Brass_Aged"], "cream": pal["M_Ceramic_Cream"], "berry": pal["M_Accent_Berry"],
        "mint": pal["M_Enchanted_Mint"],
    })

    # Fresh map every run
    if eal.does_asset_exist(MAP):
        lvl.load_level("/Game/Maps/L_ImportTest")
        eal.delete_asset(MAP)
    lvl.new_level(MAP)

    # ---------------------------------------------------------- shell 24 x 18 x 6
    box("Floor", -0.2, 24.2, -0.2, 18.2, -0.1, 0.0, M["floor"])
    wall_x("Wall_South", -0.1, -0.2, 24.2, WALL_H)
    wall_x("Wall_North", 18.1, -0.2, 24.2, WALL_H)
    wall_y("Wall_West", -0.1, 0.0, 18.0, WALL_H)
    wall_y("Wall_East", 24.1, 0.0, 18.0, WALL_H)

    # ---------------------------------------------------------- loading bay + shutter
    # Shutter centre (22, 2): interior wall at y=2 with a 3 m opening (x 20.5-23.5).
    wall_x("LoadingBay_Wall", 2.0, 19.4, 24.0, INNER_H, gaps=[(20.5, 23.5, 0.0, 2.6)])
    wall_y("LoadingBay_Side", 19.4, 0.0, 2.0, INNER_H)
    box("Loading_Shutter", 20.5, 23.5, 1.96, 2.04, 0.0, 2.6, M["ink"], "Graybox/Gameplay")
    for hx in (20.0, 23.0):  # two separated release handles (pull together)
        cyl(f"Shutter_Handle_{hx:.0f}", hx, 2.45, 0.0, 1.1, 0.18, M["berry"])
        box(f"Shutter_Handle_{hx:.0f}_Grip", hx - 0.15, hx + 0.15, 2.38, 2.52, 1.0, 1.1, M["brass"], "Graybox/Gameplay")
    box("Shutter_KeySlot", 23.12, 23.22, 2.4, 2.5, 0.85, 1.0, M["mint"], "Graybox/Gameplay")
    box("Exit_Zone", 20.5, 23.5, 0.1, 1.9, 0.0, 0.01, M["low"], "Graybox/Gameplay")
    label("LOADING SHUTTER\n(key slot right post)", 22.0, 2.6, 3.0)
    label("Release handle", 20.0, 2.45, 1.7, 22)
    label("Release handle", 23.0, 2.45, 1.7, 22)

    # ---------------------------------------------------------- office alcove + corridor
    # Office x 19-24, y 14-18. Door at (21, 14); high window from the upper shelf side.
    wall_x("Office_South", 14.0, 19.0, 24.0, INNER_H, gaps=[(20.25, 21.75, 0.0, 2.4), (22.5, 23.7, 1.1, 2.3)])
    wall_y("Office_West", 19.0, 14.0, 18.0, INNER_H, gaps=[(15.25, 16.75, 0.0, 2.4)])
    # Corridor y 14-18 from the repair-bench hatch (6, 14) to the office.
    wall_x("Corridor_South_Tall", 14.0, 0.0, 7.0, INNER_H, gaps=[(5.6, 6.4, 0.0, 0.6)])
    box("Low_Divider", 7.0, 19.0, 13.9, 14.1, 0.0, 1.0, M["low"])  # see the goal, not watched constantly
    label("OFFICE ALCOVE", 21.5, 16.8, 3.3)
    label("Office door", 21.0, 13.8, 2.6, 22)
    label("Office corridor", 12.0, 16.0, 1.4, 26)
    label("Hatch (6,14)", 6.0, 13.8, 0.9, 22)
    label("Low divider 1 m", 13.0, 13.8, 1.3, 22)

    # Key display cabinet (21, 16): glass alarm sensor, mint winding key inside
    box("Key_Cabinet", 20.25, 21.75, 16.4, 17.2, 0.0, 1.8, M["cream"], "Graybox/Gameplay")
    box("Winding_Key", 20.94, 21.06, 16.33, 16.4, 1.05, 1.3, M["mint"], "Graybox/Gameplay")
    sphere("Cabinet_Alarm_Sensor", 21.0, 16.8, 1.9, 0.18, M["berry"])
    label("KEY CABINET\n(winding key)", 21.0, 16.0, 2.3)

    # ---------------------------------------------------------- Lensling camera (12, 17, 4.7)
    box("Lensling_Mount", 11.92, 12.08, 17.0, 18.0, 4.62, 4.78, M["brass"], "Graybox/Gameplay")
    sphere("Lensling_Camera", 12.0, 17.0, 4.7, 0.45, M["berry"])
    spawn_mesh(CYL, "Lensling_Lens", (12.0, 16.72, 4.62), (0.2, 0.2, 0.15), M["ink"], "Graybox/Gameplay",
               pitch=0.0, roll=90.0)
    label("LENSLING CAMERA\nsweeps W->E every 8 s", 12.0, 16.6, 5.4)

    # ---------------------------------------------------------- main aisle (12,3)->(12,15)
    box("Main_Aisle_Stripe", 10.5, 13.5, 3.0, 15.0, 0.0, 0.005, M["ink"], "Graybox/Routes")
    label("MAIN AISLE (exposed)", 12.0, 9.5, 0.4, 40)

    # Cover islands
    box("Cover_A_GrandfatherClock", 8.7, 9.3, 6.775, 7.225, 0.0, 1.2, M["teal"], "Graybox/Cover")
    label("Cover A\n1.2 m clock", 9.0, 7.0, 1.6, 22)
    box("Cover_B_Plinth", 14.5, 15.5, 7.5, 8.5, 0.0, 0.9, M["cream"], "Graybox/Cover")
    label("Cover B\n0.9 m plinth", 15.0, 8.0, 1.6, 22)

    # Clock-face crank (10, 13, 0)
    box("Crank_Pedestal", 9.7, 10.3, 12.7, 13.3, 0.0, 1.0, M["walnut"], "Graybox/Gameplay")
    cyl("Crank_ClockFace", 10.0, 13.0, 1.0, 1.06, 0.55, M["brass"])
    box("Crank_RedHand", 9.98, 10.02, 13.0, 13.25, 1.06, 1.08, M["berry"], "Graybox/Gameplay")
    label("CLOCK-FACE CRANK\n(align red hand)", 10.0, 13.0, 1.8, 24)

    # Pendulum anchor & brake (15, 12, 3.0) hanging from a beam to the east wall
    box("Pendulum_Beam", 14.8, 24.0, 11.9, 12.1, 3.1, 3.3, M["walnut"], "Graybox/Gameplay")
    cyl("Pendulum_Brake_Anchor", 15.0, 12.0, 2.85, 3.15, 0.3, M["brass"])
    cyl("Pendulum_Rod", 15.0, 12.0, 1.2, 2.85, 0.05, M["brass"])
    spawn_mesh(CYL, "Pendulum_Bob", (15.0, 12.0, 1.1), (0.6, 0.6, 0.08), M["brass"], "Graybox/Gameplay", roll=90.0)
    label("PENDULUM BRAKE (chain hook)", 15.0, 12.0, 3.6, 24)

    # ---------------------------------------------------------- repair-bench low route (west)
    # Interpretation: 0.75 m bench along x 2-3, floor route x 3-6 hidden from the aisle
    # camera by 1.4 m shelving at x 6.
    box("Repair_Bench", 2.0, 3.0, 5.0, 14.0, 0.0, 0.75, M["walnut"], "Graybox/Routes")
    box("Bench_Route_Shelving", 6.0, 6.3, 5.0, 13.0, 0.0, 1.4, M["low"], "Graybox/Cover")
    box("Tremor_Mat", 4.9, 6.1, 12.6, 13.8, 0.0, 0.02, M["brass"], "Graybox/Gameplay")
    label("REPAIR-BENCH ROUTE (low, concealed)", 4.5, 9.5, 1.8, 26)
    label("Tremor mat", 5.5, 13.2, 0.4, 20)

    # ---------------------------------------------------------- upper clock shelf (east)
    box("Upper_Clock_Shelf", 17.0, 22.0, 5.0, 13.0, 0.0, 1.1, M["walnut"], "Graybox/Routes")
    box("Pip_Climb_Crate", 16.2, 17.0, 5.6, 6.4, 0.0, 0.55, M["low"], "Graybox/Routes")
    box("Safe_Tock_Placement", 17.4, 18.6, 9.4, 10.6, 1.1, 1.12, M["teal"], "Graybox/Gameplay")
    label("UPPER CLOCK SHELF (1.1 m)\nPip climbs, carries Tock", 19.5, 9.0, 2.4, 26)
    label("Safe Tock placement\n(chain reaches brake)", 18.0, 10.0, 1.7, 20)
    label("Climb crate", 16.6, 6.0, 0.9, 20)

    # ---------------------------------------------------------- start display shelf (2, 2)
    box("Start_Display_Shelf", 1.0, 3.0, 1.7, 2.7, 0.0, 0.05, M["cream"], "Graybox/Gameplay")
    for i, px in enumerate((1.6, 2.4)):
        ps = A.spawn_actor_from_class(unreal.PlayerStart, V(px, 2.2, 1.0), unreal.Rotator(0, 0, 90))
        ps.set_actor_label(f"PlayerStart_{'Pip' if i == 0 else 'Tock'}")
        ps.set_folder_path("Gameplay")
    label("START DISPLAY SHELF\n(spawn)", 2.0, 2.2, 1.8)

    # ---------------------------------------------------------- prop dressing
    shared, gallery = "/Game/Art/Props/Shared", "/Game/Art/Props/ClockGallery"
    for py in (6.0, 7.6, 11.4, 12.4):            # clocks on the upper shelf, facing west
        prop("SM_Clock_Mantel_A", gallery, 21.5, py, 1.1, yaw=90)  # face west (assets face +Y)
    prop("SM_Clock_Mantel_A", gallery, 0.5, 4.0, 0.0)       # disguise spot near start
    prop("SM_Stool_Wood_A", shared, 11.0, 12.3, 0.0)
    prop("SM_Lamp_Table_A", shared, 2.5, 7.0, 0.75)
    prop("SM_Book_Stack_A", shared, 2.5, 10.5, 0.75)
    prop("SM_Vase_Teal_A", shared, 15.0, 8.0, 0.9)
    prop("SM_MusicBox_A", shared, 2.7, 2.2, 0.05)
    prop("SM_Book_Stack_A", shared, 8.2, 7.0, 0.0)

    # ---------------------------------------------------------- lighting (amber pools + moonlight)
    moon = A.spawn_actor_from_class(unreal.DirectionalLight, V(12, 9, 8), unreal.Rotator(0, -50, 35))
    dl = moon.get_component_by_class(unreal.DirectionalLightComponent)
    dl.set_editor_property("intensity", 2.5)
    dl.set_light_color(unreal.LinearColor(0.62, 0.74, 1.0, 1.0), True)  # cool moonlight
    moon.set_actor_label("Light_Moon")
    moon.set_folder_path("Lighting")
    sky = A.spawn_actor_from_class(unreal.SkyLight, V(12, 9, 7))
    sky.get_component_by_class(unreal.SkyLightComponent).set_editor_property("intensity", 0.6)
    sky.set_actor_label("Light_Sky")
    sky.set_folder_path("Lighting")
    atmo = A.spawn_actor_from_class(unreal.SkyAtmosphere, V(12, 9, 7))
    atmo.set_actor_label("SkyAtmosphere")
    atmo.set_folder_path("Lighting")
    for name, (x, y, z) in {"Start": (2, 2.5, 2.6), "Bench": (3.2, 9, 2.6), "Crank": (10, 12.5, 2.6),
                            "Office": (21.5, 16, 2.6), "Shelf": (19.5, 9, 3.4), "Shutter": (22, 3, 2.8)}.items():
        light(name, x, y, z)

    # ---------------------------------------------------------- navigation
    nav = A.spawn_actor_from_class(unreal.NavMeshBoundsVolume, V(12, 9, 1.5))
    nav.set_actor_scale3d(unreal.Vector(12.3, 9.3, 1.7))  # 200 cm brush -> 24.6 x 18.6 x 3.4 m
    nav.set_actor_label("NavMeshBounds")
    nav.set_folder_path("Gameplay")

    lvl.save_current_level()
    log(f"built {MAP}")


def main():
    build()
    log("clock gallery DONE")


if __name__ == "__main__":
    run_and_maybe_quit(main)
