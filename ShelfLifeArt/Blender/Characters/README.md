# Characters — skeleton record, rigs and first-test clips

Required by `Docs/09` §6 step 1 and `Docs/02` "Skeleton decision".

## 1. Game Animation Sample player skeleton (inspected 2026-11-24)

| | |
|---|---|
| Player Blueprint | `/Game/Blueprints/SandboxCharacter_CMC` |
| Skeletal mesh | `/Game/Characters/UEFN_Mannequin/Meshes/SKM_UEFN_Mannequin` |
| Skeleton | `/Game/Characters/UEFN_Mannequin/Meshes/SK_UEFN_Mannequin` |
| Root bone | `root` (at the origin, between the feet) |
| Bone count | 90 (incl. `ik_foot_*`, `ik_hand_*` virtual IK bones) |
| Height | 166 cm |
| Facing | +Y in mesh space (Character BP rotates the mesh −90° yaw) |

Main hierarchy, with joint heights in cm:

```
root
└─ pelvis (93)
   ├─ spine_01 (100) → spine_02 (107) → spine_03 (113) → spine_04 (121) → spine_05 (131)
   │     ├─ neck_01 (142) → neck_02 (147) → head (152)
   │     └─ clavicle_l (136) → upperarm_l (135) → lowerarm_l (117) → hand_l (103)   (+ _r)
   └─ thigh_l (91) → calf_l (52) → foot_l (9) → ball_l (3)                          (+ _r)
root also parents ik_foot_root/ik_foot_l/r and ik_hand_root/ik_hand_gun/l/r
```

The full 90-bone list can be regenerated with `ShelfLifeArt/Unreal/tools/dump_sample_skeleton.py`.

## 2. Decision: new toy skeletons, mannequin bone names

Pip (75 cm, head ≈ 40% of height) and Tock (85 cm, barrel body) don't match the
mannequin's proportions or spine/neck counts, so **they do not share `SK_UEFN_Mannequin`**.
Each has its own clean skeleton. Bones that correspond to mannequin bones use the
**same names** (`root, pelvis, spine_01, spine_02, neck_01, head, clavicle/upperarm/lowerarm/hand_l|r,
thigh/calf/foot/ball_l|r`). An IK Rig + IK Retargeter can then auto-map the chains if
sample animations are wanted later (Docs/09 §6 step 4, §7).

| | Pip (`SK_Pip`) | Tock (`SK_Tock`) |
|---|---|---|
| Bones | 26 = 22 biped + `ear_l/r`, `tail_01/02` | 14: root, pelvis (wobble pivot), spine_01-02, neck_01, head, arms l/r. **No legs** (v0.3) |
| Height | ~76 cm (ear tips) | ~85 cm (headphone band) |
| Weighting | Rigid: every hard part 100% on one bone, cuffs/collars hide the joints | same |
| Facing / origin | +Y in mesh space (same as the mannequin), origin between the feet at Z = 0 | same |
| Source | `Blender/Characters/Pip/SK_Pip.blend` ← `Blender/Scripts/build_SK_Pip.py` | `…/Tock/SK_Tock.blend` ← `build_SK_Tock.py` |
| Unreal | `/Game/Art/Characters/Pip/` (`SK_Pip`, `SK_Pip_Skeleton`, `SK_Pip_PhysicsAsset`) | `/Game/Art/Characters/Tock/` |

Blender files use a **centimetre scene** (unit scale 0.01, displayed in metres). This way the
FBX carries no object scale: Unreal's Interchange importer ignores object scale, which is
why the first clock arrived 100× too small. The chain is **not** bones; it stays an Unreal
spline/gameplay component (Docs/02).

## 3. Sockets (re-add after each character redesign: clean re-import resets them): add by hand (≈2 min)

Unreal's Python API can't name skeletal-mesh sockets (the property is read-only), so
add these in the **Skeleton editor** (right-click the bone → *Add Socket*, rename it, then
drag it into place with the preview open). Positions are from the Blender files.

| Mesh | Socket | Bone | Where |
|---|---|---|---|
| SK_Pip | `Carry_Tock` | `spine_02` | On Pip's back, ~11 cm behind and 4 cm above the spine_02 joint (between shoulder blades, above the key) |
| SK_Pip | `Key` | `spine_02` | Centre of the brass winding key, 15 cm behind the back |
| SK_Pip | `Disguise_Shell` | `root` | At the origin |
| SK_Tock | `Chain_Origin` | `lowerarm_l` | Front face of the brass spool on the left forearm |
| SK_Tock | `Brace_Point` | `hand_r` | Centre of the right glove |
| SK_Tock | `Disguise_Shell` | `root` | At the origin |

Exact mesh-space positions (cm) are in `Exports/FBX/Characters/SK_*.sockets.json`.

## 4. First-test clips (Docs/09 §6)

All clips: 30 fps, start frame 1, **in place** (no root motion; the Character Movement
component moves the actor), keyed rigid rotations only.

| Clip | Frames | Length | Loop | Content |
|---|---|---|---|---|
| `A_Pip_Idle` | 1–61 | 2.0 s | yes | breathing, head tilt, ear twitches, tail sway |
| `A_Pip_Walk` | 1–25 | 0.8 s | yes | quick light stride, arm swing, bob, tail counter-sway |
| `A_Tock_Idle` | 1–61 | 2.0 s | yes | clockwork head ticks, gentle sway, spool arm held |
| `A_Tock_Shuffle` | 1–49 | 1.6 s | yes | wobble-walk: rocks side to side, tips forward with a little hop, uneven (right side rocks further). 2× slower than Pip's walk |
| `A_Tock_CarriedAim` | 1–31 | 1.0 s | yes | compact carried pose (legs tucked), spool arm aimed forward, right arm bracing |

## 5. Acceptance tests (Docs/09 §6) — status

| Test | Status |
|---|---|
| Expected height, same facing as the sample | ✅ 75.6 / 85.1 cm, +Y facing, verified on import |
| No extra parent / duplicate `Armature` / leaf bones | ✅ root is `root`; leaf bones off |
| Tock's shuffle visibly slower than Pip's walk | ✅ 1.6 s vs 0.8 s cycle (check in `L_ImportTest`) |
| Joints bend the right way, no parts detach | ⏳ review in the Animation editor |
| Tock on Pip's carry socket without intersecting | ⏳ after adding sockets: attach `SK_Tock` (CarriedAim) to `Carry_Tock` |
| Disguise shell on socket, character hidden | ⏳ gameplay (Unreal) |
