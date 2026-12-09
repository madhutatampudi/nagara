# World 1 Hill City Implementation Plan

> **For agentic workers:** REQUIRED SUB-SKILL: Use superpowers:subagent-driven-development (recommended) or superpowers:executing-plans to implement this plan task-by-task. Steps use checkbox (`- [ ]`) syntax for tracking.

**Goal:** Build the abandoned hill city on world 1's eastern ridge. It has a ruined wall, a broken market at the foot, an empty switchback street, and the bigger temple on the summit with a boss hall and a back entrance. It is placed in the game from a hand-laid layout.

**Architecture:** Blender builds a kit of ruined city pieces and the bigger temple with the existing POI tools (`poi_kit.py`, `poi_check.py`, `run_poi.ps1`). C++ adds the city to world 1's land plan as data and shapes the ridge into terraces as a pure, tested height pass, then exports those heights. Blender lays the city out by hand on the exported heights. Unreal imports the pieces and turns the layout into a data asset. The map generator places it with instanced meshes.

**Tech Stack:** Blender 5.2 Python (headless via `run_poi.ps1`), Unreal 5.8 C++ (`Nagara` module, automation tests), Unreal Python (`-run=pythonscript`).

**Spec:** `Docs/Design/2026-12-01-world1-hill-city-temple-design.md` (APPROVED 2026-12-01). Parent: `Docs/Design/2026-11-29-world1-dungeon-places-design.md` (unchanged except place 5).

## Global Constraints

- About a 30 s walk at the run speed (450 cm/s) from the market edge to the temple doors: 120-150 m of street, a climb of 25-30 m.
- Street 4-6 m wide; houses: 20-30 shells, walk-in only 2-4 m (doorways and broken corners), no full interiors.
- Market: open, roughly level, 30-40 m across. No vendors, people, banners, fires or lit braziers anywhere in the city.
- Wall: about 500 m (owner-approved change 2026-12-01: about 600 m) around the whole city, 8-12 m where standing, towers at corners and turns, a main gate (market), a back gate (summit far side), 3-5 walkable breaches; elsewhere it blocks; its top can't be reached.
- Temple: 40-45 m to the tower top; boss hall clear floor about 25 x 25 m, pillars only at the edge, headroom 8 m or more; sanctum behind it with an empty pedestal (no deity); back door actor (blocking until `Open()`).
- Enemies: random camps and encounters never spawn inside the city footprint; the city has 2-4 climb enemies (existing raider/elite) at street turns, chosen per run; 3-4 marked boss-add points in the hall, not spawned by this plan.
- Footprint: an oriented rectangle about 150 x 110 m (owner-approved change 2026-12-01: about 200 x 110 m, so the temple fits whole; market moved 17 m down the axis) with a 30 m blend band. World 1 outside it and worlds 2-5 are unchanged; the spot may move up to 40 m, keeping 140 m spacing to other landmarks.
- Budgets: video memory +150 MB at most at peak; temple main body 800k triangles at most; kit piece 60k at most; 3,000 kit instances at most; Rust texture set 2K; layout build time +300 ms at most.
- Materials: existing roles (Stone, StoneTrim, Rock, Gold, Wood, Cloth, Ivy) plus a new Rust role; at most 6 slots per mesh.
- Anti copy-paste: no two neighbouring houses share mesh variant and yaw; repeats vary rotation, damage and moss.
- All names are PLACEHOLDER (comment them so).
- Owner gate after Tasks 1, 2, 4, 5 and 6: stop until the owner says OK. Every task updates `CHANGELOG.md` and `Docs/OpenChecks.md` (owed items).

## Review Focus

1. **The hero snags on stalls, rubble or house corners in the street.** Expect a smooth walk up the middle of the street. Covered by the Task 4 walk-line check (no blocking hull within 1.5 m of the street centreline) and the Task 6 scripted walk (no stall over 2 s).
2. **Gaps between wall pieces where the wall steps down the slope.** Expect the only ways in to be the gates and breaches. Covered by the Task 4 `wall_closed` check and the Task 6 `CityWall` stage, which walks the wall's outside.
3. **The camera clips through house walls or the hall ceiling.** Expect a readable view on the street and in the fight. Covered by the street-width check (4 m minimum, Task 4) and the hall headroom check (Task 2).
4. **A trail seed whose trail ends somewhere other than the main gate.** Expect every run to arrive at the market. Covered by `Plan.LandmarkTrails` over seeds 1-50 with the city landmark (Task 3).
5. **The temple shredding on the 4 GB laptop because Nanite streaming runs short of memory** (seen in C82). Expect the temple to draw whole. Covered by the Task 6 summit and 300 m screenshots, taken with apps closed and the VideoMem stage.

---

### Task 1: City kit pieces (market, houses, wall), then GATE 1

**Files:**
- Create: `Nagara/Tools/Blender/poi_city_kit.py`: builders, one function per piece family (calls `poi_kit` primitives: `wall`, `platform`, `stairs`, `pillar`, `gate_arch`, `rubble`, `vine`, `moss_pad`, `paint_masks`, `export_poi`).
- Create: `Nagara/Tools/Blender/build_poi_city_kit.py`: builds and exports every piece.
- Modify: `Nagara/Tools/Blender/poi_check.py` (allow slot `Rust`; per-piece triangle cap 60k; new `--kit` mode with a short per-piece check list).
- Modify: `Nagara/Tools/Blender/poi_kit.py:37` `preview_material` (Rust: brown-orange, rough).

**Interfaces:**
- Produces: FBX `Downloads/Blender/POI/SM_City_<Family>_<Variant>.fbx` with pivot at ground level, front along -X. Families and minimum variants:
  - `House_S/M/L/XL` x3 (whole, half-fallen, roofless);
  - `Stall` x3; `Awning` x2; `Cart` x2;
  - `Scale`, `PotSet`, `Chains`, `Fountain`;
  - `StreetStair` (2 m rise); `StreetRamp`; `TerraceWall` x2; `Paving` x2;
  - `Wall_Straight` x4 (whole, worn to stump, cracked, leaning); `Wall_Slope` x2; `Wall_Breach` x2 (with rubble ramp); `Wall_Tower` x2; `Gate_Main`; `Gate_Back`.
- Produces: `POI_CHECK <name> PASS|FAIL <reason>` lines (existing format).

- [ ] **Step 1: Add the failing checks.** In `poi_check.py`, add `check_kit(obj)`:
  - fails on more than 60,000 triangles, more than 6 slots, a slot outside the role list plus `Rust`, a pivot not at z = 0 ± 0.05 m, or no `UCX_` hull;
  - for `Wall_*`, fails if the hull's top is lower than 3 m (it must block);
  - for `Wall_Breach`, fails if no walk line over the rubble keeps every rise at 0.26 m or less;
  - for `House_*`, fails if a doorway walk-in is deeper than 4 m.
- [ ] **Step 2: Run it on an empty kit and confirm it fails.** Run `Tools/Blender/run_poi.ps1 -Build build_poi_city_kit.py -Check SM_City_*`. Expected: `BLENDER_EXIT 1` (the build script and the pieces don't exist yet).
- [ ] **Step 3: Write `poi_city_kit.py` and `build_poi_city_kit.py`.**
  - Market metal (scale, chains, cart fittings, pot rims) uses `Rust`. Cloth is torn, with missing panels.
  - Moss is heavy: call `paint_masks` with moss on upward faces and joints at least as strong as the temple's.
  - Every family's variants differ in silhouette, not just texture.
- [ ] **Step 4: Run the checks and confirm they pass.** Same command. Expected: every piece prints `POI_CHECK ... PASS` and `BLENDER_EXIT 0`.
- [ ] **Step 5: Render and review.** Run `run_poi.ps1 -Render` for a lineup of each family (front and three-quarter, with a 1.8 m figure). Review with game-visual-qa (shrink to 1024 px or smaller, 6 images at most).
- [ ] **Step 6: Commit.** Commit the scripts with a CHANGELOG entry (what was checked; renders in `Saved/Review/poi/city_kit/`).
- [ ] **Step 7: GATE 1.** Show the owner the lineups. Stop until OK.

### Task 2: The bigger temple with the boss hall, then GATE 2

**Files:**
- Modify: `Nagara/Tools/Blender/build_poi_temple.py`:
  - scale up to 40-45 m;
  - the hall becomes the arena; add a back door opening, side porches, more carving bands, more mini-towers in the shikhara cascade, and statue niches (no deities).
- Create: in `build_poi_city_kit.py`, `SM_City_Shrine` x3 and `SM_City_Niche` x2 (repeated temple details split out of the main body).
- Modify: `Nagara/Tools/Blender/poi_check.py` (temple checks below).

**Interfaces:**
- Produces: `SM_POI_GrandTemple.fbx`, same name, so `poi_import.py` replaces it. Empties exported as `SOCKET_BackDoor`, `SOCKET_BossAdd_1..4` and `SOCKET_HallCentre` (positions read by Task 4).

- [ ] **Step 1: Add the failing temple checks.** In `poi_check.py`, for `SM_POI_GrandTemple`:
  - the tower top is between 40 and 45 m;
  - a 25 x 25 m rectangle centred on `SOCKET_HallCentre` has no hull inside it and a level floor (±0.1 m);
  - the headroom over that rectangle is 8 m or more;
  - a walk line from the front door through the hall reaches `SOCKET_BackDoor` with every rise at 0.26 m or less and 2.2 m of headroom;
  - the main body has 800,000 triangles or fewer;
  - all four `SOCKET_BossAdd_*` sockets exist on the hall floor.
- [ ] **Step 2: Run the checks on the current temple and confirm they fail.** Run `run_poi.ps1 -Check SM_POI_GrandTemple`. Expected: FAIL on height and hall size.
- [ ] **Step 3: Rebuild the temple in `build_poi_temple.py`.** Keep the existing front route (stair, porch, 7 m doorway) at the new scale. The sanctum sits behind the hall; its pedestal stays empty.
- [ ] **Step 4: Run the checks and confirm they pass.** Run `run_poi.ps1 -Build build_poi_temple.py,build_poi_city_kit.py -Check SM_POI_GrandTemple,SM_City_Shrine*,SM_City_Niche*`. Expected: all PASS.
- [ ] **Step 5: Render.** Front, three-quarter, back (the back entrance), top, and inside the hall with a figure. Review the renders.
- [ ] **Step 6: Commit,** with a CHANGELOG entry.
- [ ] **Step 7: GATE 2.** Stop until OK.

### Task 3: The city in world 1's plan, the terraced ground, and the height export

**Files:**
- Modify: `Nagara/Source/Nagara/World/NagaraLandPlan.h`:
  - add `HillCity` to `ENagaraLandmarkId`;
  - add `FNagaraPlannedCity` and `FNagaraLandPlan::City`.
- Modify: `Nagara/Source/Nagara/World/NagaraWorldPlans.cpp` (`MakeWorld1Plan`: the city and its landmark).
- Create: `Nagara/Source/Nagara/World/NagaraTerrainCity.cpp` (`NagaraTerrain::ApplyCityTerraces`, `NagaraTerrain::IsInsideCity`, `NagaraTerrain::CityLocalFrame`).
- Modify: `Nagara/Source/Nagara/World/NagaraTerrain.h` (declarations).
- Modify: the terrain build, so `ApplyCityTerraces` runs as the **last** height pass (after erosion and trail carving). The implementer finds the call site in `NagaraTerrain.cpp`, `BuildTerrain`.
- Test: `Nagara/Source/Nagara/Tests/NagaraLandPlanTests.cpp`.

**Interfaces:**
- Produces:
```cpp
struct FNagaraCityTerrace { float Along = 0.f; /** cm from the market edge, up the slope */ float Height = 0.f; /** cm above the market */ };
struct FNagaraPlannedCity
{
	bool bSet = false;
	FVector2D Market = FVector2D::ZeroVector;   // fractions: centre of the main gate (the trail end)
	FVector2D Summit = FVector2D::ZeroVector;   // fractions: temple centre; Market->Summit is the long axis
	float Width = 11000.f;                      // cm across the slope
	float BlendBand = 3000.f;                   // cm
	TArray<FNagaraCityTerrace> Terraces;        // ascending Along; the last one is the summit
};
NAGARA_API void NagaraTerrain::ApplyCityTerraces(FNagaraTerrain& T);
NAGARA_API bool NagaraTerrain::IsInsideCity(const FNagaraTerrain& T, const FVector2D& Local, float Margin = 0.f);
NAGARA_API FTransform NagaraTerrain::CityLocalFrame(const FNagaraTerrain& T); // origin: the market at ground height; +X toward the summit
```
- Produces: the console command `nagara.ExportCityHeights`, which writes `D:/AI/Game/Downloads/Blender/POI/world1_city_heights.json` (`{"cell_cm":100,"origin":[x,y,z],"yaw_deg":..,"w":..,"h":..,"z":[...]}`) in the city frame, covering the footprint plus the blend band.

- [ ] **Step 1: Write the failing test `Nagara.World.Plan.CityTerraces`.** For world 1 at terrain seed 1:
  - each terrace's ground is level within ±30 cm away from its edges;
  - summit minus market is between 2,500 and 3,000 cm;
  - the market terrace is 3,000-4,000 cm across;
  - every footprint sample is inside the outline and not in water;
  - the city's Spot is 14,000 cm or more from every other landmark;
  - outside the footprint plus the blend band, heights equal a build with `City.bSet = false`, exactly.
- [ ] **Step 2: Extend `Nagara.World.Plan.LandmarkTrails`.** Over trail seeds 1-50, a trail ends within 10 m of `City.Market`. Extend `Plan.OthersUnchanged` so worlds 2-5 are unchanged with the city present.
- [ ] **Step 3: Run the tests and confirm they fail.** Run `UnrealEditor-Cmd.exe Nagara.uproject "-ExecCmds=Automation RunTests Nagara.World.Plan" "-TestExit=Automation Test Queue Empty" -nullrhi -unattended`. Expected: `CityTerraces` FAIL (no city).
- [ ] **Step 4: Implement the plan data and the terraces.**
  - Put the city in `MakeWorld1Plan` with the summit near (0.72, -0.16) on ridge 3 and the market downslope to the south. Choose a spot by a survey (the same way as `Plan.LandmarkSurvey`), and move it at most 40 m.
  - Use 4 terraces: market at 0; street levels at about +800 and +1,600 cm; summit at +2,500 to +3,000 cm.
  - Raise ridge 3 or the summit if the natural rise is short.
  - Add the `HillCity` landmark: Spot = `City.Market`, Approach 15 m outside the main gate, FootprintRadius 9,000.
- [ ] **Step 5: Run the tests and confirm they pass.** Same command. Expected: all `Nagara.World.Plan.*` pass, including `LandmarkSurvey` and `BuildTime`.
- [ ] **Step 6: Run the export.** Run the world 1 map with `-ExecCmds="nagara.ExportCityHeights"`. Expected: the JSON exists, and its summit-minus-market difference matches the test.
- [ ] **Step 7: Commit,** with a CHANGELOG entry.

### Task 4: The city laid out by hand on the real ground, then GATE 3

**Files:**
- Create: `Nagara/Tools/Blender/city_layout_data.py`. This is the hand-laid layout: a list of `(piece, x, y, yaw, scale, tag)` in the city frame, in metres. Tags are `climb_spawn` (6-8 candidate points at street turns), `boss_add` (from the temple sockets), `door_back` and `temple`.
- Create: `Nagara/Tools/Blender/build_poi_city_layout.py`. It loads the heights JSON as a ground mesh, instances the kit and the temple from the layout, snaps each piece's base to the ground, and writes `D:/AI/Game/Downloads/Blender/POI/world1_city_layout.json` (`[{"mesh":"SM_City_House_M_2","loc_cm":[..],"yaw":..,"scale":..,"tag":""}]`).
- Modify: `Nagara/Tools/Blender/poi_check.py` (new `--city` checks).

**Interfaces:**
- Consumes: the Task 1 and 2 FBX files, and the Task 3 heights JSON.
- Produces: `world1_city_layout.json` (format above). Every Task 1 kit piece is used at least once.

- [ ] **Step 1: Write the failing `--city` checks.**
  - The street centreline (a polyline in `city_layout_data.py`) is 12,000-15,000 cm long, at least 400 cm wide along its length, with every rise at 0.26 m or less.
  - No blocking hull lies within 150 cm of the centreline.
  - `wall_closed`: walking around the footprint just outside the wall, the only openings at least 1 m wide are the 2 gates and 3-5 breaches.
  - Houses number 20-30, and no two neighbours share both mesh and yaw (±15°).
  - Instances number 3,000 or fewer.
  - The 6-8 `climb_spawn` points sit at street turns on the walkable ground.
  - The 4 `boss_add` points are in the hall.
- [ ] **Step 2: Run the checks on an empty layout and confirm they fail.**
- [ ] **Step 3: Write the layout by hand in `city_layout_data.py`.** Market at the main gate, switchback street with 2-3 turns, 1-2 dead-end lanes, houses on both sides, wall around, temple on the summit terrace with its shrines.
- [ ] **Step 4: Run the checks and confirm they pass.**
- [ ] **Step 5: Render.** Market, mid-climb, summit, top view, and the city from 300 m (temple over the wall). Review the renders.
- [ ] **Step 6: Commit** `city_layout_data.py`, the build script and the checks, with a CHANGELOG entry.
- [ ] **Step 7: GATE 3.** Stop until OK.

### Task 5: Import to Unreal, the Rust material and the layout asset, then GATE 4

**Files:**
- Create: `Nagara/Source/Nagara/World/NagaraCityLayout.h/.cpp`: `UNagaraCityLayout : UPrimaryDataAsset` with `TArray<FNagaraCityPiece> Pieces` (`TSoftObjectPtr<UStaticMesh> Mesh; FTransform Local; FName Tag;`).
- Create: `Nagara/Tools/Python/poi_city_import.py`. It reads `world1_city_layout.json` and writes `/Game/World/City/DA_World1City`.
- Modify: `Nagara/Tools/Python/poi_import.py`:
  - import `SM_City_*` into `/Game/World/City/`;
  - add the `Rust` role material (2K, built like the others: world-projected, moss from `POI_Mask`).
- Modify: `Nagara/Tools/Python/poi_preview_map.py` (a kit lineup and the new temple in `Test/Lvl_POIPreview`).

- [ ] **Step 1: Import.** Run `run_game.ps1 -Script poi_import.py`, then `-Script poi_city_import.py`. Expected: `POI_IMPORT DONE fails=0`, and the DA logs its piece count, equal to the JSON's.
- [ ] **Step 2: Build and compile Blueprints.** Expected: the build is clean and `CompileAllBlueprints` reports 0 errors.
- [ ] **Step 3: Take preview shots** in `Lvl_POIPreview`, in the foreground with apps closed: the temple, the hall inside, and the kit lineup. Look at them: no default checker material, and Rust reads as rust.
- [ ] **Step 4: Commit,** with a CHANGELOG entry.
- [ ] **Step 5: GATE 4.** Stop until OK.

### Task 6: Place the city in world 1, then GATE 5 (the owner plays it)

**Files:**
- Modify: `Nagara/Source/Nagara/World/NagaraMapGenerator.h/.cpp`:
  - add `UPROPERTY(EditAnywhere, Category="Models") TSoftObjectPtr<UNagaraCityLayout> CityLayout;`;
  - add `void BuildHillCity();`, called in world 1 when `Plan.City.bSet`. It places each piece at `CityLocalFrame * Local`, with one instanced mesh component per mesh. `temple` places `GrandTempleMesh`, and `door_back` spawns `ANagaraTempleDoor`.
- Create: `Nagara/Source/Nagara/World/NagaraTempleDoor.h/.cpp`: `ANagaraTempleDoor : AActor` with `UFUNCTION(BlueprintCallable) void Open();` and `bool IsOpen() const;`. Closed it blocks; open it is walkable.
- Modify: the camp and encounter spawning in `NagaraMapGenerator.cpp`: skip any spot where `NagaraTerrain::IsInsideCity(T, Spot, 1000.f)`. Spawn 2-4 climb enemies at `climb_spawn` points chosen by the run seed (existing `ANagaraEnemy` raider; one may be the elite).
- Modify: `Nagara/Tools/Python/world_looks.py` (set `CityLayout` on `Lvl_ForestWorldV2`'s generator). Then rebake the world 1 navmesh.
- Modify: the map check (`NagaraMapGenerator.cpp`, beside `NavReach`). Add stages `City` and `CityWall`, and NavReach targets at the market, mid-street, the summit and the hall centre.
- Test: `Nagara/Source/Nagara/Tests/NagaraLandPlanTests.cpp` (`Nagara.World.Plan.CitySpawns`).

- [ ] **Step 1: Write the failing unit test `Nagara.World.Plan.CitySpawns`.** Over seeds 1-20, using the pure spawn-spot picker, no camp or encounter spot satisfies `IsInsideCity(…, 1000)`, and the climb picker returns 2-4 distinct points from the candidates.
- [ ] **Step 2: Write the failing map-check stages.**
  - `City`: teleport to the main gate, then walk the street polyline at full input. PASS when the temple door is reached in 25-35 s with no stall over 2 s, and the hall centre is reached on navmesh.
  - `CityWall`: sample the outside of the wall every 2 m and try to step in. PASS when the only entries are the gates and the breaches.
- [ ] **Step 3: Run them and confirm they fail.** Run `run_game.ps1 -Check /Game/Maps/Lvl_ForestWorldV2 -Flag NagaraMapCheck -Extra "-NagaraWorld=1 -NagaraSeed=1234"`. Expected: `City` FAIL (no city).
- [ ] **Step 4: Implement the placement, the door, the spawn rules and the stages.**
  - Mood: low mist cards on the summit terrace (the existing mist material), no fire lights in the city, and a soft fill light in the hall so its floor reads.
  - Then run `world_looks.py` and rebake the navmesh (`run_game.ps1 -Nav /Game/Maps/Lvl_ForestWorldV2`).
- [ ] **Step 5: Run everything and confirm it passes.**
  - Unit tests `Nagara.World.Plan.*` pass.
  - The map check passes all stages, with `VideoMem` peak no more than +150 MB over today's world 1 run and `Layout` no more than +300 ms over today's run. Record both baselines first, on the same machine, with apps closed.
  - Run the map check 3 times (enemy AI involved), with seeds 1234, 7 and 42.
- [ ] **Step 6: Take screenshots and look at them,** with apps closed: the wall and main gate on approach, the market, mid-climb, the summit, inside the hall, and the city from 300 m. Check the temple draws whole and nothing floats or sinks (game-map-asset-fixer codes).
- [ ] **Step 7: Commit,** with a CHANGELOG entry (verified and not verified) and OpenChecks for anything owed.
- [ ] **Step 8: GATE 5.** The owner plays world 1 to the temple. Stop until OK. Next: the boss design (separate).
