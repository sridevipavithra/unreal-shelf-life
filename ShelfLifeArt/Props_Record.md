# Shelf Life — Prop Records

Per-asset records required by `Docs/07_Tooling_and_Asset_Pipeline.md` ("Per-asset record").
Geometry facts are measured by the build scripts. Gameplay fields are **proposed** starting
values from Docs 01/03/05/09. Tune them in Unreal Data Assets, not here (Docs/07 "Data-driven game content").

## Shared rules (all props)

| | |
|---|---|
| Built by | `Blender/Scripts/build_<asset>.py` using `shelflife_kit.py` (palette, materials, bevel style, export) |
| Rebuild everything | `blender --background --factory-startup --python ShelfLifeArt/Blender/Scripts/build_all.py -- ShelfLifeArt` |
| Pivot | Footprint centre at floor, Z = 0. Front = Blender −Y, which is **+X (forward) in Unreal** |
| Export | One combined static mesh per FBX, one material slot per material, transforms baked (cm) |
| Materials | `M_Wood_Walnut`, `M_Paint_Teal`, `M_Paint_InkBlue`, `M_Brass_Aged`, `M_Ceramic_Cream`, `M_Accent_Berry`, `M_Enchanted_Mint` |
| Magic accent | Each prop has exactly one small `M_Enchanted_Mint` element (make it emissive in Unreal) |
| Collision | Simple primitive(s) added in Unreal's Static Mesh Editor, never per-decoration collision |
| Previews | `ShelfLifeArt/Previews/` (rendered by `render_previews.py`) |
| Into Unreal | `ShelfLifeArt/Unreal/setup_props.py` imports every FBX, assigns `MI_*` instances of `/Game/Art/Materials/M_ShelfLife_Master`, sets collision and places the props in `L_ImportTest`. Run it with the editor closed: `UnrealEditor.exe ShelfLife.uproject -ExecutePythonScript="…/setup_props.py" -ShelfLifeQuit -unattended` |

## Records

| Field | SM_Clock_Mantel_A | SM_Stool_Wood_A | SM_Vase_Teal_A |
|---|---|---|---|
| Source `.blend` | `Blender/Props/ClockGallery/` | `Blender/Props/Shared/` | `Blender/Props/Shared/` |
| Exported mesh | `Exports/FBX/Props/SM_Clock_Mantel_A.fbx` | `…/SM_Stool_Wood_A.fbx` | `…/SM_Vase_Teal_A.fbx` |
| Unreal path | `/Game/Art/Props/ClockGallery/` | `/Game/Art/Props/Shared/` | `/Game/Art/Props/Shared/` |
| Size W × D × H (m) | 0.52 × 0.25 × 0.91 | 0.32 × 0.33 × 0.42 | 0.26 × 0.21 × 0.32 |
| Triangles | 6,994 | 3,720 | 3,416 |
| Size class | Floor – tall | Floor – low | Tabletop / floor |
| Disguise family | Clocks | Furniture | Ceramics |
| Pickup eligibility | No (static floor/display prop) | No; **climb aid** for Pip | No (proposed); disguise only |
| Simple collision | 1 box | 1 box (or cylinder) | 1 capsule |
| Mass / noise response | Static; bells could chime on hard bump (later) | Static; wood knock on impact | Static; ceramic clink if bumped |
| Valid sockets | Floor display, wide shelf | Floor | Tabletop, shelf, floor |
| Material family | Walnut, teal, brass, cream, ink, berry, mint | Walnut, teal, brass, mint | Teal, cream, brass, ink, mint |
| Memorable feature | Big cream dial, bell "ears" | Tack-ringed teal cushion | Two arching leaves |

| Field | SM_Lamp_Table_A | SM_MusicBox_A | SM_Book_Stack_A |
|---|---|---|---|
| Source `.blend` | `Blender/Props/Shared/` | `Blender/Props/Shared/` | `Blender/Props/Shared/` |
| Exported mesh | `…/SM_Lamp_Table_A.fbx` | `…/SM_MusicBox_A.fbx` | `…/SM_Book_Stack_A.fbx` |
| Unreal path | `/Game/Art/Props/Shared/` | `/Game/Art/Props/Shared/` | `/Game/Art/Props/Shared/` |
| Size W × D × H (m) | 0.22 × 0.22 × 0.28 | 0.23 × 0.20 × 0.24 | 0.25 × 0.19 × 0.21 |
| Triangles | 3,368 | 3,100 | 1,496 |
| Size class | Tabletop | Tabletop | Tabletop / floor (low cover) |
| Disguise family | Lighting | Toys & music | Books |
| Pickup eligibility | No (proposed) | Yes, later (decoy source) | Movable later (Docs/09) |
| Simple collision | 1 capsule | 1 box | 1 box |
| Mass / noise response | Possible light source: point light at the mint bulb (Z ≈ 0.20 m) | **Decoy/audio source**: plays a tune that attracts sound-reactive Watchwork | Low cover; soft thud if pushed |
| Valid sockets | Tabletop, shelf | Tabletop, shelf | Floor, shelf, tabletop |
| Material family | Walnut, brass, teal, berry, mint | Walnut, brass, teal, cream, berry, mint | Walnut, ink, teal, cream, brass, berry, mint |
| Memorable feature | Scalloped shade, berry finial | Open lid, ballerina, brass winding key | Offset coloured spines, berry bookmark |

## Design notes and deviations

- **Vase leaves use deep ink blue.** The palette has no foliage green, and mint is reserved for small glows, so ink blue was used for a dark, readable leaf silhouette. Easy to swap if a leaf colour is added to the palette.
- **Music box width** includes the winding key (box 0.175 m + key ≈ 0.23 m). That's within the 2 cm tolerance of the 0.22 m spec.
- **Clock deviations** (parts moved so nothing floats) are listed at the top of `build_SM_Clock_Mantel_A.py`.
- Props that appear in many rooms live in `Props/Shared/`. Room-specific props go in `Props/<Room>/` (e.g. `ClockGallery`).
