# Four-biome environment system: Phase 1 project audit

**Date:** 2026-11-14 · **Status:** AUDIT ONLY. Nothing in the game was changed for this report. · **Requested by:** the owner's "Master implementation prompt: four biome environment system".
Everything about biomes below is PROPOSED until the owner approves it. Biome and point-of-interest names are PLACEHOLDERS.

## 1. What was inspected
- The project file and config:
  - `Nagara.uproject` and `Config/DefaultEngine.ini`.
  - Every map, the content folders, the scanned models and the Blender-built buildings.
  - The world generation code: `World/NagaraMapLayout`, `NagaraMapGenerator`, `NagaraTerrain`, `NagaraTerrainValidate`, `NagaraTerrainActor`, `NagaraGreatTree`, `NagaraRunGenerator`.
- The story canon: `Narrative/PHASE_A_KINGDOM_DECISIONS.md` and the Story Bible.
- The map generation v2 design and plan, which are in progress.
- The engine install, for plugins the biome work might want.

## 2. The project today

| Area | Finding |
|---|---|
| Engine | Unreal Engine 5.8.4, C++ module `Nagara`. Targets: Windows and Android. |
| Rendering | DX12. Lumen global illumination and reflections. Virtual shadow maps. No static lighting. Mesh distance fields on; Lumen does not trace mesh SDFs. |
| Plugins enabled | ModelingToolsEditorMode, StateTree, GameplayStateTree, GeometryCollection, Fracture, PythonScript. |
| Plugins present but off | `PCG` (procedural content), `Experimental/Water`, `WaterExtras`, `Landmass`. |
| Main level | `Lvl_ForestWorld`: the open procedural level on the old 30 m chunk grid, working and checked. |
| New level (in progress) | `Lvl_ForestWorldV2`: one continuous generated world, 1.8 x 1.2 km per level. Map generation v2 part 1, tasks 1–6 of 8 done. |
| Other maps | `Lvl_ForestRun` (seven-room runs), `Lvl_ForgottenForest` (handcrafted), test maps: combat, physics, Great Tree, terrain. |
| World Partition | Not used by the game maps. The external-actor files belong to the engine's template maps only. |
| Run structure | Roguelite. Each level of a run is a new world built from a seed when it loads. Levels get a little longer as the run goes on; dying ends the loop. |

### World generation (what the biomes would plug into)
- **`NagaraTerrain` (v2, pure data, unit tested).** It builds the world in this order:
  1. About 24 organic regions, each with a type (forest, clearing, ruin, camp, trap ground, warden, start, goal).
  2. A smooth height field every 2 m, with region heights blended across borders.
  3. Two rivers with fords, and two lakes.
  4. 167 sites on flat pads.
  5. A validator and a score.
  All of it is deterministic from a seed.
- **`ANagaraTerrain`.** The ground is 100 m dynamic mesh tiles, with detail and collision near the hero. Water meshes follow the banks, and there are unseen walls on deep water. A navigation box follows the hero.
- **The ground material, `M_NagaraGround`,** blends four layers (forest floor at two scales, trodden earth, wet mud, rock) by each vertex's colour: slope, pads and wetness.
- **The forest, `ScatterForestV2`:** trees and plant clumps with one density per region type, blended over about 40 m. They keep off slopes over 30°, off water and off pads. Tree kinds are not chosen per region.
- **Landmark protection exists in a simple form.** Pads keep trees off content, and the temple and Sacred Tree are placed by code. There is no general occupancy map yet; that is map v2 part 2.

## 3. Reusable existing assets

| Kind | Assets | Fits |
|---|---|---|
| Trees (scanned, Poly Haven, CC0) | `island_tree_01`, `island_tree_02`, `tree_small_02`, `dead_tree_trunk_02`, `tree_stump_01`, `root_cluster_01` | Deepwood and Riverlands broadleaf; dead or fallen trees anywhere |
| Plants | `fern_02`, `shrub_02/03/04`, `grass_medium_02`, `periwinkle_plant` | Deepwood and Riverlands undergrowth |
| Rocks | `boulder_01`, `rock_moss_set_01/02`, `rock_07`, `rock_09`, `rock_face_01/02`, `mountainside` | Deepwood (mossy); Highland cliffs (rock faces, mountainside) |
| Ground textures (2K–4K) | forest floor, stony dirt path, mossy rock, bark brown 02, forest leaves 02, ruin wall | Deepwood soil and moss; Highland rock; paths |
| Materials | `M_NagaraGround`, `M_NagaraBark` (aged dark brown with moss, from your texture brief), `M_NagaraFoliage` (masked leaves, tint per instance), `M_NagaraWater`, `M_NagaraPlain` | Every biome, with new instances |
| Blender pipeline | `Tools/Blender/nagara_kit.py`, `nagara_arch.py` and the build scripts (temple, Sacred Tree, hall, market, watchtower, bridge, kit) | Shelters, walkways, bridges, markers and ruins for every biome |
| Landmarks | Great Tree blockout (Asset 001, awaiting your approval), Sacred Tree, Grand Temple | The Great Tree at the centre of the Nagara |
| Code | Region types, the height field, rivers and lakes, sites and pads, density blending, the HUD map, the validator | The base of a biome system |

## 4. Missing: what would have to be created
- **Trees:**
  - Pines and conifers (none at all).
  - Willow-like hanging trees, swamp trees with exposed roots, partly drowned trunks.
  - A giant ancient broadleaf at forest scale (the Great Tree is a city landmark, not a forest tree).
  - Hollow trunks, fruit trees, wind-shaped highland trees.
- **Plants:** reeds, water lilies, marsh grass, aquatic leaves, hanging vines, mushrooms, wildflowers, mountain grass, pine bushes.
- **Ground materials:** the prompt lists 40, ten per biome. The project has six scanned sets. Missing:
  - Riverlands: sand, river pebbles, wet stone.
  - Wetlands: mud, silt.
  - Highland: gravel, pine needles, weathered rock variants, sparse mountain grass, and more.
- **Water:** flowing rivers (direction and foam), waterfalls (modular), mist, darker wetland water. Today there is one water material and flat water surfaces.
- **Highland terrain:** real mountains, ridges, cliffs and plateaus. Today's heights only reach about 16 m plus hills, and nothing is steeper than 35° except river banks.
- **A biome field in the generator:** biome per area, transition blending, per-biome tree and plant lists, per-biome ground layers, per-biome light and fog.
- **A data-driven point-of-interest system:** ID, name, biome, category, discovery and visibility state, links. Today sites carry only a type, a difficulty and a variant.
- **A world map screen** that tells settlements, villages, landmarks and dungeons apart. Today there is only the small HUD map.
- **The Great Tree City (the Nagara):** not built. Canon says it is handcrafted and that no implementation is approved yet.

## 5. Conflicts found (decisions only the owner can make)

1. **The four biomes do not match the approved regions.** Approved canon (2.1, working descriptions) has six regions: Deepwood, Greenheart, Rootlands, High Canopy, Mistbound, Outer Marches.

   | Proposed biome | Fit with canon |
   |---|---|
   | Ancient Deepwood | Matches **Deepwood** |
   | Mistbound Wetlands | Matches **Mistbound** |
   | Emerald Riverlands | No direct match. Closest is **Greenheart** (fertile clearings, farms, villages) |
   | Highland Forest | No match. **High Canopy** means settlements up in the trees, not mountains |

   Adding mountains, or replacing regions, changes canon and needs your decision.
2. **Names.** The approved naming rule is invented names from Sanskrit roots. "Emerald Riverlands", "Frostpeak Ridge" and the other names in the prompt can only be working labels; final names must follow the rule.
3. **The Great Tree City is "the Nagara".** It is approved as handcrafted and central, but canon says "no implementation is approved". The prompt's Phase 6 would build it, so that step needs its own approval when we get there.
4. **The run structure versus one continuous kingdom.** Today every run level is a new 1.8 x 1.2 km world built from a seed. The prompt asks for one connected kingdom with the city at its centre and four biomes you walk between. These can be combined in several ways, and the choice changes almost everything below. It is the first question in the report's closing message.
5. **Map v2 is half-built.** The biome system belongs inside the v2 world (regions become biomes). Map v2 tasks 7–8 (its map check and the 100-seed pool) are not done, and part 2 (occupancy map and placement) was planned next. Biome work should start after part 1 is closed, or be planned together with part 2.
6. **Landscape, Water plugin and PCG.**
   - The approved v2 design rejected Unreal's Landscape.
   - The engine's Water system is Experimental and built around Landscape.
   - PCG would duplicate the C++ generator that already exists.
   - **Proposed:** keep all three off and extend the existing generator. Water and waterfalls would be our own meshes and materials. If you want any of these plugins, that is a plugin change for your approval.

## 6. Technical risks
- **Ground material.** Ten ground layers per biome cannot all be blended in one material: the texture-sampler limit is 16. Each tile has to use a few layers. Proposed: each biome has three or four main layers plus transition layers, with a material instance per tile chosen from its biomes.
- **Mountains.** Mountain-scale height in a 1.8 x 1.2 km level means steep slopes. Today's rule keeps 95% of land walkable. Highland needs cliffs that block on purpose but never trap the player, and the validator must allow for them.
- **Frame rate with four times the plant variety.** The v2 level already has about 74,000 instances. More kinds of trees mean more draw calls. Each biome slice needs its own frame-rate test, as the prompt says.
- **The open stutter.** Render-thread and GPU spikes of 60–120 ms happen while moving, even with streaming off. It must be understood before frame-rate budgets are set.
- **Downloads.** Most missing trees, plants and ground sets would come from free CC0 sources (Poly Haven), each listed with its size for your approval, or would be modelled in Blender. Pines, willows and reeds modelled from scratch take much longer than scanned assets.

## 7. Performance today (measured, not invented)
- **Old level (seed 1234):** 62–75 FPS at 720p with all the Blender buildings, measured after the PC quietened.
- **v2 bare terrain:** 99–107 FPS average while walking; stutter as above.
- **v2 with content:** builds in 1.0–1.3 s with about 73,600 instances. Its frame rate during play has **not** been measured yet.

## 8. Proposed implementation plan (after your decisions)
These phases follow your prompt, mapped onto this project:

0. **Close map v2 part 1:** task 7 (the v2 map check) and task 8 (the 100-seed pool).
1. **Biome field and greybox blockout (your Phase 2).**
   - Biome as a property of the world, with smooth transition bands.
   - Elevation rules per biome: Highland raised with ridges, Wetlands low and wet, Riverlands along the rivers, Deepwood rolling.
   - Rivers flow from the highlands through the riverlands into the wetlands.
   - The city's place, the main routes and points of interest, drawn as colours on the ground plus a top-down map picture.
   - Placeholder geometry only. **Review gate.**
2. **Ancient Deepwood vertical slice (your Phase 3).** Ground layers, tree and plant lists, rocks, light and fog, one point-of-interest example, a frame-rate test. Starts with the assets already here. Lists of downloads or models come to you for approval first. **Review gate.**
3. **Riverlands, Wetlands and Highland (your Phase 4)**, each the same way, with flowing water, waterfalls and mountains as the new pieces.
4. **Transitions (your Phase 5).**
5. **The point-of-interest data system and world map screen.** This can run alongside phases 2–4.
6. **City integration (your Phase 6).** Only once the Nagara itself is approved for building.
7. **Quality pass (your Phase 7).** Repeatability across seeds, navigation, collision, frame rate per biome, and the old checks.

Each phase ends with the report your prompt asks for: what was inspected, created, changed and reused, what is missing, technical issues, frame rate, screenshots, and the decisions you need to make.

## 9. Decisions needed from the owner
1. How the four biomes sit in the run structure: per level, all in every level, or one big kingdom map.
2. Which canon regions the biomes are: whether the canon changes to add mountains, and what becomes of Greenheart, Rootlands, High Canopy and Outer Marches.
3. Whether to close map v2 part 1 first (recommended), or fold its last two tasks into the biome work.
4. Keep Landscape, Water and PCG off (recommended), or turn any on.
