# Biome map generation: implementation plan

> **For agentic workers:** REQUIRED SUB-SKILL: Use superpowers:subagent-driven-development (recommended) or superpowers:executing-plans to implement this plan task by task. Steps use checkbox (`- [ ]`) syntax for tracking.

**Goal:** Each level of a run is generated as one of four landscapes (Highland, Wetlands, Riverlands, Deepwood, then repeating). Each is built from the owner's reference pictures, with natural transitions and per-biome water, fog and sun, on the map v2 generator.

**Architecture:**
- A pure-data biome profile (`NagaraBiome`) feeds the existing `NagaraTerrain::Generate`.
- The shared passes (regions, height, rivers, sites, pads) take biome settings, and each biome adds one landform pass after the shared height field.
- The validator learns walls and trap pockets.
- The generator actor applies per-biome placement, water material instance and atmosphere.
- Each biome is built and shown before the next.

**Tech stack:** UE 5.8 C++ (`NagaraTerrain`, `ANagaraTerrain`, `ANagaraMapGenerator`), automation tests, Python editor scripts for materials, the `-NagaraMapCheck` and `-NagaraShot` checks.

**Spec:** `Docs/Design/2026-11-14-biome-map-generation-design.md` (approved 2026-11-14). It builds on `Docs/Design/2026-11-14-map-generation-v2-design.md` and `Docs/Plans/2026-11-14-map-v2-part1-ground.md`.

## Global constraints
- Biome order per level: 1 Highland, 2 Wetlands, 3 Riverlands, 4 Deepwood, then repeating (5 Highland and so on). Each Deepwood has no blend at its far end; each Highland after the first starts fresh.
- Transitions: the last **250 m** blends into the next biome; the first **120 m** carries the previous one; the blend line is noise-warped.
- Walking limit stays **35°**. Steeper ground is a wall.
- New hard fails:
  - a trap pocket (walkable area under 30 x 30 m that cannot be left);
  - a site within **15 m** of a wall's top edge.
  - Walls do not count toward the 5% unwalkable limit.
- The goal stands on a knoll **6–10 m** above its surroundings.
- Wetlands holds about 60% of the standard sites, all dry, with about **40%** of its land as pools. The other biomes keep 167 sites; spacing may drop to **45 m**.
- Great Tree silhouette distance past the goal follows the biome: Highland 2.3 km, Wetlands 1.9, Riverlands 1.5, Deepwood 1.1. In Highland the mountains dip to a saddle in a **300 m** band on the line toward it.
- Seed pool: a seed passes only if levels **1–8** all validate.
- Generation stays under **3 s** per level; **60 FPS** or more at 720p; no new stutter.
- Map generation only:
  - Stand-ins are existing meshes, listed in each profile as PLACEHOLDER.
  - Missing roles (reeds, lily pads, pines, willows, mushrooms) are listed as missing, never faked.
  - Asset phase later: everything in 4K, as detailed as possible.
- Canon: mountains and Riverlands stay PROPOSED; biome names are placeholders.
- Do not edit `Variant_*`. Every tunable value is a profile field or `UPROPERTY` with a unit comment.
- Commit after every task with a CHANGELOG entry. Anything not run goes into `Docs/OpenChecks.md`. Commit messages end with `Co-Authored-By: Claude Opus 5.5 <noreply@anthropic.com>`.
- Commands, run from PowerShell: `Nagara/Tools/build_and_test.ps1 -Tests Nagara.World` and `Nagara/Tools/run_game.ps1`.

## Review focus
1. **A level-5 Highland is 240 m longer than level 1.** Expect: the mountains, saddle and blend still land at the right distances. Test `Nagara.World.Biome.LongerLevels` (Task 1).
2. **A river or stream meeting a mountain wall or gorge wall.** Expect: it is carved through (a gap in the wall) or ends in a lake, never flooding a valley up to the wall top. Test in `Nagara.World.Biome.Highland` and `.Deepwood`: no water within 1 m of a wall top.
3. **The start pad or the goal knoll landing on a wall, in a gorge, or in a wetland channel.** Expect: start and goal are always dry, on walkable ground with a walkable way out. Covered by `Nagara.World.Biome.EndsSound` (Task 1), run for all four biomes.
4. **Transition stretch: Highland mountains next to Wetlands water.** Expect: the walls fade down before the water table begins, with no cliff dropping into a pool. Test `Nagara.World.Biome.Seam` (Task 3).
5. **Trails meeting water or walls.** Expect: a trail crosses only at fords or wadeable water, and never runs up a wall. Test `Nagara.World.Biome.Trails` (Task 5).

---

## File structure

| File | Responsibility |
|---|---|
| `World/NagaraBiome.h/.cpp` (new) | `ENagaraBiome`, `FNagaraBiomeProfile`, `NagaraBiome::ForLevel`, `NagaraBiome::Profile(ENagaraBiome)`, `NextBiome`, `PreviousBiome` |
| `World/NagaraTerrain.h/.cpp` (modify) | Biome fields on `FNagaraTerrain`, the trend curve, blend field, sites per profile, the knoll under the goal |
| `World/NagaraTerrainLandforms.cpp` (new) | `NagaraTerrain::ApplyHighland`, `ApplyWetlands`, `ApplyRiverlands`, `ApplyDeepwood`: one landform pass per biome, plus waterfall records |
| `World/NagaraTerrainTrails.cpp` (new) | `NagaraTerrain::BuildTrails`: A* over the walking grid, smoothing, flattening, dirt mask |
| `World/NagaraTerrainValidate.cpp` (modify) | Wall class, trap pockets, wall-edge clearance, walkable-zone share |
| `World/NagaraTerrainActor.h/.cpp` (modify) | Waterfall strips, water material instance per biome, trail and rock masks in vertex colour, world-aligned rock |
| `World/NagaraMapGenerator.h/.cpp` (modify) | Per-biome placement lists and densities, atmosphere, horizon distance, the v2 map check |
| `Tests/NagaraBiomeTests.cpp` (new) | `Nagara.World.Biome.*` |
| `Tools/Python/phase5_terrain.py` (modify) | Parameterised `M_NagaraWater` and four instances; `M_NagaraGround` rock world-aligned on steep faces |
| `Editor/NagaraMapSeedsCommandlet.h/.cpp` (new) | Seed pool across levels 1–8, with previews |

---

### Task 0a: Fix regression C12 (old level, seed 7, Ramp stage)

**Files:** Modify `World/NagaraMapGenerator.cpp` (`BuildContent`, the placement of the house, the Sacred Tree and the watchtower).

- [ ] **Step 1:** Reproduce: `run_game.ps1 -Check /Game/Maps/Lvl_ForestWorld -Flag NagaraMapCheck -Extra "-NagaraSeed=7"`. Expected: `Ramp FAIL`.
- [ ] **Step 2:** Log what the check's chosen ramp (in `GRamps`) overlaps: every unseen blocker within 10 m of the ramp's foot and lip. Name the culprit before changing anything.
- [ ] **Step 3:** Make fixed-position placements (house, Sacred Tree, watchtower, pavilion) skip, or shift by up to 8 m, when their blocker would overlap any ramp keep-out circle in their chunk. Build ramps before content: they already are.
- [ ] **Step 4:** Rerun seeds 7 and 1234. Expected: both 15/15.
- [ ] **Step 5:** Commit with subject "Keep fixed buildings off ramps (seed 7 ramp regression)". Move C12 to Done.

### Task 0b: The v2 map check

**Files:** Modify `World/NagaraMapGenerator.cpp` (`TickCheck` for v2).

Use the stage list in `Docs/Plans/2026-11-14-map-v2-part1-ground.md`, task 7 (rewritten after task 4): `Layout`, `Reach`, `Walk`, `TileBorders`, `Fps`, `NavLag`, plus the kept stages `Camp`, `DeathLoop` and `NextLevel`.

- [ ] **Step 1:** Write the stages behind `IsWorldV2()`. Remove the `!IsWorldV2()` guard on `TickCheck` in `Tick`.
- [ ] **Step 2: Watch one fail.** Run once with `CollisionRadius = 0` and see `Walk` fail.
- [ ] **Step 3:** Run on seeds 1234 and 7 on `Lvl_ForestWorldV2`. Record each stage's numbers, including the FPS with content in (closes C3) and NavLag (closes C5).
- [ ] **Step 4:** Commit with subject "Map check covers the v2 world". Update `Docs/OpenChecks.md`.

### Task 1: Biome profile, trend, transitions, water colour and air

**Files:**
- Create: `World/NagaraBiome.h/.cpp`, `Tests/NagaraBiomeTests.cpp`
- Modify: `World/NagaraTerrain.h/.cpp`, `World/NagaraTerrainActor.cpp`, `World/NagaraMapGenerator.cpp`, `Tools/Python/phase5_terrain.py`

**Interfaces:**
- Produces:
  - `enum class ENagaraBiome : uint8 { Highland, Wetlands, Riverlands, Deepwood }`.
  - `struct FNagaraBiomeProfile`, with these fields:
    - `Trend`: an enum of `Climb`, `ClimbThenDrop`, `Flat`, `Fall`;
    - `HeightMin`, `HeightMax`, `HillAmplitude` (cm);
    - `NumRivers`, `NumLakes`, `RiverWidthMin`, `RiverWidthMax`;
    - `SiteScale` (1.0, or 0.6 for Wetlands), `MinSiteSpacing`;
    - `ForestTrees`, `OpenTrees`, `ForestPlants`, `OpenPlants` (per ha);
    - `TArray<FName> TreeRoles`, `PlantRoles`, `RockRoles` (with a PLACEHOLDER stand-in table);
    - `FLinearColor GrassTint`, `WaterColor`, `FogColor`, `SunColor`;
    - `FogDensity`, `FogFalloff`, `HorizonTreeDistance` (cm).
  - `NagaraBiome::ForLevel(int32 Level) -> ENagaraBiome`.
  - `NagaraBiome::Next(ENagaraBiome) -> TOptional<ENagaraBiome>`: none after Deepwood.
  - `NagaraBiome::Previous(int32 Level) -> TOptional<ENagaraBiome>`: none for any Highland.
  - `NagaraBiome::Profile(ENagaraBiome) -> const FNagaraBiomeProfile&`.
  - On `FNagaraTerrain`: `ENagaraBiome Biome`, `TOptional<ENagaraBiome> NextBiome`, `TOptional<ENagaraBiome> PrevBiome`, `TArray<float> BiomeBlend` (0 this biome, 1 next, -1..0 previous).
  - `NagaraTerrain::SampleBiomeBlend(const FNagaraTerrain&, FVector2D) -> float`.

- [ ] **Step 1: Failing tests.**
  - `Nagara.World.Biome.Order`: levels 1–8 give H, W, R, D, H, W, R, D. `Next(Deepwood)` is unset. `Previous(5)` is unset; `Previous(6)` is Highland.
  - `Nagara.World.Biome.Blend`: on 10 seeds, blend is 0 everywhere more than 250 m (+ warp) from the far end and reaches 1 at the far edge. Level 4 blend is 0 everywhere. No blend line runs straight for over 40 m.
  - `Nagara.World.Biome.EndsSound`: for levels 1–4, on 20 seeds each, the start and goal sites are dry, walkable, not within 15 m of a wall edge, and the goal pad stands 6–10 m above the median ground within 60 m.
  - `Nagara.World.Biome.LongerLevels`: level 5 (2040 m) still blends only over its last 250 m, and its Highland walls (Task 2) start at the same distance from the edges as in level 1.
- [ ] **Step 2:** Run them and see them fail to compile.
- [ ] **Step 3: Implement.**
  - The profile table with values from the spec's section 3.
  - `Generate` reads the profile:
    - the trend curve replaces the single climb in `LinkRegions`;
    - river and lake counts and widths;
    - site counts scaled by `SiteScale`;
    - the knoll: raise the ground under the goal pad by 6–10 m, blending over 60 m, before pads.
  - The blend field is computed from distance to the far edge (and the start edge for `PrevBiome`), warped by noise. Shared passes lerp their numbers by it.
- [ ] **Step 4: The air and the water.**
  - `phase5_terrain.py` rebuilds `M_NagaraWater` with parameters `Color`, `DeepColor`, `Opacity`, `FlowDir`, `FlowSpeed`, and creates `MI_Water_Highland`, `_Wetlands`, `_Riverlands`, `_Deepwood` with the spec's colours.
  - The generator picks the instance by biome and sets the height fog (density, falloff, colour), the sun colour and the sky light intensity from the profile. In the blend stretch these lerp by the hero's X, four times a second.
  - The horizon tree distance comes from `HorizonTreeDistance`.
- [ ] **Step 5:** Tests pass, then run `-NagaraShot` on levels 1–4 by passing `-NagaraLevel=N`. That flag is new: `UNagaraRunSubsystem` starts at that level when it is given. Look at the screenshots: fog, sun and water differ.
- [ ] **Step 6:** Commit with subject "Biome profile per level: trend, transitions, water colour and air".

### Task 2: Highland (picture 3)

**Files:** Create `World/NagaraTerrainLandforms.cpp`. Modify `World/NagaraTerrainValidate.cpp`, `World/NagaraMapGenerator.cpp` (placement), `Tests/NagaraBiomeTests.cpp`.

**Interfaces:**
- Produces:
  - `NagaraTerrain::ApplyHighland(FNagaraTerrain&, FRandomStream&)`, called from `Generate` after the shared height and before rivers.
  - `enum class ENagaraGround : uint8 { Walk, Wall, Water }`.
  - `NagaraTerrain::ClassifyGround(const FNagaraTerrain&, FVector2D) -> ENagaraGround`.
  - `NagaraTerrain::FindTrapPockets(const FNagaraTerrain&) -> int32`.

- [ ] **Step 1: Failing tests.**
  - `Nagara.World.Biome.Highland`, on 20 seeds:
    - ground within 100 m of each long edge and behind the goal reaches 60 m or more above the valley median, except a saddle at most 25 m high within ±150 m of the tree line;
    - the valley interior keeps 85% of its land walkable;
    - no water within 1 m of a wall top;
    - no wall line runs straight for over 40 m.
  - `Nagara.World.Biome.Traps`: Highland on 20 seeds has zero trap pockets. A planted 20 x 20 m pocket ringed by walls is found.
  - `Nagara.World.Terrain.Validator` is updated: walls do not count as lost land; a site within 15 m of a wall top fails as "site N by a wall".
- [ ] **Step 2:** Run and see them fail.
- [ ] **Step 3: Implement.**
  - Ridged noise mountains rise from 80–150 m inside the edges.
  - The saddle; 2–4 plateaus with ramped sides; spurs and outcrops.
  - Streams: 1–2 narrow ones, no lakes (profile).
  - The validator's wall class and trap search: a flood fill over walkable components, any component under 900 m² not touching the main one is a trap.
  - The unseen border wall stays only where the mountains do not already wall the edge.
- [ ] **Step 4: Placement.**
  - Highland roles: pine clumps of 5–12 trees, with stand-ins `island_tree_02` and `tree_small_02` scaled narrow (x0.55) and tall (x1.4), tinted dark green, marked PLACEHOLDER pine. None above 70% of mountain height. Density falls with height.
  - Rocks and outcrops on slopes.
  - Golden grass tint.
- [ ] **Step 5:** Run the tests, the map check on seed 1234 (level 1), and screenshots: a meadow looking toward the mountains and the Great Tree (picture 3 viewpoint), and a plateau. Put picture 3 and the screenshot side by side for the owner.
- [ ] **Step 6:** Commit with subject "Highland: mountain walls, valley, plateaus, streams".

### Task 3: Wetlands (picture 5)

**Interfaces:** Produces `NagaraTerrain::ApplyWetlands(FNagaraTerrain&, FRandomStream&)`, plus `FNagaraTerrain::WaterTable` (cm) for that level.

- [ ] **Step 1: Failing tests.**
  - `Nagara.World.Biome.Wetlands`, on 20 seeds:
    - 30–50% of land samples are wet;
    - over 80% of the wet area is wadeable (20–60 cm);
    - 4–8 islands of at least 40 m across;
    - every site is dry;
    - the start can reach every site on foot through wadeable water;
    - site count about 60% of standard (±10%).
  - `Nagara.World.Biome.Seam`: level 1's last 250 m, sampled, has no wall within 30 m of a wet sample, so the walls fade before the water starts.
- [ ] **Step 2:** Run and see them fail.
- [ ] **Step 3: Implement.**
  - A flat water table with ±1.5 m noise ground.
  - Raised islands; deep channels that never close a route (checked with the walking grid as they are cut).
  - Dark water instance.
  - Ground mist: fog falloff high, density from the profile, keeping 40 m of visibility.
  - Sites on dry ground only.
- [ ] **Step 4: Placement.**
  - Big-root trees: `island_tree_*` at 1.5–2x on `root_cluster_01`, in and beside water.
  - Dead and twisted trees; ferns and shrubs on banks.
  - Reeds and lily pads listed as missing.
- [ ] **Step 5:** Tests, map check (level 2), screenshots: a swamp bank looking over pools toward big-root trees (picture 5 viewpoint).
- [ ] **Step 6:** Commit with subject "Wetlands: water table, pools, islands, mist".

### Task 4: Riverlands (picture 4)

**Interfaces:**
- Produces `NagaraTerrain::ApplyRiverlands(FNagaraTerrain&, FRandomStream&)`.
- `struct FNagaraWaterfall { FVector2D A, B; float TopZ, BottomZ; }`, with `TArray<FNagaraWaterfall> Waterfalls` on `FNagaraTerrain`.
- `ANagaraTerrain::BuildWaterfalls()`.

- [ ] **Step 1: Failing tests.**
  - `Nagara.World.Biome.Riverlands`, on 20 seeds:
    - 4–6 lakes along X, each surface 3–8 m below the previous;
    - each step has 1–3 waterfalls with top above bottom;
    - every lake has a walkable way round;
    - sites reachable;
    - no lake edge straight over 50 m.
- [ ] **Step 2:** Run and see them fail.
- [ ] **Step 3: Implement.**
  - Valley along X; lake basins stepped with lips (cliff bands 3–8 m); flood-filled lakes per step.
  - Inflow and outflow rivers.
  - Valley sides at 25–40° with a few pale cliffs (rock layer).
  - Waterfall records; turquoise water instance.
- [ ] **Step 4: Waterfall strips** in `ANagaraTerrain`: a dynamic mesh per waterfall, the water instance with a downward pan, no collision.
- [ ] **Step 5:** Tests, map check (level 3), screenshot from a slope above a lip looking down the chain (picture 4 viewpoint).
- [ ] **Step 6:** Commit with subject "Riverlands: stepped lakes and waterfalls".

### Task 5: Deepwood and trails (pictures 1 and 2)

**Interfaces:**
- Produces `NagaraTerrain::ApplyDeepwood(FNagaraTerrain&, FRandomStream&)`.
- `NagaraTerrain::BuildTrails(FNagaraTerrain&)`, with `TArray<TArray<FVector2D>> Trails` on `FNagaraTerrain`.
- Trails mark `DirtMask` through the actor.

- [ ] **Step 1: Failing tests.**
  - `Nagara.World.Biome.Deepwood`, on 20 seeds:
    - a gorge 15–35 m deep and 25–60 m wide at the floor along most of the level;
    - a wadeable stream on its floor;
    - 3–6 walkable exits;
    - 2–4 waterfalls on its walls;
    - no trap pockets.
  - `Nagara.World.Biome.Trails`, for all four biomes:
    - every site on a trail's network within 40 m;
    - trails never cross a wall;
    - trails cross water only where it is 60 cm deep or less.
- [ ] **Step 2:** Run and see them fail.
- [ ] **Step 3: Implement.**
  - The gorge course, chosen like a river; carve walls; side ramps; stream; waterfalls.
  - Densest forest above it.
  - Trails: A* with slope cost, Chaikin smoothing, flattening across 2–3 m, kept clear of trees.
- [ ] **Step 4: Placement.**
  - Tallest trees, close.
  - Leafy floor tint, blue-grey gorge fog.
  - Moss and autumn leaves listed as missing.
- [ ] **Step 5:** Tests, map check (level 4), screenshots: the gorge floor looking along the stream (picture 1 viewpoint) and a forest trail (picture 2 viewpoint).
- [ ] **Step 6:** Commit with subject "Deepwood: gorge, waterfalls and trails".

### Task 6: Seed pool and the full map check

**Files:** Create `Editor/NagaraMapSeedsCommandlet.h/.cpp` and `Config/NagaraMapSeeds.txt`. Modify `World/NagaraRunSubsystem.cpp` and `Nagara.Build.cs` (`UnrealEd` for editor builds only).

- [ ] **Step 1:** Write the commandlet `-run=NagaraMapSeeds -Count=100 -Start=1`.
  - A seed passes if `Validate(Generate(seed, L))` is empty for L = 1..8.
  - It writes `seed,score` lines and one 450 x 300 preview per biome per seed (level 1–4 worlds) to `Saved/MapPreviews/`.
- [ ] **Step 2:** The run subsystem picks pooled seeds when v2 is on; `-NagaraSeed=N` still wins.
- [ ] **Step 3:** Add `Nagara.World.Biome.PoolValid`: the first 3 pooled seeds are embedded as constants, and the test checks they validate on levels 1–8.
- [ ] **Step 4:** Run the commandlet. Check the file has 100 lines and look at 8 previews.
- [ ] **Step 5: Full verification:**
  - build; all `Nagara` tests;
  - Blueprint compile;
  - the v2 map check on 3 pooled seeds across levels 1–4;
  - the old map check (seeds 1234 and 7);
  - the run, route and combat checks.
- [ ] **Step 6:** Commit with subject "Seed pool across the four-biome journey". Update `Docs/OpenChecks.md` and the CHANGELOG.

---

## Self-review notes
- Every spec section has a task:
  - profile and transitions: Task 1;
  - landforms: Tasks 2–5;
  - cliffs and walkability: Task 2;
  - water and waterfalls: Tasks 1 and 4;
  - trails: Task 5;
  - placement: Tasks 2–5;
  - atmosphere: Task 1;
  - seeds and checks: Tasks 0b and 6;
  - the owed work: Tasks 0a and 0b.
- `ENagaraGround`, `ClassifyGround` and `FindTrapPockets` are defined in Task 2 and used by Tasks 3–5.
- `Waterfalls` is defined in Task 4 and reused by Task 5.
