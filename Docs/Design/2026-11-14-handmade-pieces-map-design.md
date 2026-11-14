# Map pieces: a world that looks made by hand (design)

**Date:** 2026-11-14 · **Status:** APPROVED by the owner on 2026-11-14 ("Approved") · **Phase:** 5 (procedural generation)
**Builds on:** `2026-11-14-map-generation-v2-design.md` (approved) and `2026-11-14-biome-map-generation-design.md` (approved).
- This design changes one call in the biome design: approach 3 there ("handmade templates, rejected for now") is now the owner's choice.
- Riverlands and Deepwood (biome build steps 4 and 5) are folded into this design. Their landforms become pieces.

## Why (the owner's words, 2026-11-14)
The owner looked at the current levels and said:
- the ground should **have real hills**; today it is "some sort of up and down" instead;
- the ground needs **more detail**;
- the world is **"just rectangular"**, and should be "an actual gaming world";
- today it "looks AI generated"; it should look **like a human made it**;
- it should be **"very detailed, eye grabbing, with nice nature and beautiful waterfalls, rocks"**;
- **textures 2K or more, ideally 4K**;
- take reference from **different games** with maps like ours.

What Claude saw in the current screenshots matches this:
- one brown ground texture everywhere;
- trees spread evenly like an orchard;
- nearly flat land to the horizon, so nothing hides anything else and there is nothing to discover;
- the square edge shows on the minimap.

## Decisions the owner made
- **Hand-made pieces, joined by the game** (2026-11-14, "Hand-made pieces (B)"). Each level is built from designed areas, not from noise alone.
- **Claude builds the pieces** (2026-11-14, "u build it"), taking reference from other games.
- **Pieces are pressed into the generated ground** (2026-11-14, "Pressed into ground (1)"), not separate sub-levels.
- **Textures: 2K minimum, 4K wherever possible.** This tightens the earlier 4K standard into a hard floor.
- **Still standing from earlier designs:** one continuous height field per level, built from a seed at load, in streamed mesh tiles; no Unreal Landscape, Water plugin or PCG; journey Highland → Wetlands → Riverlands → Deepwood, repeating; a pool of checked seeds.

## References: what we take from other games (principles only)
We copy no game's map, landmark, layout or art. We take these ideas:

| Game | Idea we use |
|---|---|
| Dead Cells, Returnal (roguelites) | Designers build the pieces; the computer only chooses and orders them. Leaning on pure generation gives "bland, messy" levels. |
| Zelda: Breath of the Wild | Hills shaped like triangles and cones, in different sizes. Each hides what is behind it and offers a choice: over or around. |
| Ghost of Tsushima | Something to draw the eye about every 30 seconds of walking. Only a few plant types per area, so each area is memorable. |
| Most open worlds | Edges are cliffs, deep water or thick forest, never a visible wall. Ground looks natural after rain erosion has carved it. |

Sources: [Dead Cells](https://deepnight.net/tutorial/the-level-design-of-dead-cells-a-hybrid-approach/), [Returnal](https://www.unrealengine.com/developer-interviews/deciphering-the-narrative-driven-procedural-horror-of-returnal?lang=en), [Breath of the Wild](https://www.nintendolife.com/news/2017/10/zelda_breath_of_the_wilds_ingenious_design_is_all_about_triangles_apparently), [Ghost of Tsushima](https://gamedeveloper.com/design/a-taxonomy-of-weenies-the-landmarks-that-define-i-ghost-of-tsushima-i-), [terrain erosion](https://gamedeveloper.com/programming/procedural-terrain).

## Goals
1. **Real hills.** Shaped hills and ridges of clearly different sizes, high enough to hide what lies behind them.
2. **Designed places.** Every level is mostly made of pieces Claude designed, each with one strong feature: a waterfall basin, a gorge, a shrine on a hill, a valley pass.
3. **Something to look at, often.** From anywhere on the main route, a landmark is in view, and a new one appears about every 30 seconds of walking.
4. **No rectangle.** The playable land has a natural, irregular outline closed by cliffs, mountains, deep water or thick forest. The player never sees a straight edge, a wall or the square on the map.
5. **Detailed ground.** Several textures blended by slope, height, wetness and trails, with rocks breaking through slopes and small clutter underfoot.
6. **Waterfalls and rocks that catch the eye.** Real cliff steps with falling water, foam and mist; big rock faces; boulder fields.
7. **Still a roguelite.** Every run differs: which pieces, their order, their mirroring and rotation, and the land between them. Camps, enemies and loot still vary per run.
8. **Everything stays deterministic** from seed and level, and checked by tests, the validator and the map check.

## Non-goals
- Sub-levels or editor-sculpted pieces. (Pieces are written so they could later be reshaped by hand, but no editor tool is built now.)
- New characters, enemies, story locations, swimming, climbing, caves you can enter.
- Copying any other game's map, landmark or layout.
- Sound for waterfalls (a later audio pass; listed in OpenChecks).

## Anti-goals (failure even if it technically works)
- The player notices the same piece twice in one level, or the same piece in the same spot every run.
- A visible seam, ring or flat pad where a piece meets the land around it.
- Hills that are the same size, evenly spaced, or round like bubbles.
- A cliff, edge or wall that runs straight along an axis.
- Being trapped: any pocket that can be entered and not left.
- Frame rate under 60 at **1080p on High** on the dev PC (the target recorded in `Docs/Decisions.md`), or new stutter.
- A blurry or tiled-looking ground up close.

## Approaches considered

| | Approach | Trade-off | Outcome |
|---|---|---|---|
| 1 | **Pieces pressed into the generated height field**, then one erosion pass over everything | Keeps the tested terrain, navmesh, streaming and validator; no seams | **Chosen by the owner** |
| 2 | Each piece as its own Unreal sub-level dropped into the world | Easy to edit in the editor, but the edges between piece ground and generated ground show; streaming and walking checks get harder | Rejected |
| 3 | Unreal Landscape with its procedural tools | Engine-native, but a Landscape is made in the editor and cannot be rebuilt for each run | Ruled out |

## Design

### 1. What a piece is
- A piece is **one designed place**, 80–250 m across, written by Claude as data in C++ (one source file per biome, for example `World/Pieces/NagaraPieces_Highland.cpp`).
- **Each piece holds:**
  - **Shape:** a list of shaped features in the piece's own space: cone and triangle hills, ridges, cliff steps, basins, terraces, gorge sections, ramps. Each has an exact position, size, height and edge profile.
  - **Water:** pools and streams with their surface heights; waterfalls from one cliff top to the pool below.
  - **Dressing:** exact positions for hero rocks, cliff-face meshes, landmark trees, boulder fields and ruins. Around them are zones where plants are scattered with the piece's own density and plant list.
  - **Ground paint:** areas forced to rock, moss, mud, dirt path or grass.
  - **Doors:** 2–4 points on the piece's edge where the route enters and leaves, with their height.
  - **Slots:** places for a site (shrine, camp, ruin, cache) that the run fills.
  - **Landmark:** the tall thing that is seen from afar (a waterfall, a lone giant tree, a rock spire, a shrine), with its height.
- **Variation per run, so repeats are not obvious:** mirror, rotation, 0.85–1.15 scale, and small seeded changes to the shape's noise and the plant scatter. The designed features stay where they are.
- **Pressing in:** each feature changes the height field with a soft falloff around the piece's edge, so it blends into the land. The whole map is eroded after all pieces are in, which removes any edge line.

### 2. Pieces per biome (first set; names are PLACEHOLDER)
At least **8 pieces per biome** in the first set, growing to 12. A level uses 5–8 pieces, never the same piece twice.

| Biome | First pieces |
|---|---|
| Highland (picture 3) | valley pass between two peaks; shrine on a cone hill; tarn under a cliff with a thin waterfall; ridge walk with a view of the Great Tree; boulder field; pine-clad knoll; rock spire; plateau ruin |
| Wetlands (picture 5) | giant root-tree island; sunken ruin in a pool; winding raised bank; dead-tree grove in mist; lily pool; old causeway; reed channel; mud flat with a lone tree |
| Riverlands (picture 4) | stepped lakes with waterfalls (two or three pieces join into one chain); cliff basin with a tall waterfall; river bend with a ford; pale cliff wall; meadow shelf above the water; rock bridge |
| Deepwood (pictures 1 and 2) | gorge section with side waterfalls (joinable into a longer gorge); fallen giant over a ravine; trail through tall trunks; mossy hollow; root arch; stream with stepping stones |

Reeds, lily pads and pines are listed as missing assets until approved downloads exist. Stand-ins are labelled PLACEHOLDER as before.

### 3. How a level is laid out
1. **Route:** a winding line from start to goal. It curves and doubles back a little; it never runs straight.
2. **Pieces along the route:** 5–8 pieces are chosen for the biome (seeded) and placed along it, doors joined to the route. One or two more sit off the route as side places to find.
3. **Sight lines:** each piece's landmark must be visible from the door of the piece before it (a line-of-sight check over the height field). If it is not, the generator nudges it.
4. **Land between pieces:** triangle and cone hills of three sizes:
   - small, 4–8 m high, walked over;
   - medium, 12–20 m, walked round or climbed by a ramp;
   - large, 25–40 m, walked round; they hide the next piece.
   They are placed so the route bends round them and new views open as the player walks.
5. **Sites:** the run fills piece slots first, then places the rest of the camps and clearings in the land between, as today.
6. **Biome landforms stay:** the Highland mountain walls and the Wetlands water table are kept as the frame the pieces sit in.

### 4. Hills and erosion
- **Triangle hills** as above, each with a crest line, a steeper and a gentler side, and noise on its slopes so no two look alike.
- **Erosion pass** over the whole map after pieces and hills: simulated rain carves gullies and valleys and drops sediment into flats; a short thermal pass then softens slopes past their natural angle.
  - It runs at load, in C++, from the seed.
  - It never moves a site pad, a door, a piece's water surface or a waterfall lip: those are masked.
- **Generation time:** today's limit is 3 s. With pieces and erosion it may rise to **5 s at level 1**, measured by the timing test. Above that, the erosion step is cut back.

### 5. The world's outline
- **The owner chose a big area with a natural edge** (2026-11-14, "b"), not a narrow winding band.
  - The playable land covers **60–75% of today's area**, so roaming, site counts and run length stay about as now.
  - Its outline is irregular, with bays, points and cliffs, and is **never narrower than 150 m** anywhere.
  - It is never a rectangle.
- Outside it, the biome closes the world naturally:
  - Highland: mountain slopes rising beyond walking;
  - Wetlands: deep water and dense reeds or dead trees;
  - Riverlands: high cliffs and the lake;
  - Deepwood: gorge walls and very dense forest.
- The unseen border wall follows this outline, set back behind the natural edge.
- The minimap and world map draw the outline, not a square.
- The height field stays a rectangle in memory. The land beyond the outline is shaped as scenery: mountains, distant forest, water.

### 6. Ground detail
- **Ground material rebuilt** with blended layers, each at least 2K, 4K where available:
  - grass, rocky ground, cliff rock (projected from the sides on steep faces, so it never stretches), mud, moss, forest leaves, dirt path;
  - each biome has its own mix and tint.
- **Blending:** by slope, height, wetness near water, trails, erosion gullies, and the pieces' ground paint.
- **No visible tiling:** large-scale colour variation and a second, rotated sample of each layer blend over distance.
- **Clutter underfoot:** small rocks, twigs, leaves and grass clumps densely near the camera and thinning with distance.
- **Rocks breaking through:** rock meshes half-buried on steep slopes and on hill crests.

### 7. Waterfalls and rocks
- **A waterfall** is a cliff step in a piece, from a pool or stream above to a pool below:
  - a falling-water mesh with a flowing, foaming material;
  - foam where it lands, and mist (Niagara, the engine's built-in effects system) at the base;
  - wet dark rock around it.
- **Cliffs** are dressed with the scanned cliff and rock-face meshes, so they read as rock, not stretched ground.
- **Boulder fields and rock spires** come from the pieces' dressing lists.

### 8. Assets
- **Standard:** 2K minimum, 4K wherever the source offers it. Trees, rocks and ground all count.
- **What we have:** about 20 Poly Haven models (rocks, boulders, cliff faces, mountainside, ferns, grass, shrubs, roots, three tree types). Most are 2K in game; the trees are 1K in game, though 4K versions of some are already downloaded.
- **What is missing:** ground layers (grass, rocky ground, cliff rock, mud, moss, path), waterfall and foam textures, pines, reeds, lily pads, more large rocks.
- **Downloads:** Claude lists each one (name, source, size, licence) for the owner's approval before anything is downloaded. Free CC0 sources only (Poly Haven, ambientCG). Nothing paid, nothing online at run time.
- **Get 4K once, show 2K where needed** (answer to the owner's question, 2026-11-14). Textures are downloaded and imported at their 4K source size. Unreal streams only the mip levels a machine can hold. On the dev laptop the game can be capped to 2K per texture group (a scalability or device-profile setting, so the owner is asked first). On a stronger PC the full 4K shows, with no rework. Upscaling 2K files to 4K later is not used: it adds pixels, not real detail.
- **Until downloads are approved:** the existing 4K files are used, and anything below 2K is listed as below standard in OpenChecks.

### 9. Walkability and checks (unchanged rules, more cases)
- The 35° walking limit, wall rules, trap rule, two routes and site rules all stay.
- **Each piece is tested alone:** every door reaches every other door; slots are flat and dry; no trap pockets; its landmark stands above its surroundings.
- **Each level:** all of the above, plus the sight-line rule and no straight edges on the outline.

## Build order (each step built, verified and shown to the owner before the next)
0. **Close the Wetlands step** already built: in-game map check, screenshots, changelog, commit.
1. **Hills, erosion and the outline**, with no pieces yet. This is the first visible change: real hills, carved ground, no rectangle.
2. **Ground material** with blended layers, first with the textures we have, then with approved 4K downloads.
3. **The piece system** and the first three Highland pieces, one with a waterfall.
4. **Waterfalls and cliff dressing** finished to the standard above.
5. **The rest of the pieces:** Highland, then Wetlands, Riverlands and Deepwood, at least 8 each.
6. **Seed pool and full map check** over levels 1–8, with screenshots of each biome and each piece.

## Verification (on top of the project's standard)
- **Unit tests:** determinism; each piece alone (doors, slots, traps); erosion leaves masked areas untouched; generation time; the outline has no straight run longer than 30 m; no piece repeats in a level; sight lines.
- **Validator** on 100 seeds per biome.
- **Map check** per biome: walk start to goal, frame rate at least 60 at start, middle and goal, no frame over 50 ms at tile borders.
- **Video memory:** measured per biome once 4K textures are in. If the texture streaming pool needs raising, that is a project setting, so the owner is asked first.
- **Screenshots** of every piece and every biome for the owner, with the reference pictures beside them.
- **`Docs/OpenChecks.md`** records anything not run.

## Left to the builder (Claude)
- The exact shape of each piece within its description.
- Erosion settings, and the exact hill counts and sizes within the ranges.
- How the route curves.
- The texture blend math.
- The waterfall mesh and effect details.

## Answered after the builder check (Claude's calls unless marked)
- **Two routes.** The rule still gates seeds, across the whole level. A piece with one way through (a gorge section, a lake chain, a pass) must have land around it or a rim path, so the level as a whole always has two separate routes. `CountSeparateRoutes` stays in the validator.
- **Regions stay.** The v2 regions still sit under everything and still drive difficulty, camp types and plant scatter in the land between pieces. Inside a piece's footprint, the piece's plant list and density replace the region's, blended over the piece's soft edge.
- **Every biome keeps a level-wide frame.** Highland keeps its mountain walls and Wetlands its water table. Riverlands keeps a valley for its lake chain, and Deepwood keeps a gorge running along the level, as the biome design says. Pieces sit along the frame. Joinable pieces (lake steps, gorge sections) are designed stretches of the frame, not the whole of it.
- **Erosion and the frames.** Generation order: frame → pieces → hills → erosion → rivers and lakes → sites and pads → trap filling → validation. The Wetlands water-table flats and every mask listed in section 4 are protected from erosion. Highland walls are eroded, and the validator and trap filling run after erosion as they do now.
- **Frame rate.** The project target in `Docs/Decisions.md` wins: **60 FPS on High at 1080p** on the dev laptop (RTX 3050 Ti, 4 GB video memory). The map check measures at 1080p. The 4 GB of video memory is the tightest limit for 4K textures, so texture streaming is measured per biome.
- **Showing steps with stand-ins.** Steps are shown with the textures we have, labelled. The download list goes to the owner right after step 1, so approved 4K textures can arrive in time for steps 2 and 4.

## Risks
- **4 GB of video memory** on the dev laptop with many 4K layers. 4K is used where it shows (ground, hero rocks, close trees); mips stream; measured per biome.
- **Erosion time** at 2 m cells over a whole level. Mitigated by the 5 s cap and cutting erosion back.
- **4K textures and video memory** on this PC. Measured per biome.
- **Repeats** with only 8 pieces per biome. Mitigated by variation and growing to 12.
- **2 m cells look faceted on cliffs.** Mitigated by rock meshes on cliff faces.
- **Waterfalls and mist cost frame rate.** Measured per biome.
