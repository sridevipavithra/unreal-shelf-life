# Blender 5.3 Production Guide: Shelf Life

Version 0.2 | First asset: Enchanted Mantel Clock | Target engine: Unreal Engine 5

> **v0.3 updates (supersede the numbers below where they differ):** the world is built at **4× real size** (`WORLD_SCALE` in `shelflife_kit.py`), so prop sizes are real × 4: mantel clock 1.40 m, table lamp 1.92 m, vase 1.20 m, book stack 0.52 m, stool 1.80 m, music box 0.64 m wide. The palette is extended (see Docs/01). Pip and Tock are redesigned (see Docs/02), and Tock has no legs. All assets are script-built: `ShelfLifeArt/Blender/Scripts/build_all.py`, then `ShelfLifeArt/Unreal/run_pipeline.py`. Props export with transforms baked; characters export from a centimetre scene (Unreal's Interchange importer ignores FBX object scale).

This guide is written as a hands-on first session, not a general art brief. Follow it to create, save, export, and verify one finished prop. Later sections establish the repeatable pipeline for prop families, Pip and Tock, and animation. Blender is used to make original assets; gameplay behavior, collision tuning, sockets, and procedural placement are implemented in Unreal.

## 1. Visual direction: whimsical fantasy

The game's art direction is **whimsical fantasy**: a believable antique shop has quietly become magical after closing. The magic feels handmade and charming. Avoid horror cues, realistic grime, hard sci-fi panels, and noisy surface detail. Think warm wood, painted toys, tiny brass mechanisms, soft moonlight, embroidered labels, and one or two impossible details that suggest the objects are alive.

For asset making, use these rules:

- Give every prop a readable outline and one memorable feature visible from across a split-screen view.
- Use broad color regions and bevels. Reserve small details for close-up focal points.
- Make magic visible through a restrained accent: a glowing rune, floating dust motes, a tiny orbiting star, or a softly lit seam. Do not make emissive decoration cover an interaction cue.
- Keep the prop's shape and color plausible for its display location. This lets players hide among believable shop objects.
- Use the same material families across the set so generated assets look like they belong together.

Starter palette (hex values are art targets; adjust in Unreal's material instances after import):

| Material | Hex | Use |
|---|---|---|
| Bellwether teal | `#386F70` | painted wood and fabric |
| Deep ink blue | `#263B56` | secondary paint, shadow accents |
| Warm cream | `#F2DDB2` | ceramic, clock faces, labels |
| Aged brass | `#C58A3A` | trim, keys, hinges |
| Berry red | `#B65358` | small focal accents |
| Walnut | `#593B2D` | dark wood |
| Enchanted mint | `#8DD6B0` | tiny magical glow only |

Keep the base color values consistent, but do not bake the room's lighting into the asset. The Clock Gallery's amber lamps and cool moonlight are Unreal lighting, not Blender textures.

## 2. Folder and naming setup

In the project folder, create or use this structure:

```text
ShelfLifeArt/
  Blender/
    Props/ClockGallery/
    Characters/Pip/
    Characters/Tock/
    Characters/Watchwork/
    Materials/
  Exports/
    FBX/Props/
    FBX/Characters/
```

For the first prop, save the source file as:

```text
ShelfLifeArt/Blender/Props/ClockGallery/SM_Clock_Mantel_A.blend
```

Use the same stem for the export: `SM_Clock_Mantel_A.fbx`. Prefixes: `SM_` static mesh, `SK_` skeletal mesh, `RIG_` armature, `M_` material, `MI_` material instance in Unreal, `A_` animation. Suffix variants with `_A`, `_B`, etc. Do not put version numbers like `final_final` in asset names; use source control or dated backups for history.

## 3. First practical asset: Enchanted Mantel Clock

Make this asset first because it exercises scale, silhouette, bevels, materials, pivot placement, and the Blender-to-Unreal export path without requiring a rig.

### Asset specification

- Unreal size target: **52 cm wide × 24 cm deep × 92 cm tall**.
- Blender scene units: Metric, Unit Scale `1.0`; model dimensions below are in metres.
- Object origin: center of the footprint at floor level `(X=0, Y=0, Z=0)`.
- Front direction: Blender `-Y`; top: `+Z`.
- Classification in game: floor/display prop; static; eligible disguise shell; not handheld in the first prototype.
- Silhouette: broad stepped wooden base, narrow body, rounded shoulders, peaked arch, large cream clock face, two brass bells, and a small mint rune above the dial.
- Detail budget: 10–14 visible pieces, no tiny gears that disappear at gameplay distance.

### Blender steps

1. Open Blender 5.3 and choose **File > New > General**. Save immediately with **File > Save As** to `SM_Clock_Mantel_A.blend` in the folder above.
2. In **Scene Properties → Units**, set **Unit System** to `Metric` and **Unit Scale** to `1.000`. Work in metres. A Blender dimension of `1.0 m` should import as `100 cm` in Unreal when the export/import scale is correct.
3. Delete the default cube, camera, and light. Keep the scene empty except for your model. Use the Outliner to create a collection named `EXP_SM_Clock_Mantel_A`; put only exportable mesh objects in this collection. Create a second collection `REF_NonExport` for any reference image or measuring helper.
4. Build the large forms first. In Blender, add a cube with **Shift+A → Mesh → Cube**. Use the Item panel (`N`) to enter dimensions and location numerically. Apply dimensions with **Object → Apply → Scale** before beveling.

Use these dimensions and centers (all dimensions in metres, locations are object centers):

| Object name | Shape / dimensions (X × Y × Z) | Location (X, Y, Z) | Material |
|---|---|---|---|
| `Clock_Base_Walnut` | Beveled box `0.52 × 0.24 × 0.12` | `(0, 0, 0.06)` | Walnut |
| `Clock_Base_Trim` | Beveled box `0.46 × 0.21 × 0.035` | `(0, -0.002, 0.14)` | Aged brass |
| `Clock_Body_Teal` | Beveled box `0.37 × 0.19 × 0.56` | `(0, 0, 0.45)` | Bellwether teal |
| `Clock_Crown_Walnut` | UV sphere scaled to `0.41 × 0.21 × 0.30` | `(0, 0, 0.76)` | Walnut |
| `Clock_Crown_Trim` | Torus, major radius about `0.16`, minor radius `0.012` | `(0, -0.106, 0.79)` | Aged brass |
| `Clock_Dial_Rim` | Cylinder, radius `0.148`, depth `0.025`; rotate X `90°` | `(0, -0.113, 0.52)` | Aged brass |
| `Clock_Dial_Cream` | Cylinder, radius `0.132`, depth `0.012`; rotate X `90°` | `(0, -0.13, 0.52)` | Warm cream |
| `Clock_Bell_L` | UV sphere scaled to `0.105 × 0.105 × 0.09` | `(-0.15, 0, 0.865)` | Aged brass |
| `Clock_Bell_R` | Duplicate left bell | `(0.15, 0, 0.865)` | Aged brass |
| `Clock_Rune` | 5-point star or small bevelled diamond, width `0.07` | `(0, -0.14, 0.72)` | Enchanted mint |

The highest point is approximately `0.91 m` with the rounded crown and bells, within the 92 cm target. Keep the lower footprint centered over the origin. The dial faces toward `-Y`, so it is visible from the usual Blender front view and from an Unreal camera placed in front of the prop.

5. Add a bevel to the wooden boxes: select a box, **Ctrl+B**, type `0.015`, then use the mouse wheel for 2–3 segments; or add a Bevel modifier with Width `0.015 m` and Segments `3`. Apply scale before beveling. Use smaller bevel widths (`0.004–0.008 m`) on brass details.
6. Add the clock hands from thin cubes or curves. Place them just in front of the cream dial (slightly more negative Y than the dial surface). Use a short brass minute hand and a berry-red hour hand. Add 12 simple raised hour marks rather than numerals. Keep hands and marks visually large enough to survive the split-screen camera.
7. Assign materials. In **Material Properties → New**, name them `M_Wood_Walnut`, `M_Paint_Teal`, `M_Brass_Aged`, `M_Ceramic_Cream`, `M_Enchanted_Mint`, and `M_Accent_Berry`. For a simple first pass, use Principled BSDF with Metallic `0.0` for wood/paint/ceramic, `0.65` for brass, Roughness `0.55` for painted wood, `0.35` for brass, and `0.7` for ceramic. Use the palette hex values above for Base Color. In a game material, the mint rune can become emissive; keep the Blender preview subtle.
8. Give the large forms the same broad visual language: soft bevels, smooth shading only on curved forms, and no extra surface noise. For flat-shaded forms, use **Object → Shade Auto Smooth** if available in the current context menu; otherwise keep the faces flat and bevel edges. Do not let smoothing distort hard-surface edges.
9. In the Outliner, select all export meshes and move them into `EXP_SM_Clock_Mantel_A`. Rename every object before export. Remove any camera, light, helper, or reference object from that collection. Save the `.blend` file.
10. Check from the front, side, and a 3/4 view. Set the viewport to **Material Preview** and zoom out until the clock is about 15% of the viewport height. The teal body, cream dial, bells, and rune should still read separately. If the dial or rune vanishes, enlarge it; do not solve readability only by adding a glow.

### Optional AI-generated Blender script prompt

Use this prompt in ChatGPT or another coding assistant if you want the scene built by a Blender Python script. Ask for the script text first; review it before running. Do not provide Fab asset files or textures as reference inputs.

```text
Write one self-contained Blender 5.3 Python script that creates an original, whimsical-fantasy antique mantel clock prop for the game Shelf Life. Use only bpy and Blender primitives; do not use external files, internet access, add-ons, operators that require a specific editor context, or destructive filesystem actions. Do not clear or modify objects outside the collection created by the script.

Requirements:
- Create a collection named EXP_SM_Clock_Mantel_A and place all newly created export meshes inside it.
- Build a static, non-rigged prop with its footprint centered at world X=0,Y=0 and its base at Z=0. Front faces Blender -Y; Z is up.
- Target final bounds: 0.52 m wide, 0.24 m deep, 0.92 m tall (allow max 2 cm tolerance). Use applied object scales and bevels that do not exceed the silhouette.
- Include a stepped walnut base, teal painted body, rounded walnut crown, aged-brass trim and two bells, large warm-cream dial, simple readable hands and 12 large hour marks, one small enchanted-mint rune, and a restrained berry accent.
- Use 10–14 major visible pieces. Keep the shape readable at split-screen gameplay distance. Style: cozy antique shop, playful magical detail, soft bevels, low-poly/stylized, clean geometry. No horror, no realistic dirt, no logos, no text, no tiny gear clutter.
- Create named Principled materials: M_Wood_Walnut (#593B2D), M_Paint_Teal (#386F70), M_Brass_Aged (#C58A3A), M_Ceramic_Cream (#F2DDB2), M_Enchanted_Mint (#8DD6B0), M_Accent_Berry (#B65358). Use hex-to-linear conversion correctly or state clearly if assigning display-space RGB.
- Name objects with Clock_ prefixes and put all export meshes in EXP_SM_Clock_Mantel_A. Do not create cameras or lights. Set metric units and Unit Scale 1.0.
- At the end, print a short report of object count and world-space bounding-box dimensions. Include comments explaining the major sections.

Return only the complete Python script in one code block. Do not claim it was tested unless it was actually run in Blender 5.3. If an API detail may differ, favor simple stable bpy data APIs and note it in a comment.
```

To use the response: in Blender, choose the **Scripting** workspace, click **New** in the Text Editor, paste the reviewed script, and click **Run Script**. Check the Outliner, dimensions, materials, and front view against the specification. Save a separate `.blend` copy before making manual edits. A script-generated mesh is a starting blockout; fix silhouette, bevels, normals, and readability by eye.

## 4. Export the clock to Unreal

Do the first export only after the mesh looks correct and is saved.

1. Select only the clock mesh objects in `EXP_SM_Clock_Mantel_A`. Do not select the reference collection.
2. Choose **File → Export → FBX (.fbx)**. In the export panel, set the file path to `ShelfLifeArt/Exports/FBX/Props/SM_Clock_Mantel_A.fbx`.
3. In the FBX export options, enable **Selected Objects**; set **Object Types** to Mesh; set **Forward** to `-X` and **Up** to `Z`; enable **Apply Unit**; leave export Scale at `1.00`. Blender's FBX options convert its Y-forward/Z-up convention to the selected target axes. If you use a different exporter preset, do a single test import rather than trusting the filename or preview.
4. In Unreal, create `/Game/Art/Props/ClockGallery`. Drag the FBX into that folder. In the import dialog, use **Static Mesh** (not Skeletal Mesh), enable **Combine Meshes** so the clock arrives as one actor mesh for this first prototype, and enable **Import Materials** only if you want a placeholder. Create/assign proper Unreal materials afterward. Do not generate collision from all decorative pieces; use a simple box or capsule collision in the Static Mesh Editor.
5. Check the imported asset in Unreal: expected height about `92 cm`, base rests on ground at Z=0, dial faces the expected direction, no 90° rotation, no unexpected scale, no missing pieces, and no black/inverted faces. Place it in a simple lit test map and compare front/side silhouette with Blender.
6. If the model imports at 0.92 cm or 92 m, stop and correct the unit/export setup before exporting the rest of the library. Do not compensate by scaling every Unreal instance.

Blender's current FBX manual documents axis conversion, selected-object export, and unit settings. Epic's static-mesh pipeline guide describes the FBX import path and mesh setup. Use these as references when UI labels differ: [Blender 5.3 FBX export](https://docs.blender.org/manual/en/5.3/files/import_export/fbx_legacy.html) and [Unreal Engine 5.8 static-mesh FBX pipeline](https://dev.epicgames.com/documentation/en-us/unreal-engine/fbx-static-mesh-pipeline-in-unreal-engine).

## 5. Build the prop set after the clock test passes

Keep each deliverable independent and test one from each size class before making variants.

| First prop | Target size | Gameplay role | Distinct silhouette |
|---|---:|---|---|
| `SM_Lamp_Table_A` | 0.28 m tall | tabletop disguise; possible light source | wide shade, thin stem, round base |
| `SM_Vase_Teal_A` | 0.32 m tall | floor/table disguise | broad belly, narrow neck, two leaves |
| `SM_Book_Stack_A` | 0.20 m tall | low cover; movable later | three offset thick books, cloth bookmark |
| `SM_Stool_Wood_A` | 0.42 m tall | cover / climb aid | round padded seat, four chunky legs |
| `SM_MusicBox_A` | 0.22 m wide | decoy/audio source | square box, open lid, visible ballerina silhouette |

For every asset, make an `A` base version, then only add a `B` variant when it changes a gameplay read (color family, silhouette, or display size), not merely a tiny ornament. Before building many props, create a shared palette and test colors in Unreal's warm and cool lighting.

Per-asset completion checklist: source `.blend` saved; mesh names follow convention; origin and dimensions match the specification; transforms applied; visible faces have correct normals; materials use the approved palette; export collection contains only intended objects; FBX imports at correct scale/orientation; collision and gameplay metadata are recorded in Unreal.

## 6. Character production plan: Pip and Tock

Do not begin final character modeling until the sample skeleton is inspected in the actual Unreal project. UE5 skeleton compatibility is not mandatory; it is a reuse decision. Matching the Game Animation Sample Skeleton can save setup only if the bone hierarchy and proportions support the toy designs.

### Character blockout order

1. In Unreal, open the actual Game Animation Sample player skeletal mesh and its Skeleton asset. Record the asset path, root bone, bone names, parent-child hierarchy, facing direction, character height, and the location of pelvis, shoulders, wrists, ankles, and head. Save a screenshot or a short bone-name table in `Characters/README.md`.
2. In Blender, make a neutral gray blockout for Pip and Tock from separate primitive pieces. Target Pip height `0.75 m` and Tock height `0.85 m`. These are prototype targets, not final balance values. Stand both on Z=0, face `-Y`, and keep the origin between the feet at ground level. Tock must fit Pip's carry socket without hiding Pip's face or chain-aiming arm.
3. Test the silhouette in Unreal beside a 1 m cube and a 92 cm clock prop. Adjust proportions before adding materials or detailed sculpting.
4. Decide whether each toy can use the sample hierarchy. If yes, reproduce its bone names and hierarchy exactly and keep matching scale/orientation. If not, create a clean toy skeleton and plan an IK Rig/IK Retargeter setup in Unreal. Do not rename sample bones casually and expect direct Skeleton sharing.

### Toy geometry and rigid weighting

Pip and Tock are toy characters built from hard parts. Model head, torso, arms, hands, upper/lower legs, and feet as separate meshes or clearly separated mesh islands. Tock's leg joints should support a small, uneven shuffle cycle; he needs no run, jump, or climb animation. Keep eyes, ears, costume panels, and clockwork decorations as separate pieces attached to a stable bone. In Blender, parent each hard part to the corresponding bone or assign its vertices fully to one bone at weight `1.0`; do not run automatic smooth weights across rigid wooden plates. At joints, hide gaps with a collar, cuff, or overlap. Keep the winding key, chain, and disguise shell as separate accessories, not bones unless animation requires them.

For the first rig test, make only these clips: `A_Pip_Idle`, `A_Pip_Walk`, `A_Tock_Idle`, `A_Tock_Shuffle`, and `A_Tock_CarriedAim`. A clip should be 30 fps, begin at frame 1, have a documented end frame, loop only if intended, and keep root motion consistent with the chosen Unreal movement setup. Export one animation at a time during the first test. Verify Pip's walk, Tock's much slower shuffle, and Tock aiming while attached to Pip before authoring the full carry or stealth set.

### Rig and animation acceptance tests

- Both characters stand at the expected height and face the same direction as the sample; Tock's shuffle is visibly much slower than Pip's walk.
- Root/pelvis hierarchy has no extra unintended parent; no duplicate `Armature` or leaf bones are added on export.
- At idle, Pip's walk, and Tock's shuffle extremes, joints bend in the intended direction; no hard parts twist or detach.
- The character can be attached to the teammate carry socket without feet/head intersecting the carrier in the compact pose.
- A disguise shell can attach to a socket while the character mesh is hidden; no gameplay capsule or ability logic is authored in Blender.

## 7. Animation and character export checklist

For a skeletal FBX, export only the intended character mesh and armature. In Blender FBX options, use the same axis conversion and unit settings as the successful prop test. Disable **Add Leaf Bones**. Do not export cameras, lights, reference images, or unrelated characters. Export the mesh separately from animation clips for the initial rig check; once verified, use a consistent animation export method and naming scheme. In Unreal, import the first mesh as a new Skeleton unless the hierarchy is proven compatible. Only select an existing Skeleton after comparing bone names and parent links.

If the rig is different from the sample rig, use Unreal's IK Rig and IK Retargeter tools to map root, pelvis, spine, head, arms, and legs. Inspect retargeted poses in engine; a successful import alone does not prove that the result animates well. Keep the Tock chain as an Unreal spline or gameplay component for the prototype, not a long chain of deform bones.

## 8. Troubleshooting table

| Problem in Unreal | Check in Blender first | Corrective action |
|---|---|---|
| Asset is tiny or enormous | Scene units, dimensions, FBX Apply Unit, export scale | Fix export/import scale, then reimport; avoid per-instance compensation |
| Asset faces sideways | Front direction and FBX Forward/Up values | Re-export with `-X` Forward and `Z` Up; verify using the clock's dial |
| Origin floats or rotates oddly | Origin location and object transforms | Set origin to footprint center at Z=0; apply rotation/scale before export |
| Dark or missing faces | Face normals and negative scale | Recalculate outside normals; remove negative scale; re-export |
| Materials look wrong | Material slot names and unsupported nodes | Use simple named materials; author final Unreal materials separately |
| Character twists on import | Bone names, hierarchy, weights, leaf bones | Compare skeleton hierarchy; remove leaf bones; use IK retargeting if mismatched |

## 9. Source references

- Blender 5.3 Manual, FBX (Legacy): https://docs.blender.org/manual/en/5.3/files/import_export/fbx_legacy.html
- Epic Games, Importing Static Meshes Using FBX in Unreal Engine 5.8: https://dev.epicgames.com/documentation/unreal-engine/importing-static-meshes-using-fbx-in-unreal-engine
- Epic Games, FBX Static Mesh Pipeline in Unreal Engine 5.8: https://dev.epicgames.com/documentation/en-us/unreal-engine/fbx-static-mesh-pipeline-in-unreal-engine
- Epic Games, Importing Skeletal Meshes Using FBX in Unreal Engine 5.8: https://dev.epicgames.com/documentation/unreal-engine/importing-skeletal-meshes-using-fbx-in-unreal-engine
- Epic Games, IK Rig and Animation Retargeting: https://dev.epicgames.com/documentation/unreal-engine/ik-rig-animation-retargeting-in-unreal-engine
