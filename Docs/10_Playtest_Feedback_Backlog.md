# Playtest feedback backlog

Feedback is collected here first. Work starts only once the user says the round is complete.

## Round 1 (2026-11-25, after watching the autopilot demo video)

1. **Villain intros on first encounter.** Each guard's intro (Lensling, puck, tremor mat...) plays when the player first meets it, not up front.
2. **Keep the opening environment shot.** The opening shot of the shop stays. Drop the guard, tremor mat and cabinet tour from the intro; each of those cutscenes plays together with its dialogue line.
3. **Shorter dialogue.** Lines should be short and whimsical, in character for Pip (bouncy mushroom) and Tock (little clockwork robot). The VO needs re-recording.
4. **Demo 1:20-1:50: stuck characters.** Confirmed in the frames: Pip, carrying Tock, is wedged against the purple pillar by the toy train on the way to the brake spot. The nav path runs through decor that has no navmesh cut or collision mismatch, so the autopilot timed out and teleported.
5. **Rethink the level design.** Placement of guards and objectives must make the level solvable and fair; right now the player feels always caught.
6. **What's pending.** Answered in chat; see "Carried over" below.
7. **Dialogue timing.**
   - Shorten the lines first, then fix when they trigger: no queue lag, and stale lines are dropped.
   - A dialogue line about a guard or area plays with its cutscene.
   - A line about a mechanic shows a subtle key prompt instead.
8. **Getting caught.** Being caught resets the run. Show a "You were caught" game-over screen with a Retry button.
9. **Carried Tock blocks the view.** Fix with a higher or further camera while carrying, and/or make Tock smaller.

Also noticed (by Claude): the bottom row of each demo frame has a garbage pixel strip (capture artifact).

## Carried over (not started)
- Audio:
  - Generate the remaining SFX (Crank_Turn, Latch_Open, Shutter_Open, UI_PageTurn, AMB_ClockGallery_Loop) and the 4 music tracks.
  - Download 4 already-generated SFX.
  - Hook SFX and music into gameplay (only VO plays today).
- Verify the gravity-wall camera in actual motion.
- Fix the autopilot's stuck walks (they should disappear with the level redesign).

## Round 2 (2026-11-25, user playtest screenshots)

10. **Grapple aiming.** Add a crosshair or a target highlight that shows what Tock's chain will hit before pressing RMB/RT.
11. **Grapple VFX.** Replace the current chain look with the one from the GameMechanics project ("Mechanics Lab"; the FX system was ported from there, but the chain look was not). Find that project's chain/grapple VFX and port it.
12. **Interactions look bad.**
    - Carrying: the camera sits inside Tock's headphones and a drum fills the frame, so you can't see where you're going (links to #9).
    - Gravity wall and the star-button panel: the camera points straight down the wall, the honeycomb lattice covers everything, and Pip reads as a red ball. It needs proper framing, and the lattice should be subtler from up close.
13. **HUD on screen:** with the controls shown, the help text block plus the icon rows is a lot. Revisit once the interactions are redesigned.
14. **No idea where to go at the start.** Redesign the Clock Gallery as a linear level with a single path forward:
    - Rooms and lanes connect in a chain, with nothing open-plan.
    - Each puzzle step gates the next space.
    - The way forward is lit and framed so the player reads it without UI. This merges with #5 (solvable placements) and #1 (meet each guard as you reach its section).
15. **Intro dialogue looks static.** Pip and Tock need motion while they talk in the intro: a hesitant walk, shuffling, turning to each other, looking around nervously, small steps toward the shelf edge. Add the clips in Blender (Pip and Tock) and stage them per line in the intro cutscene.

## Status after the v1.0 pass (2026-11-26)

| # | Item | Status |
|---|------|--------|
| 1, 2 | Guard intros on first encounter; opening keeps only the environment crane shot | Done. The beats are TickBeats/StartBeat in ShelfLifeBeats.cpp. Encounter beats cover the Lensling, puck, tremor mat, pendulum brake and each opening gate. |
| 3 | Short, whimsical dialogue | Done. 24 new lines were re-recorded (keys N0-N4, X*). |
| 4, 5, 14 | Stuck spots; solvable, linear level | Done. Three lanes with gates (Gate 1 opens when Tock is carried, Gate 2 when the key is taken). The brake is chained from the hall doorway, and it jams once the key is out. |
| 7 | Late dialogue | Done. Queued lines are dropped after 4 s; beat lines play with their cutscene; mechanic lines show a key hint. |
| 8 | Caught = game over + retry | Done. "CAUGHT!" screen with a Retry button (also E / Enter / gamepad A). Retry reloads the level and skips the intro and beats already seen. |
| 9, 12 | Carry camera / Tock blocking | Done. Tock rides at 72% size, the pivot sits above Tock, and the arm is longer. A crane lift handles squeezes. Whichever toy is in front of the lens is hidden. The probe ignores particles and physics toys. |
| 10 | Grapple crosshair | Done. Centre ring, plus a gold lock ring that snaps onto the target; the aim cone is tightened to 16 degrees. |
| 11 | Chain VFX from GameMechanics | Done. Verlet cable with the braided, energy-pulse M_Rope material (ported). |
| 12 | Gravity wall | Done. Chase camera in wall space; the honeycomb is dimmer and fades near the camera. |
| 15 | Intro motion | Done procedurally: hesitant stop-start steps, nervous glances, turning to each other. No new Blender clips yet. |
| - | Device prompts / lines through lane walls | Fixed with line-of-sight checks. |

Still open: SFX/music generation and hookup; Blender-authored "sneak" / "look around" clips; HUD density (13).

## Round 3 (2026-11-26)

16. **"CAUGHT!" as soon as I press Play.** In game-over mode, the first frame any guard glimpsed a toy ended the run: no suspicion build-up, no grace period, and guards were watching during the intro.
17. **Christmas tree in the middle of the start aisle.** At full size it is 4.6 m wide, in a 6 m lane.
18. **Start Pip and Tock on the shelf.**
19. **Intro camera passes through the wall.** The crane started 14 m out and 8.5 m up, which is outside the building.
20. **Too claustrophobic.** The 11 m walls between 6 m lanes made every lane feel like a slot. Lanes should also be wider.
21. **Static meshes must not overlap** (like the tree did).

| # | Status |
|---|--------|
| 16 | Done. Suspicion builds normally (grace ramp) and the run ends only when the meter fills. Guards are blind during cinematics and for 3 s after control returns (Watchwork `bHold`). |
| 17, 21 | Done. The tree is scaled to 60% and tucked into the north-west corner, and the gift box moved beside it. The level build now runs `check_overlaps()`, which logs `OVERLAP a <-> b` for floor meshes against each other and the walls; it fixed 12 real overlaps and reports 0 now. |
| 18 | Done. The toys spawn on the start display shelf's first board (1.1 m), between the books and the music box, and hop down into the aisle. |
| 19 | Done. Every crane position is swept from the toys outward and stops short of walls, the ceiling and furniture. When standing still in the intro, the toys turn partly toward the camera. |
| 20 | Done. Lanes are 8 m wide (the shop is 24 x 24 m), and the partitions are 4.2 m display dividers with a walnut cap, so the room and the 11 m ceiling read as one shop. Toys can't get over the dividers, and the Lensling can't see over them. The level script remaps layout y to built y with `Y()`: items against a wall keep their distance to it. |

## Round 4 (2026-11-26) - collected, not started

22. **Intro: Pip shakes its head too much.** Pip should look at Tock, or turn slightly toward him, while they talk.
23. **Intro: one shot zooms in far too close.** On "Then we bounce tonight! I carry, you gadget." the frame is filled by Pip's cap and blurry eyes.
24. **Camera at the start of play is confusing.**
    - Control begins facing the Christmas tree corner, away from the aisle.
    - The Tock card fills the lower right.
    - Two "Pick up Tock" prompts show at once (F, plus F with a star).
25. **Puck introduction was blocked.** The camera was behind a block or prop, so the shot was a blurry orange surface.
    - FTUE must be strictly sequential: finish the pick-up FTUE and land on the floor first.
    - Introduce the puck only once the player actually sees it.
    - Each beat happens in order, never overlapping or jumping ahead.
26. **Wall walk switched on by itself, and there's no clear way out.**
    - Stepping onto the plum honeycomb pad by the south wall of the display aisle (gravity zone at x~17) flips gravity at once, with no prompt or confirmation.
    - The only way out is walking sideways off the edge of the honeycomb panel (A/D).
    - Walking back down the wall doesn't release you, because the floor then acts like a wall.
    - The wall leads nowhere useful in the linear layout.
27. **The puck is already patrolling and visible (cone and all) from the start shelf, before pick-up.** It steals attention from the pick-up FTUE and spoils its own introduction.
    - Proposed: the puck sleeps in a charging dock at the side of the aisle: eye dark, no sight cone, can't see.
    - It wakes only after Pip has Tock and has landed on the floor: eye lights up, a beep, and it rolls out.
    - The wake-up is the puck's introduction beat, with the camera placed with a clear line of sight (ties to #25).
    - This makes the FTUE order explicit: intro -> pick up Tock -> hop down -> puck wakes and is introduced -> sneak past.
28. **Puck detection range is too long.** Reduce it: the sight cone and the distance at which it notices, so slipping past behind cover is readable and fair.
29. **Move the wall walk to the far end of the display aisle, as the way into the clock hall.** Pick up Tock, then walk up and over the divider, instead of the gate opening by itself.
    - This replaces the loose gravity pad (#26) with a purposeful mechanic: gate 1 becomes a wall you climb.
    - Wall-walking while carrying Tock must be allowed. It's blocked today ("too heavy").
    - Needs a continuous route: floor -> up the divider face -> across the walnut cap -> down the far face -> floor. Each surface change gets a smooth gravity and camera transition, so you never get stuck (fixes the no-exit problem in #26).
    - Teach it with a key/hint the first time, and an intro beat for the honeycomb wall.
30. **No walk animation while wall-walking.** Pip slides along the wall in an idle pose. The locomotion (walk/run blend) has to play relative to the wall's up direction, with feet planted on the wall.
31. **"Point me at anything brass" means nothing to a player.** Players can't tell which objects are brass or chainable. Make chainable objects readable:
    - When Pip (or Tock) is in chain range and the crosshair is on or near one, it glows: a fresnel outline / rim highlight in the chain's gold, plus a soft pulse.
    - Objects in range but not aimed at get a faint shimmer, so you can scan the room for them.
    - The lock ring (#10) stays on top of the glow.
    - Rewrite the line and hint as "Aim at anything that glows" (re-record the VO).
32. **Caught screen: just "CAUGHT!" and RETRY.** Remove the "Spotted by..." line, the flavour line and the key-hint line. Keep the dim, the title slam and the button (the keys still work).
33. **(Investigate) The caught screen above said "Spotted by The sensor puck" while Pip was in the clock hall**, which has no puck, only the Lensling. Either a puck sees through or over a divider, or the catch credits the wrong watcher. Check line-of-sight collision on the dividers and the cap, and the SeenBy bookkeeping.
34. **The pendulum puzzle is unreadable: "it does nothing".** Chaining the brake stops the pendulum, and the stopped pendulum creates an invisible "gaze shadow" box that hides the crank and cabinet from the Lensling. None of that is shown on screen.
    - Make the cause and effect visible:
      - The Lensling's cone stops visibly at the pendulum.
      - A dark shadow band falls across the floor where it's safe.
      - A short beat camera: brake hooked -> pendulum stops -> the Lensling's light is cut off.
    - Objective text should say why ("Stop the pendulum to block the Lensling's view").
    - Otherwise, consider simplifying the puzzle.
35. **The grapple looks wrong while holding the brake.**
    - The rope runs from Tock down to the floor behind Pip instead of up to the brake by the grandfather clock.
    - The lock ring floats at the top left, far from the rope end.
    - The rope must visibly connect Tock's hand to the hooked object the whole time it's held, and stay taut or sagging toward it.
    - The rope must not pass through geometry.
36. **Camera breaks while hiding behind cover from the puck.**
    - In the narrow gap between a toy-block stack and the divider, the camera squeezes in behind Pip.
    - The fade-hide removes both Pip and Tock, so you can't see yourself.
    - The view is just block faces and wall.
    - Hiding is the core puck mechanic, so this camera has to be good. Proposed:
      - When squeezed, crane up over the cover (blocks are about 2 m, so there's room above) and look down at Pip, so you see both yourself and the puck.
      - Dither-fade any cover between the camera and Pip instead of hiding Pip.
      - Never hide Pip entirely; show a silhouette or outline when occluded.
      - Leave either no gap or a 1.5 m+ gap between cover and walls, so the camera never gets trapped in a slot.
37. **Timed holds and locks need a visible timer.** When Tock holds or locks the Lensling (or anything else timed, e.g. a Q time lock), it only lasts a few seconds and nothing shows that.
    - Draw a world-space radial timer ring over the held/locked object that drains as time runs out.
    - Gold while it's safe; it flashes or turns berry for the last ~1 s.
    - Add a matching small ring on the HUD ability icon.
    - When it expires: an audible tick and a release snap.
38. **Decoy isn't used (bad timing, never needed).** Decision proposal:
    - Remove the decoy ability (G, the HUD icon, the hints and the line).
    - Make **time lock (Q)** the answer to pucks instead. In the loading run, the second puck patrols a choke too narrow to sneak past (no cover, it sees the whole width).
    - Tock time-locks it, it freezes for 4 s with the radial timer (#37), and you walk past it.
    - Puck 1 in the display aisle stays the "hide behind cover" lesson. Puck 2 is the "freeze it" lesson, with a hint plus a beat the first time.
    - The level then teaches one new verb per space: carry -> hide -> wall-walk over gate 1 (#29) -> chain the brake -> crank/cabinet -> time-lock the puck -> walk the mat -> shutter.
    - Review rewind / stomp / dodge for the same reason: anything no space needs gets cut from the HUD.
39. **Get-on / get-off carry animations for Pip and Tock.**
    - Tock hops or climbs onto Pip's cap: Pip crouches to receive him and Tock jumps up.
    - Tock jumps off and lands beside Pip, with Pip bracing.
    - Today Tock snaps on and off instantly. Author the clips in Blender and play them during pick-up and put-down, blending the attach over the clip.

## Status after the v1.2 pass (2026-11-26)

| # | Status |
|---|--------|
| 22 | Done. Pip always faces Tock, turned slightly toward the camera; no random glances (Tock keeps small ones). Turns are slower, and the idle clip's head turn went from ±5° to ±1.5°. |
| 23 | Done. Over-the-shoulder shots fall back to the two-shot if the lens would come closer than 95 cm. The two-shot tries several heights (the shelf board above used to push it into Pip's face). |
| 24 | Done. After the intro Pip turns to Tock and the camera looks over Pip's shoulder at him. A mechanic hint is hidden while an interaction prompt is on screen, so there are no duplicate prompts. |
| 25, 27 | Done. Puck 0 sleeps on a brass charging dock (eye dark, no cone, blind). It wakes only once Tock is aboard and Pip is on the floor, and the wake-up is its intro beat. Beat cameras now fall back to a clear spot near the subject instead of a blocked shot. |
| 26, 29, 30 | Done. Gate 1 is gone: the divider runs the full width, and its east end has a glowing crossing wall (needs Tock aboard; otherwise "Pick up Tock first"). Walk up the wall, step onto the cap at the top, then hop down into the hall. Ways off: Space lets go, and S at the bottom steps off. The walk and carry clips now play on the wall (speed measured in the wall plane), and Tock tilts with Pip. The old loose gravity pad is removed. A "Climb" beat and W hint appear the first time. |
| 28 | Done. Puck sight is 5.5 m (was 10 m). |
| 31 | Done. Chainable objects in range and in view shimmer faint gold, and the aimed one glows strong gold. The line is now "Point me at anything that glows" (VO pending: ElevenLabs was busy). |
| 32 | Done. The caught screen shows "CAUGHT!" and RETRY only. |
| 33 | Likely cause fixed. Pucks were drawn by sounds up to 22 m away, so puck 0 could follow the brake's chain noise through the open gate into the clock hall. Pucks are now leashed to 9 m of their post and ignore sounds behind walls. |
| 34 | Redesigned. The Lensling runs on the grandfather clock's tick: stopping the pendulum makes it doze (eye dims, head droops, light cone fades, blind). A "Doze" beat shows its eye closing the first time. The objective now reads "Stop the pendulum - the Lensling dozes off". |
| 35 | Fixed. The cable end was measured in the wrong space (UCableComponent uses the owner's root when no end component is set), which sent the rope to the floor. |
| 36 | Done. When squeezed by cover, the camera cranes over it (up to 2.3 m) and looks down past Pip. Pip is no longer hidden. Aisle cover stacks sit flush to the walls. |
| 37 | Done. A draining radial ring (gold, then pulsing berry in the last 25%) appears over anything time-locked or chain-held (Lensling hold). |
| 38 | Done. Decoy removed from the HUD, input and hints. Q time lock works from Pip's cap while Tock rides, and lasts 5 s. The loading run is a sentry corridor: a 2.4 m block lane with a stationary puck facing the entrance, so the only way past is to freeze it. Sentry beat plus Q hint, voiced. |
| 39 | Done. Pick-up: Pip plays a crouch-to-catch and Tock springs up in a 0.5 s arc, shrinking to ride size. Put-down: Pip braces and pushes, and Tock jumps off in a 0.45 s arc with dust on landing. Four new Blender clips. |
40. **Remove the "SHELF LIFE" title card from the opening.** The intro just begins with the narrator's subtitle and voice. Done in source; builds next time the editor is closed.
41. (Found in the verification run) **After stepping onto the cap at the top of the crossing wall, Pip could tip back onto the aisle side** and the wall grabbed him again. He's now placed on the far half of the cap, and there's a 4 s cooldown before the wall can catch him again. Done in source; builds next time the editor is closed.
42. **Camera collapses into Pip when walking up to a block stack.**
    - Cause: the camera probe's sweep started inside the block (pivot pressed against it), counted as a hit at distance 0, and dropped the arm to its 40 cm minimum. The camera ended up inside Pip and both toys were hidden.
    - Fix: hits the probe starts inside are ignored.
    - Fix: a hard 1.3 m minimum distance; closer than that and the camera fully cranes up over the obstacle and looks down.
    - Done in source; builds next time the editor is closed.
43. **Two gravity-wall intros** (the "sparkly wall" beat plus Tock's "purple wall" line). Merged into one: the "Climb" beat at the purple wall uses Tock's voiced line "A purple wall? Wall-walking time!" with a GRAVITY WALL card and the W hint; the separate cue is removed.
44. **Gravity camera doesn't switch properly; use a regular spring-arm camera like GameMechanics.** Pip's custom director camera (probe, crane, wall chase cam) is replaced by a standard USpringArmComponent on Pip:
    - Pawn control rotation, collision probe on the Camera channel (12 cm), camera lag 12.
    - The arm is 1.1 m longer and the pivot 75 cm higher while carrying Tock, with a shoulder offset.
    - The camera actor just sits on the arm's end. The old custom code remains only as a fallback.
45. **"I don't know how to get past the second gate."** Pip's checklist is now the whole one-way route, ticked off by position:
    1. Pick up Tock.
    2. Climb the purple wall into the clock hall.
    3. Chain the glowing brake.
    4. Crank.
    5. Take the key.
    6. Go through the gate by the Lensling (it opens when the key is taken).
    7. Freeze the sentry (Q) and walk past.
    8. Put the key in the slot.
    9. Pull both handles.
46. **On the gravity wall the view is wrong ("my forward should be towards the wall").** The spring arm now rotates in gravity space. On the wall the view eases round so the wall reads as the floor: Pip stays upright on screen and W walks away from the camera, up the wall. The mouse still orbits; on normal floors it's a plain spring arm.
47. **Tock's movement in the intro isn't smooth.** Tock no longer does the stop-start shuffle in the intro; he talks in place (turns plus talk clip). Only Pip takes small steps.
48. **"Pull the other shutter handle - how?"** The shutter handles are now chain targets (glow gold). Pip pulls one with E, then Tock's chain (RMB, from Pip's cap) yanks the other. The window is 5 s (was 3). Hint and objectives updated.
    - Freezing the sentry is Tock's (Q, pressed while he rides).
49. **HUD top-left: only round Pip and Tock avatars, with the current objective below.**
    - The controlled toy is bright with a coloured ring; the other is dimmed.
    - The key badge shows on whoever carries the key.
    - Removed: names, taglines, time-meter label, the full checklist and Tock's top-right list.
50. **Crank: "turn the red hand to the triangle" was unreadable, and the dial spun on the wrong axis** (pitch instead of the face's own Z axis, so the whole face flipped). Now one press of E winds it: the face spins round its own axis for 1.3 s and clicks. That's the cabinet's first lock.
51. **Carry camera too high.** Extra arm while carrying is now 60 cm (was 110), and the pivot lift is 35 cm (was 75).
52. **On the wall Pip must face up the wall.** On entering, Pip is rotated to face up the wall, and the camera's gravity-space yaw is set so it sits right behind him.
53. **Key pickup needs an animation, and the key was too big on Pip.** The key now flies in a spinning, sparkling arc from the cabinet to Pip's back (0.5 s) while Pip does a happy hop, and its scale is 0.32 (was 0.6).
54. **Floating on the tremor mat.** The mat mesh blocked pawns (toys stood on its collision box). It now ignores pawns and the camera; the zone still feels footsteps.
55. **Rewind (R) and its "Q freezes, R rewinds" line aren't used anywhere.** R is cut from input, HUD and lines; the Q hint is reworded.
56. **Tock's role in solo; "Pip left me holding the pendulum".**
    - Solo: Tock always rides on Pip's cap. No put-down prompt or action; Tab swap is disabled (co-op unchanged).
    - From the cap: chain (RMB, now also on Pip's ability bar) and time lock (Q). The brake hold persists while Pip works the hall, with a 12 m leash.
    - Tock passes the sentry and reaches the end gate on Pip's cap.
57. **Grapple needs a max distance or it feels useless.** Chain range is 10 m (was 18 m).
58. **On the gravity wall Tock faced a different way from Pip.** Tock now takes his facing from Pip's visible body (upright along Pip's up), on floors and walls.
59. **"Key in, then pull together" didn't work.**
    - Cause: riding Tock's near-reach beat his chain, so at the shutter RMB grabbed the handle Pip had just pulled.
    - Riders now only chain.
    - Pulled handles are no longer targetable.
60. **"Can't drop Tock after picking him up"** is intentional in solo (#56). Revert if unwanted.
61. **The tremor mat had no consequence.**
    - A sleeping puck now naps on a dock just past the mat, facing it.
    - Running on the mat (Shift-sprint or very fast) rattles it within about 0.5 s; the puck wakes ("The rattle woke the puck!"), rushes the noise and spots fast, so you're caught.
    - Afterwards it goes home and dozes off again.
    - Walking never sets the mat off. The old carried and key-taken thresholds were below Pip's walk speed.
    - The mat beat now says so.
61b. Solo put-down (F) restored at the user's request; Tab swap stays off in solo.
62. **There is no solo mode: the game is always two-player split screen** (player 2 = Tock on a gamepad, or IJKL on the shared keyboard). Player 2 now joins automatically when the intro ends. Gamepad IDs are already offset, so the controller drives Tock while player 1 uses mouse and keyboard. Solo-only rules (no Tab swap) don't apply with two players.
63. **The gravity wall misbehaved in a recorded playtest.**
    - What the recording showed: the camera spun on entry (with a black frame), Pip floated and couldn't climb with W for about 10 s, and Pip and Tock flipped facing.
    - Causes: the sample character turns toward the world-space control rotation, which is wrong on a wall; and with sideways gravity Pip was never reliably "on the ground", so W only gave air control.
    - Replaced with a context traversal. Walking into the purple panel with Tock aboard plays a scripted 2.7 s move: onto the wall, walk up (carry-walk clip, plum sparkle trail), over the cap, hop down into the hall. The plain spring-arm camera tilts from looking up to looking down. No gravity flip, no roll, no stalls.
64. **Start menu: 1 PLAYER / 2 PLAYERS.**
    - 1 player: you're Pip, and Tock rides (RMB chain, Q freeze).
    - 2 players: split screen. Player 2 joins as the intro ends; Tock is on a controller.
    - Keys 1 / 2, gamepad A selects 2 players.
    - Retry keeps the choice; the autopilot and smoke tests skip the menu.
65. **Split screen.**
    - In PIE ("Play in viewport") Tock's half renders garbage; in a standalone game it renders correctly. Use Standalone / New Editor Window for two-player testing.
    - Cutscenes now play once, full screen (split screen force-disabled while a cinematic is on).
    - The 80% split-screen HUD scale is no longer applied to cutscene bars.
    - Player 2's riding camera: 3.8 m arm, raised, framing Pip and Tock (it was a 2.3 m floor-level robot camera).
    - The mouse appeared to turn both players' views. An automated check (-ShelfLifeSplitTest turns P1 and logs both control rotations) is added to pin down whether this is device routing.
66. **The designer moved the player starts** to the floor by the tree. They're now persisted in the level script (built coords), and spawns snap onto the floor (the 1.6 m-high starts made the toys drop and pop at Play).
67. **Split screen looks skewed, and Tock's camera is wrong.**
    - Skew: a fixed horizontal FOV in a tall half-screen meant a huge vertical FOV (fish-eye). Fixed with `AspectRatioAxisConstraint=AspectRatio_MaintainYFOV`.
    - Tock's camera: his spring arm probed on Visibility, which Pip's capsule blocks, so with Pip behind him the arm collapsed into his head. It now probes on the Camera channel, with the riding framing from #65.
68. **Root cause of the broken split screen** (garbage in PIE, a frozen floor-level frame in standalone, "Tock's camera is wrong"):
    - Temporal anti-aliasing (TSR and TAA) never updated player 2's view in this project. Player 2's camera was computed correctly every frame (logged), but its picture didn't change.
    - Verified by A/B captures: AA off or FXAA renders both views correctly; TSR and TAA don't.
    - When player 2 joins, the game sets `r.AntiAliasingMethod 1` (FXAA) at console priority (a game-setting priority is outranked by the project setting). Single player keeps TSR.
    - Also: player 2's view now goes through a director-placed camera on Tock's spring arm (TockCam), like Pip's, and Tock is never hidden globally.
    - Mouse isolation was checked: turning player 1 left player 2's control rotation unchanged.
    - Test harness: `-ShelfLifeSplitTest` (2 players, in-engine frame captures, logs both views).
69. **Tock stutters while moving (player 2).** TockCam was placed before Tock moved that frame. Now the director ticks after Tock (tick prerequisite) and refreshes Tock's camera arm before reading it, as Pip's camera already did.
70. **Split screen: show only your own avatar** in each half (solo still shows both).
71. **The sensor puck intro fired as soon as Tock was picked up.** The docked puck now wakes (and is introduced) only once Pip, with Tock aboard and on the floor, is within 7 m of it.
72. **Don't auto-trigger the wall climb.** At the purple wall with Tock aboard, the prompt reads "E Climb the purple wall" (X on gamepad); the traversal only starts on E. The hint is updated, and the autopilot presses E.
73. **"No climbing - I will walk on the wall."** Back to player-driven wall walking, modeled on GameMechanics (reviewed its gravity code):
    - E at the purple wall (with Tock aboard) steps on with GameMechanics' hop-and-somersault flip; E or Space lets go. WASD walks on the wall, camera-relative.
    - Going past the top steps onto the cap; walking back down or off the panel sideways steps off.
    - Stalls fixed: a flat walking panel (3 m x 4.27 m, 30 cm proud, flush with the cap) covers the crossing section. The divider's trims and the cap's 25 cm overhang were ledges in wall-space that snagged Pip and blocked the top; GameMechanics walked on a flat block.
    - Facing flips fixed: the sample character re-enables controller facing every frame, which reads the gravity-space camera as world yaw. On the wall, orient-to-movement is re-asserted each tick, and the original settings are restored on leaving.
    - The scripted traversal (#63) is kept in code but unused.
74. **Gravity wall:** on E, Pip is placed at half the wall's height (then seated onto the panel with the flip), so the camera starts with room around him.
75. **The sensor puck looked away in its intro.** At the start of its beat the puck turns, body and eye, to face Pip and Tock.
76. **Crosshair: never for Pip; for Tock only when something is in reach** (a chain target within 10 m in view, or a time-lockable device within 10 m). Solo: it shows on Pip's screen only while Tock rides and a target is in reach. Chain glow follows Tock's aiming player.
77. **VO recorded and imported:** XD1 (Pip, "its eye's closing"), XB3 (Tock, the pendulum line) and XC2 (Tock, "anything that glows").
78. **Grapple range 2 m** (was 10 m). The pendulum brake is lowered to 1.2 m on the clock so Tock can reach it; the Lensling is awake while he approaches, so it's harder. The time-lock crosshair reach is 8 m (the sentry sees 5.5 m).
79. **Tock walks; carrying is only for the purple wall** (two players). Pip can pick Tock up only within about 3.5 m of the crossing wall; elsewhere he gets "Tock walks on his own". Only Pip walks walls.
    - Objectives reworked. Pip: "At the purple wall: pick up Tock (F), walk up it (E)". Tock: walk to the wall and ride over it, get close to the brake and chain it, pull the other shutter handle.
    - The puck wakes when either toy is near; the wall intro no longer needs Tock aboard; "Scoop me up" is solo only.
    - Solo and the autopilot keep free carrying.
80. **SFX were recorded but never played.** Now wired through `FShelfLifeSound`: positional with a soft falloff (full volume within 3.5 m, gone by about 25 m), so in split screen each player mainly hears their own toy's surroundings.
    - Pip: footsteps paced by speed, jump, dodge, stomp, carry pickup, wall on and off.
    - Tock: wobble loop by speed, hop on and off, chain throw and pull, time lock.
    - Devices: Lensling scan-hum loop (fades as it dozes), notice chime, doze; puck roll loop by speed, wake beep, notice; pendulum brake; crank wind; cabinet latch and alarm; key pickup and insert; shutter handles and roll-up; gate; tremor-mat rattle; caught sting.
    - New SFX generated: key pickup, crank wind, latch, pendulum brake, shutter, gate, puck wake, Lensling doze, Tock hop.
    - Still missing: SFX_Gravity_Shift (the free tier was busy; it's silently skipped until recorded) and the ambience loop (the generator returned 1 s, not usable).
    - Music not started (4 tracks scripted in AUDIO_SCRIPT.md).
81. **Missing audio.**
    - Generated: SFX_Gravity_Shift, AMB_ClockGallery_Loop (20 s, text-to-sound v3), MUS_Sneak_Loop (90 s), MUS_Alert_Sting (6 s).
    - Code: `TickMusic` plays the ambience loop always; the intro theme over the menu and intro; the sneak loop in play (ducked to 45% during beats and the caught screen); the alert sting when a toy's suspicion passes 0.55 (10 s cooldown); escape music on escape. Missing tracks are skipped silently.
    - Still to generate (free tier busy): MUS_Intro_Theme, MUS_Escape_Win.
    - Note: the music model ran with "Instrumental: False", so check the sneak loop for vocals.
82. **The brake cog filled Tock's camera** after it was lowered to 1.2 m. Its scale is 0.11 (was 0.28).
83. **Tock's instructions showed on Pip's screen too.** In two-player, Pip no longer borrows Tock's chain or time lock (prompt, RMB and Q are solo-only), and Pip's checklist drops the brake step (it's Tock's); the sentry line reads "Wait for Tock to freeze the sentry puck".
84. **The tremor mat could be walked round.** It's now laid across the mouth of the sentry corridor, scaled 1.75x to cover the full 2.4 m width, ending outside the sentry's sight; the old side stacks are removed. Its sleeping puck docks beside it, facing it.
85. **The sentry intro played too early.** The "Sentry" beat now needs a toy to have crossed the mat (x past mat + 1.3 m).
86. **Tock couldn't get past the sentry in time.** He walks about 0.9 m/s and needs about 6 m (nearly 7 s) from outside its sight to behind it; the freeze was 5 s. Time lock now lasts 9 s. Gate 2 sinks for good when the key is taken, so Tock walks through.
87. **Players didn't know it was safe to let go of the brake.** When Pip takes the key while Tock holds the brake, Tock says "It's jammed! The clock stays stopped - I can let go." (VO_XJ1) and the hint "Safe to let go - the brake is jammed" appears. Tock's objective reads "Hold the brake until Pip has the key (then it jams - let go)".
88. **Tock's camera went inside his head, looking straight up; the stick was hard to control.** Tock's view now has pitch limits (-50 to +20 degrees, +25 while riding), so the arm can't fold into the floor. Stick look has a squared response curve and lower top speeds (110 deg/s yaw, 75 deg/s pitch; was linear 140).
89. **Removed the always-on "H show controls" footer** (H still toggles the controls panel).
90. **Pip says "Hold it till I get the key!"** (VO_XH1) the first time Tock gets hold of the brake, before the key is taken.

## Round 6 (2026-11-26) - collected, not started

91. **Mechanic hints show on both players' screens** (e.g. Tock's "Q Time lock" hint on Pip's half). Hints must be per-player: Tock's hints only in Tock's view, Pip's only in Pip's.
92. **Overlapping text: subtitles collide with prompts and hints** (e.g. "Red hand to the triangle..." over "E Turn the crank"; "It's jammed..." over "X Chain: hold the pendulum brake"). Rule: while a subtitle is up, hold back hints until it finishes, and keep prompts out of the subtitle's band.
93. **Remove the crank's "red hand to the triangle - click, click, click" line and hint** (the old dial puzzle; confusing). Keep it simple: E winds it, done.
94. **No text once an action is complete:** "E The crank is wound" and similar "done" prompts shouldn't show at all.
95. **Move the objective to the bottom middle**, near the subtitle area, so it's easier to see (instead of the top-left under the avatar).
96. **More overlapping text** at the brake and jam moment: the subtitle sits on top of the interaction prompt. Same fix as #92.
97. **Pip floats over the tremor mat.** Likely cause: Pip's foot-grounding trace (Visibility channel) still hits the mat mesh and lifts the visual onto its top; the mat already ignores Pawn collision. Fix: have the mat ignore Visibility too, or skip it in the grounding trace.
98. **Pip and Tock walk at the same speed.** Tock is about 25% faster than now (0.9 to about 1.1 m/s), and Pip's walk matches it.
99. **Remove the carry line from the intro** ("I carry, you gadget" / scoop-me-up talk). Carrying is no longer the premise; it's only for the wall.
100. **Sneak.** Both walk by default. Pip sneaks with Shift (keyboard), Tock with B (controller); sneaking halves the speed.
    - The tremor mat must be crossed sneaking: a normal walk rattles it (replaces the current "sprint rattles it" rule). Shift stops being sprint.
101. **Tock controller remap:** X = grapple (chain) the pendulum brake, X again = release; Y = time lock; B = sneak.
    - Currently: RT chain, LB time lock, X use, Y brace.
    - All prompts, hints and objectives need the new buttons.
102. **Retry must remember the game mode** (1 or 2 players) and reset into it. Retry already passes `?Players=N`, but it apparently didn't work in play; investigate.
103. **Shutter handles at the end:** Tock pulls his handle with A (controller), Pip with E. Pulling together didn't work before; investigate (key-in order, Tock's interact focus at the handle, the 5 s window) and fix.

## Status after round 6 (2026-11-26)

| # | Status |
|---|--------|
| 91 | Done. Hints have an owner (both, Pip, Tock); in split screen each shows only on its player's half. Tock hints show controller buttons. |
| 92, 96 | Done. No hint while a subtitle plays (its 6 s timer pauses). Layout from the bottom: objective, subtitle (above it), prompt (210 px), hint (256 px), so they no longer stack. |
| 93 | Done. The "red hand to the triangle" line and crank hint are removed, and the cabinet line about the triangle is dropped. |
| 94 | Done. A wound crank offers no prompt (CanInteract false once wound). |
| 95 | Done. The objective is bottom-middle in gold, under the subtitles; the top-left now has only the avatar. |
| 97 | Done. The mat ignores the Visibility channel (Pip's foot-grounding trace was standing him on it). |
| 98 | Done. Both walk at 1.12 m/s (Tock +25%; Pip's speed forced to match). |
| 99 | Done. Intro N3 is now "Then we sneak out tonight - side by side!" (VO_N3b). |
| 100 | Done. Sneak at 0.56 m/s: Pip holds Shift, Tock holds B. Any walk faster than 0.8 m/s rattles the mat. |
| 101 | Done. Controller: A use, X chain (X again releases), Y time lock, B sneak (brace moved to D-pad left). Prompts, objectives and help text updated. |
| 102 | Fixed (likely cause). Local players survive a level reload, so on a 2-player retry CreatePlayer failed and Tock wasn't possessed. Join now reuses the existing player 2, and a 1-player retry removes a stale player 2. |
| 103 | Tock now pulls with A (Interact). The likely old failure was that Tock's use button was X while the hint said otherwise. Not yet verified in play. |
104. **Detection range +50%** (all guards): pucks 8.25 m (was 5.5), Lensling 24 m (was 16). Rebalanced: the sentry moves to x 21.5 (past the corridor end) so its sight stops short of the tremor mat; time lock 12 s (was 9); Tock's lock crosshair reach 12 m.
105. **Time lock is earned: Tock picks up a time spring just before the tremor mat.** Before that, Y/Q does nothing (message: "Tock needs a time spring - there's one by the tremor mat"), the icon stays dimmed and there's no lock crosshair. The spring is a glowing, bobbing gold cog; walk into it (Tock, or Pip carrying him). On pickup: sparkle, ring, chime, Tock's line "A time spring! Now I can freeze gadgets!" (VO_XTS1) and a Tock-only hint (Y). Tock's objective "Grab the time spring by the tremor mat" sits before the sentry step. The autopilot and smoke test bypass the gate.
106. **Devices glow on approach:** Tock's chain targets (pendulum brake, shutter handles) shimmer gold within 6 m of Tock, and Pip's devices (crank, cabinet, handles) within 4.5 m of Pip. The glow is brighter (charge 0.3). The strong aimed or focused glow is unchanged.
107. Removed Tock's "Wheee! Point me at anything that glows." line. "Don't leave me ticking here" is solo only.
108. **The objective is hard to read.** It now sits bottom-left of each player's half, with a checkbox, 16 pt bold gold with a shadow. Subtitles move down to the bottom-centre.
109. **Don't show "release the brake" until the key is collected and its cutscene has ended.** The prompt is hidden while Tock holds the brake before then.
110. **The gravity-wall intro now plays once both Pip and Tock are past the first puck.**
111. **"E to gravity walk didn't work" on a second run.** The wall offer zone is more forgiving (90 cm margin, no need to hug the panel), and E logs `[Wall] E ignored: ...` with the reason if it fails again.
112. **"Retry doesn't work."** It did reload the level (log: Browse ... ?ShelfLifeRetry ... ?Players=2), but the reload froze the window about 8.5 s on the CAUGHT screen and the player closed it. Retry is now instant and in place: back to the start of the current room (aisle start / hall entrance / loading-run entrance) with progress kept (key, jammed brake, time spring). Suspicion clears, pucks return to their posts (the mat sleeper nods off again), the Lensling calms, any time lock releases, inputs and cameras come back, and guards are blind for 3 s.
113. **The designer's player start rotation must not change.** Level rebuilds keep the hand-placed player starts (position and rotation) and only create them if none exist. At intro end, Pip and Tock face their own player start's yaw, with the camera behind Pip (the old code turned Pip to face Tock).
114. The "X Safe to let go" hint showed up too late, so it's removed. Tock's jammed line stays.
115. **"Shift to sneak doesn't work for Pip."** The template binds Shift to sprint, so the 0.56 m/s cap still looked like sprinting. Shift now also crouches Pip (a sneak pose) at 0.56 m/s, except on the wall or while carrying Tock. The log shows `[Sneak] Pip on/off`.
116. **Gravity-wall intro only when close:** it plays only when Pip or Tock is within 4.5 m of the wall, and still only after both are past the first puck.
117. **Sentry intro only once both players have crossed the tremor mat** (was: either player).
118. **"Retry doesn't work" (again).** The log showed CAUGHT but no Retry call: the button / Slate-focus path never delivered input in split screen. Retry now polls E / Enter / Space / left click / A / X on every player's controller, and auto-retries after 4 s. It logs `[GameOver] retry requested`.
119. **Objectives switched too fast.** A finished step stays up for 2 s, ticked (mint check, mint text), before the next one shows. Each step has a tip line under it. Loading run order: "Go through the gate together" (both players, after the key) → after the mat cutscene, "Sneak across the tremor mat" (until both are across) → sentry → shutter. Tock also has the time-spring step.
120. **No sprint.** IA_Sprint mappings removed from IMC_Sandbox (LeftShift, Gamepad LB) via `ShelfLifeArt/Unreal/tools/remove_sprint.py`. Shift is only sneak.
121. **The sentry sleeps until both players are past the tremor mat**, then wakes (click, sparkle, wake sound) and its cutscene plays.
122. **New Tock controller layout:** A jump (Tock can hop now), X interact (devices first, otherwise hop onto Pip / hop off), RT chain, LT release, Y time lock, B sneak. Dodge moves to D-pad right. A still confirms retry, intro and cutscenes. Prompts and hints show X / RT / LT.
123. **No F for Pip.** The carry button and its HUD icon are removed. In two-player, Tock hops on and off himself (X, only near the purple wall). In solo, Pip's E picks Tock up / puts him down when no device is in front. All F text is removed (objectives, help, "Pick up Tock first" message).
124. **Objective list reviewed:** Pip: walk up the purple wall with Tock → wind crank → open cabinet → through the gate together → sneak across the mat → sneak past the frozen sentry → key in → pull a handle together. Tock: ride Pip over the wall → (hop off X) chain the brake (RT) → hold until key (LT lets go) → through the gate → time spring → sneak across mat → freeze sentry (Y) → pull the other handle (X). Every step has a tip.
125. **First objective (both players): "Get past the sensor puck without being seen"**, tip "Hide behind the blocks - go while it looks away". Done once both toys are past the aisle puck. In solo it follows "Pick up Tock".
126. **Objectives clear when done and wait for their trigger.** A finished step shows its tick for 2 s, then the box is empty until the next step's cutscene fires: puck step after the puck cutscene, purple wall after the gravity-wall cutscene (or on reaching the hall), crank / brake after the pendulum-brake cutscene (or once the brake is held), mat after the mat cutscene, sentry after the sentry cutscene. Steps in between (cabinet, gate, spring, shutter) follow straight on.
127. **Start menu:** "1 PLAYER - You play both Pip and Tock - Tab to switch" / "2 PLAYERS - Split screen". 1 player now uses the same rules as 2 players, on one screen: Tab switches the controlled toy, and objectives and prompts follow whoever you play. Removed the cap-rider chain and time lock, Pip's E carry, "Scoop me up" and "Don't leave me ticking". Tock keyboard keys: E use / hop on, RMB chain, R release, Q time lock, Space jump, Shift sneak. Pip's bar no longer shows chain and time lock. The shutter's solo assist stays, since one person can't pull both handles. A "Tab - Switch between Pip and Tock" hint shows at the start.
128. **Far less text on screen:** no pop-up messages (all Watchwork messages are off, logged only), no pop-up hints (the objective tips carry them), and no sub-text on cutscene cards (only the title and the voice-over). Prompts and objectives stay.
129. **New key flow:** the crank winding opens the cabinet by itself (no E) and jams the pendulum brake. Tock's prompt then reads "Safe to let go now" (no release prompt before that), and Tock says "It's jammed! ... I can let go." The key sits out of reach: Tock hops onto Pip (X, now also allowed by the open cabinet) and presses A. Pip's mushroom cap springs him much higher (launch 680), and touching the key mid-air takes it; it flies to Pip's back as before. Objectives: Pip "Boost Tock up to the key"; Tock "Hold the brake until Pip winds the crank", then "Jump for the key off Pip's mushroom cap".
130. **Loading run reordered:** the tremor mat moves next to Gate 2 (x 6, stretched across the lane, scale 1.75 × 5.5), its sleeping puck sits just past it, and the time spring lies after the mat (x 9.6). Order: gate → mat → spring → sentry. The sentry still wakes, with its cutscene, only once both are across the mat.
131. **Bug: the sentry intro played by the first puck.** After the tremor mat moved to x 6, the past-the-mat check (X only) was also true in the display aisle, which runs past the same X. The sentry wake/cutscene and the mat objective now also require both toys in the loading run (within 5 m of the mat's Y).
132. **The grapple is RT only.** Up close, the brake was in Tock's direct focus, so X grabbed it and the prompt showed X. The pendulum brake and the Lensling are now grapple-only: X ignores them, RT grapples them at any distance in reach, and the prompt shows RT. Shutter handles stay on X.
133. **X to hop onto Pip failed the second time** (at the open cabinet; the log shows Jammed, then nothing). Likely causes: (a) X near the jammed brake re-grabbed it as a direct-focus device (fixed by #132: the brake is RT-only), and (b) the hop area was measured from the cabinet's pivot (400 cm). It's now 6 m from the key itself. X logs `[Hop] X: state/near/here/wall/carried/dist` to show why if it fails again.
134. **Camera pitch tightened for both:** look down to -40° (was -55 Pip / -50 Tock), look up to +10° (was +35 Pip / +20-25 Tock; +12 riding), so the camera only dips just below the toy.
135. **Hopping on is no longer restricted:** Tock can hop onto Pip (X) anywhere, not only at the purple wall or the cabinet.
136. **Cutscenes wait for jumps to land:** no beat starts while Pip or Tock is mid-air, and the gate-open cutscene waits up to 8 s for the landing. **A is free any time:** hop on anywhere, and A off Pip's cap anywhere does the big jump with no side effects. **The key is a timed grab:** no auto-pickup. Tock must press X while level with the key (within 1.2 m across, 55 cm in height); the prompt "X Grab the key" shows only in that window. Tip: "Hop onto Pip (X), jump (A) - press X when you're level with the key".
137. **The tremor mat was stretched along the walkway instead of across it.** The mesh is long on its local X, so the scale is now (5.5, 1.75) and the stretch spans the lane. Its trigger zone follows the mesh bounds automatically. Needs a level rebuild.
138. **Pip's Shift sneak still didn't work:** the log showed it flickering on/off in under a second (crouching shrank the capsule and Pip left the ground for a frame, which cancelled it). Sneak is now just the half-speed walk (0.56 m/s) while Shift is held, with no crouch; Shift-sprint is already gone. **Feet sank into the tremor mat** (it ignores pawn collision so the toys don't float on it): the mat is flattened to 30% height so feet sit on top, and its trigger zone keeps its full height.
139. **Keep the designer's sentry position:** level rebuilds now remember the hand-placed transform of Sensor_Puck_1 (the sentry) and restore it (DESIGNER_PLACED in build_clock_gallery_dressed.py; add labels there to keep others). Gameplay reads its home from wherever it stands.
140. **Keep every level adjustment the designer makes:** each rebuild records where the script placed every actor (`clock_gallery_built_xforms.json`). Next rebuild, anything whose saved position, rotation or scale differs was moved by hand and is stored in `clock_gallery_designer_xforms.json`, then re-applied after every rebuild. New actors go in an outliner folder starting with "Designer" and the rebuild leaves them alone. Player starts are never rebuilt. Replaces the sentry-only rule (#139).
141. **Objective changes were hard to notice:** each new objective now slides in from the left with an ease-out, a 25% pop and a white-to-gold fade (0.45 s). A finished step still shows its mint tick first.
142. **Hop prompts teach once:** "X Hop onto Pip" / "X Hop off" disappear after each has been used once.
143. **A on Pip's cap is straight up and back:** Tock's XY stays locked over Pip's head for the whole flight, and he's caught back on the cap when he comes down to launch height (he used to drift forward and fall off).
144. **Prompts match the objective:** while Tock rides Pip and the open cabinet still holds the key, the prompt is "A Jump off Pip's cap" (not "X Hop off"). At the top of the jump it switches to "X Grab the key".
145. **Players missed the time spring.** Level-design fix: it now sits dead centre in the sentry corridor's mouth (x 11.8), the one spot everyone must pass, and stays outside the sentry's 8.25 m sight. Within 4 m it flies to Tock, its pickup radius is 1.4 m, and its glow is bigger and brighter (4000 / 4.2 m).
146. **Laser trap** (AShelfLifeLaserTrap) across the sentry corridor mouth (x 12.3, 2.6 m beam between brass posts, red glow). It's on 1 s / off 0.5 s, too quick to walk through at 1.12 m/s. Touching the beam = caught. It's TimeLockable and frozen = off. The spring sits just before it (x 11.2), so Tock collects the spring and then immediately uses it. Objectives: Tock "Freeze the laser trap", Pip "Get through the laser trap".
147. **Subtitles:** bottom-middle (26 px up), max width 620 px at 18 pt, so lines wrap to about two.
148. The first rebuild with designer-edit tracking kept the designer's moves: Sensor_Puck_1 (sentry), Puck_Dock, L1_Cover_A_0/1, L1_Cover_B_0/1, the rug runner and a toy block. One overlap remains: the moved toy block (SM_Env_ToyBlock_A_16_1) intersects L1_Cover_C_0.
149. **Cap jump made seamless:** A on Pip's cap is now an animation. Tock stays carried (no hop-off / hop-on clip, so no "double jump"), rises in a clean parabola straight up and lands back on the cap with a small squash and sound. The height peaks just above the key when he's under it (otherwise 70 cm), and Tock's camera holds still during the jump.
150. **Sneak:** Pip sneaks with **Space** (pad B), Tock with B; both at a quarter speed (28 cm/s, 75% slower). IA_Jump:SpaceBar was removed from IMC_Sandbox, and the wall let-go key is E (or pad A).
151. **Laser cutscene** "LASER TRAP" with Tock's VO "A laser! Too quick to slip through - I'll freeze it!" (VO_XLZ_Tock). It plays once Tock has the hourglass, after the mat and near the laser; the laser objectives wait for it. **The sentry now wakes, with its cutscene, only once both toys are through the laser.**
152. **Objective animation:** a green filled box and green text when done; a pop, a 1.2 s hold, then it slides out left with a fade; the next one slides in. Active objectives breathe slightly (±2.5% scale).
153. **Gate 2 and its cutscene removed:** grab the key and walk on. Route tracking and the retry checkpoint use the lane lines (hall y > 8.3 m, loading run y > 16.6 m). Objective: "Head to the loading run together - Through the doorway by the Lensling".
154. **The time spring is now an hourglass** (SM_Env_Hourglass_A, sized to about 45 cm at runtime). Objective "Grab the hourglass"; new VO "An hourglass! Now I can freeze time!" (VO_XTS2_Tock).
155. **"I don't know what I'm targeting with time lock":** the current lock target gets a pulsing cyan light and cyan sparkles, and Tock's prompt names it ("Y Freeze: Laser trap / Sentry puck / Lensling"). Y only fires when something is marked. Tips: "Aim at ... until it glows blue - then Y".
156. **"Y to freeze the laser doesn't work":** the time-lock search measured only colliding components, and the laser has none, so its bounds were empty and it was never targetable. It now falls back to all components.
157. **Pendulum brake:** removed the mint ring spawned at the pendulum (it floated in the wrong place). The held brake now stays lit, and Tock's crosshair hides while his chain holds something.
158. **Tremor mat warped:** the one stretched mat is replaced by three mats side by side at an even 1.85 scale (flat 0.3), spanning the lane at x 6.
159. **Story moments queue:** no cutscene starts while a line is on screen or queued (e.g. the hourglass line now plays before the laser cutscene), and objectives don't change while a cutscene or line is playing. They update right after.
160. **Hop prompts only where needed:** "X Hop onto Pip" shows only by the purple wall (before the hall) or when the key step needs it. "X Hop off" shows only in the hall while Tock rides and the brake isn't held. Hopping itself still works anywhere. **The key as live steps:** (1) Tock "Hop onto Pip" / Pip "Let Tock hop on"; (2) Tock "Ride to the cabinet" / Pip "Walk under the cabinet"; (3) Tock "Jump and grab the key" (prompt A, then X at the top) / Pip "Hold still under the key". Steps already met are skipped (Tock already riding → step 2). Changes are instant: only finished steps get the tick-and-slide, and these steps also update during voice lines.
161. **Pip's sneak "doesn't work at all":** the sample's Blueprint rewrites MaxWalkSpeed on its actor tick, which could run after ours, so our speed never applied. Our component now ticks after the actor too, and as a backstop Pip's ground speed is clamped while sneaking. The log shows `[Sneak] Pip moving at N cm/s` once a second while sneaking.
162. **On the tremor mat both toys move at a quarter speed (28 cm/s).** The mat now rattles from walking without holding sneak (Pip Space / Tock B), whatever the speed.
163. **Key steps trimmed:** dropped "Let Tock hop on" (Pip) and "Ride to the cabinet" (Tock). Pip: "Walk under the cabinet" → "Hold still under the key"; Tock: "Hop onto Pip" → "Jump and grab the key".
164. **The tremor mat's upright dial looked skewed** (squashed by the 0.3 height scale). The mats are back to an even 1.85 scale, and the mat mesh now uses complex-as-simple collision with pawns blocking: the toys stand on the real mat surface instead of floating on a box that covered the dial's height (the original reason collision was off).
165. **The mat wakes the puck on any noise:** a single step without holding sneak, or a jump/landing (any toy airborne over the mat), triggers it at once. It used to need about half a second of fast movement.
166. **The brake didn't feel part of the pendulum** (it floated beside the clock, and the grapple hooked somewhere unexpected). At BeginPlay the brake now mounts itself on the clock case: it traces toward the pendulum at its height, sits on the hit surface and faces out. The log shows `[Brake] mounted on ...`.
167. **Caught on the tremor mat while sneaking:** with real-surface collision, the mat's raised ridges made toys "fall" for a frame, which counted as a jump. Now only a real jump or drop (vertical speed > 1.8 m/s) counts. The sneak check is shared (ShelfLifeIsSneaking: Space / pad B / Shift; a carried Tock counts as quiet).
168. **Pucks hear footsteps:** an awake, unfrozen puck that has a toy within 4 m moving without sneaking turns to face it at once and reports a Sound clue. It then investigates through its normal clue logic (leashed to its room, blocked by walls). At most once every 0.8 s.
169. **Hearing toned down:** footsteps are heard from 2.5 m (was 4 m), at most every 1.5 s (was 0.8), with a weaker clue (0.4).
170. **Bug: the sentry woke by the pendulum.** The past-the-laser check allowed 5 m sideways, which reached the clock hall's north side (the hall ends at y 16 m, the laser sits at 20 m). The laser and mat checks now also require being inside the loading run (y > 16.4 m), with the laser window narrowed to 3 m.
171. **Subtitles showed on both screens** (an earlier edit had commented out the subtitle's visibility rule, so it also showed during cutscenes). Now: never during a cutscene (the cutscene caption bar shows it once); in split screen only on the speaking toy's half (narration on both); one screen in 1-player. Wrapping is fixed at 600 px, so it no longer squeezes into a narrow column.
172. **Pip's feet sank under the tremor mat:** his foot-placement trace still ignored the mat (an earlier box-collision workaround) and planted the feet on the floor below. The mat now blocks Visibility too; with real-surface collision, feet land on the mat's top.
173. **"Key in, then we pull together!" fired too early:** it played within 6 m of the shutter actor's pivot (off to one side), for either toy. It now plays only when Pip (who has the key) is within 3.2 m of the key slot, past the sentry.
174. The shutter line also needs Tock past the sentry (both toys).
175. **Tock keeps the key:** the mid-jump grab gives the key to Tock (it was flying to Pip). Tock puts it in the shutter (X, shutter usable by Tock, objective "Put the key in the shutter"). Pip's key-in step is removed, and the shutter line is measured from Tock.
176. **Pulling both handles together did nothing.** The key was never in the shutter (the locked-shutter message is off, so the handles just sprang back silently). The handles now only accept a pull, and show a prompt, once the key is in, and Pip's handle objective appears only then. The handles are no longer chain targets, so Tock's X pulls one directly (as a chain target his X was ignored unless he stood right on it). Pulls log `[Shutter] ... pulled by ... (key in N)`.
177. **"Where to put the key? Which handle?"** The key slot is now a 60 cm brass post in the doorway, midway between the two handles, that pulses gold and sparkles while someone carries the key; the shutter's focus moves to it. Once the key is in, both handles glow on approach for both toys (Tock's approach glow now counts devices he uses by hand). Tips name them: "The glowing brass post in front of the shutter - X" / "The glowing handles beside the shutter - take one ...".
178. **Hourglass picked up from too far:** the 4 m magnet is removed and the pickup radius is 0.7 m (was 1.4 m), so Tock walks right up to it.
179. **Tip lines under objectives removed.** Objectives only; prompts and voice-over carry the how-to.
180. **RT grapple and LT let-go prompts show once:** after Tock's first grapple, RT prompts stay hidden; after his first let-go, LT prompts stay hidden.
Verified by the player (2026-11-27): feet on the mat (#172), sentry waits for the laser (#170), puck hearing at 2.5 m (#169), subtitles once per screen (#171).
181. **Fewer cutscenes:** removed the "eye closing" (Doze) and laser cutscenes, and the pendulum card. The pendulum and laser lines are now voice-only: the pendulum line plays once Pip is down on the hall floor, the laser line when Tock comes within 6 m with the hourglass. No cutscene starts while Pip is on the gravity wall or going over it. The laser objectives follow the hourglass pickup. **Y did nothing on the laser:** the time lock still cost meter and failed silently once messages went off. It's now free once Tock has the hourglass (and its ring uses the real bounds). Freezes log `[TimeLock] froze ...`.
182. **The laser line plays only after the hourglass line:** it requires Tock's "An hourglass!" line to have been said, and waits for it to finish.
183. **Cutscenes kept: the Lensling** (over-the-top reveal), sensor puck, tremor mat. **Voice-only:** the gravity wall (Tock's "A purple wall? Wall-walking time!" within 4.5 m) and the sentry (it wakes, then Tock's "That one won't budge..." line).
184. **Caught from far away** (the sentry sees 8.25 m): suspicion now scales with distance, full rate within 3 m, down to 12% at the edge of sight. Being seen far off gives a long warning; close up still catches fast. **Freeze timer:** smaller (44 px) with the seconds left in the middle, and placed at the real bounds (it was off-target for the laser, which has no collision). Removed the big gold ring around frozen things. There is no cooldown: Y on another target moves the freeze (one thing at a time) and Y again unfreezes.
185. **Laser = two-lever co-op crossing:** two levers (AShelfLifeLaserLever, shutter-handle mesh) at x 11.5 (near) and 13.3 (far). While either lever is held (E / X, stay within 1.6 m), the beam is off; the lever tips over while held. The beam is steady (no blinking) and no longer a time-lock target. Objectives: Pip "Hold the lever so Tock can cross" → "Cross while Tock holds the far lever"; Tock "Cross while Pip holds the lever" → "Hold the far lever for Pip". New VO "A laser! Pip, hold that lever - I'll grab the other one!" (VO_XLV_Tock). The time lock's first use is the sentry.
186. **"Too many white trail particles - make it cute dust":** every sparkle is now a soft dust puff: half as many, slow, drifting up, swelling as it fades, tinted by its colour, with low glow (no white bloom or streaks).
187. **The laser levers were too big:** each is now a small switch box (24 × 14 × 30 cm, brass) with a red toggle that flips up while held. It's built in OnConstruction, so it shows in the editor too; the designer positions it (edits are kept on rebuild).
