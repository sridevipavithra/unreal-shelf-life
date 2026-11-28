# Shelf Life - audio script (for any generator: ElevenLabs site, ChatGPT + ElevenLabs, etc.)

Save every file with the **exact name** below (mp3 or wav, any sample rate) into the folder shown.
`ShelfLifeArt/Audio/fetch_audio.sh` / the Unreal import converts and imports them; the game plays
`VO_<key>_<Speaker>` automatically when that line is spoken (subtitles still show without it).

## Voices (ElevenLabs library, model Eleven v4 / v3 for [audio tags])
| Speaker  | Voice | voice_id |
|---|---|---|
| Pip (golden wind-up fox, eager, mischievous) | Paula Paw - Energetic and Adventurous | iukn3a1vSSNFmdi5NZS4 |
| Tock (small wobbly robot, dry, deadpan, kind) | Vector - Tec Voice | NoiYxL9g25M4orC8Q0ls |
| Narrator (storybook) | Jacob L. - Cozy Bedtime Storyteller | ClJgKDmNG7k80szipMzi |

## Voice-over -> `ShelfLifeArt/Audio/VO/`
Done already: I0-I7, S1, S2, C1, LB1, L1, L2, P1, P2, P3, M1, M2, B1, B2, B3.

| File | Speaker | Line (bracket = delivery tag) |
|---|---|---|
| VO_K1_Pip | Pip | [puzzling it out] A clock-face crank with a red hand... and the cabinet has a little triangle painted on it. Hmm! |
| VO_CB1_Tock | Tock | [calm, precise] It's alarmed. Brake held, red hand on the triangle - then the latch. One thing at a time. |
| VO_G1_Tock | Tock | [curious] See the plum rings on the wall? Clockwork gravity. Walk in and the wall becomes the floor. |
| VO_KY1_Pip | Pip | [triumphant, then uneasy] Got it! Our key! ...why is everything ticking louder? |
| VO_KY2_Tock | Tock | [urgent] Because the whole Watchwork is awake now. To the shutter - south wall! |
| VO_SH1_Tock | Tock | [focused] Key in the slot, then two handles, one each. Pull together - on three! |
| VO_CA1_Tock | Tock | [dazed, reassuring] Oof. Back on the display. It's fine - it puts us back, it doesn't throw us out. |
| VO_CA2_Pip | Pip | [determined] It remembers where it saw us, though. Let's try another way round. |
| VO_TP1_Pip | Pip | [delighted] My spring feels extra wound when we work together. That's the time meter! |
| VO_TP2_Tock | Tock | [instructive] Q freezes one gadget for a few ticks. R rewinds us both. Spend it wisely. |
| VO_E1_Pip | Pip | [overjoyed, shouting] We're out! Tock, we're OUT! |
| VO_E2_Tock | Tock | [quiet, moved] Four hundred and twelve thousand and one ticks. Best one yet. |

## Sound effects -> `ShelfLifeArt/Audio/SFX/` (ElevenLabs Sound Effects, ~1-3 s unless noted)
| File | Prompt |
|---|---|
| SFX_Footstep_Pip | tiny toy feet pattering on a polished wooden floor, soft, light, 4 steps |
| SFX_Jump | small toy spring boing, cartoon jump, wooden toy creak |
| SFX_Stomp | small toy stomping down hard on wooden floorboards, thump with a little rattle |
| SFX_Dodge | quick cartoon whoosh, small toy dashing sideways |
| SFX_Tock_Wobble | small plastic and porcelain robot wobbling side to side, gentle rocking clicks and soft ticking |
| SFX_Carry_Pickup | toy scooped up, soft plastic clack and a happy little clockwork whirr |
| SFX_Chain_Throw | small brass chain whipping out and a hook clinking onto metal |
| SFX_Chain_Pull | brass chain pulling taut, metal creak and strain |
| SFX_Lensling_Scan_Loop | (5 s, loopable) quiet camera iris servo whirring and slowly panning, soft clockwork |
| SFX_Lensling_Notice | curious rising two-note music-box chime, mechanical eye focusing |
| SFX_Alarm | music-box alarm bells ringing urgently with a clockwork rattle, cosy not scary |
| SFX_Caught_Reset | magical clockwork rewind whoosh ending in a soft chime |
| SFX_Puck_Roll_Loop | (5 s, loopable) small brass puck rolling on wooden floorboards, faint ticking |
| SFX_TremorMat_Tick | woven rug with hidden clockwork ticking under footsteps |
| SFX_Decoy_Windup | wind-up toy mouse being wound then scurrying away, ticking |
| SFX_TimeLock | time freeze: clock ticking stops abruptly with a shimmering glassy whoosh |
| SFX_Rewind | tape-like magical rewind with clock ticks running backwards |
| SFX_Key_Pickup | sparkly brass key pickup chime, warm and magical |
| SFX_Crank_Turn | small clock crank ratcheting, brass gears clicking |
| SFX_Latch_Open | small cabinet latch click and glass door creaking open |
| SFX_Pendulum_Brake | brass brake clamping onto a swinging pendulum, clunk and stop |
| SFX_Shutter_Open | (4 s) heavy metal roller shutter rattling upward |
| SFX_Gravity_Shift | low magical whoomp, world tilting, soft chime |
| SFX_UI_PageTurn | storybook page turning, paper rustle |
| AMB_ClockGallery_Loop | (20 s, loopable) quiet antique clock shop at night, many clocks ticking at different rates, distant creaks |

## Music -> `ShelfLifeArt/Audio/Music/` (ElevenLabs Music, instrumental)
| File | Length | Prompt |
|---|---|---|
| MUS_Intro_Theme | 60 s | Cosy whimsical storybook theme for a toy-shop adventure at night: celesta, music box, pizzicato strings, soft clarinet, warm and curious, gentle ticking clock percussion |
| MUS_Sneak_Loop | 90 s, loopable | Playful sneaking music for a co-op stealth game in a toy shop at night: pizzicato strings, muted bassoon, celesta, brushed percussion with clock ticks, light tension, mischievous |
| MUS_Alert_Sting | 6 s | Short music-box alarm sting, rising tension, cartoon surprise, ends abruptly |
| MUS_Escape_Win | 20 s | Triumphant cosy celebration: music box and strings swelling, joyful bells, warm ending |

Free-plan note: ElevenLabs free-tier output is non-commercial and needs attribution; use a paid plan before release.
