# Map pieces, part 1: hills, erosion and the world's outline (implementation plan)

> **For agentic workers:** REQUIRED SUB-SKILL: Use superpowers:subagent-driven-development (recommended) or superpowers:executing-plans to implement this plan task-by-task. Steps use checkbox (`- [ ]`) syntax for tracking.

**Goal:** Close the Wetlands step, then give every level real triangle-shaped hills, rain-carved ground and an irregular natural edge in place of the rectangle. These are build steps 0 and 1 of the design. Pieces, the ground material and waterfalls get their own plans after the owner has seen this step.

**Architecture:** Everything is pure functions on `FNagaraTerrain` in new focused files (`NagaraTerrainShape.cpp`, `NagaraTerrainHills.cpp`, `NagaraTerrainErosion.cpp`), called from `NagaraTerrain::Generate` in the design's order. The actor side (`ANagaraMapGenerator`, `ANagaraHUD`) only reads the new outline data.

**Tech Stack:** Unreal Engine 5.8 C++, the Automation test framework, PowerShell tools in `Nagara/Tools/`.

**Spec:** `Docs/Design/2026-11-14-handmade-pieces-map-design.md` (sections 3.4, 4, 5, 9, and "Answered after the builder check"). It builds on `2026-11-14-biome-map-generation-design.md`.

## Global Constraints
- Deterministic from seed and level; every new random stream is derived from `Seed` and `T.Level`.
- The walking limit stays 35°; climb limit 44°; the trap rule, two-route rule and site rules are unchanged.
- **Playable land is 60–75% of the height field, never narrower than 150 m, never a rectangle.**
- Hills come in three sizes: small 4–8 m (walked over), medium 12–20 m (walked round or up a gentle side), large 25–40 m (walked round; they hide things).
- Generation stays **under 5000 ms at level 1** (raised from 3000 ms by the approved design). Over that, erosion is cut back, not the limit.
- Erosion never touches site pads, the goal knoll, Wetlands table flats or any sample under water.
- **Frame-rate target: 60 FPS on High at 1080p** on the dev laptop.
- No project-setting or plugin changes. No downloads in this plan.
- Never weaken a test to pass. A threshold that changes is changed in the open, in the CHANGELOG.
- Use unique names for anonymous-namespace helpers (unity builds clash), and avoid shadowed names (C4456/C4458 are errors).
- Run the scripts from PowerShell, not Git Bash. After any map script, rebake the navmesh with `-Dynamic`.

## Review Focus
1. **The hero walks out of the world over a low spot in the outline.** Expected: blocked by ground too steep to climb, by deep water, or by the unseen wall. Pinned by `Shape.EdgeHolds` (Task 1) and the map check's Edge stage (Task 4).
2. **Erosion carves a trap pit or cuts the only route to a site.** Expected: the seed is filled or rejected as today. Pinned by `Erosion.ValidatorStillPasses` (Task 3).
3. **The outline pinches the start or the goal.** Expected: both stand at least 60 m inside. Pinned by `Shape.EndsInside` (Task 1).
4. **Longer levels (5–8).** Expected: the outline share, width and timing hold there too. Pinned by running the Shape tests and the timing test over levels 1–8 (Tasks 1 and 3).
5. **A river ford lands outside the outline,** so the river cannot be crossed on foot. Expected: every ford is inside. Pinned by `Shape.FordsInside` (Task 1).

---

### Task 0: Close the Wetlands step

**Files:**
- Modify: `CHANGELOG.md`, `Docs/OpenChecks.md`
- Create: `Docs/Phase5/Biomes/Wetlands_*.png`

The code is already built, and all 47 tests passed on 2026-11-14.

- [ ] **Step 1:** Run the map check on level 2, once with seed 1234 and once with seed 7:
  `.\Tools\run_game.ps1 -Check /Game/Maps/Lvl_ForestWorldV2 -Flag NagaraMapCheck -Extra "-NagaraSeed=1234 -NagaraLevel=2"`.
  Expected: 14/14 stages pass.
- [ ] **Step 2:** Take screenshots with `-NagaraShot -NagaraLevel=2` and copy them to `Docs/Phase5/Biomes/Wetlands_*.png`. Look at them.
- [ ] **Step 3:** Write the CHANGELOG entry (what was verified, and what was not). Add to OpenChecks that reeds and lily pads are missing and that the trees standing in water are placeholders.
- [ ] **Step 4:** Commit: "Wetlands: water table, pools, islands, trees in water".

### Task 1: The world's outline

**Files:**
- Create: `Nagara/Source/Nagara/World/NagaraTerrainShape.cpp`
- Modify: `World/NagaraTerrain.h` (struct fields and declarations), `World/NagaraTerrain.cpp` (`Generate`, `PlaceSites` edge rule)
- Test: create `Nagara/Source/Nagara/Tests/NagaraShapeTests.cpp`

**Interfaces:**
- Produces, on `FNagaraTerrain`:
  - `TArray<float> EdgeDistance`: signed distance to the outline in cm, per sample; positive inside.
  - `bool IsPlayable(const FVector2D& Local) const`, true where `SampleEdgeDistance > 0`.
- Produces, in `NagaraTerrain`:
  - `void BuildOutline(FNagaraTerrain& T, FRandomStream& Rng)`;
  - `void ShapeOutside(FNagaraTerrain& T)`;
  - `NAGARA_API float SampleEdgeDistance(const FNagaraTerrain& T, const FVector2D& Local)`.
- Produces, on `FNagaraTerrainSpec`:
  - `float PlayableShareMin = 0.60f`, `float PlayableShareMax = 0.75f`;
  - `float MinPlayableWidth = 15000.f`;
  - `float EndsInside = 6000.f`;
  - `float EdgeRise = 3000.f` (how far the ground beyond the outline rises within 30 m: about 45°, steeper than the hero can climb).

**How `BuildOutline` works (Claude's call):**
1. For each X column, the playable band runs between two noise-warped curves `Lo(X)` and `Hi(X)`. Each has 2 octaves along X, plus 2D noise that pushes bays and points of 20–80 m into the edge.
2. The band's centre wanders up to ±25% of `SizeY`.
3. Its width is clamped to at least `MinPlayableWidth`.
4. It is widened round the start and goal so both are `EndsInside` clear.
5. The share is fitted into 60–75% by scaling the half-width, at most 8 tries.
6. `EdgeDistance` is filled by a two-pass chamfer distance transform.

**How `ShapeOutside` works:** beyond the outline, the ground rises by `EdgeRise` over 30 m, as a bank steeper than `ClimbSlopeDeg`, then keeps rising gently as scenery. The rock dressing on these banks comes in part 4. (Highland mountains already do this).
- In the Wetlands it instead drops to deep water (`WaterTable − 150`, deeper than wading) and sets `WaterSurface`.
- It runs after the biome frame and before hills.
- `PlaceSites` requires `SampleEdgeDistance >= SiteEdgeClear` in place of today's rectangle-edge rule.

- [ ] **Step 1: Write the failing tests** in `NagaraShapeTests.cpp`. Each runs seeds 1–10 on levels 1–8 unless noted.
  - `FNagaraShapeShareTest` (`Nagara.World.Shape.Share`): playable share in [0.60, 0.75].
  - `FNagaraShapeWidthTest` (`Nagara.World.Shape.MinWidth`):
    - shrink the playable mask by 7500 cm (samples with `EdgeDistance >= 7500`);
    - start and goal must lie in one connected set of what remains (flood fill on 4-neighbours).
  - `FNagaraShapeStraightTest` (`Nagara.World.Shape.NoStraightEdge`):
    - no outline run along one row or column longer than 15 samples (30 m);
    - reuse the `LongestStraightRun` logic from `NagaraTerrainTests.cpp`, moved into a shared test helper header `Tests/NagaraTestHelpers.h`.
  - `FNagaraShapeEndsTest` (`Nagara.World.Shape.EndsInside`): `EdgeDistance` at the start and goal site is at least 6000.
  - `FNagaraShapeSitesTest` (`Nagara.World.Shape.SitesInside`): every site has `EdgeDistance >= SiteEdgeClear`.
  - `FNagaraShapeEdgeHoldsTest` (`Nagara.World.Shape.EdgeHolds`): for every outline sample, walking 30 m outward along the distance gradient meets ground steeper than `ClimbSlopeDeg`, or water deeper than `WadeDepth`, or the map's end. An `EGround::Wall` alone is not enough: the hero can climb up to 44°.
  - `FNagaraShapeFordsTest` (`Nagara.World.Shape.FordsInside`): every entry of `T.Crossings` has `EdgeDistance > 0`.
- [ ] **Step 2:** Run `.\Tools\build_and_test.ps1 -Tests Nagara.World.Shape`. Expected: compile failure (`EdgeDistance` undefined). That counts as watching the test fail.
- [ ] **Step 3:** Implement the fields, `BuildOutline`, `ShapeOutside`, `SampleEdgeDistance` and the `PlaceSites` change. Call order in `Generate`: after the biome landform and `DropPastGoal`, then `BuildOutline`, then `ShapeOutside`. Rivers that run outside are fine; fords must land inside (`CarveRivers` picks ford positions only where `EdgeDistance > 0`).
- [ ] **Step 4:** Run `.\Tools\build_and_test.ps1 -Tests Nagara`. Expected: all Shape tests pass and every existing test still passes, including the biome validator rates (at least 18 of 20).
- [ ] **Step 5:** Commit: "Terrain: irregular world outline in place of the rectangle".

### Task 2: Triangle hills

**Files:**
- Create: `World/NagaraTerrainHills.cpp`
- Modify: `World/NagaraTerrain.h`, `World/NagaraTerrain.cpp` (`Generate`), `World/NagaraBiome.h/.cpp` (a `HillScale` per biome)
- Test: create `Tests/NagaraHillsTests.cpp`

**Interfaces:**
- Consumes: `EdgeDistance` and `IsPlayable` from Task 1.
- Produces:
  - `struct FNagaraHill { FVector2D Centre; FVector2D Crest; float Height; float Radius; uint8 Size; /*0 small,1 medium,2 large*/ };`
  - `TArray<FNagaraHill> Hills` on `FNagaraTerrain`;
  - `void PlaceHills(FNagaraTerrain& T, FRandomStream& Rng)`;
  - `float FNagaraBiomeProfile::HillScale`: Highland 1.0, Riverlands 0.8, Deepwood 0.9, Wetlands 0.25. In the Wetlands only small hills are placed; there they are islands.

**Hill counts and shapes (starting values; tune against screenshots):**
- **Counts per 100 ha of playable land:** 26 small, 9 medium, 3 large.
- **Shape:** an elongated cone along a random crest direction, 1.3–2.0 times as long as it is wide, with one side steeper than the other.
  - Small and medium hills have every side under 30°.
  - Large hills have one side up to 50° (a wall) and one under 28°, so they can be climbed from one side.
  - Noise of ±15% on the radius gives every hill its own outline.
- **Height is added, not taken as a maximum,** so hills stack into ridges.
- **Placement:**
  - not within 60 m of the start or goal, and inside the outline by at least the hill's radius;
  - hills of the same size at least 2.5 radii apart;
  - large hills lie within 150 m of the straight start–goal line, so they hide the way ahead.

- [ ] **Step 1: Write the failing tests** (seeds 1–10, levels 1, 2 and 4):
  - `FNagaraHillsSizesTest` (`Nagara.World.Hills.Sizes`): for Highland and Deepwood, at least 1 large, 3 medium and 10 small hills, with heights inside their ranges (scaled by `HillScale`).
  - `FNagaraHillsHideTest` (`Nagara.World.Hills.HideView`):
    - from an eye 170 cm above the start pad, cast line of sight over the height field to every playable sample 100–400 m away;
    - at least 25% are hidden (Highland, Deepwood, Riverlands);
    - the same seed with `Hills` disabled through a test-only spec flag `bNoHills` must score lower, which shows the test measures the hills.
  - `FNagaraHillsWalkTest` (`Nagara.World.Hills.Walkable`): the existing `Validate` returns empty for at least 18 of 20 seeds per biome. This is the existing rate; it must not drop.
- [ ] **Step 2:** Run the tests. Expected: they fail (`Hills` undefined).
- [ ] **Step 3:** Implement `PlaceHills` with `HillScale` and the test flag. Call it after `ShapeOutside`.
- [ ] **Step 4:** Run `.\Tools\build_and_test.ps1 -Tests Nagara`. Expected: all pass.
- [ ] **Step 5:** Commit: "Terrain: triangle hills of three sizes that hide the way ahead".

### Task 3: Erosion

**Files:**
- Create: `World/NagaraTerrainErosion.cpp`
- Modify: `World/NagaraTerrain.h`, `World/NagaraTerrain.cpp` (`Generate`), `Tests/NagaraTerrainTests.cpp` (timing threshold)
- Test: create `Tests/NagaraErosionTests.cpp`

**Interfaces:**
- Produces:
  - `void Erode(FNagaraTerrain& T, FRandomStream& Rng, const TArray<uint8>& Protect)`;
  - `TArray<uint8> ErosionProtectMask(const FNagaraTerrain& T)`, where 1 means untouched: samples under water, Wetlands samples within 60 cm of `WaterTable`, and the 60 m round the start and goal region seeds;
  - on the spec: `int32 ErosionDroplets = 120000` and `int32 ThermalPasses = 4`.

**The algorithm (Claude's call):**
- **Hydraulic pass:** a droplet starts at a random playable sample. It moves down the bilinear gradient with inertia 0.05, carries up to capacity 4, erodes at 0.3 and deposits at 0.3, evaporates at 0.02, and lives at most 64 steps. Its brush has a 3-sample radius. Protected samples neither give nor take.
- **Thermal pass:** moves material from any sample steeper than 40° to its lowest neighbour by half the excess.
- **Order in `Generate`:** hills → erosion → `CarveRivers` → `AddLakes` → the rest as today.

- [ ] **Step 1: Write the failing tests:**
  - `FNagaraErosionProtectTest` (`Nagara.World.Erosion.Protected`): build a world with a test hook that runs everything up to erosion, copy the heights, run `Erode`, and require every protected sample to be bit-identical.
  - `FNagaraErosionGulliesTest` (`Nagara.World.Erosion.Gullies`):
    - flow accumulation (D8) over playable land;
    - after erosion, the share of samples draining 200 or more cells is at least 1.5 times the share without erosion, on seeds 1–5 at level 1.
  - `FNagaraErosionDeterminismTest` (`Nagara.World.Erosion.Determinism`): the same seed gives identical heights twice.
  - `FNagaraErosionValidTest` (`Nagara.World.Erosion.ValidatorStillPasses`): at least 18 of 20 seeds valid per biome, levels 1–4.
  - **Timing:** `Nagara.World.Terrain.Timing` runs over levels 1, 4 and 8, with its threshold changed openly from 3000 ms to 5000 ms (as the design records).
- [ ] **Step 2:** Run the tests. Expected: they fail (`Erode` undefined).
- [ ] **Step 3:** Implement `Erode` and `ErosionProtectMask`, and call them from `Generate`. If timing is over 5000 ms at level 8, lower `ErosionDroplets` and record the number used.
- [ ] **Step 4:** Run `.\Tools\build_and_test.ps1 -Tests Nagara`, then the 100-seed validator line (`seeds 1-100 valid` in the log). Expected: all tests pass, and at least 99 of 100 seeds are valid (today's figure; seed 14 is tracked as C17).
- [ ] **Step 5:** Commit: "Terrain: rain erosion carves gullies, protected around pads and water".

### Task 4: The game follows the outline

**Files:**
- Modify: `World/NagaraMapGenerator.cpp` (`BuildBorderV2`, the `EdgeBand` lambda in `ScatterForestV2`, the map check stages), `Combat/NagaraHUD.cpp` (`DrawWorldMapV2` and the minimap)

**Interfaces:**
- Consumes: `SampleEdgeDistance` from Task 1.

- [ ] **Step 1:** `BuildBorderV2`: replace the 4 boxes with wall boxes about 20 m long, placed along the outline 30 m outside it (samples where `EdgeDistance` is in [−3200, −2800], chained) and rising from the lowest height there to `Top`.
- [ ] **Step 2:** `EdgeBand`: use `-SampleEdgeDistance + BorderInset`, so the dense forest band follows the outline (it gives way to water in the Wetlands).
- [ ] **Step 3:** HUD: draw land with `EdgeDistance <= 0` as dark scenery on the world map and the minimap, so the square never shows.
- [ ] **Step 4: Map check stage "Edge" (new):**
  - teleport the hero 10 m inside the outline at 4 seeded points;
  - hold forward, outward, for 6 s;
  - pass if the hero's `EdgeDistance` never goes below −3000 (the wall line).
  - Watch it fail first: run once with `BuildBorderV2` skipped through `-NagaraNoBorder` (a check-only flag) and confirm the stage fails.
- [ ] **Step 5:** Build, then run the map check for levels 1–4 with seed 1234 and again with seed 7, at 1080p (`-ResX=1920 -ResY=1080`). Expected: every stage passes, including Edge, at 60 FPS or more at start, middle and goal.
- [ ] **Step 6:** Commit: "World border, forest band and maps follow the outline".

### Task 5: Show the owner

**Files:**
- Modify: `CHANGELOG.md`, `Docs/OpenChecks.md`
- Create: `Docs/Phase5/MapPieces/Part1_*.png`

- [ ] **Step 1:** Rebuild the map and rebake the navmesh with `-Dynamic`. Take screenshots per biome (levels 1–4):
  - a view across hills;
  - a gully;
  - the edge of the world;
  - the world map.
  Put the old screenshots beside them and look at them.
- [ ] **Step 2:** Write the CHANGELOG entry, including the timing threshold change and any erosion droplet count lowered. Add to OpenChecks anything not run (for example a human play test of the edge).
- [ ] **Step 3:** Prepare the 4K download list for the owner's approval, with name, source, size and licence for each. It covers ground layers (grass, rocky ground, cliff rock, mud, moss, forest leaves, dirt path) and 4K versions of the current rocks and trees, from CC0 sources only. Nothing is downloaded yet.
- [ ] **Step 4:** Commit. Send the screenshots to the owner, and ask for approval of both the step and the download list before part 2 (the ground material).
