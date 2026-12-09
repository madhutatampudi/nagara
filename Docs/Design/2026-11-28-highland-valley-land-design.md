# Highland Valley land: a planned pine and birch forest valley — design

**Date:** 2026-11-28 · **Status:** step 1 built 2026-11-29 (APPROVED by the owner 2026-11-28, with the answers to Q1-Q3) · **World:** 1 (Highland Valley) only · Names of places are PLACEHOLDER.

Step 1 note (2026-11-29): the even round-bump pattern the visual check found turned out to be the site pads, not stamped hills; it carries into step 2 (sites).

## Why
After playing world 1 on 2026-11-28 the owner approved the trail rock clusters and said the map itself is still bad. Their points:
- it looks as if a quarter of the map was made and copy-pasted over the rest, so it reads as AI-made;
- it should look natural, lively and pleasing to the eye, the way other games build their maps;
- assets must look as if they belong where they stand, not dropped on the map;
- each world needs its own points of interest, specific to it;
- every world must look different (this sharpens C73).

Success: walking through world 1 and looking at its Tab map, the owner sees a real place shaped by hand: a forest valley with three places worth finding, and no repeated shapes.

## What the owner decided (2026-11-28)
- **Three landmarks:** a waterfall pool, a ruined watchtower, a stone circle.
- **Between them: dense forest with clearings.** The landmarks are found, not seen from afar.
- **World 1 is a highland pine and birch forest:** warm gold sunlight falling into clearings, rocky mossy ground, cool streams. World 4 (Deepwood Gorge) keeps its broad dark canopy, teal fog and gorge walls, so the two differ at a glance.
- **Approach A** (below): a hand-made plan per world, built by the existing generator.
- **Order (Claude's call, not objected to):** world 1's land comes before loot. Loot and the later Highland steps move back one place.

## What reads as copy-pasted today (found 2026-11-28)
1. **The outline is a comb.** `ShapeOutside` cuts ridge spurs at an even spacing (`SpurSpacing`, plus or minus 15%), alternating sides, each the same cosine bell (`NagaraTerrainShape.cpp` ~327). World 1 has 4: on the Tab map they read as copies of one bay.
2. **The hills are stamped.** `PlaceHills` drops 26 small, 9 medium and 3 large hills per 100 ha, spread evenly. They show as a regular pattern of round bumps on the Tab map.
3. **The trees are an orchard.** `ScatterForestV2` puts trees on a jittered grid with one density field, and world 1 loads 2 tree meshes (both broad PolyHaven island trees). That is 6,195 trees over 216 ha (about 29 per hectare), mostly on flat grass with no understorey. Ground shots of the forest, the highland and a camp are close to identical.
4. **One recipe for all five worlds.** Worlds differ only by seed, biome table and look (fog, sun, density). Worlds 1 and 5 share the Highland biome.

## Goals
- G1: world 1 reads as made by hand, on foot and on the Tab map: no regular spacing and no repeated landform.
- G2: three landmarks, in the same place every visit, each fitted into the land around it and always reached by a trail.
- G3: a forest that follows nature's rules: species by ground, groups, edges, young near old, dead wood underneath.
- G4: world 1 unlike any other world, and a method that makes the next world a new plan (data), not new code.

## Non-goals
- Rebuilding worlds 2-5 (each gets its own plan later, C73).
- Loot, the cave level and mission rules (only where a landmark hosts a mission, owner question Q1).
- Story canon: landmark names and any history are PLACEHOLDER.

## Anti-goals (it fails even if it "works")
- Any visible regular pattern: spacing, repeated shapes, a row of identical trees.
- World 1 starts to look like world 4.
- A maze: the player cannot find the landmarks.
- Frame rate under 28, video memory over budget, or build time clearly worse than today.
- Worlds 2-5 or story mode change by accident.

## Constraints
- The world is built at run time by C++ (`NagaraTerrain::Generate`, `ANagaraMapGenerator`). World 1's land is fixed (layout seed 1); only the trails reshuffle each visit.
- Height field only: no overhangs. The cave is its own level.
- Budgets: 30 FPS cap, MapCheck Perf at least 28. Level build limit 5000 ms is already missed on world 1 (4.8-5.5 s, C71). VideoMem: world 1 peaks at 2.9 GB of a 3.25 GB budget in the editor; the packaged build is already ~500 MB over (C70). Today: 648,450 instances in world 1 (6,195 trees, 77,347 plant clumps, 432 stone groups).
- The plan hangs off the world (`FNagaraWorldLayout`, like `bMissions`), not the biome: world 5 shares the Highland biome and must not change.
- Ask the owner before any download.

## Approaches (the owner picked A)
- **A. A hand-made plan per world, built by the generator (picked).** A short data plan per world (outline, river, landforms, landmark spots) that `Generate` shapes the land to, with noise and erosion adding detail. Trails, streaming, the map, missions and every check keep working. A new world is a new plan.
- **B. A sculpted height map per world.** Most artistic control, but every world must be sculpted, walkability and the closed outline re-proved on each sculpt, and reworking it through scripts is slow.
- **C. Unreal's PCG framework for placement.** The UE5 standard for scattering, but our world is built at run time with its own streaming and checks; switching means rewriting most of the generator, for no clear gain in looks.

## Design

### 1. The world plan (data on the world)
A new `FNagaraWorldPlan`, held by world 1's `FNagaraWorldLayout`. A world without a plan builds exactly as today. Positions are fractions of the map (X 0 at the start to 1 at the goal, Y -0.5 to 0.5 across), so the plan survives size changes. It holds:
- **Outline:** 12-20 hand-placed points of the playable edge, wobbled by noise when built. It replaces `BuildOutline`'s random outline, and world 1 has no ridge spurs (`SpurSpacing` 0). The start and goal clearances and the minimum playable width still hold.
- **River:** 4-8 control points from the waterfall pool down the valley, handed to the existing river carving as world 1's main river. At most one small extra stream from the random rules.
- **Landforms**, each with a position, size, direction and height:
  - **Ridges:** a curved crest built from several overlapping hills of different sizes along a line, so high ground forms long, irregular ridges, not dots.
  - **Tower knoll:** 25-35 m above its surroundings, one rocky steep side and one walkable side the trail climbs.
  - **Circle hilltop:** a flat top about 40 m across with a gentle approach.
  - **Waterfall step:** a rock step 8-15 m high across the upper valley; the river falls into a pool and leaves through a short, narrow gorge.
  - **Wet hollows:** low damp ground where birch, ferns and moss gather.
- **Small bumps:** only where a slow noise field allows them, so some ground is lumpy and some smooth, never an even sprinkle.
- **Landmark spots:** tower, circle and waterfall, tied to their landforms.

How `Generate` changes for a planned world (everything else is unchanged):

| Stage today | With a plan |
|---|---|
| `PlaceRegions` | Kept (regions drive sites, camps, difficulty and MapCheck); region seeds keep clear of the landmark footprints |
| `BuildOutline` | The plan's outline |
| `ApplyHighland` (meadow valley walled by mountains) | Kept for the long side walls; the plan's landforms are added on top |
| `ShapeOutside` spurs | Off for world 1 |
| `PlaceHills` | Replaced by the plan's ridges and knolls plus the noise-gated small bumps |
| `Erode` | Kept |
| `CarveRivers` / `AddLakes` | The plan's river first, then at most one small stream |
| `BuildScenicLandmarks` | The waterfall is the plan's waterfall (`ENagaraLandmarkKind::Waterfall`, `AddWaterfallFeature`) |
| `PlaceSites` | Kept, at least 60 m from each landmark |
| `PlanTrailNetwork` | The three landmarks are forced trail ends (a new end kind), whatever the trail seed |

### 2. The forest (world 1's planting rules)
For a planned world, the jittered tree grid is replaced by rules read from the land:
- **What each point knows:** slope; height above the valley floor; wetness (near water, in a hollow, or where the erosion pass gathered flow); sun or shade (which way the slope faces); and a forest-edge value (0 deep in the forest, 1 at an edge, more than 1 in the open). Clearings, trails, landmark scenes, sites and rocky crests are the open ground.
- **Who grows where (starting values):**
  - **Pine:** the main tree on dry ground, ridges and rocky slopes; tall and straight, in groups of 3-12.
  - **Fir:** shaded slopes and the rims of hollows.
  - **Birch:** groves of 5-20 on low damp ground, along streams and at clearing edges, never on ridges.
  - **Saplings:** 5-15 m from a parent of the same kind, at edges and in gaps.
  - **Dead wood:** fallen logs and stumps under the canopy; pine roots on rocky slopes.
  - **Shrubs and ferns:** a band at every forest edge (edge value about 0.8-1.2) and in wet hollows, thin in the deep forest.
  - **Ground:** moss and half-sunk mossy rocks under the trees; grass and heather in the clearings, where the gold light falls.
- **How it is placed:** spacing-based sampling per kind (small things pack tighter), groups, density from the fields above, never a grid. Every model is sunk by its footprint (`RestingHeight`), leaned 0-4 degrees, and turned at random.
- **Density (starting values):** deep forest 90-140 big trees per hectare plus saplings; clearings 0-5.
- **Budget:** grass and plant clumps drop under the canopy (a dark forest floor has little grass), which pays for the extra trees. The instance total aims at or under today's 648,450; it is a target, not a gate. The gates are fps, video memory and build time (section 8). Only trees within reach of trails and sites get a collision post. Distant trees rely on Nanite and the existing cull distance.

### 3. The landmarks (hand-made scenes fitted to the land)
- **Ruined watchtower:** the existing `SM_Watchtower`, broken down in Blender (top gone, one wall fallen) or rebuilt from the broken wall and column kit. It stands on the knoll's rock, with rubble spilling downhill, toppled stones and a young pine growing from the ruin. Its broken top shows above the canopy from 2-3 clearings.
- **Stone circle:** 9-13 standing stones in a hilltop clearing of grass and heather: 2-3 leaning, 1 fallen, some half sunk, plus a centre stone. The stones come from the rock kit or are carved in Blender. A leaning stone at the nearest trail fork hints the circle is near.
- **Waterfall pool:** the plan's step and pool, built with the existing waterfall pieces, with wet mossy rocks, ferns and mist, leaving through the gorge. Its sound carries about 80 m if waterfall audio exists (to check).
- **Every scene:** clears its own forest (an irregular clearing with an edge band), is sunk 10-30% into the ground, follows the slope, and has debris at its foot.

### 4. Light
World 1 keeps its approved warm gold look. Clearings get light shafts through the existing fog and sun settings, tuned in the world look table.

### 5. Missions at the landmarks (owner decided Q1: fixed)
The owner chose fixed missions on 2026-11-28, changing the approved missions design's rule that the kind on each end is drawn from the trail seed:
- the **tower** is always the **Bounty**: raiders in the ruin, with the knoll's rock face as the arena wall;
- the **stone circle** is always the **Shrine Trial**: the circle is the ring the player defends;
- the **waterfall** is always the **Cave mouth**, behind the falls;
- the **Rescue** and the **two caches** still change every visit.

Each scene is built for its mission.

### 6. Assets
- **Already downloaded** (PolyHaven, CC0, 2k glTF, in the git-ignored `Downloads/PolyHaven/models`, not yet imported): `pine_tree_01`, `fir_tree_01`, `fir_sapling`, `fir_sapling_medium`, `pine_sapling_medium`, `pine_sapling_small`, `pine_roots`, `tree_stump_01`, `tree_stump_02`, `dead_tree_trunk`, `shrub_01` to `shrub_04`, `rock_moss_set_01`, `rock_moss_set_02`, `moss_01`, `root_cluster_01`, `root_cluster_02`, `bark_debris_01`, `dry_branches_medium_01`. Imported with `Tools/Python/phase5_import_models.py` (Nanite on) into `/Game/World/Models/<name>`.
- **Birch (owner Q2: yes, download one):** look for a free birch (CC0 on PolyHaven, or free for Unreal on Fab) and show the owner which one before it goes in.
- **Texture size (owner Q3):** trees, plants and rocks at 2K, since Nanite carries their shape detail. The three landmark scenes at 4K, since the player walks right up to them. Estimate: about +0.3 GB at most for the forest.
- World 1 loads only its own tree set, so video memory does not carry the island trees as well.

### 7. Build steps (each shown to the owner before the next)
1. **The land:** plan, outline, river, knoll, hilltop, waterfall step and ridges. A top-down picture beside today's Tab map. **Owner gate.** This is the cheapest point to catch "still looks AI-made".
2. **The forest:** planting rules, groves, edges, clearings. Ground shots plus Perf and VideoMem numbers. **Owner gate.**
3. **The landmarks:** tower ruin, stone circle, waterfall pool, forced trail ends, and the fixed Bounty, Shrine Trial and Cave mouth hooked up. Shots. **Owner gate.**
4. **Checks and cleanup:** `CHANGELOG.md`, `Docs/OpenChecks.md`, design status.

### 8. Verification
- **New unit tests:**
  - the plan is valid (closed outline, minimum width, start and goal clear);
  - every landmark is reachable on the walking grid;
  - trails end at all three landmarks for trail seeds 1-50;
  - the same seeds give the same world;
  - planting rules: nothing on a tread, in water or on too steep ground; no birch on a ridge; the edge band exists; minimum spacing per kind; and **no grid**: the spread of nearest-neighbour distances is wide, with a threshold set from today's grid;
  - **no comb:** no two ridges or knolls match in size within 10%.
- **Tests expected to change** (world 1's land changes on purpose): `Nagara.World.Layouts.Table`, `AllValid`, `Closed`, `Journey` for world 1's score and seed. The validators stay hard gates: closed outline, two separate routes, no trap pockets.
- **Regression:** worlds 2-5 (pinned seeds) and story mode keep their exact instance counts and `NAGARA_TRAILS` lines.
- **MapCheck world 1, three times:** Perf at least 28 fps; NavReach to the sites and the three landmarks; VideoMem within budget; build time no worse than today's 5.5 s, with 5.0 s the target.
- **Pictures:** the top-down picture and ground shots, checked with `visual-scout` and then by the owner.

### 9. Risks
- **Dense forest cost** (fps, build time, memory): budgets are checked at step 2, and grass under the canopy is cut first.
- **Third-person camera among trunks:** check the camera's collision in dense forest at step 2.
- **Getting lost:** trails, the hints in section 3, and the minimap. Ask the owner after step 3.
- **Navmesh with many trunks:** only near-trail trees collide; NavReach covers it.
- **Shared code paths:** the plan is optional, and worlds without one run today's code (checked by the regression counts).

## Builder's questions settled (Claude's calls, 2026-11-28, from the builder check)
- **Closed world:** today `bClosedWorld = bClosedLayout && OpenWorldSpurSpacing > 0` (`NagaraMapGenerator.cpp` ~3541), so switching spurs off would drop the closed-world rules (tree cull, rim formations, cliff lining). A world with a plan counts as closed: it takes the closed-world spec with spurs at 0, and its own outline closes it in. The `Closed` and `Journey` validators stay hard gates, unchanged.
- **Landmarks and trails:** the landmarks are extra forced ends added to the random trail network, like site ends. The end point is fixed and the approach changes with the trail seed. Each landmark's plan entry names its entry side (the knoll's walkable side, the gorge mouth below the pool, the hilltop's gentle side), and its trail must arrive from that side. "Two separate routes" is the start-to-goal walking check (`Journey`), not the trails. Tested over trail seeds 1-50.
- **Shared code:** worlds without a plan are bit-identical, terrain included. A unit test compares a height checksum for worlds 2-5 before and after, as well as the instance counts. New fields on `FNagaraTerrainSpec` are allowed only with defaults that keep today's path.
- **Regions:** region seeds stay random but are rejected within a landmark's footprint plus 60 m. Landmarks don't take a region's difficulty; any mission there sets its own.
- **Build time:** no worse than today's 5.5 s is a gate, and 5.0 s is the target. Profile `Generate` and the forest placement before step 2.
- **World 1's baselines** (instances, layout score, `NAGARA_TRAILS` line) are re-pinned after the step 1 owner gate.

## Left to the builder
Exact numbers (densities, sizes, thresholds), the plan's data format, how the plan's landforms feed the existing hill and erosion code, and test thresholds, all within the rules above.
