# The Watchwork: Security AI, Device Behaviors & Memory

Version 0.2 | The antique shop's safeguards have come alive

## Fiction and role

The antique shop's security system is called **the Watchwork**. It is a network of ordinary theft-prevention devices enchanted by the shop's old clockwork routing core. The enemies remain recognizable as equipment: swiveling cameras, anti-theft gate pedestals, pressure mats, motorized shelf scanners, alarmed glass cases, inventory scales, and a small rolling sensor puck. No humanoid sentries patrol the rooms.

The routing core shares recent clues, not perfect knowledge. A camera may report a moving silhouette; a mat may report vibration; a gate may report a tagged object. The network can combine these clues, decay them over time, and investigate a likely source. It cannot see through walls, know player positions without a sensor, or instantly identify every disguise.

## Device roster

| Device | Reads | Tell | Counterplay |
|---|---|---|---|
| Lensling camera | line of sight, motion, silhouette | iris clicks, scan beam sweeps, head pauses before lock | freeze behind cover; use Tock's chain to turn or hold its housing; time a crossing |
| Threshold gate | tagged objects crossing a narrow field | paired chime rises as a tag approaches | carry Tock or an untagged prop through; use Tock to hold one pedestal open while Pip crosses |
| Tremor mat | footsteps, impacts, heavy landing | small indicator ticks faster with vibration | Pip tiptoes or waits for masking machinery; Tock braces a rattling prop or is placed to hold a counterweight |
| Indexing arm | label, order, and unexpected movement on a shelf | scan bar lights left-to-right, then clicks | rearrange labels/props, use decoy movement, or chain the arm to a shelf stop |
| Alarmed cabinet | opening, forced latch, missing display object | latch glows and glass gives a warning ring | Tock holds the latch quiet while Pip retrieves the item; use two-point interaction |
| Inventory scale | weight and item identity | needle bounces, then a bell begins a short count | use Tock's mass as a counterweight; exchange objects while Pip handles the label or switch |

The mobile sensor puck is a later variant: a small brass-and-porcelain floor unit that rolls toward the last sound source, pauses to scan, and can be looped around furniture. Use it sparingly; the device roster should be learned before adding mobile pursuit.

## Shared behavior model

Implement each device with a small state machine: **Dormant → Scanning → Notice → Investigate → Verify → Search → Reset**. A confirmed detection can briefly enter **Pursuit** if the device physically moves; fixed cameras and gates instead raise a room alert and redirect nearby devices. Each transition has an animation, light, and sound cue.

1. **Scanning:** follows its local schedule and reports stimuli to the routing core.
2. **Notice:** turns, speeds up its indicator, or pauses its scan. Players still have time to react.
3. **Investigate:** moves its attention toward the strongest recent clue; it does not automatically know a player's exact position.
4. **Verify:** checks a bounded set of plausible objects or locations. Disguised toys can pass if still, plausibly placed, and compatible with that sensor's rules.
5. **Search:** checks a small number of last-known locations, then lets suspicion decay.
6. **Reset:** returns to the local route or resumes scanning with a short changed pattern.

## Memory ledger

Store a compact, expiring record per room: stimulus type; world location; time; confidence; source device; player visibility; prop ID and expected display slot; recent decoy locations; objective changes; last-known key carrier. Confidence decays when no device confirms the clue. Rewind does not delete a Watchwork observation; it adds a time-echo event at the rewind origin.

Adaptation must remain bounded and visible. After two decoys from the same shelf, the network can send one device to inspect that shelf earlier. It cannot permanently blacklist that shelf, learn across sessions in the prototype, or increase all sensor ranges invisibly.

## Cooperation checks

- Tock can chain-hook a marked camera housing to rotate it a few degrees or hold its sweep for a short duration. The camera makes a tension sound before it breaks free.
- Tock can brace a trembling mat or motorized lever while Pip crosses, but a placed Tock may be visible to another sensor.
- Pip can carry Tock through a sensor's blind interval; carrying reduces speed and can trigger vibration or silhouette checks.
- Pip's decoy creates a sound/motion stimulus at its landing point. A device investigates the source; it does not ignore other clues already in memory.
- Time lock pauses a selected device without erasing its memory or redirecting its target.

## Fairness rules and tuning

No timer-only detection. A stimulus begins an investigation rather than an instant catch. Show a warning interval before confirmation. Every room keeps at least one recovery route and a safe surface where Pip can place Tock. Device view cones, scan arcs, gate widths, mat radii, reaction times, suspicion decay, and search counts are editable per map. Debug view displays device state, sensor field, stimulus, confidence, memory expiry, current target, and the reason for a state change.

## Prototype AI acceptance tests

1. A player can predict a camera's scan direction from its tells.
2. Standing still in a plausible disguise stops a motion-based suspicion rise when no other sensor sees them.
3. A decoy attracts a compatible device to its source but does not erase an already confirmed clue.
4. Tock can shuffle slowly on level ground and interrupt one device without matching Pip's agile movement.
5. Rewind resets toy/prop transforms while retaining the Watchwork's logged observation.
6. After a catch, the team can recover and reach the objective by another route.
