# Gameplay Mechanics & Features

Version 0.2 | Core promise: one player carries, the other changes the room

## Core asymmetric roles

**Pip is the agile mover.** Pip moves quickly, climbs, ducks through gaps, winds decoys, and carries or places Tock. Carrying Tock slows Pip, limits tight turns, and changes the silhouette, so the route decision matters.

**Tock can shuffle slowly.** Tock's player remains active in every state. Tock can move across level ground at about 40% of Pip's walk speed, but cannot sprint, jump, climb, vault, or squeeze through narrow gaps. While carried, Tock can aim the chain, hook marked mechanisms or loose props, brace against recoil, tug, and help Pip manipulate devices. When placed, Tock can anchor a mechanism or sensor while Pip takes a second position.

This division makes cooperation physical and legible without leaving Tock's player stranded. Every major puzzle should ask: can Tock reach this position by shuffling, or does Pip need to carry him; where does Tock anchor; and what can Pip do during that opening?

## Carry, place, and rescue

- Pip approaches Tock and holds the carry input to pick him up. The pickup has a short, interruptible animation.
- Pip can carry Tock on the back or shoulder. Pip's move speed is reduced to 75% of solo speed, jump becomes a short hop, and sprinting produces a noticeable clatter. Carrying is faster than Tock's shuffle and opens low ledges and carry sockets that Tock cannot reach alone.
- At a valid surface, Pip can place Tock into a stable pose. Tock's player chooses a small orientation adjustment before release; placement snaps to a marked socket or a broad safe surface.
- Pip can toss Tock across a short gap only after Tock confirms brace. Tock can use the chain to catch a marked anchor or Pip can catch him. A missed toss is recoverable, not an instant loss.
- Tock can brace as a counterweight, wedge, hook, or living decoy. Carrying Tock is faster than his shuffle and grants access to vertical routes; placing him can solve the puzzle while Pip moves elsewhere.
- If Pip is caught, Tock can pull the dropped key or trigger a nearby rescue anchor. If Tock is caught, Pip can recover him from the nearest safe display.

## Stealth and disguise

Players can assume the silhouette of eligible nearby props. Disguise changes the visible mesh and pose, not the gameplay actor. While a Watchwork sensor is looking, movement, wrong placement, mismatch, or sound can raise suspicion. Freezing in a plausible location lets suspicion fall. A camera sees movement and silhouette; a magnetic gate senses a tagged object; a motion mat detects vibration. Disguise rules are sensor-specific and taught through feedback.

## Character abilities

**Pip — wind-up decoy:** place or roll a ticking toy toward a chosen location. The noise attracts devices with sound or motion response. Repeating the same source makes the Watchwork check that location sooner.

**Pip — carry and launch:** transport Tock or give him a short, confirmed toss to an anchor or shelf. Launching is a deliberate co-op move with a visible trajectory and safe landing targets.

**Tock — clockwork chain:** aim at marked anchors, handles, loose objects, camera housings, and teammate assist points. Tock may pull, hold, or release. Long tension and metal impacts create noise. The chain is a physical interaction tool with explicit range, target highlights, and feedback.

**Tock — brace:** hold a rotating camera, pin a spring-loaded lever, weigh a pressure plate, damp a rattling object, or counter-pull while Pip crosses. Bracing requires Tock to stay in place and is broken by excessive force or a new threat.

## Shared time powers

- **Time lock:** briefly pauses a selected Watchwork device or moving hazard. Players remain mobile. It does not erase memory or suspicion; the device resumes with its previous target.
- **Rewind:** returns Pip, Tock, and loose props to their positions from a few seconds earlier. The Watchwork's learned clue remains, and a visible time echo marks the rewound action. It cannot duplicate or restore a collected key.
- **Meter:** recharges through coordinated puzzle actions, successful rescues, and clean traversal. Waiting in a hiding spot does not refill it.

## Watchwork and detection response

The Watchwork uses cameras, anti-theft gates, vibration mats, scanning arms, alarmed display cases, and inventory scales. Each reads a different signal and has a distinct tell. Detection moves through curiosity, investigation, bounded search, and a short catch attempt. Being caught drops the key or returns the affected toy to a nearby safe display; the other player can recover or continue the rescue. Repeated catches tighten patrol timing slightly but never remove every route.

## First playable implementation order

1. Split-screen, Pip locomotion, Tock's slow ground shuffle, Tock player input while carried, pick-up/place.
2. Tock chain targeting, brace, and one sensor interruption.
3. One camera device with sight, movement detection, clear warning, and bounded recovery.
4. Disguise/freeze, ticking decoy, key pickup/drop, paired exit control.
5. Add the pressure mat and EAS gate as distinct sensor types.
6. Add time lock and rewind after the base loop is readable.

## Clarity and accessibility

Use distinct visual and audio tells per sensor. Keep action prompts short, remappable, and shown in each player's half of the screen. Offer split orientation, camera sensitivity, reduced motion, wider interaction forgiveness, and a longer shutter timing window. Never encode a critical sensor state by color alone.
