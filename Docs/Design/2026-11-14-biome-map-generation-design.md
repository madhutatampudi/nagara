# Biome map generation: four landscapes for the journey inward (design)

**Date:** 2026-11-14 · **Status:** APPROVED by the owner on 2026-11-14 ("lets go with ur pick or the idea/plan we have") · **Phase:** 5 (procedural generation)

**Asset standard set by the owner with the approval:** trees and every other asset in **4K, as detailed as possible**. This binds the asset phase that replaces this design's stand-ins.
- **Textures:** 4K for every tree, rock, plant and ground set.
- **Models:** high-detail models, with Nanite where it fits.
- **Requirements still stated in the master prompt** (they keep it playable): LODs and wind on foliage, and frame-rate tests per biome.
- **Downloads:** each one is still listed with its source and size for approval.
**Builds on:** `2026-11-14-map-generation-v2-design.md` (approved; part 1 tasks 1–6 built).
**Context:** the owner's four-biome master prompt (`Docs/Biomes/2026-11-14-four-biome-audit.md` is the Phase 1 audit) and five reference pictures.
**Scope set by the owner:** "only focus on the map generation for now".

## Why
The owner wants the forest kingdom to feel like a real place with genuinely different landscapes, not one forest recoloured. They gave five reference pictures and asked to "make them in game":

| # | Picture | Biome (PLACEHOLDER names) |
|---|---|---|
| 1 | A misty gorge: steep mossy walls, a stony stream on the floor, thin waterfalls down the sides, boulders, fallen leaves | Deepwood |
| 2 | A worn trail winding between tall, close trunks into fog, over a floor of leaves | Deepwood |
| 3 | Rolling grass hills with scattered pines and rock, mountains behind, the Great Tree far off | Highland |
| 4 | A chain of turquoise lakes stepping down, waterfalls spilling between them, steep green slopes, pale cliffs | Riverlands |
| 5 | Mud flats, shallow dark pools, lily pads, reeds, huge trees on arching roots, low mist | Wetlands |

## Decisions the owner made
- **Journey inward** (2026-11-14, "go with ur pic"). Each level of a run is mostly one biome and blends into the next one at its far end.
  - Order: **Highland → Wetlands → Riverlands → Deepwood**, toward the Nagara.
  - The Great Tree on the horizon grows nearer level by level.
- **Map generation only, for now.** This means the shape of the land and water, and where trees, plants and rocks go. Missing art is stood in for by existing assets, labelled as placeholders. No new models or textures.
- **Earlier, still standing:** the approved v2 design. One continuous height-field world per level, built from a seed at load, in streamed mesh tiles; no Unreal Landscape; a pool of checked seeds.

## Canon status
- **Mountains (the Highland biome) are not an approved region.** The approved regions are Deepwood, Greenheart, Rootlands, High Canopy, Mistbound and Outer Marches. The owner supplied the highland picture and asked for it in game, so it is built as a level landscape. Adding a mountain region to canon stays PROPOSED until the owner confirms it in so many words; the narrative decision log records it that way.
- **Riverlands has no approved region either.** The closest is Greenheart, so it is PROPOSED in the same way.
- **Biome names are PLACEHOLDER working labels.** Final names follow the Sanskrit-root rule.
- **The Nagara is approved as handcrafted, but not for building.** Nothing here builds it.

## Goals
1. **Four landscapes, each recognisable from its picture within seconds**, from the shape of the land and water and the way trees stand, before any new art exists.
2. **Landforms the generator cannot make today:** gorges, cliffs, mountains, stepped lakes, waterfalls, swamp pools and islands, worn trails.
3. **Natural transitions.** The last stretch of each level turns into the next biome, so the journey reads as one country.
4. **Still easy to walk.** Cliffs and mountains wall the playable ground and shape routes, but never trap the player. Every site is reachable, and there are at least two separate routes to the goal.
5. **Everything stays deterministic** from seed and level, checked by unit tests, the validator and the map check.
6. **Each biome's own air:** fog colour and density, sun colour, and water colour per biome.

## Non-goals (this design)
- New models, textures or VFX. That is the asset phase: the stand-ins named here get replaced there, with downloads listed for approval.
- The Nagara itself, swimming (map v2 part 3), enterable buildings, caves you can enter, climbing.
- Unreal Landscape, the Water plugin and PCG. All stay off (audit section 5.6).
- Enemies per biome, loot per biome, story locations. The data-driven point-of-interest system is its own later design.

## Anti-goals (failure even if it technically works)
- Four levels that look like the same forest at different heights.
- Being trapped: a cliff pocket with no way out, a site behind a wall, a swamp that cannot be crossed on foot.
- Straight, square or grid-aligned landforms the player can see: a cliff line along an axis, stepped terracing that looks like stairs, round lakes.
- A gorge or swamp so foggy the player cannot read the ground.
- Frame rate under 60 at 720p on this PC, or new stutter.

## Approaches considered (the how was left to Claude)

| | Approach | Trade-off | Outcome |
|---|---|---|---|
| 1 | **A biome profile per level inside the existing `NagaraTerrain` generator:** biome-specific landform passes (mountains, gorge, stepped lakes, swamp) on top of the shared regions, rivers, pads and validator | Reuses everything built and tested; one place to check; each biome is mostly data plus one landform pass | **Chosen (Claude's call)** |
| 2 | A separate generator class per biome | Cleaner on paper, but duplicates regions, pads, rivers, validator and tiles four times; transitions between two generators are hard | Rejected |
| 3 | Handmade biome templates (stamped heightmaps) mixed with noise | Strong look, but repeats are noticed in a roguelite and every template is art work; against "map generation only" | Rejected for now; could later add stamped landmarks such as a waterfall cliff |

## Design

### 1. Biome profile (pure data, `World/NagaraBiome.h/.cpp`)
- `ENagaraBiome { Highland, Wetlands, Riverlands, Deepwood }`.
- `FNagaraBiomeProfile` holds every number that makes a biome:
  - its height range and hill shape;
  - which landform pass runs, and that pass's settings;
  - river count and width, and lake style;
  - region type mix;
  - tree and plant density;
  - which stand-in meshes play which role;
  - ground-colour tints;
  - water colour;
  - fog density, height and colour;
  - sun colour.
  Values are in the code as defaults, with unit comments, so they can be tuned.
- `NagaraBiome::ForLevel(Level)`: level 1 Highland, 2 Wetlands, 3 Riverlands, 4 Deepwood, then **the journey repeats**: level 5 Highland, 6 Wetlands, and so on (owner's decision, 2026-11-14, "B: journey repeats").
  - **Harder each time round:** levels keep getting longer (60 m per level, as today) and difficulty keeps rising with the level, as it already does.
  - **Each Deepwood level has no next biome and no blend at its far end:** that is the forest's edge before the Nagara.
  - **Each Highland after the first starts fresh,** with no Deepwood carried in, so each round reads as a new journey inward.
  - **The Great Tree's distance on the horizon follows the biome,** not the level: 2.3 km in every Highland, down to 1.1 km in every Deepwood.
- `FNagaraTerrain` gains its `Biome`, the `NextBiome` it blends into, and a per-sample `BiomeBlend` (0 in this biome, 1 in the next).

### 1a. Which way the land runs, per biome (Claude's call, from the builder check)
v2 builds every level as one climb from a low start to a high goal. The biomes change that trend. The goal itself always stands on a **local knoll 6–10 m above its surroundings**, so the shrine flame is still seen from afar.

| Biome | Trend from start to goal |
|---|---|
| Highland | Climbs through the valley to a high pass near the far end, then drops through the last 250 m toward the wetlands. The goal sits on the pass. |
| Wetlands | Nearly flat around the water table, falling 2–4 m overall toward the far end. |
| Riverlands | Falls toward the goal. The lake chain runs **along the level (X)**, start to goal, and is walked beside. Its lakes are a corridor, not a barrier; only side streams are crossed. The goal knoll stands beside the last lake. |
| Deepwood | Rises gently toward the goal. The gorge runs along the level, with forest on its rims; the goal stands on the rim near the gorge's head. |

The shared region-height pass takes a per-biome trend curve in place of today's single climb.

### 1b. Sites per biome (Claude's call)
- Site counts move into the biome profile.
- **Wetlands holds about 60%** of the standard count (about 100 sites: 24 camps, 24 clearings, 20 ruins, 16 trap grounds, 8 caches, and 3 each of elites, secrets and puzzles). All of them are on dry ground: islands and banks.
- Wetlands aims at about **40% of its land as pools**.
- The other three biomes keep the standard 167 sites. Their walls reduce usable land, so their site spacing may drop to 45 m where needed, which still keeps pads apart.

### 1c. The Great Tree on the horizon (Claude's call)
- The far silhouette that already exists (`BuildHorizon`: hazy and unreadable, because the tree's fate is open canon) stays.
- It stands beyond the goal end, at **2.3 km past the goal in level 1, 1.9 km in level 2, 1.5 km in level 3 and 1.1 km in level 4**, so it grows nearer through the run.
- In Highland the mountains behind the goal drop to a low saddle in a 300 m band around the line toward the tree, so it is framed as in picture 3, not hidden.
- The Great Tree blockout (Asset 001, still waiting for approval) is not used here.

### 2. Transitions
- The last **250 m** before the goal end blends toward the next biome: the height shape, tree mix, ground tint and fog all lerp by `BiomeBlend`.
- The first **120 m** after the start carries the previous biome's look, fading out. Level 1 has no previous biome.
- The blend line is warped by noise, never a straight edge.

| Seam | What changes across it |
|---|---|
| Highland → Wetlands | The land descends, streams slow and spread, pines thin out, reeds and pools begin |
| Wetlands → Riverlands | Water starts to flow and gather into lakes, ground dries, open meadow |
| Riverlands → Deepwood | Valley walls close in, trees get taller and denser, light dims, the lakes become the gorge stream |

### 3. Landforms per biome
Each is one deterministic pass after the shared height field and before rivers, sites and pads. Numbers are starting values; the builder tunes them against the pictures.

**Highland (picture 3)**
- **Shape:** a broad playable valley of rolling meadow, with height up to about 25 m inside the valley.
- **Mountains:** ridged noise rising to 60–120 m along both long sides and behind the goal, starting about 80–150 m in from the edge.
  - These slopes are steeper than walkable: a wall with a visible reason, replacing the unseen border wall where they stand.
  - A few low spurs and rock outcrops reach into the valley.
- **Plateaus:** 2–4 low plateaus with ramped sides.
- **Water:** one or two narrow mountain streams, clear, falling quickly. No lakes.
- **Trees:** scattered pine clumps (5–12 trees), densest low down and thinning with height. None above about 70% of the mountain height.
  - Stand-in: the tall scanned trees scaled narrow and tall, with a dark green tint, labelled `PLACEHOLDER pine` until real pines exist.
- **Ground:** grass-dominant ground, tinted golden; rock on steep faces.

**Wetlands (picture 5)**
- **Shape:** low, nearly flat land with a water table. Gentle noise of ±1.5 m around a single water level makes many shallow pools (wading depth, 20–60 cm) between low islands and winding dry banks.
- **Water:** a few deep channels (over 60 cm, blocked until swimming), never closing a route. Water is dark and murky.
- **Raised islands:** 4–8 of them, each holding sites.
- **Trees:** huge trees on root clusters standing in and beside the water, and dense dead or twisted trees.
  - Stand-ins: `island_tree_*` set on `root_cluster_01` at 1.5–2x.
  - Plants: ferns and shrubs, with reeds and lily pads absent until those assets exist (listed missing).
- **Air:** low, thick ground mist (fog dense near the water level, thinning above about 4 m). The player can still read the ground 40 m away.

**Riverlands (picture 4)**
- **Stepped lakes:** a chain of 4–6 lakes descends along a valley that runs across the level. Each lake has its own flat surface, 3–8 m below the one before.
  - Between lakes is a **lip**: a short cliff band 3–8 m high with 1–3 waterfall sheets spilling over it.
  - Lake shapes are irregular, from flood fill as today.
- **Valley:** steep green valley sides (25–40°, part walkable) and a few pale cliff faces (over 45°, rock layer).
- **Water:** turquoise and clear. The chain is fed by a river coming in from the start side, and a river leaves at the far end.
- **Crossings:** the lake chain is crossed by fords at the lips and by walkable land between lakes. Every lake has at least one walkable way round.
- **Trees:** broadleaf, dense on the slopes and open on the meadows by the water.

**Deepwood (pictures 1 and 2)**
- **The gorge:** a winding valley 15–35 m deep and 25–60 m wide at the floor. It runs along most of the level, its course chosen like a river's.
  - The floor carries a shallow stony stream: wadeable, with boulders.
  - The walls are steep, so mostly unwalkable, with 3–6 side ravines or ramps where the player climbs out.
  - 2–4 thin waterfalls run down the walls into the stream.
- **Above the gorge:** rolling forest at the highest density in the game, with tall trunks.
- **Trails:** worn trails (dirt, lightly flattened) wind between sites through the forest. Picture 2 is the reference.
- **Air:** blue-grey fog in the gorge, dim light under the canopy, and brighter clearings.

### 4. Cliffs and walkability
- **The 35° walking limit stays.**
  - Mountain sides, gorge walls and lake lips are deliberately steeper; they are **walls**.
  - The validator classifies every sample as walkable land, wall, or water.
- **Hard fails:**
  - a site that is unreachable, or within 15 m of a wall top edge;
  - fewer than two separate routes;
  - a walkable pocket smaller than 30 x 30 m that cannot be left on foot (a trap);
  - more than 5% of the *walkable-zone* land cut off.
  - Mountains and gorge walls do not count as lost land.
- **Wall faces must not stretch the ground texture.** The rock layer of `M_NagaraGround` becomes world-aligned (sampled from the sides) wherever the slope is over 45°.
- **Cliff dressing:** the scanned `rock_face_*` and `mountainside` meshes may be placed on big walls, in the occupancy order of v2 part 2.

### 5. Water
- Each lake keeps its own surface. Rivers keep their falling surface.
- **Waterfalls:** a dynamic mesh strip from the upper surface down a cliff band to the lower one, in the water material with a downward pan. They are walk-through scenery with no collision; splash and mist come in the asset phase.
- **Water material:** `M_NagaraWater` gains parameters:
  - colour, depth colour, opacity, flow direction, flow speed;
  - a material instance per biome: Highland clear, Wetlands dark and murky, Riverlands turquoise, Deepwood clear grey-green.
- **Deep water (over 60 cm)** stays blocked by unseen walls until swimming.

### 6. Trails (moved forward from v2 part 2, needed for Deepwood)
- Trails join the start, the goal and nearby sites. Each follows the gentlest slope over the walking grid (A* with a slope cost) and is smoothed into curves.
- Trails mark the ground's dirt layer, flatten the ground across 2–3 m, and keep trees and plants off.
- Every biome gets trails:
  - faint and narrow in Highland;
  - raised banks between pools in Wetlands;
  - lakeside paths in Riverlands;
  - leaf-covered paths in Deepwood.

### 7. Placement with stand-ins
- `ScatterForestV2` reads the biome profile: densities per region type, height and slope limits, and the mesh lists per role (tall tree, broad tree, dead tree, big-root tree, bush, fern, rock, boulder).
- Every stand-in is listed in a table in the profile, marked PLACEHOLDER, so the asset phase knows what to replace.
- Missing roles (reeds, lily pads, pines, willows, mushrooms) are listed as missing, not faked with unrelated meshes.

### 8. Atmosphere per biome
- At level start the generator sets the scene's height fog (density, falloff, colour), the sun's colour and angle within a small range, and the sky light intensity from the profile.
- In the transition stretch these lerp by the hero's position along the level, checked a few times a second.
- No new lights. Fog never reduces visibility below about 40 m on the ground.

### 9. Seeds, validator, checks
- **Seed pool:** a seed joins the pool only if it validates for **levels 1–8** (all four biomes, twice). This replaces the single-biome pool of map v2 task 8.
- **Map check (`-NagaraMapCheck` on `Lvl_ForestWorldV2`)** runs one pass per biome on the same seed:
  - layout valid, every site reachable, no trap pockets;
  - a walk from start to goal over the validator's route, staying on the ground;
  - frame rate of 60 or more at start, middle and goal;
  - no frame over 50 ms at tile borders;
  - navigation box lag;
  - screenshots matching each picture's viewpoint (a gorge floor, a forest trail, a highland meadow toward the mountains, a lake lip with a waterfall, a swamp bank).
- The stutter already open (`Docs/OpenChecks.md` C4) is measured per biome too.

## Build order (each step built, verified and shown before the next)
0. **Close map v2 part 1:** task 7 (the v2 map check) and the open regression C12 (seed 7 ramp). Task 8's seed pool is replaced by step 6 below.
1. **Biome profile and transitions:** level → biome; blend band; per-biome fog, sun and water colour; the parameterised water material.
2. **Highland:** mountains as walls, valley, plateaus, streams, pine stand-ins; validator walls and traps.
3. **Wetlands:** water table, pools and islands, channels, root trees, ground mist.
4. **Riverlands:** stepped lakes, lips, waterfall strips, valley sides and cliffs.
5. **Deepwood:** the gorge with side exits and waterfalls, trails, dense tall forest.
6. **Seed pool and full map check** across all four biomes; top-down previews for each.

## Verification (on top of the project's standard)
- **Unit tests per biome, on 20 seeds each:**
  - determinism;
  - its landform present (mountain height reached, lakes stepped, gorge depth, pool share);
  - no visible straight wall lines;
  - every site reachable, two routes, no trap pockets;
  - generation under 3 s.
- **Transition tests:** the blend reaches the far end. Heights match across the level seam in shape class, not exact height, since levels are separate worlds.
- **Map check per biome**, as section 9.
- **Screenshots of each biome**, side by side with its reference picture, for the owner.
- **`Docs/OpenChecks.md`** records anything not run.

## Left to the builder
- Noise functions and settings, exact heights and widths within the ranges above.
- Waterfall mesh details.
- The A* cost function for trails.
- Fog curve shapes.
- How the rock layer goes world-aligned.
- The numbers that make each picture's look come through.

## Answered after the builder check
- **The uncommitted `M_NagaraWater` and `MI_Nagara_Horizon` edits.** They are not work in progress: `phase5_world_map.py` rebuilds both every time it runs, and it ran for the v2 map. They were restored to the committed version. Step 1 rebuilds `M_NagaraWater` with parameters on purpose.
- **Stability of the numbers.** The blend lengths (250 m and 120 m), the biome order and the new hard fails are fixed once this design is approved. A later change means rebuilding the seed pool, which is a re-run, not lost work.

## Owner's answer: after level 4
**The journey repeats** (B, 2026-11-14). Level 5 is the Highland again, harder and longer.
- **Consequence for the seed pool:** a seed joins only if it validates for **levels 1–8** (two rounds of the journey). That covers the longer second round. Levels 9 and on are generated and validated at load, but are not pre-checked.
- Building the pool takes about twice as long as for four levels. That is a one-off tool run, not a cost in the game.

## Risks
- **Mountains and gorges multiply wall area.** Navigation and routes need watching; the trap check is new.
- **Steep ground at 2 m spacing looks faceted.** It may need a finer step near walls, or cliff meshes on the faces.
- **More fog and translucent water cost frame rate.** Each biome is measured.
- **Stand-ins limit how close each biome can look to its picture.** The pictures' moss, autumn leaves, reeds and lily pads need the asset phase. Each biome report states this plainly.
