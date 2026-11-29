# Highland Valley land, step 1 (the land) Implementation Plan

> **For agentic workers:** REQUIRED SUB-SKILL: Use superpowers:subagent-driven-development (recommended) or superpowers:executing-plans to implement this plan task-by-task. Steps use checkbox (`- [ ]`) syntax for tracking.

**Goal:** World 1's land comes from a hand-made plan (drawn outline, planned river from a waterfall step, ridges, a tower knoll, a stone-circle hilltop, wet hollows) instead of the generic comb and stamped hills, with the three landmarks as forced trail ends. Shown to the owner as a top-down picture beside today's Tab map.

**Architecture:** A pure-data `FNagaraLandPlan` rides on `FNagaraTerrainSpec` (empty by default, so every other world builds exactly as today). `NagaraWorlds::WorldSpec(Index)` attaches world 1's plan. Inside `NagaraTerrain::Generate`, a set plan swaps four stages for planned versions (outline, hills, rivers, scenic landmarks) and adds landmark ends to the trail planner. Regions, sites, erosion, pads, trails and validators are the existing code.

**Tech Stack:** Unreal Engine 5.8 C++, Automation tests (`Nagara.*`), editor Python only for nothing new here, PowerShell tool scripts.

**Spec:** `Docs/Design/2026-11-28-highland-valley-land-design.md` (APPROVED 2026-11-28). This plan covers its build step 1 only. The forest is step 2 and the landmark scenes are step 3.

## Global Constraints

- **Build** with the editor and game closed: `D:\UE\UE_5.8\Engine\Build\BatchFiles\Build.bat NagaraEditor Win64 Development -Project="D:\AI\Game\Nagara\Nagara.uproject" -WaitMutex`.
- **Tests:** run them with `powershell -NoProfile -ExecutionPolicy Bypass -File D:/AI/Game/.superpowers/sdd/2026-11-28-highland-step1-trails-mission-sites/strict_tests.ps1 -Tests <filter>`. Do not use `build_and_test.ps1`, which exits 0 even when tests fail.
- **Shell:** run game, check and script commands from PowerShell, not Git Bash (Git Bash rewrites `/Game/...` paths).
- **Leave alone:** files under `Source/Nagara/Variant_*`; never read `.uasset`/`.umap` files, or `Saved/`, `Intermediate/`, `Binaries/`, `DerivedDataCache/`.
- **No accidental changes elsewhere:** worlds 2-5 and story mode stay bit-identical (heights, sites, trails). Task 0's checksum test is the gate.
- **Budgets:** 30 FPS cap, MapCheck Perf at least 28 fps; world 1 Layout build time no worse than 5.5 s (target 5.0 s); VideoMem within budget.
- **Names:** landmark names are PLACEHOLDER, and code comments say so. No lore.
- **Rules are pure functions** in `NagaraTerrain`/`NagaraWorlds` with no actor access. Tunable numbers are named constants or spec fields, with their unit in a comment.
- **Coordinates:** plan positions are fractions of the map: X 0 (start end) to 1 (goal end), Y -0.5 to 0.5 across. Local cm = `(X * T.SizeX, Y * T.SizeY)`.
- **Git:** branch `highland-land` off `highland-step1` (after step 1's "verified" commit). Commit messages are a short imperative subject plus a body saying what changed and what was verified, ending with `Co-Authored-By: Claude Opus 5.5 <noreply@anthropic.com>`.
- **Changelog:** a `CHANGELOG.md` entry and `Docs/OpenChecks.md` rows for anything skipped (Task 7).

## Review Focus

1. **Story mode and raw-seed checks** (`CurrentWorld` 0) must never get world 1's plan, even though `NagaraWorlds::Get(0)` clamps to world 1. `WorldSpec(0)` and `WorldSpec(-1)` carry no plan (Task 1 test).
2. **A landmark trail climbing the wrong side,** up the knoll's rock face or the step's cliff, instead of the walkable side. Each landmark trail must pass within 10 m of its Approach point, and the validator's walkability check covers the slope (Task 5 test).
3. **Trap pockets** from the new landforms (saddles between ridge hills, hollows beside the river). `NagaraTerrain::Validate` must stay empty for world 1 over trail seeds 1-50 (Task 5 test).
4. **The river or pool cutting the trunk** with no wadeable crossing, or the waterfall trail ending in deep water. ValidateTrails' "too steep or deep" check must be clean over trail seeds 1-50, and the waterfall trail's end has 0 water depth (Task 5 test).
5. **A landmark squeezed against the outline,** so its scene or trail cannot fit. Every landmark Spot and Approach must be at least 40 m inside the outline after the wobble (Task 2 test).

---

### Task 0: Baseline numbers and the "others unchanged" gate

**Files:**
- Create: `Source/Nagara/Tests/NagaraLandPlanTests.cpp`

**Interfaces:**
- Produces: test `Nagara.World.Plan.OthersUnchanged`, plus a file-local helper `uint32 LandChecksum(const FNagaraTerrain& T)` (CRC32 over every `Height` rounded to whole cm, then every site's `Local` rounded to cm, then every trail's point count and last point rounded to cm).

- [ ] **Step 1:** Write `Nagara.World.Plan.OthersUnchanged`. It builds worlds 2-5 the way the Trails tests' `BuildWorld` does today (`NagaraWorlds::TerrainSpec()`, `Spec.Trails.Seed = 7`, `Generate(W.TerrainSeed, W.TerrainLevel, Spec)`) and story mode (`Generate(1, 1)`). It prints `LandChecksum` for each with `AddInfo`, and fails with "record the checksums" while the expected table is empty.
- [ ] **Step 2:** Build and run `-Tests Nagara.World.Plan.OthersUnchanged`. It fails and prints 5 checksums. Copy them into the test's expected table: `{World 2, 3, 4, 5, story}` → value.
- [ ] **Step 3:** Run it again. Expected: PASS.
- [ ] **Step 4:** Record the in-game baselines in this plan's Notes:
  - `run_game.ps1 -Check /Game/Maps/Lvl_ForestWorldV2 -Flag NagaraMapCheck -Extra "-NagaraWorld=2 -NagaraSeed=59659967"`: gives worlds 2 and 3. Record each level's Layout `built in`, `instances` and `NAGARA_TRAILS` line. World 2 was 357,306 instances.
  - `-Extra "-NagaraWorld=4 -NagaraSeed=59659967"`: gives worlds 4 and 5. Record the same.
  - World 1 pinned (`-NagaraWorld=1 -NagaraSeed=192511744`) is already recorded: 5267/5464 ms, 645,745 instances, 14/15.
  - Also save today's world 1 Tab map shot path for the comparison: `Nagara/Saved/Review/hud_v6/NagaraWorld_Map.png`.
- [ ] **Step 5:** Commit: "Plan tests: pin worlds 2-5 and story land (checksums)".

### Task 1: The plan data, world 1's plan, `WorldSpec`

**Files:**
- Create: `Source/Nagara/World/NagaraLandPlan.h` (data only)
- Create: `Source/Nagara/World/NagaraWorldPlans.cpp` (world 1's plan values, `NagaraWorlds::LandPlan`, `NagaraWorlds::WorldSpec`)
- Modify: `Source/Nagara/World/NagaraTerrain.h` (add `FNagaraLandPlan Plan;` to `FNagaraTerrainSpec`, include the header), `Source/Nagara/World/NagaraWorlds.h` (declarations)
- Create: `Source/Nagara/World/NagaraTerrainPlan.cpp` (`NagaraTerrain::ValidatePlan`, `NagaraTerrain::PlanToLocal`)
- Test: `Source/Nagara/Tests/NagaraLandPlanTests.cpp`

**Interfaces:**
- Produces:
```cpp
enum class ENagaraLandformKind : uint8 { Ridge, Knoll, Hilltop, Hollow };
enum class ENagaraLandmarkId : uint8 { Waterfall, Watchtower, StoneCircle };   // PLACEHOLDER names

struct FNagaraPlannedLandform {
	ENagaraLandformKind Kind = ENagaraLandformKind::Ridge;
	TArray<FVector2D> Line;            // fractions; a Ridge's crest polyline, else one point (the centre)
	float Height = 0.f;                // cm above the land under it; a Hollow's depth (positive)
	float Radius = 0.f;                // cm; footprint (Ridge: reach of each crest hill from the line)
	float FlatTopRadius = 0.f;         // cm; level top (Knoll, Hilltop), 0 = none
	FVector2D SteepSide = FVector2D::ZeroVector; // unit direction the rock face looks (Knoll); zero = no face
};
struct FNagaraPlannedLandmark {
	ENagaraLandmarkId Id = ENagaraLandmarkId::Waterfall;
	FVector2D Spot = FVector2D::ZeroVector;      // fractions; where its trail ends (tower top's edge, circle rim, pool shore)
	FVector2D Approach = FVector2D::ZeroVector;  // fractions; the trail must pass within 10 m of here (walkable side)
	float FootprintRadius = 0.f;                 // cm; sites, region seeds and other trail ends keep this + 6000 away
};
struct FNagaraPlannedWaterfall {
	FVector2D Lip = FVector2D::ZeroVector, Pool = FVector2D::ZeroVector; // fractions
	float Drop = 1200.f;        // cm, 800..1500
	float PoolRadius = 900.f;   // cm
};
struct FNagaraLandPlan {
	TArray<FVector2D> Outline;          // fractions, closed polygon, 12-20 points, counter-clockwise
	TArray<FVector2D> River;            // fractions, 4-8 control points, from the waterfall pool downstream
	float GorgeLength = 6000.f;         // cm of river below the pool walled on both banks
	float GorgeWallHeight = 900.f;      // cm
	FNagaraPlannedWaterfall Waterfall;
	TArray<FNagaraPlannedLandform> Landforms;
	TArray<FNagaraPlannedLandmark> Landmarks;
	float BumpsPer100Ha = 26.f;         // small bumps, only where the bump noise allows
	float BumpNoiseScale = 25000.f;     // cm
	float BumpNoiseCut = 0.15f;         // bumps only where the noise (-1..1) is above this
	bool IsSet() const { return Outline.Num() >= 3; }
};
namespace NagaraTerrain {
	NAGARA_API FVector2D PlanToLocal(const FNagaraTerrain& T, const FVector2D& Fraction);
	/** Empty when the plan's data is sound (see Step 1); names the first problem otherwise */
	NAGARA_API FString ValidatePlan(const FNagaraLandPlan& Plan, const FNagaraTerrainSpec& Spec);
}
namespace NagaraWorlds {
	/** The layout's land plan; an empty plan for layouts without one and for Index <= 0 */
	NAGARA_API const FNagaraLandPlan& LandPlan(int32 Index);
	/** TerrainSpec(InSpurSpacing) plus the layout's plan; a set plan turns the spurs off (SpurSpacing 0).
	 *  Index <= 0 (story mode, raw seeds) gets TerrainSpec(InSpurSpacing) with no plan. */
	NAGARA_API FNagaraTerrainSpec WorldSpec(int32 Index, float InSpurSpacing = SpurSpacing);
}
```

- [ ] **Step 1: Write the failing tests:**
  - **`Nagara.World.Plan.World1Data`:**
    - `LandPlan(1).IsSet()`; `ValidatePlan(LandPlan(1), WorldSpec(1)) == ""`.
    - Exactly one landmark of each `ENagaraLandmarkId`, and 12-20 outline points.
    - Landmarks at least 400 m apart (with the map's `SizeX` 180000 / `SizeY` 120000).
    - No two Ridge/Knoll/Hilltop landforms within 10% of each other in both `Height` and `Radius`.
  - **`Nagara.World.Plan.OnlyWorld1`:**
    - `LandPlan(i).IsSet()` is false for 2-5, 0 and -1.
    - `WorldSpec(0).Plan.IsSet()` and `WorldSpec(-1).Plan.IsSet()` are false.
    - `WorldSpec(1).SpurSpacing == 0` and `WorldSpec(2).SpurSpacing == NagaraWorlds::SpurSpacing`.
  - **`ValidatePlan` rules:**
    - the polygon has 12-20 points and does not cross itself;
    - points (0.09, -0.08), (0.09, 0.08), (0.91, -0.08) and (0.91, 0.08) lie inside, at least `FMath::Max(Spec.EndsInside, Spec.MinPlayableWidth * 0.5f) + 3000` from every edge (the same `EndNeed` as `BuildOutline`);
    - every landmark Spot and Approach lies inside;
    - the river has 4-8 points, and its first point is within `Waterfall.PoolRadius` of `Waterfall.Pool`;
    - `Waterfall.Drop` is 800-1500.
- [ ] **Step 2:** Run `-Tests Nagara.World.Plan`. Expected: compile failure (the types don't exist yet). Record that as the red state.
- [ ] **Step 3: Implement** the header, `ValidatePlan`, `PlanToLocal`, `LandPlan` and `WorldSpec`, and world 1's plan with these **starting values**. The owner judges them at Task 7's gate; tune positions there, not the rules. If a later task's test fails only because a starting position sits in water, on a rock face or too near the outline, move that position by the smallest amount that passes and log it in the ledger. Never loosen a test to fit a position.
  - **Outline:** (0.02,-0.12) (0.10,-0.28) (0.22,-0.27) (0.33,-0.34) (0.42,-0.33) (0.48,-0.22) (0.60,-0.30) (0.73,-0.30) (0.86,-0.22) (0.98,-0.14) (0.98,0.14) (0.88,0.24) (0.76,0.27) (0.68,0.33) (0.58,0.25) (0.50,0.18) (0.40,0.33) (0.26,0.34) (0.14,0.25) (0.02,0.12).
  - **Waterfall:** Lip (0.695,0.155), Pool (0.687,0.149) (15.5 m from the lip, as the existing waterfall carving expects), Drop 1200, PoolRadius 900.
  - **River:** (0.687,0.149) (0.60,0.06) (0.52,-0.04) (0.45,-0.09) (0.36,-0.06) (0.28,-0.12).
  - **Landforms:**
    - Ridge (0.12,-0.20)(0.20,-0.22)(0.28,-0.19): H 1400, R 3500.
    - Ridge (0.47,0.22)(0.52,0.12)(0.58,0.10): H 2200, R 4500.
    - Ridge (0.62,-0.20)(0.70,-0.14)(0.80,-0.12): H 1800, R 4000.
    - Ridge (0.82,0.16)(0.86,0.10): H 1000, R 3000.
    - Knoll (tower) (0.44,-0.20): H 3000, R 7000, FlatTop 900, SteepSide (0,1).
    - Knoll (waterfall step) (0.715,0.165): H 1200, R 6000, FlatTop 3500, SteepSide (-0.89,-0.46).
    - Hilltop (circle) (0.27,0.20): H 1800, R 9000, FlatTop 2000.
    - Hollow (0.33,0.02): depth 300, R 5000.
    - Hollow (0.58,-0.12): depth 250, R 4000.
  - **Landmarks:**
    - Watchtower: Spot (0.435,-0.207), Approach (0.429,-0.223), Footprint 4000.
    - StoneCircle: Spot (0.27,0.185), Approach (0.27,0.1625), Footprint 3500.
    - Waterfall: Spot (0.684,0.134), Approach (0.673,0.121), Footprint 3000. The Spot is on the pool's downstream shore, 12 m off the river's line on the south side; the trail comes up the gorge's south ledge.
- [ ] **Step 4:** Switch `Nagara.World.Plan.OthersUnchanged` to build worlds 2-5 with `NagaraWorlds::WorldSpec(i)` (plus `Trails.Seed = 7`). Run `-Tests Nagara.World.Plan`. Expected: all PASS, and the checksums are unchanged.
- [ ] **Step 5:** Commit: "Land plan data and world 1's plan (rules + tests)".

### Task 2: Planned outline; a planned world is a closed world

**Files:**
- Modify: `Source/Nagara/World/NagaraTerrainShape.cpp`: `BuildOutline` calls `BuildPlannedOutline` when `T.Spec.Plan.IsSet()`.
- Modify: `Source/Nagara/World/NagaraTerrainPlan.cpp`: `void NagaraTerrain::BuildPlannedOutline(FNagaraTerrain& T, FRandomStream& Rng)`, declared in `NagaraTerrain.h` beside `BuildOutline`.
- Modify: `Source/Nagara/World/NagaraMapGenerator.cpp` ~3541: `bClosedWorld = bClosedLayout && (OpenWorldSpurSpacing > 0.f || NagaraWorlds::LandPlan(CurrentWorld).IsSet())`, and the spec from `NagaraWorlds::WorldSpec(bClosedLayout ? CurrentWorld : 0, OpenWorldSpurSpacing)` when closed, else `FNagaraTerrainSpec()`.
- Test: `NagaraLandPlanTests.cpp`

**Interfaces:**
- Consumes: `FNagaraLandPlan`, `PlanToLocal`, `WorldSpec` (Task 1).
- Produces: `T.EdgeDistance`, signed distance to the planned polygon (positive inside, cm). The rectangle's ends still count as outline, as today. No `SpurMask` in a planned world.

- [ ] **Step 1: Write the failing test** `Nagara.World.Plan.Outline`. Build world 1 with `WorldSpec(1)`, `Trails.Seed = 7`. Assert:
  - `SampleEdgeDistance` is positive at the polygon's centroid and at every landmark Spot and Approach, and at least 4000 cm there (Review Focus 5);
  - negative at (0.5, 0.45) and (0.5, -0.45);
  - `T.SpurMask.Num() == 0`;
  - every column's playable width (samples with `EdgeDistance > 0` times `CellSize`) is at least `Spec.MinPlayableWidth` between X 0.05 and 0.95;
  - the outline is not a straight polygon: along at least 70% of each edge, `|EdgeDistance|` at the polygon's own straight line is above 300 cm (the wobble moved it).
- [ ] **Step 2:** Run `-Tests Nagara.World.Plan.Outline`. Expected: FAIL (the outline is still the random band).
- [ ] **Step 3:** Implement `BuildPlannedOutline`:
  - signed distance to the polygon per sample, with the edge moved in or out by bays `2500 * Perlin(P/15000)` (cm; smaller than `BuildOutline`'s 6000, since the polygon is already drawn by hand) faded within `EndNeed` of the start and goal, plus the fine wobble `150*sin(Along/160) + 50*sin(Along/230)` as in `BuildOutline`;
  - the rectangle's two short ends count as outline.
- [ ] **Step 4:** Run `-Tests Nagara.World.Plan+Nagara.World.Trails+Nagara.World.Missions`. Expected:
  - `Plan.*` passes;
  - `OthersUnchanged` still passes;
  - the older Trails, Missions and Layouts tests pass too: they keep building world 1 with `TerrainSpec()` until Task 5 switches them, so every commit stays green.
- [ ] **Step 5:** Commit: "World 1 land: drawn outline, no spurs, still a closed world".

### Task 3: Ridges, knolls, hilltop, hollows; noise-gated bumps replace stamped hills

**Files:**
- Modify: `Source/Nagara/World/NagaraTerrainHills.cpp`:
  - `PlaceHills` calls `PlacePlannedLandforms` and returns when the plan is set;
  - new `void NagaraTerrain::PlacePlannedLandforms(FNagaraTerrain& T, FRandomStream& Rng)`, declared beside `PlaceHills`.
- Modify: `Source/Nagara/World/NagaraTerrain.h`: `FNagaraHill` gains `float FlatTopRadius = 0.f;` (cm). `HillHeightAt` holds the top level inside it. A default of 0 changes nothing, and `OthersUnchanged` proves it.
- Test: `NagaraLandPlanTests.cpp`

**Interfaces:**
- Consumes: `FNagaraLandPlan::Landforms`, the bump fields, `MakeHill` (file-local in `NagaraTerrainHills.cpp`).
- Produces: `T.Hills` holds every planned hill, so `HillHeightAt` and later code see them.

**Rules:**
- **A Ridge** is 3-6 overlapping hills along its line, spaced 0.6-0.9 of their reach. Sizes vary along it: ±30% height, peaking off-centre. Crests follow the line's direction.
- **A Knoll** is one hill with `FlatTopRadius`. Its steep side faces `SteepSide`, at the large-hill wall angle (40-48 degrees). The opposite side stays under 28 degrees.
- **A Hilltop** is one hill with `FlatTopRadius` and both sides under 21 degrees.
- **A Hollow** lowers the land by up to `Height`, with a smooth bowl (no trap pocket: `FillTrapPockets` still runs after).
- Planned hills carry `Size` 1 (Ridge hills) or 2 (Knoll, Hilltop); only bumps are `Size` 0. Hollows lower `T.Height` directly and are not added to `T.Hills`, since other code reads `T.Hills` as raised ground.
- **Small bumps** are small hills (size 0) at `BumpsPer100Ha`, placed only where `Perlin(P / BumpNoiseScale)` is above `BumpNoiseCut`. They keep clear of every landform's footprint, landmark footprint, the start and the goal.

- [ ] **Step 1: Write the failing test** `Nagara.World.Plan.Landforms` (world 1, `WorldSpec(1)`). Assert:
  - **tower knoll:** the ground at its centre is 2500-3500 cm above the mean ground on a 120 m ring around it (ring points inside the outline and dry only: beyond the outline the bank rises steeply);
  - **flat tops:** inside `FlatTopRadius * 0.8` of the tower knoll and the circle hilltop, the height range is ≤ 60 cm;
  - **walkable approach:** `FindWalkPath` from 80 m out on the Approach side reaches each knoll and hilltop Spot;
  - **steep face:** the tower knoll's slope 15 m beyond its flat top, toward `SteepSide`, is at least 38 degrees;
  - **no stamping:** split the playable land into a 6 x 4 grid of cells. The count of size-0 hills per cell has a coefficient of variation of at least 0.6 (today's stamping is near-even). Print it.
- [ ] **Step 2:** Run it. Expected: FAIL (no planned landforms; hills are stamped).
- [ ] **Step 3:** Implement the rules above.
- [ ] **Step 4:** Run `-Tests Nagara.World.Plan+Nagara.World.Hills`. Expected: PASS, and `OthersUnchanged` passes.
- [ ] **Step 5:** Commit: "World 1 land: ridges, tower knoll, circle hilltop, hollows; bumps by noise".

### Task 4: The planned river and the waterfall step

**Files:**
- Modify: `Source/Nagara/World/NagaraTerrain.cpp`:
  - split `CarveRivers` into course-making and `CarveRiverCourse(FNagaraTerrain& T, FRandomStream& Rng, FNagaraWaterBody& River)` (widths, surfaces, banks, fords; unchanged maths);
  - add `CarvePlannedRiver`: densify `Plan.River` to 400 cm steps with a meander of ±15 m; carve it; wall its first `GorgeLength` with banks raised `GorgeWallHeight`, leaving a walkable ledge at least 500 cm wide between the water and the wall on the south side (the waterfall trail comes up it); end it in a pool of 2500-4000 cm radius. A planned world skips random rivers and lakes.
- Modify: `Source/Nagara/World/NagaraTerrainLandforms.cpp`:
  - `BuildScenicLandmarks` builds only the planned waterfall in a planned world;
  - extract the existing waterfall carving (cliff, plunge pool, shallow wadeable rim) into `CarveWaterfall(FNagaraTerrain& T, FNagaraScenicLandmark& Lm)`, used by both paths unchanged;
  - fill `Kind = Waterfall`, `CliffTop`, `Point`, `FlowDir`, `DropHeight`, `PoolRadius`, `PoolSurface` from `Plan.Waterfall`, with `Trail` empty (the landmark trail comes in Task 5).
- Test: `NagaraLandPlanTests.cpp`

- [ ] **Step 1: Write the failing test** `Nagara.World.Plan.Water` (world 1). Assert:
  - exactly one river in `T.Water` that is not a lake, plus its end pool;
  - the river's course passes within 2000 cm of every `Plan.River` point;
  - its surface never rises downstream;
  - `T.ScenicLandmarks` has exactly 1 entry, a Waterfall, with `DropHeight` 800-1500, and the ground at `Lip` minus the ground at `Pool` is 800-1500 cm;
  - water depth at the waterfall landmark's Spot is 0;
  - where the river crosses the trunk (`T.Trails[0]`, trail seed 7), the trail points' water depth is ≤ `Spec.WadeDepth`.
- [ ] **Step 2:** Run it. Expected: FAIL.
- [ ] **Step 3:** Implement as described.
- [ ] **Step 4:** Run `-Tests Nagara.World.Plan+Nagara.World.Terrain`. Expected: PASS, with `OthersUnchanged` passing. Before running, check for `Nagara.World.Terrain` test names with Grep, since the generic river tests must still pass for the other worlds.
- [ ] **Step 5:** Commit: "World 1 land: the river from the waterfall step, gorge and end pool".

### Task 5: Sites and regions keep clear; landmarks are forced trail ends

**Files:**
- Modify: `Source/Nagara/World/NagaraTerrain.cpp`: `PlaceRegions` rejects a seed within `FootprintRadius + 6000` of a landmark Spot; `PlaceSites` (and `MoveSitesOffDrops`) keep site centres that far away too.
- Modify: `Source/Nagara/World/NagaraTerrain.h`: `ENagaraTrailEnd` gains `Landmark` (comment: "a planned landmark's spot; PLACEHOLDER scene until step 3"), and `FNagaraTrail` gains `int32 Landmark = INDEX_NONE` (index into `Plan.Landmarks`).
- Modify: `Source/Nagara/World/NagaraTerrainTrails.cpp`:
  - in a planned world, one `FEnd` per landmark is added first (`Kind = Landmark`, `P = Spot`), kept clear like other ends;
  - its path is planned to `Approach`, then straight on to `Spot`;
  - no placeholder clearing is levelled at a Landmark end (the landform shaped it);
  - `DescribeTrails` counts landmark ends (`..., 3 landmarks`).
- Modify: `Source/Nagara/World/NagaraTerrainValidate.cpp`: `ValidateTrails` accepts Landmark ends, requires each plan landmark to be the end of exactly one trail, and requires the trail to pass within 1000 cm of its Approach.
- Modify: `Source/Nagara/Tests/NagaraTrailsTests.cpp`, `NagaraWorldsTests.cpp`, `NagaraMissionSitesTests.cpp`: their world builders use `NagaraWorlds::WorldSpec(World)` instead of `TerrainSpec()`, so from here on they test what the game builds (world 1's planned land).
- Missions are unchanged in this step: the 2 dungeon and 2 side-quest placeholder ends stay, and `NagaraMissions::AssignSites` keeps using them. Step 3 moves the Bounty, Shrine Trial and Cave onto the landmarks.
- Test: `NagaraLandPlanTests.cpp`

- [ ] **Step 1: Write the failing test** `Nagara.World.Plan.LandmarkTrails` (world 1). For trail seeds 1-50, assert:
  - `ValidateTrails(T) == ""` and `Validate(T) == ""` (Review Focus 2, 3, 4);
  - exactly 3 trails end at Landmark, one per landmark;
  - each passes within 1000 cm of its Approach;
  - the water depth at each landmark trail's last point is 0;
  - no site centre lies within `FootprintRadius + 6000` of a Spot;
  - `NagaraMissions::Validate(T, NagaraMissions::AssignSites(T, Seed)) == ""`.

  Print the trail seeds that fail, if any.
- [ ] **Step 2:** Run it. Expected: FAIL.
- [ ] **Step 3:** Implement as described.
- [ ] **Step 4:** Run `-Tests Nagara.World`. Expected:
  - all PASS, including `Layouts.*` with world 1's new land (`AllValid`, `Closed` and `Journey` keep their rules) and `OthersUnchanged`;
  - if a `Layouts` test pins a world 1 number that changed on purpose, update that number and say so in the ledger;
  - never loosen a validator.
- [ ] **Step 5:** Commit: "World 1 land: landmarks are trail ends; sites and regions keep clear".

### Task 6: In the game: the map, the check and the picture

**Files:**
- Modify: `Source/Nagara/Combat/NagaraHUDArt.cpp` (~959, ~1023): draw Landmark trail ends on the Tab map as a gold ring, 9 px, and add a legend entry `Landmark (placeholder)`.
- Modify: `Source/Nagara/World/NagaraMapGenerator.cpp` (NavReach stage, ~2566-2590): after its 6 sites, also check each Landmark end's last trail point. The stage prints `N of M sites and landmarks reached ...` and passes only when all are reached.
- Modify: `Source/Nagara/Tests/NagaraTrailsTests.cpp` (`Nagara.World.Trails.Shot`): also draw:
  - water (blue);
  - the outline (black line);
  - each landmark (tower: gold disc, circle: white disc, waterfall: cyan disc, 6 px).

  When `-NagaraTrailOut=<path>` is given, write the PNG there.

- [ ] **Step 1:** Build, then run (PowerShell; `strict_tests.ps1` cannot pass the extra flags): `& "D:\UE\UE_5.8\Engine\Binaries\Win64\UnrealEditor-Cmd.exe" "D:\AI\Game\Nagara\Nagara.uproject" "-ExecCmds=Automation RunTests Nagara.World.Trails.Shot" "-TestExit=Automation Test Queue Empty" -nullrhi -unattended -NagaraTrailShot -NagaraTrailWorld=1 -NagaraTrailSeed=7 "-NagaraTrailOut=D:/AI/Game/Docs/Design/2026-11-28-highland-land-W1-plan.png"`. Expected: the PNG exists. Look at it shrunk to 1024 px (`shrink_shots.ps1`): the outline, the river from the waterfall, the knoll, the hilltop and the three landmark trails are visible.
- [ ] **Step 2:** Run `run_game.ps1 -Check /Game/Maps/Lvl_ForestWorldV2 -Flag NagaraShot -Extra "-NagaraWorld=1 -NagaraSeed=192511744 -NagaraShotDir=D:/AI/Game/Nagara/Saved/Review/land_w1"`. Expected: `NagaraWorld_Map.png` shows the new outline and 3 gold landmark rings on the Tab map.
- [ ] **Step 3:** Run CompileAllBlueprints (`UnrealEditor-Cmd.exe Nagara.uproject -run=CompileAllBlueprints -unattended -nullrhi`). Expected: 0 errors.
- [ ] **Step 4:** Commit: "World 1 land: Tab map landmarks, NavReach to landmarks, top-down picture".

### Task 7: Verify, look, report, owner gate

- [ ] **Step 1:** Run the full unit suite: `-Tests Nagara` (about 67 minutes; run it in the background). Expected: all pass. Record the count.
- [ ] **Step 2:** Run `MapCheck -NagaraWorld=1` three times (twice with `-NagaraSeed=192511744`, once random), without typing while it runs. Expected:
  - Paths, Streaming, Perf (≥28), NavReach (sites and landmarks), NavLag, Ford, NextLevel, DeathLoop and VideoMem pass;
  - Layout build time ≤ 5.5 s;
  - Camp passes counted;
  - record instances.
- [ ] **Step 3:** Rerun Task 0's two in-game baselines (worlds 2+3, worlds 4+5). Expected: identical instance counts and `NAGARA_TRAILS` lines.
- [ ] **Step 4:** Shrink the top-down picture, the new Tab map and the old Tab map (`hud_v6/NagaraWorld_Map.png`), plus 3 ground shots from `land_w1`. Give them to `visual-scout` with the codes SCALE, STRETCH, FLOAT, GAP and CLUTTER, and this question: "does any landform, ridge or bay look repeated or evenly spaced?". Fix what is found once and rerun the pictures.
- [ ] **Step 5:** Write it up:
  - a `CHANGELOG.md` entry (what was verified and what wasn't);
  - `Docs/OpenChecks.md`: rows for anything skipped, and the C73 note "world 1 planned land built";
  - the design's status line: step 1 built;
  - this plan's Notes.

  Commit: "World 1 land step 1 verified: checks, pictures, changelog".
- [ ] **Step 6:** Show the owner the top-down picture beside the old and new Tab maps, with the numbers. Wait for their OK (or the changes they want) before step 2, the forest.

## Notes (filled in while building)

- Baseline (Task 0):
  - Unit-test checksums (`Nagara.World.Plan.OthersUnchanged`): World 2 = 2645726371, World 3 = 888122515, World 4 = 3882885953, World 5 = 1031272887, story = 2512598714.
  - In-game, `-NagaraSeed=59659967` (raw output: `.superpowers/sdd/2026-11-28-highland-land-step1-plan/t0_w2.txt`, `t0_w4.txt`):
    - `-NagaraWorld=2`, L1 (world 2): built in 2612 ms, 357,306 instances; `NAGARA_TRAILS` seed 59659967: trunk 1, branches 7, sub-branches 9, deeper 0; 12 sites, 5095 m [trails valid].
    - `-NagaraWorld=2`, L2 (world 3): built in 4829 ms, 688,334 instances; `NAGARA_TRAILS` seed 587818392: trunk 1, branches 6, sub-branches 10, deeper 0; 12 sites, 5374 m [trails valid].
    - `-NagaraWorld=4`, L1 (world 4): built in 4555 ms, 729,639 instances; `NAGARA_TRAILS` seed 59659967: trunk 1, branches 5, sub-branches 11, deeper 0; 12 sites, 5206 m [trails valid].
    - `-NagaraWorld=4`, L2 (world 5): built in 4324 ms, 597,274 instances; `NAGARA_TRAILS` seed 587818392: trunk 1, branches 9, sub-branches 7, deeper 0; 12 sites, 5797 m [trails valid].
    - Build times vary run to run; instance counts and trail lines are the exact gate.
  - World 1 (pinned `-NagaraWorld=1 -NagaraSeed=192511744`): 5267/5464 ms, 645,745 instances, 14/15 (already recorded). Today's world 1 Tab map shot for comparison: `Nagara/Saved/Review/hud_v6/NagaraWorld_Map.png`.
- Phase A and verification (Task 7, 2026-11-29):
  - Full suite `Nagara`: 111 of 111. `MapCheck -NagaraWorld=1` seed 192511744 twice and once random: 14/15 (cold Layout 6838 ms), 15/15, 15/15. World 1 L1 instances 668,126 / 668,126 / 669,477 (645,745 before the plan land; Task 0 pinned run). NavReach 9 of 9 (6 sites and 3 landmarks), Perf 30 fps, Ford, Camp, NextLevel, DeathLoop, VideoMem pass.
  - Worlds 2-5 at `-NagaraSeed=59659967` against Task 0: world 2 357,306 (same), world 3 688,334 (same), world 4 729,639 (same), world 5 597,274 (same); all four `NAGARA_TRAILS` lines have identical counts and lengths (5095 / 5374 / 5206 / 5797 m); each line gains ", 0 landmarks". Instances IDENTICAL.
  - Landmark survey: 0 of 200 trail seeds fail.
  - Hidden far-land share (Layouts.Closed AddInfo): default spec 82%, planned without ridges 70%, planned 79%, old spur land 90% (owner information, not a gate).
  - Task 5 moved the waterfall: Spot (0.684, 0.134) -> (0.6822, 0.1367), Approach (0.673, 0.121) -> (0.6778, 0.1333).
- Step 4 findings (visual pass over the top-down plan picture and the new and old Tab maps):
  - Round 1, outline: passes, no copied quarter and no repeated ridge or bay (the old map had four evenly spaced wedges).
  - Round 1, dimples: same-size round ring-shaded dimples spread evenly over the land, against design line 70 ("never an even sprinkle"). Diagnosis: not the bumps. World 1 places 12-29 bumps (Wanted 30) on 115 ha; the picture shows 60-100 rings. With `Wanted = 0` the rings stay; with the site pads skipped as well they are gone. They are the site pads, one per site (about 130-145 sites).
  - Bump measures over land seeds 1-20 (a test, not kept): Clark-Evans R min 1.03 / median 1.23 / max 1.52; size spread (max/min radius) 1.66 / 2.33 / 3.15; share of playable land farther than 40 m from every bump 0.87 / 0.91 / 0.95. Bumps cover about 10% of the land; left as is.
  - Round 2, pads: imprint of the pads (height with minus without), p95 per seed over seeds 1-20: amplitude min 84.6 / median 90.1 / max 95.6 cm, slope median 9.08 degrees; flat core spread 0.0 cm. A planned-only blend of 4000 cm breaks neighbouring cores (up to 194 cm of spread against the 30 cm rule) because sites are 55 m apart; 2000 cm is the widest safe and gives 94.9 cm and 7.65 degrees. A third of today (30 cm) is not reachable with the 30 cm core. Ruling: no ground change in step 1; the owner sees the rings at the gate. Options for step 2: flatter site ground (changes where sites go) or a relaxed core rule.
  - Left for later: the site-dot lattice, the trail zig-zags, the ridge erosion lines.
  - Plan picture trails line check: Trails.Shot with the game's land seed and trail seed 192511744 prints `trunk 1, branches 11, sub-branches 5, deeper 0; ends: 9 sites, 2 side-quest and 2 dungeon PLACEHOLDERS, 3 landmarks; 4964 m`, equal to the game's MapCheck line (the first render printed 4995 m because it ran on a stale DLL from a reverted experiment; rebuilt at HEAD in e6ba763).
