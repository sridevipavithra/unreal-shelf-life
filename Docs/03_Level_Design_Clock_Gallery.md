# Level Design: Clock Gallery

Version 0.2 | First authored mission | Graybox placement plan

## Mission and story beat

At closing time, Pip and Tock discover matching shipping labels: tomorrow's auction will send them to separate collectors. Their shared winding key is locked in the gallery's glass display. The Clock Gallery teaches the whole game's promise: Pip can move quickly and carry Tock; Tock can alter the Watchwork and mechanisms from the carried or placed position. The devices are store security hardware enchanted into the shop's night watch.

## Graybox dimensions and coordinate convention

Build a rectangular room **24 m east-west × 18 m north-south × 11 m high** (v0.3: the shop is 4× real size, so this is a 6 × 4.5 m corner of the real shop with a 2.75 m ceiling). Heights below are toy-scale gameplay surfaces (shelves, ledges, crates) inside the giant furniture. Built as `L_ClockGallery_Graybox` (layout) and `L_ClockGallery` (dressed with the environment kit). Use the southwest floor corner as origin `(X=0, Y=0, Z=0)`. X increases east, Y increases north, Z is height. The room is a single loop with two side routes and a central exposed aisle. These are prototype placements; adjust after playtests, but preserve the route graph and sightline logic.

| Element | Prototype placement | Dimensions / notes |
|---|---|---|
| Start display shelf | `(2, 2, 0)` | 2.0 m wide; safe initial spawn, similar toy silhouettes |
| Loading shutter | center `(22, 2, 0)` | 3.0 m wide; key slot at right post; two release handles at `(20, 2, 0)` and `(23, 2, 0)` |
| Shopkeeper's office door | wall opening at `(21, 14)` | door is visible from the key cabinet but not from spawn |
| Key display cabinet | `(21, 16, 0)` | 1.5 m wide; inside office alcove; glass alarm sensor |
| Lensling camera | `(12, 17, 4.7)` | ceiling mount; sweeps across the aisle from west to east every 8 seconds |
| Pendulum anchor and brake | `(15, 12, 3.0)` | chain hook point reachable from upper shelf; pendulum crosses camera's view of the case |
| Clock-face crank | `(10, 13, 0)` | floor pedestal; turn 90° to align the painted hand with the case mark |
| Main aisle | centerline `(12, 3)` to `(12, 15)` | exposed; 3 m wide; camera has clear line of sight down most of it |
| Cover island A | center `(9, 7)` | 1.2 m tall grandfather clock; blocks camera cone from west aisle |
| Cover island B | center `(15, 8)` | 0.9 m tall display plinth; allows a player to freeze but does not hide Tock on top |
| Repair-bench low route | west wall, X `2–6`, Y `5–14` | 0.75 m high bench; hatch at `(6, 14)` opens to office corridor |
| Upper clock shelf route | east wall, X `17–22`, Y `5–13`, Z `1.1` | reachable by Pip's climb; Tock must be carried or launched to the shelf |
| Safe Tock placement shelf | `(18, 10, 1.1)` | broad surface; enough room to aim chain without falling |

Add a low divider between the key alcove and the central aisle so players can see the goal without being watched constantly. Keep one clear doorway from the repair-bench route into the office and a second route from the upper clock shelf to the cabinet's side. Avoid furnishing the center with small clutter; cover islands should read from both split-screen cameras.

## Puzzle: Borrowed Gaze

**Goal:** open the key cabinet while the Lensling looks at a harmless clock face instead of the moving toys.

1. **Observe:** from the start shelf, players see the camera iris click, sweep the aisle, pause, then return. A dotted reflection briefly appears on the glass cabinet at the end of its scan. The safe crossing is the pause after the eastward sweep.
2. **Move Tock:** Pip carries Tock up the east shelf route to the safe placement shelf at `(18, 10, 1.1)`. Tock's player can aim the chain while carried and highlight the pendulum brake at `(15, 12, 3.0)`. The chain target is in range from the shelf.
3. **Create the blind spot:** Tock hooks and holds the brake. The pendulum stops at a marked notch and blocks the camera's direct line to the key cabinet. The chain gives a visible tension arc and a rising metallic squeak; Tock can release early if the camera turns toward him.
4. **Use the opening:** Pip drops to the floor and reaches the clock-face crank at `(10, 13, 0)`. Pip turns it until its red hand points at the triangle painted on the cabinet. A click confirms the correct orientation. If the crank is wrong, the camera performs a short recheck instead of triggering an instant catch.
5. **Retrieve the key:** with Tock holding the brake and Pip aligned at the crank, the case latch opens. Pip crosses to `(21, 16, 0)` and takes the shared winding key. The glass chime alerts the Watchwork and begins its post-objective search phase.
6. **Exit together:** Pip can carry Tock back down the shelf route or Tock can shuffle through the office corridor after Pip opens the hatch. Insert the key at the shutter; both players pull the separated handles within a forgiving 3-second window. A miss resets the handles but keeps the key.

## Alternative routes and guard/device placement

- **Main aisle:** fastest route to the cabinet crank; fully exposed to the Lensling. Cover islands are spaced so Pip can cross in two or three readable bursts.
- **Repair-bench route:** slower and mostly hidden from camera sight. A vibration mat near the office hatch warns players that heavy movement or a running carry will be heard.
- **Upper clock shelf:** elevated and visible from the Lensling, but offers the pendulum anchor and a second approach to the cabinet. Pip's climbing/carrying ability makes this route viable; Tock cannot reach the shelf alone.
- **Secondary device:** an alarmed case sensor on the key cabinet. It gives a warning glow when the latch is pulled while the pendulum is not blocking the lens. It does not catch players by itself.
- **Mobile sensor:** keep the rolling sensor puck out of the first tutorial pass. Add it only in a later variation after the camera and mat rules are understood.

## Post-key escalation and recovery

After the key is removed, the Lensling shortens its pause and the vibration mat begins checking the office corridor. It does not cover every route at once. A caught toy is returned to the nearest safe display; the key drops at that display or remains with the free player. Pip and Tock can regroup, choose another route, and retry the shutter. Repeated decoy noise causes the network to inspect the last decoy location earlier, not to permanently disable decoys.

## Playtest checks

- Both players understand why Pip must carry Tock to the upper shelf.
- Tock's player can aim and use the chain while riding Pip.
- The camera's scan pause and the pendulum's shadow make the intended opportunity legible without a text tutorial.
- The main, low, and upper routes each feel meaningfully different and reconnect before the key objective.
- A failed puzzle attempt creates a warning/search beat and a recoverable retry, never a dead end.
- The final shutter handles are visible from both split-screen views, and players understand they must pull together.
