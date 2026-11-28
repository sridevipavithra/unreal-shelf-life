# Tooling & Asset Pipeline

Version 0.2 | UE 5.8 + Blender 5.3

## Tools and folders

Unreal handles gameplay, local split-screen, Watchwork AI, physics, procedural room assembly, materials, collision, and import checks. Blender creates original characters and props, rigs, and animation blockouts. Fab supplies selected static art assets. Store source Blender files beside the Unreal project or in the same source-controlled repository; exclude engine build and cache folders.

```text
ShelfLifeArt/Blender/Characters/{Pip,Tock,Watchwork}/
ShelfLifeArt/Blender/Props/{ClockGallery,Workshop,ToyRoom,...}/
ShelfLifeArt/Exports/FBX/{Characters,Props,Animations}/
UE Content: /Game/Art, /Game/Maps, /Game/AI/Watchwork, /Game/Gameplay
```

Use names such as `SK_Pip`, `SK_Tock`, `SK_Lensling`, `SM_Clock_Mantel_A`, `M_PaintedWood`, `MI_BrassWarm`, `A_Pip_Walk`, and `A_Tock_Shuffle`.

## Per-asset record

Each prop records: source `.blend`; exported mesh; size class; disguise family; pickup eligibility; pivot; simple collision type; mass/noise response; valid room and display sockets; material family; Unreal asset path. Each character records: source file; skeleton; scale; facing; sockets; animation set; carry/placed behavior; physics asset if required.

## Import and validation order

1. Create the Unreal project from the Game Animation Sample and inspect its actual player Skeleton.
2. Export and import the Blender 5.3 mantel clock as a static mesh. Verify dimensions, facing, origin, normals, and material assignment.
3. Import Pip and verify idle/walk. Import Tock and verify slow shuffle, carried aim, chain sockets, and attachment to Pip.
4. Assign an existing Skeleton only after checking hierarchy and bone names. Otherwise import a new Skeleton and retarget selected animations.
5. Add gameplay collision and device behavior in Unreal. Keep visual geometry separate from simple collision and from puzzle metadata.

## Data-driven game content

Store prop classes, sensor responses, movement speeds, carry penalties, cooldowns, puzzle sockets, device schedules, and objective variants in Unreal Data Assets/Data Tables or equivalent. Procedural generation chooses from validated data; it does not infer gameplay rules from mesh names.

## First setup checklist

Blender 5.3 is installed. Create the project from Game Animation Sample; inspect the player Skeleton; build and import-test `SM_Clock_Mantel_A`; test Pip locomotion and Tock's slow shuffle/carried-aim; establish folders and source control before generating asset variants.
