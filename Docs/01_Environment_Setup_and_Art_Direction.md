# Environment Setup & Art Direction

Version 0.2 | Whimsical-fantasy antique shop

## Theme

Bellwether's is a cozy, whimsical-fantasy antique shop after closing. The toys are alive; old store security equipment has awakened with them. The mood is magical, mischievous, and gently suspenseful. Use warm amber lamp pools, deep blue-green shadow, worn wood, brass, dusty glass, painted toys, tiny runes, moonlight, and occasional impossible motion. Keep horror, blood, and military security aesthetics out of the visual language.

The security devices are recognizable objects with enchanted behavior: a camera iris blinks like an eye, anti-theft gate pedestals hum and lean toward movement, sensor mats ripple when stepped on, inventory arms unfold like measuring insects, and a scale's needle points toward suspicious objects. The devices remain grounded in real shop equipment rather than becoming humanoid guards.

## Visual and gameplay rules

- **World scale (v0.3):** the shop is built at **4× real size** so the toys (Pip ≈ 0.75 m, Tock ≈ 0.85 m in engine) are small in a huge, cosy world, in the spirit of *It Takes Two*. Ceiling 11 m, a mantel clock 1.4 m, a workbench 3.6 m tall (toys walk under it). Props = real size × 4.
- Use stylized, chunky, softly bevelled shapes and simple PBR materials. Base palette: teal, walnut, cream, aged brass, berry, small mint glow. **Extended (v0.3):** oak planks, plum fabric/paper, gold ribbons/finials, warm fairy-light glow, moonlit window glow, and character colours (fox orange, robot white/blue, cyan face glow). All values live in `ShelfLifeArt/Blender/Scripts/shelflife_kit.py`.
- Mood references: warm attic/toy-room interiors with fairy lights, giant furniture, gift boxes and toy clutter; saturated but cosy; moonlight vs. amber pools.
- Give each interactive object a readable silhouette at split-screen distance. Shape and animation communicate function before text.
- Make warmth and moonlight separate display areas from exposed crossings. Keep Pip and Tock readable in both lighting conditions.
- Use prop placement to show safe hiding opportunities. Do not pack every shelf; empty visual space helps players read motion and suspicious displacement.
- Show sensor coverage with animation, reflections, moving highlights, or audio. Do not rely on a permanent visible cone or color alone.

## Clock Gallery prototype

The first map is one connected 24 m × 18 m showroom with a 6 m ceiling. It includes a start display shelf, exposed central aisle, west-side low repair-bench route, east-side raised clock shelf, the shopkeeper's office alcove with the winding-key cabinet, and the loading shutter. The detailed coordinate plan and puzzle sequence are in `03_Level_Design_Clock_Gallery.md`.

Provide three route types between start and objective: short exposed aisle, concealed lower route, and visible upper route. Put recovery cover near every exposed crossing. Give Pip places to set Tock down safely, and keep a carry route to all required elevated puzzle sockets. Do not design a route that requires Tock to climb or jump.

## Lighting and readability

The Lensling camera iris and scan sweep communicate its gaze. Subtle audio and visual cues indicate curiosity, investigation, and confirmation. Test split-screen framing from both character cameras and check that carried Tock does not hide Pip's face, chain aim, or contextual prompts.

## Asset integration

Use the selected free Cozy Room Props pack for early scale and prop language. Its meshes are static; build gameplay behavior in Unreal. The pack does not supply a complete antique-shop environment. Build graybox architecture and bespoke routes; add original props from written art rules. Do not upload Fab source files or textures into AI tools.

## Modular environment rules

Use a 4 m architectural grid (v0.3, world scale 4×). Wall modules are 4 m long and 11 m high (wainscot to 3.6 m, chair rail, picture rail, crown); window modules have a 3.75 m sill ledge; doorway modules have a 3.2 × 8 m opening. Toy-sized passages (hatches, gaps) are cut separately. Shelf units are 4 × 1.6 × 8.8 m with the first shelf at 1.1 m. The kit is in `ShelfLifeArt/Blender/Scripts/build_SM_Env_Kit.py`. Each procedural room piece needs a stable origin, bounds, room tag, doorway sockets, and navigation data. Use simple gameplay collision and separate it from decorative mesh detail.

## First art pass

Graybox the Clock Gallery, place the Lensling and puzzle props, then add only six disguise silhouettes: mantel clock, table lamp, vase, book stack, stool, and music box. Validate route readability and Tock's carry placement before decorating the rest of the shop.
