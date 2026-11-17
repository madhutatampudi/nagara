# Dark forest look: misty pockets in an open world (design, AWAITING OWNER APPROVAL)

Date: 2026-11-16. Builds on `2026-11-14-handmade-pieces-map-design.md` and the living-world plan; changes them where it says so.

## Why (the owner, 2026-11-16)
The owner sent a four-panel concept picture and said the world is still "bland and boring". Today the levels are wide, sunny plains with scattered trees and a blue sky. The picture is the target.

**What the picture shows:**
- **Mood:** dark and misty, teal-green fog, light shafts through the canopy, low saturation. Gold is the only bright accent.
- **Forest:** tall, dense trunks close around the player. A worn dirt trail winds between ferns and roots.
- **Ruins:** black obsidian arches and stones with gold trim, half swallowed by the forest.
- **Water:** layered rock ledges with small waterfalls into a pool.
- **Emerald:** glows only at what reads as an Astra spot.

(The picture is AI-made concept art; its "61 FPS, 3.9 GB" readouts are not real measurements.)

## Decisions the owner made (2026-11-16)
- **Layout: a mix.** Open roaming between areas, but each place (ruin, waterfall, camp, shrine, cache) is an **enclosed pocket** of dense forest with trails into it.
- **Tone: every biome.** The whole game takes the picture's mood. Each biome keeps its own ground, trees and water: Highland stays rocky and Wetlands stays wet, only darker and mistier.
- **Frame rate: the 30 FPS cap stays.** Checks need 28 FPS. This replaces "60 FPS at 1080p" in the handmade-pieces design and in the owner's rule prompt.
- **Palette (unchanged, `Docs/ArtDirection.md`):** black obsidian, royal gold, and emerald only for Astra and the player.

## Design

### 1. Mood, all biomes (the biggest change for the least work)
- **Sun:** lower and dimmer, warm gold light. The sun is placed so light falls through the canopy at a raking angle.
- **Fog:** teal-green exponential height fog, denser near the ground. **Volumetric fog** is turned on for light shafts. Each biome profile gets its own fog colour, density and volumetric strength, blended across biome bands as today.
- **Sky:** darker and hazier, so it never reads as bright blue.
- **Grading:** a post-process volume per level with lower saturation, teal shadows, gold highlights, a slight vignette, and controlled bloom on gold.
- **Per biome (PROPOSED, tuned from screenshots):**
  - Highland: cold grey-teal mist on the slopes.
  - Wetlands: thick, low, green fog over the water.
  - Riverlands: lighter haze with shafts over the water.
  - Deepwood: the darkest, closest to the picture.
- **Cost:** volumetric fog is the most expensive part. It is measured per biome, and its resolution and distance are cut back if a level drops below 28 FPS.

### 2. Pockets: enclosed places in an open world
- **Every site becomes a pocket.** Ruin, camp, cache, shrine and elite sites are ringed by a band of dense forest, 25–40 m deep, with **2–3 trail openings**.
  - The band uses the biome's trees at about 3× forest density, plus fallen trunks, rocks and thick undergrowth.
  - Inside the ring, the site's own clearing stays open for fighting, as today.
  - Each trail opening is a gap 6–10 m wide.
- **Between pockets the land stays open.** Groves, meadows and hills keep their current density, so the player can roam in any direction. The pockets are what you walk into, not walls around the level.
- **Trails** connect neighbouring pockets: a worn dirt line (the ground material's earth layer through vertex colour G), 2–4 m wide, curving round hills. Trails are paths, not roads; the player can always leave them. This starts the "walking paths" part of the living-world plan.
- **Framed views:** each opening faces the trail it serves, so walking toward a pocket shows its landmark through the gap.

### 3. Obsidian and gold ruins
- **New materials:** obsidian (near-black, glossy, a faint gold-veined pattern) and gold trim (metallic, warm). Ruins, arches, columns and the temple use them instead of today's grey stone.
- **Gateways:** a ruined arch (the existing `RuinArchMeshes`) stands over one trail opening of each ruin and shrine pocket, half covered by roots and plants.
- **Scattered ruin pieces:** broken obsidian stones with gold edges lie in the forest bands and along trails, as in the picture.
- **Emerald:** only on Astra things. The bright green cache-pad marker seen in the level 3 screenshot is checked and changed to gold if it is not an Astra cue.

### 4. Waterfalls and rock ledges
- This is unchanged from the handmade-pieces design (steps 3–4): the first Highland pieces are a tarn under a cliff with a thin waterfall, a shrine on a cone hill, and a valley pass.
- The picture adds **layered rock ledges** (stacked flat rock slabs) as the waterfall's cliff. The scanned rock meshes are stacked to make them.

### 5. Trees
- The picture's tall, straight trunks need **tall forest trees**: conifers or tall straight hardwoods. Today there are three scanned broadleaf trees, with stand-in pines.
- **A download list** (free CC0, name, source, size, licence) goes to the owner for approval when this step starts. Until then, the existing trees are drawn taller and narrower inside pocket bands, labelled PLACEHOLDER.

## Build order (each step built, checked at 28 FPS and shown to the owner)
0. **Finish the video-memory fix** already in progress (part 2, task 0).
1. **Mood:** fog, volumetric light, sun, sky and grading per biome. Screenshots of all four biomes.
2. **Pockets and trails:** forest rings with openings around sites, and trails between them.
3. **Obsidian and gold ruins**, gateway arches, scattered ruin pieces, and the emerald check.
4. **Pieces part 3:** the piece system with the tarn and waterfall, the shrine and the pass.
5. **Tall trees**, after the owner approves the download list.

## Rules kept
- Every map is generated in C++ from the seed at load; nothing is hand-placed.
- Plants, trees and rocks use instanced meshes, as today.
- The walking, two-route, trap and site rules all stay. The validator checks that every pocket has at least two openings reachable on foot, so no pocket can trap the player.
- Video memory is measured per biome (the 4 GB card). Every step reports its frame rate at 1080p with the 30 FPS cap.

## Risks
- **Volumetric fog cost** on the RTX 3050 Ti. Mitigation: lower its resolution and distance per biome.
- **Dense forest bands cost** frame rate and memory. Mitigation: instancing, a shorter draw distance for band trees, and cheaper mesh levels of detail (LODs).
- **Darkness hurts readability.** Enemies and red danger telegraphs must stay clear. Grading is checked in the combat screenshots.
- **Pockets can block navigation.** The validator and the NavReach check cover every pocket.
