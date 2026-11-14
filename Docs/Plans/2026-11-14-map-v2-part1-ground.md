# Map v2 part 1: ground and layout. Implementation plan

> **For agentic workers:** REQUIRED SUB-SKILL: Use superpowers:subagent-driven-development (recommended) or superpowers:executing-plans to implement this plan task by task. Steps use checkbox (`- [ ]`) syntax for tracking.

**Goal:** Replace the square chunk ground of `Lvl_ForestWorld` with one continuous generated landscape. It has organic regions, smooth hills, natural rivers and lakes, and streamed mesh tiles, and today's content sits on flat pads inside it.

**Architecture:**
- A new pure-data module, `NagaraTerrain` (namespace of free functions, no actors), turns a seed into regions, a height field, water and point-of-interest sites. A new validator scores the result.
- A new actor, `ANagaraTerrain`, cuts the height field into `UDynamicMeshComponent` tiles and streams their detail and collision around the hero.
- `ANagaraMapGenerator` gets a switch, `bWorldV2`. When it is on, the generator takes its sites from `NagaraTerrain` instead of the chunk grid and keeps building content as today. When it is off, the old level is untouched, so the old tests and checks stay green until v2 passes its own.

**Tech stack:** UE 5.8 C++. Engine runtime modules `GeometryCore` and `GeometryFramework`, under `Engine/Source/Runtime`, so this is not a plugin change. `ImageWrapper` for the preview PNGs. Python editor scripts for the ground material.

**Spec:** `Docs/Design/2026-11-14-map-generation-v2-design.md` (approved 2026-11-14). Read it before starting.

## Global constraints

- Level 1 is **1.2 km × 1.8 km** (X 1800 m start to goal, Y 1200 m). It holds about 24 regions averaging 300 m across. Later levels add 60 m of length each.
- Height samples every **2 m**: 901 × 601 = 541,501 samples. Generation must stay **under about 3 s**.
- Walkable means slope **under about 35°**. Water **under about 60 cm** deep is waded at `WadeSpeedScale`. Deeper water is blocked until part 3.
- Tiles are **100 m**, with shared edge vertices and no seams. Distant tiles always draw, so the horizon is continuous.
- No visible straight, square or grid-aligned shape: ground steps, water edges, cliff lines, tree rows.
- Same seed and level always give the same world. No `FMath::Rand` and no time-based values in `NagaraTerrain`: use `FRandomStream` seeded from the seed.
- Frame rate **60 or more** at 720p on this PC, and no frame **over 50 ms** while crossing tile borders.
- Do not edit `Variant_*` files. Tunable numbers are `UPROPERTY(EditAnywhere)` or fields of `FNagaraTerrainSpec`, each with a unit comment.
- Commit after every task, with a short imperative subject and a body saying what changed and what was verified. End with `Co-Authored-By: Claude Opus 5.5 <noreply@anthropic.com>`. Add a CHANGELOG entry per task.
- Commands: `Nagara/Tools/build_and_test.ps1 -Tests Nagara.World.Terrain` and `Nagara/Tools/run_game.ps1 ...`, run from PowerShell, never Git Bash.

## Review focus

1. **A seed whose goal sits in a basin or under a lake.** Expect: the goal is moved to high dry ground, or the seed is rejected by the validator, never placed under water. Test: `Nagara.World.Terrain.SitesDry` (Task 3).
2. **A river that cuts the map in two with no ford.** Expect: every river has at least two crossings (a ford or a narrow point) per 400 m of length, so no region is cut off. Test: `Nagara.World.Terrain.RiverCrossings` (Task 2).
3. **The hero standing exactly on a tile border, or sprinting across corners where four tiles meet.** Expect: no seam, no fall, no hitch over 50 ms. Check stage `TileBorders` (Task 7).
4. **A later level (level 3, 1920 m long).** Expect: generation stays under 3 s and still validates. Test: `Nagara.World.Terrain.Timing` runs levels 1 and 3 (Task 1).
5. **The death loop and the next level reloading a v2 world.** Expect: the second build gives the same world for the same seed, and no tile or collision is left over from the last one. Check stages `DeathLoop` and `NextLevel`, kept from today's check (Task 7).

---

## File structure

| File | Responsibility |
|---|---|
| `World/NagaraTerrain.h/.cpp` (new) | `FNagaraTerrainSpec`, `FNagaraTerrain`: regions, height field, water, sites, pads; `NagaraTerrain::Generate`, `SampleHeight`, `SampleWater`, `SlopeAt`. Pure data |
| `World/NagaraTerrainValidate.cpp` (new) | `NagaraTerrain::Validate` (hard fails), `Score`, `Walkability` grid and route counting. Pure data |
| `World/NagaraTerrainActor.h/.cpp` (new) | `ANagaraTerrain`: dynamic mesh tiles, level of detail, collision near the hero, water surface meshes, deep-water blockers |
| `World/NagaraMapGenerator.h/.cpp` (modify) | `bWorldV2` switch, the site adapter, v2 tree scatter, wading by depth, a v2 check path |
| `Combat/NagaraHUD.cpp` (modify) | Draws regions and sites when the generator is in v2 mode |
| `World/NagaraRunSubsystem.cpp` (modify) | Picks seeds from `Config/NagaraMapSeeds.txt` when v2 is on |
| `Editor/NagaraMapSeedsCommandlet.h/.cpp` (new, `WITH_EDITOR`) | Runs seeds until 100 pass; writes the list and the preview PNGs |
| `Tests/NagaraTerrainTests.cpp` (new) | Unit tests `Nagara.World.Terrain.*` |
| `Tools/Python/phase5_terrain.py` (new) | `M_NagaraGround` material (vertex-colour blend of grass, dirt, rock, mud); sets `bWorldV2` and the materials on the map's generator and terrain actor |
| `Nagara.Build.cs` (modify) | Adds `GeometryCore`, `GeometryFramework`, `ImageWrapper`; adds `UnrealEd` for the editor build only |

## The site adapter (how today's content moves over)

All of today's content code works in **chunk indices** (`Runtime[Index]`, `KeepOut` per chunk, `ChunkCenter(Layout.Cell(Index))`) and assumes a flat 30 m square around `C`. v2 keeps that contract:

- Each v2 **site** is a point of interest: a pad flattened to the terrain, radius 17 m, blended into the surrounding slope over 12 m. Its 30 m content square fits on it.
- In v2 mode the generator fills `Layout` as a **one-row layout**: `Length = Sites.Num()`, `Width = 1`, `Chunks[i]` copied from `Sites[i].Chunk`. `Start` is `(StartSite, 0)` and `Goal` is `(GoalSite, 0)`.
- `ChunkCenter(Cell)` returns `SiteCenter(Cell.X)` (the pad centre on its height). `WorldToCell` returns the nearest site.
- `BuildGround`, `BuildEdges` and `BuildBorder` are skipped. `bOnPath` is false for every site, so the path code that reads edges never runs. Trails come in part 2.
- Content that reads neighbours through `GetEdge` is only the path code (checked: `BuildContent` lines 847–870). Grep for `GetEdge` and `DirOffset` in `BuildContent` before starting Task 5, and confirm nothing else does.
- Streaming: `ActiveRadius` is in chunks today. In v2 a site is active when the hero is within `SiteActiveDistance` (new property, default 9000 cm).

---

### Task 1: Regions and the height field

**Files:**
- Create: `World/NagaraTerrain.h`, `World/NagaraTerrain.cpp`, `Tests/NagaraTerrainTests.cpp`
- Modify: `Nagara.Build.cs` (add `GeometryCore`, `GeometryFramework`, `ImageWrapper` to the private dependencies)

**Interfaces:**
- Produces:
  - `struct FNagaraTerrainSpec { float SizeX = 180000.f; float SizeY = 120000.f; float LengthPerLevel = 6000.f; float CellSize = 200.f; int32 NumRegions = 24; float MinRegionSpacing = 22000.f; float BorderWarp = 6000.f; float HillAmplitude = 900.f; float RegionHeightMin = 0.f; float RegionHeightMax = 1600.f; float MaxWalkSlopeDeg = 35.f; }` (all cm, with unit comments).
  - `struct FNagaraRegion { FVector2D Seed; ENagaraChunkType Type; float BaseHeight; uint8 Difficulty; int32 Distance; }`
  - `struct FNagaraTerrain { int32 Seed, Level; FNagaraTerrainSpec Spec; int32 NumX, NumY; TArray<float> Height; TArray<uint8> RegionId; TArray<FNagaraRegion> Regions; int32 StartRegion, GoalRegion; /* water and sites added in Tasks 2-3 */ }`
  - `namespace NagaraTerrain { NAGARA_API FNagaraTerrain Generate(int32 Seed, int32 Level = 1, const FNagaraTerrainSpec& Spec = {}); NAGARA_API float SampleHeight(const FNagaraTerrain&, FVector2D Local); NAGARA_API float SlopeDegAt(const FNagaraTerrain&, FVector2D Local); NAGARA_API int32 RegionAt(const FNagaraTerrain&, FVector2D Local); }`
  - Local space: X 0..SizeX from start to goal, Y −SizeY/2..+SizeY/2. Heights are cm above the generator actor.

- [ ] **Step 1: Write the failing tests** in `Tests/NagaraTerrainTests.cpp`:
  - `FNagaraTerrainDeterminismTest` / `Nagara.World.Terrain.Determinism`: `Generate(1234)` twice gives identical `Height` and `RegionId` arrays; `Generate(1235)` differs in more than 10% of `RegionId`.
  - `FNagaraTerrainBordersTest` / `Nagara.World.Terrain.Borders`: for 10 seeds, walk every border between two regions. No straight run longer than 40 m, meaning no 21 consecutive border samples on one row or column. Each map has between 18 and 30 regions.
  - `FNagaraTerrainSlopeTest` / `Nagara.World.Terrain.Slope`: for 10 seeds, at least 85% of land samples have `SlopeDegAt` under 35°.
  - `FNagaraTerrainTimingTest` / `Nagara.World.Terrain.Timing`: `Generate(seed, 1)` and `Generate(seed, 3)` each take under 3000 ms, measured with `FPlatformTime::Seconds`. The message prints the time.
  - Start region centre X under 15% of `SizeX`; goal region centre X over 85%; goal `BaseHeight` is the highest of all regions.

- [ ] **Step 2: Run them to verify they fail.** Run `build_and_test.ps1 -Tests Nagara.World.Terrain`. Expected: compile error, because `NagaraTerrain.h` does not exist yet.

- [ ] **Step 3: Implement `Generate`.** Builder's choices within these rules:
  - **Region seeds:** dart throwing with `MinRegionSpacing`. Pin the start seed near X = 5% and the goal near X = 95%, both at Y ≈ 0.
  - **Region of each sample:** the nearest seed to the sample position after domain warping. Warp with two octaves of `FMath::PerlinNoise2D` at amplitude `BorderWarp`.
  - **Type and difficulty:** `Distance` is the steps from the start region over the region adjacency graph. `Difficulty = clamp(1 + round(4 * Distance / MaxDistance) + Level - 1, 1, 8)`, the same as the old layout. Types: Start, Goal, and for the others a mix of Forest (about half), Clearing, Ruin, Camp, TrapGround. Elite goes on the region before the goal.
  - **`BaseHeight`:** rises with distance from the start, with random spread, from `RegionHeightMin` to `RegionHeightMax`. The goal is highest.
  - **Height:** the region heights blended across borders, using inverse-distance weights over the 3 nearest warped seeds with a smooth falloff. Add `HillAmplitude` multi-octave Perlin on top. No terracing.

- [ ] **Step 4: Run the tests to verify they pass.** Expected: `tests passed: N of N` with every `Nagara.World.Terrain.*` test listed. The Timing message shows under 3000 ms for levels 1 and 3. If not, profile before moving on.

- [ ] **Step 5: Commit** with subject "Add v2 terrain: regions and height field".

### Task 2: Rivers, lakes and water depth

**Files:** Modify `World/NagaraTerrain.h/.cpp` and `Tests/NagaraTerrainTests.cpp`.

**Interfaces:**
- Produces, on `FNagaraTerrain`:
  - `TArray<float> WaterSurface`: per sample; `-BIG_NUMBER` where there is no water.
  - `TArray<FNagaraWaterBody> Water`, where `struct FNagaraWaterBody { bool bLake; TArray<FVector2D> Course; float Width; }`.
  - `TArray<FVector2D> Crossings`: ford and narrow points, for the bridge in part 2.
- Produces: `NagaraTerrain::SampleWaterDepth(const FNagaraTerrain&, FVector2D Local) -> float`, which returns 0 where dry.
- Spec fields: `int32 NumRivers = 2; float RiverWidthMin = 900.f, RiverWidthMax = 2200.f; float RiverDepth = 220.f; float WadeDepth = 60.f; int32 NumLakes = 2; float LakeRadiusMin = 4000.f, LakeRadiusMax = 9000.f; float CrossingEvery = 40000.f;`

- [ ] **Step 1: Write the failing tests.**
  - `Nagara.World.Terrain.WaterSmooth`: for 10 seeds, the depth between neighbouring samples never changes by more than 80 cm (a bed slope of about 22°). No water edge runs along one row or column for over 50 m.
  - *Changed while building:* the first numbers, 40 cm and 40 m, could not be met. A smooth bed 2 m deep in a 9 m river is steeper than 40 cm per sample. Any bend of radius over about 100 m runs 40 m along one row at its apex.
  - `Nagara.World.Terrain.RiverCrossings`: every river has a crossing (a stretch of 6 m or more at depth ≤ `WadeDepth`) at least every `CrossingEvery`. A flood fill over dry and wadeable samples reaches more than 95% of land samples from the start.
  - `Nagara.World.Terrain.WaterFlowsDown`: along each river course, the surface height never rises by more than 10 cm going downstream.

- [ ] **Step 2: Run to verify they fail.** Expected: compile error on `SampleWaterDepth`.

- [ ] **Step 3: Implement.**
  - **Rivers:** start each at a high border point. Step 4 m at a time toward the lowest neighbour, with a little noise on the heading, until the river reaches the map edge or a lake. Smooth the course with Chaikin, 3 passes.
  - **Carving:** lower the ground along the course with a smooth cross-section, wider on the outside of bends. The surface is the carved bank height minus 40 cm.
  - **Fords:** raise the bed to 40 cm below the surface over 8 to 14 m of length, at least every `CrossingEvery`, choosing the narrowest stretches.
  - **Lakes:** fill the lowest basins of low regions to a surface level, with banks blended.
  - **Start and goal:** never get water within 60 m.

- [ ] **Step 4: Run to verify they pass.**

- [ ] **Step 5: Commit** with subject "Add v2 terrain: rivers, lakes and fords".

### Task 3: Sites, pads and the validator

**Files:** Modify `World/NagaraTerrain.h/.cpp`. Create `World/NagaraTerrainValidate.cpp`. Modify `Tests/NagaraTerrainTests.cpp`.

**Interfaces:**
- Produces:
  - `struct FNagaraSite { FVector2D Local; float Height; FNagaraChunk Chunk; int32 Region; }`, reusing today's `FNagaraChunk` for type, difficulty, variant and distance.
  - `TArray<FNagaraSite> Sites; int32 StartSite, GoalSite;` on `FNagaraTerrain`.
  - `NagaraTerrain::Validate(const FNagaraTerrain&) -> FString` (empty when sound).
  - `NagaraTerrain::Score(const FNagaraTerrain&) -> float`.
  - `NagaraTerrain::CountSeparateRoutes(const FNagaraTerrain&, int32 MaxRoutes = 2) -> int32`.
- Spec fields: `int32 NumSites = 130; float MinSiteSpacing = 6000.f; float PadRadius = 1700.f; float PadBlend = 1200.f; float SiteMaxSlopeDeg = 20.f;`

- [ ] **Step 1: Write the failing tests.**
  - `Nagara.World.Terrain.SitesDry`: for 20 seeds, no site has water within `PadRadius + 300`, and every pad is flat (height spread across the pad under 30 cm).
  - `Nagara.World.Terrain.SiteMix`: for 20 seeds, there is exactly one Start and one Goal. There are at least 3 Elite, 3 Secret, 3 Puzzle, 30 Camp, 20 TrapGround, 10 Cache, 25 Ruin and 30 Clearing sites, roughly today's counts (old level: camps 8%, traps 6%, caches 3%, ruins 9%, clearings 12% of about 560 walkable chunks). An Elite site lies within 150 m of the goal.
  - `Nagara.World.Terrain.Validator`: `Validate(Generate(s))` is empty for at least 80 of seeds 1..100. A terrain with one site moved into a lake fails with "under water". A terrain with a ridge of 60° slope samples cutting the map from Y-min to Y-max fails with "fewer than two routes".
  - `Nagara.World.Terrain.Pads`: no two pads overlap. Pads do not straddle a 35°+ slope.

- [ ] **Step 2: Run to verify they fail.**

- [ ] **Step 3: Implement.**
  - **Sites:** dart throwing on dry, low-slope land with `MinSiteSpacing`. Each site takes its type from its region type and the counts above. Hand out the rarer types first, by difficulty band, the same way the old `Take()` does (`NagaraMapLayout.cpp:373-405`).
  - **Pads:** flatten each pad to the median height under it, then blend over `PadBlend` with smoothstep. Apply pads after water and re-check the water distance.
  - **Walkability grid** (4 m, in Validate): a cell is walkable when its slope is under `MaxWalkSlopeDeg` and its depth is ≤ `WadeDepth`.
  - **Hard fails, in this order, with these exact messages:**
    1. "site N unreachable"
    2. "fewer than two routes"
    3. "unwalkable land X%" (when over 5%)
    4. "site N under water"
    5. "site N on a slope"
  - Overlap checks belong to part 2's occupancy map. Here, only pad-to-pad overlap is checked: "pads N and M overlap".
  - **Separate routes:** the old unit-capacity max flow, run over the walkability grid at 16 m.
  - **`Score`:** route length, variety of region types, spacing of fights, and the open share, each normalised to 0..1 and averaged.

- [ ] **Step 4: Run to verify they pass.**

- [ ] **Step 5: Commit** with subject "Add v2 sites, pads and terrain validator".

*Changed while building:*
- Site counts are per kind in the spec (167 sites in all) instead of one `NumSites`.
- Spacing is 55 m.
- A pad may sit where the ground rises at most 3.5 m across the pad and its blend (`PadMaxRise`), instead of a 20° slope limit. The slope rule rejected too much of the gently bumpy land.
- The validator checks the sites first (overlap, under water, slope), then reachability, routes and walkable share, so each failure gives its clearest message.
- A "separate route" must stay 20 m clear of the first, away from the start and goal.

### Task 4: Mesh tiles, the ground material, and walking on them (the main risk: do it before content)

**Files:** Create `World/NagaraTerrainActor.h/.cpp` and `Tools/Python/phase5_terrain.py`. Create the map `Content/Maps/Test/Lvl_TerrainTest` from the script, with a sun, sky, a `ANagaraTerrain`, a player start and a dynamic navmesh with invokers.

**Interfaces:**
- Consumes: `FNagaraTerrain`, `SampleHeight`, `SampleWaterDepth` (Tasks 1–3).
- Produces: `ANagaraTerrain` with:
  - `void Build(const FNagaraTerrain& Terrain)`
  - `void UpdateAround(const FVector& HeroLocation)`
  - `float GroundZAt(const FVector2D& World) const`
  - `float WaterDepthAt(const FVector2D& World) const`
  - `UPROPERTIES`: `GroundMat`, `WaterMat`, `float TileSize = 10000.f`, `float CollisionRadius = 15000.f` (tiles with collision around the hero), `float HighDetailRadius = 25000.f`, and `int32 FarStep = 4` (sample step for far tiles: 8 m).
- Vertex colour carries the blend for `M_NagaraGround`: R = rock (slope), G = dirt (pads, banks), B = wet (near water), A = height 0..1.

- [ ] **Step 1: Build the tiles.**
  - One `UDynamicMeshComponent` per 100 m tile, with vertices on the 2 m grid. Edge vertices are shared exactly, because heights are sampled from the same grid.
  - Normals come from the height field, not per tile, so lighting has no seam.
  - Two meshes per tile: full detail (2 m) and far (8 m). The far mesh has a skirt hanging 3 m down at the tile edge, which hides cracks against a full-detail neighbour.
  - Collision: complex as simple, `bUseAsyncCooking = true`, `SetDeferredCollisionUpdatesEnabled(true)`. Collision is enabled only on tiles within `CollisionRadius`, and `UpdateCollision` is called when a tile enters it. Tiles far out keep collision off.
  - `bCanEverAffectNavigation` is on only for tiles with collision.

- [ ] **Step 2: Build the water.**
  - One dynamic mesh per water body. Triangles exist only where depth > 0, so the edge follows the bank. Use `WaterMat` and no collision.
  - Deep water (depth > `WadeDepth + 60`) gets a collision-only prism: its outline sits at the surface and rises 4 m, with walls and a top. It blocks the hero and the navmesh until part 3.

- [ ] **Step 3: Write `phase5_terrain.py`.**
  - It creates `M_NagaraGround`, which blends the existing forest ground, path, rock and mud textures (`/Game/World/Materials`) by the vertex colour, with world-space tiling and macro variation noise so no tiling pattern shows.
  - It builds `Lvl_TerrainTest`.
  - Run it through `run_game.ps1 -Script`, then rebake the navmesh with `-Nav /Game/Maps/Test/Lvl_TerrainTest -Dynamic`.

- [ ] **Step 4: Verify in the running game** (`run_game.ps1`, the test map, `-NagaraTerrainCheck`, a new small check inside `ANagaraTerrain`). The check passes when:
  - the hero spawns on the ground at the start site;
  - it walks 300 m along a straight line over hills and stays on the ground the whole way (no fall below `GroundZAt − 50`);
  - every frame is under 50 ms while crossing four tile borders and while collision cooks, and the worst frame is printed;
  - a navmesh path is found from the start to a site 200 m away;
  - the frame rate is 60 or more at 720p;
  - two screenshots from the hero's view, one at a hill and one at a riverbank, show no seams, squares or straight water edges.
  - **If collision cooking hitches over 50 ms, stop and report.** The design's fallback is to cook all collision behind the loading screen. Choose it with the owner.

- [ ] **Step 5: Commit** with subject "Add v2 terrain tiles, water and ground material", including the screenshots in `Docs/Phase5/MapV2/`.

### Task 5: The open level on v2 ground

**Files:** Modify `World/NagaraMapGenerator.h/.cpp` and `Tools/Python/phase5_world_map.py` (sets `bWorldV2` and spawns the `ANagaraTerrain` actor), `phase5_terrain.py`.

**Interfaces:**
- Consumes: `NagaraTerrain::Generate`, `FNagaraSite`, `ANagaraTerrain::Build/UpdateAround/GroundZAt/WaterDepthAt`.
- Produces, on the generator:
  - `UPROPERTY bool bWorldV2 = false`
  - `UPROPERTY TObjectPtr<ANagaraTerrain> Terrain`
  - `UPROPERTY float SiteActiveDistance = 9000.f`
  - `UPROPERTY int32 TreesPerHectare = 70`
  - `const FNagaraTerrain& GetTerrain() const`
  - `bool IsWorldV2() const`

- [ ] **Step 1: Branch `BeginPlay`.**
  - When v2 is on: `Terrain->Build(NagaraTerrain::Generate(Seed, Level))`, then fill `Layout` as the one-row site list (see "The site adapter").
  - Then `BuildContent` for each site, a v2 tree and rock scatter over the land, and `BuildUndergrowth` and `BuildHorizon`. Skip `BuildGround`, `BuildEdges` and `BuildBorder`.
  - Wrap the level in an unseen wall following the map outline, set back 40 m behind a band of dense trees and rising ground, so the edge reads as forest, not a wall.

- [ ] **Step 2: v2 tree scatter.** Use Poisson discs at about `TreesPerHectare`. Trees go only on slopes under 30°, out of water, and out of pads plus 4 m. They snap to `GroundZAt`. Forest regions are dense; clearings are sparse; density blends across region borders over 40 m. This is the simple version; the occupancy map is part 2.

- [ ] **Step 3: Streaming and wading.**
  - A site is active when the hero is within `SiteActiveDistance`.
  - Every 0.25 s, call `Terrain->UpdateAround(hero)`.
  - `EnvironmentSpeedScale = WaterDepthAt(hero) > 10 ? WadeSpeedScale : 1`.

- [ ] **Step 4:** Run `phase5_world_map.py` and `phase5_terrain.py`, rebake the navmesh, then run `-NagaraShot` with v2 on. Look at the start, highland, goal and each kind of site. Confirm that content sits on pads, nothing floats, and no squares show.

- [ ] **Step 5: Commit** with subject "Open level on v2 ground: content on region pads".

### Task 6: The HUD map draws regions

**Files:** Modify `Combat/NagaraHUD.cpp` (the open-map drawing near lines 488–540).

- [ ] **Step 1:** When `Map->IsWorldV2()`, draw the terrain's `RegionId` grid downsampled to 16 m as coloured cells. Shade them by height, colour water blue, and mark sites with today's type colours (`IsCampCleared`, `IsRevealed` per site index). A region is revealed when the hero has been within 60 m of any of its samples. Keep the old drawing for v2 off.
- [ ] **Step 2:** Verify with an in-game HUD screenshot that the map shows irregular regions, rivers and the hero marker in the right place.
- [ ] **Step 3: Commit** with subject "HUD map draws v2 regions".

### Task 7: The map check on v2

**Files:** Modify `World/NagaraMapGenerator.cpp`, `TickCheck`.

- [ ] **Step 1:** Keep stages 0 (navmesh settle, `DeathLoop`, `NextLevel`), the camp fight, the death and the level advance. They work on sites through the adapter. Replace the chunk-specific parts with these stages:
  - `Layout`: `NagaraTerrain::Validate` is empty, and the build takes under 3000 ms.
  - `Reach`: reachability across the whole map comes from `NagaraTerrain::FindWalkPath` over the walking grid.
    - For 40 random sites, the hero is teleported near the site and the navigation box is given time to build. A local navmesh path then has to reach the pad from 30 m away.
    - Secret and Puzzle sites are skipped: their walls close them by design.
    - *Changed after task 4:* navigation now exists only in a 240 m box around the hero, so navmesh paths of 1.8 km cannot exist.
  - `NavLag`: the time from each box move until navigation stops building. Everything that moves on the navmesh (`SiteActiveDistance`, wake and leash distances) must stay inside the box's guaranteed cover, which is half its size minus its step: 60 m ahead of the hero.
  - `Walk`: the hero is moved along the start-to-goal navmesh path in 50 m hops. At each hop it must stand on ground within 1 m of `GroundZAt`.
  - `TileBorders`: the hero sprints over 4 tile borders and one four-tile corner. The worst frame time must be under 50 ms, and it is printed.
  - `Fps`: 60 or more at the start, middle and goal, averaged over 3 s each.
- [ ] **Step 2: Watch it fail first.** Temporarily set `CollisionRadius = 0` and see `Walk` fail. Then put it back.
- [ ] **Step 3:** Run the check on seeds 1234 and 7. It must pass on both. Report each stage's numbers.
- [ ] **Step 4: Commit** with subject "Map check covers the v2 world".

### Task 8: The pool of 100 checked seeds

**Files:**
- Create: `Editor/NagaraMapSeedsCommandlet.h/.cpp` (inside `#if WITH_EDITOR`; add `UnrealEd` to the dependencies only when `Target.bBuildEditor`) and `Config/NagaraMapSeeds.txt`
- Modify: `World/NagaraRunSubsystem.cpp`

**Interfaces:**
- Produces:
  - The command `UnrealEditor-Cmd.exe Nagara.uproject -run=NagaraMapSeeds -Count=100 -Start=1 -unattended -nullrhi`.
  - The file format: one line per seed, `seed,score`, with `#` comments.
  - `NagaraRun::LoadSeedPool() -> TArray<int32>`, reading from `FPaths::ProjectConfigDir()`.

- [ ] **Step 1:** The commandlet runs `Generate` and `Validate` on seeds from `-Start` upward until `-Count` pass. It writes the passing seeds sorted by score, and writes a 450 × 300 PNG per seed to `Saved/MapPreviews/<seed>.png`, showing the height shade, region borders, water, sites and the start and goal. It logs `NAGARA_SEEDS tried T, passed P`.
- [ ] **Step 2:** In `BeginRun` and `NextSeed`, when v2 is on and the pool is not empty, pick the next seed from the pool instead of `NagaraRun::NextSeed`. `-NagaraSeed=N` still wins.
- [ ] **Step 3:** Run the commandlet. Check that the file has 100 lines and look at 6 previews. Add `Nagara.World.Terrain.PoolValid` (it embeds the first 5 seeds of the file as constants, so the test does not need the filesystem, and checks that they validate).
- [ ] **Step 4:** Run the full verification: build, all `Nagara` tests, Blueprint compile, the map check on 3 pool seeds, and the run, combat and route checks, which should be unaffected.
- [ ] **Step 5: Commit** with subject "Add the pool of 100 checked v2 seeds and their previews". Update the CHANGELOG with what was verified and what was not.

---

## Not in part 1 (comes in part 2 or 3)

- The occupancy map and clipping checks: trees against buildings, buildings on slopes.
- Trails.
- Placing the bridge at `Crossings`.
- Cliff meshes on steep faces.
- Swimming.
