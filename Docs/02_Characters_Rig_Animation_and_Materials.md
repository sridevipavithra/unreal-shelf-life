# Characters: Design, Rig, Animation & Materials

Version 0.2 | Pip and Tock are deliberately asymmetric

## Character designs

**Pip** is an upright wind-up fox toy (v0.3 look: chibi orange fox with a big round head, large expressive eyes, tall ears, cream muzzle and tail tip, white martial-arts gi with a belt, and a brass winding key on the back). Pip is quick, walks, climbs, ducks through narrow gaps, and carries Tock. Pip can wind a ticking decoy. The silhouette must stay readable with Tock riding on Pip's back or shoulder.

**Tock** is a heavier clockwork robot toy (v0.3 look: glossy white shell with blue trim, dark visor face with glowing cyan eyes and smile, blue headphones, a big clock in his belly, jointed arms with white gloves, a chain spool on the left forearm). **He has no legs**: he wobbles on a rounded base, and a damaged balance spring pokes out of the back, which is why he is slow and unsteady. His "shuffle" is a rocking wobble-walk across level floors; he cannot jump, climb, vault, or squeeze through narrow gaps. Pip carries and places him to reach raised displays, cross obstacles, or quickly reposition for a joint action. Tock remains a full player character: the Tock player aims the chain, hooks objects and mechanisms, braces, tugs, catches Pip, and triggers interactions while riding or placed. Design his hands, chain spool, and face for clear aim and brace poses.

**The Watchwork** is the store's network of animated theft-prevention devices. There is no humanoid guard character. Devices include camera eyes, magnetic anti-theft gates, sensor mats, telescoping inventory scanners, alarmed cases, and a motorized scale. Each device has one clear sensor and one recognizable tell. Dress them in the same whimsical-fantasy language as the shop: enchanted brass, porcelain, painted wood, and small magical indicators.

## Skeleton decision

A UE5 skeleton is not mandatory. Pip may use a compatible biped skeleton if the actual Game Animation Sample hierarchy and proportions support it. Tock needs a short, slow shuffle cycle plus aim, hook, brace, tug, carried poses, and recovery. Inspect the sample skeletal mesh and Skeleton asset before modeling to match it. If the toy hierarchy differs, use Unreal IK Rig/IK Retargeter only for animations that make sense for that character, and inspect the result. Documentation: [Importing Skeletal Meshes Using FBX](https://dev.epicgames.com/documentation/unreal-engine/importing-skeletal-meshes-using-fbx-in-unreal-engine) and [IK Rig Animation Retargeting](https://dev.epicgames.com/documentation/unreal-engine/ik-rig-animation-retargeting-in-unreal-engine?lang=en-US).

## Recommended rigs and sockets

- **Pip:** compact biped; root at ground pivot; sockets `Carry_Tock`, `Key`, and `Disguise_Shell`.
- **Tock:** upper-body rig plus a simple slow-shuffle leg cycle; sockets `Chain_Origin`, `Brace_Point`, and `Disguise_Shell`.
- Build toy bodies from separate hard-surface pieces and assign each piece rigidly to its controlling bone. Add cuffs, collars, or overlapping plates to hide joint gaps. Avoid smooth automatic weights across rigid wooden or brass parts.
- Keep the chain as a separate Unreal spline or gameplay component. Avoid a long deform-bone chain for the prototype.
- Store scale and facing consistently. Both characters' ground reference is Z=0 and their front faces the same direction in Blender and Unreal.

## Animation needs

**Pip:** idle, walk, run, start/stop, turn, stumble, recover, squeeze-under, climb, pick-up, carry loop, set-down, throw/receive, wind decoy, disguise enter/exit, freeze.

**Tock:** slow shuffle, turn-in-place, carried idle, carried aim, hook launch, chain tension, pull, brace, release, stumble/recovery, disguise enter/exit, freeze. No run, jump, or climb animation set.

**Watchwork devices:** rotate/scan, notice, confirm alarm, investigate, jam, reset, and time-locked reactions, tailored to each device type.

First import test: Pip idle/walk and Tock carried-idle/aim. Validate that Tock can aim while carried and that both players retain useful input before making the full animation set.

## Materials, disguise, and physics

Use painted wood, brass, ceramic, fabric, and glass with modest texture detail and readable faces. Disguise is a gameplay state: retain the character's gameplay state and collision, hide or fold the toy mesh, then attach a static prop shell. A complex morph system is unnecessary for the prototype.

Pip's Unreal Character capsule handles agile locomotion. Tock uses a low-speed movement mode on level ground and a carried/placed mode for vertical or obstructed routes. Chain pulls use explicit anchors and controlled movement, not ragdoll. When carried, Tock attaches to Pip's carry socket in a compact pose and keeps separate player input for chain actions.

## First acceptance tests

1. Pip walks and climbs at the intended prototype scale; Tock shuffles at a clearly slower pace on flat ground.
2. Pip can pick up, carry, and set down Tock without clipping through the floor or nearby shelves.
3. Tock's player can aim and fire the chain while Tock is carried.
4. A placed Tock can brace a mechanism while Pip moves elsewhere; neither player waits through a long forced animation.
5. Tock cannot enter jump, climb, or squeeze routes alone; the level communicates where Pip must carry or place him.
6. Both characters remain readable in warm amber light and cool moonlight, including in split-screen.
