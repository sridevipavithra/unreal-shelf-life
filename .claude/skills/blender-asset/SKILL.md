---
name: blender-asset
description: Create or change a Shelf Life prop, environment piece, device or character with the scripted Blender kit, render review images, and export FBX for Unreal. Use for any new asset, asset variation, or art change (shape, colour, face, animation clip).
---

# Scripted Blender assets

All art is procedural Python on top of `ShelfLifeArt/Blender/Scripts/shelflife_kit.py` (palette, materials,
primitives, export) and `shelflife_character.py` (rigs, seamless skinning, clips). One script per asset or kit:
`build_SM_<Name>.py` for static meshes, `build_SK_<Name>.py` for characters.

## Before building

Read `Docs/01` (art direction) and, for characters, `Docs/02` and `Docs/09`. Constraints:
- **World scale 4x real** (`WORLD_SCALE`): the toys are ~0.75 m; furniture is giant.
- Colours from the kit palette only (oak, plum, gold, brass, mint, berry, cream...). Matte vertex-colour gradients,
  not gloss.
- Pip: wind-up toadstool, painted face (no 3D features, **no blush**). Tock: final design — don't change it.

## Build

```powershell
blender --background --factory-startup --python ShelfLifeArt/Blender/Scripts/build_SM_Devices.py -- ShelfLifeArt
blender --background --factory-startup --python ShelfLifeArt/Blender/Scripts/build_all.py -- ShelfLifeArt   # everything
```

Each script starts from an empty factory scene and ends with a bounds check; `build_all.py` prints a PASS / FAIL
table. A FAIL means the asset's size breaks the scale rules — fix the script, not the check.

## Review before importing

Render and **look** before anything goes to Unreal:

```powershell
blender -b --factory-startup --python ShelfLifeArt/Blender/Scripts/render_sheet.py -- ShelfLifeArt <out.png> <folder> [...]
```

`render_previews.py` (per-asset three-quarter views), `render_diorama.py` (a toy's-eye scene), `render_icons.py`
(HUD icons). For a character face, render a close-up first.

## Variations

Make variations by parameters in the script (size, palette entry, part counts) and a loop that writes
`SM_<Name>_A/_B/...`, so every variant stays reproducible and consistent with the kit.

## Gotchas

- Blender 5.3: call `view_layer.update()` after linking an object, before selecting or exporting it.
- Primitives carry a `UVMap`; remove it before adding face UVs (painted faces).
- Characters face +Y in Unreal; sockets are written to `<name>.sockets.json` and restored on import.

Then run the `unreal-pipeline` skill (`props` / `environment` / `characters` step).
