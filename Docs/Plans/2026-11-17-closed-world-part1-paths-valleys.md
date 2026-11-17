# Closed world, part 1: finish C42, then the path network and carved valleys (implementation plan)

> **For agentic workers:** REQUIRED SUB-SKILL: Use superpowers:subagent-driven-development (recommended) or superpowers:executing-plans to implement this plan task-by-task. Steps use checkbox (`- [ ]`) syntax for tracking.

**Goal:** Commit the unfinished C42 work on a clean footing, then make the v2 world a closed one: a winding main route and side branches carved as valleys through rocky hills, with saddle gaps and pocket clearings. These are the design's build step 0 and step 1. Stretch unloading, ground layers, waterfalls and side-quest pockets get their own plans after the owner has seen this step.

**Architecture:** Pure functions on `FNagaraTerrain` in one new focused file, `NagaraTerrainPaths.cpp` (path network, valley carving), called from `NagaraTerrain::Generate` after `ShapeOutside` and before `PlaceHills`, so hills and erosion still run on the carved ground. Data lives in new fields on `FNagaraTerrain`. The actor side only reads them. A new switch `FNagaraTerrainSpec::bClosedWorld` (**default false**, owner's 2026-11-17 decision: the current map stays the open world; story and endless maps set it true) leaves the open generator and its tests unchanged.

**Tech Stack:** Unreal Engine 5.8 C++, the Automation test framework, PowerShell tools in `Nagara/Tools/`.

**Spec:** `Docs/Design/2026-11-17-closed-world-paths-design.md` (sections 1, 2 and "Verification"). It builds on `2026-11-14-handmade-pieces-map-design.md` and `2026-11-14-map-generation-v2-design.md`.

## Global Constraints
- Deterministic from seed and level; every new random stream is derived from `Seed` and `T.Level`.
- Everything is generated from the seed. No handmade or baked maps.
- The walking limit stays 35°; climb limit 44°; the trap rule, two-route rule and site rules are unchanged (a branch that loops back counts as a second route).
- **Main route winds:** at least 120° of heading change per 300 m of path.
- **Branches:** 3 to 6 per level (a property), each ending in a pocket 40 to 70 m across; a few loop back to the main route.
- **Valley floor:** 12 to 30 m walkable, wider only at pockets and junctions.
- **Hills:** 15 to 60 m high beside the valley; walls steeper than the walkable limit; about one hill in four to six has a saddle 6 to 10 m wide, always walkable.
- Generation stays **under 5000 ms at level 1**. Over that, erosion is cut back, not the limit.
- Frame-rate goal is the 30 FPS cap less 2 (28) through `NagaraWorld::PerfGoalFps`. Video memory peak stays under the 3.1 GB budget, and loop 2 does not exceed loop 1 by more than 10% (`VideoMem`).
- Tunables are `UPROPERTY(EditAnywhere)` / spec fields with a unit comment (`.claude/rules/nagara-gameplay-code.md`). Rules are pure functions.
- No project-setting or plugin changes. No downloads. No story canon: quest names and loot are PLACEHOLDER.
- Never weaken a test to pass. A threshold that changes is changed in the open, in the CHANGELOG.
- Unique names for anonymous-namespace helpers (unity builds clash); avoid shadowed names (C4456/C4458 are errors).
- Run scripts from PowerShell, not Git Bash. After any map script, rebake the navmesh with `-Dynamic`. The editor and game must be closed before building.
- Do not edit files under `Variant_*`.

## Review Focus
1. **A seed makes a pocket or the goal unreachable on foot, or a walkable pit beside a valley.** Expected: validator rejects or fills it. Pinned by `Paths.Reachable` and `Paths.Seeds` (Task 2).
2. **A straight or near-straight main route** (short levels, narrow playable land). Expected: still at least the turning rate, or the seed is rejected. Pinned by `Paths.Winding` (Task 1).
3. **The valley carve cuts through the outline, the start pad or the goal knoll.** Expected: both ends stay 60 m inside and flat. Pinned by `Paths.EndsKept` (Task 2).
4. **Wetlands (water table) and Highland (mountain walls) fight the carve.** Expected: valleys still walkable, no unwalkable share over 5%. Pinned by running every Paths test on levels 1, 3, 4 and 8 (Task 2).
5. **A saddle opens a view or a route that breaks the hiding or the two-route rule.** Expected: saddles stay walkable and are logged for part 2. Pinned by `Paths.Saddles` (Task 2).

---

### Task 0: Finish and commit C42 (video-memory fix and mood)

**Files:**
- Modify: `CHANGELOG.md`, `Docs/OpenChecks.md` (C42 to Done, C41 stays)
- Existing uncommitted: `Nagara/Source/Nagara/World/NagaraBiome.*`, `NagaraMapGenerator.*`, `NagaraRunSubsystem.h`, 18 capped model textures, `Tools/Python/cap_model_textures.py`

**Interfaces:**
- Produces: a clean commit the rest of the plan starts from.

- [ ] **Step 1: Close the running game, then build and run the unit tests.** Run: `Nagara/Tools/build_and_test.ps1 -Tests Nagara` (PowerShell). Expected: build clean, all unit tests pass (65 or more). Read the real result, not the tail.
- [ ] **Step 2: Compile Blueprints.** Run the Blueprints command from `Game/CLAUDE.md`. Expected: 0 errors, 0 warnings, 0 failed to load.
- [ ] **Step 3: Prove `VideoMem` can fail.** `$env:NAGARA_MODEL_MAX="0"; run_game.ps1 -Script cap_model_textures.py`, then the level 1 map check. Expected: `VideoMem` FAIL. Then `$env:NAGARA_MODEL_MAX="2048"`, rerun the script. Never leave the cap off (assets are uncommitted: confirm 18 textures are capped again with `git status`).
- [ ] **Step 4: Map check and shots on levels 1 to 4** (seed 1234, 1080p, capped), shots into `Saved/Screenshots/2026-11-17-mood/`, at most 6 per pass. Expected: every level 14/14 with `VideoMem` passing; run level 1 and level 4 twice more (C41). Look at the shots with the `visual-scout` agent, say what looks wrong, and show the owner.
- [ ] **Step 5: CHANGELOG entry** (what was verified and what was not, failures and intermittent results in the open), update `Docs/OpenChecks.md`, then commit with the project's message style and the attribution line.

---

### Task 1: Path network (pure data)

**Files:**
- Create: `Nagara/Source/Nagara/World/NagaraTerrainPaths.cpp`, `Nagara/Source/Nagara/Tests/NagaraPathsTests.cpp`
- Modify: `Nagara/Source/Nagara/World/NagaraTerrain.h` (new types and spec fields below), `NagaraTerrain.cpp` (call the new pass; see Task 2)

**Interfaces:**
- Produces, in `NagaraTerrain.h`:
  - `struct FNagaraPath { bool bMain = false; TArray<FVector2D> Points; TArray<float> HalfWidth; int32 JoinsPath = -1; int32 Pocket = -1; };` (Points a point every 10 m, local space; HalfWidth is half the walkable floor in cm)
  - `struct FNagaraPocket { FVector2D Local = FVector2D::ZeroVector; float Radius = 0.f; float Height = 0.f; int32 Path = 0; };`
  - on `FNagaraTerrain`: `TArray<FNagaraPath> Paths; TArray<FNagaraPocket> Pockets; TArray<FVector2D> Saddles;`
  - on `FNagaraTerrainSpec` (all with unit comments): `bool bClosedWorld = false; int32 BranchesMin = 3, BranchesMax = 6; float ValleyHalfWidthMin = 600.f, ValleyHalfWidthMax = 1500.f; float PocketRadiusMin = 2000.f, PocketRadiusMax = 3500.f; float MinTurnDegPer300m = 120.f; float HillRiseMin = 1500.f, HillRiseMax = 6000.f; float SaddleShare = 0.2f; float SaddleWidthMin = 600.f, SaddleWidthMax = 1000.f;`
  - in namespace `NagaraTerrain`: `void BuildPaths(FNagaraTerrain& T, FRandomStream& Rng);` (fills `Paths` and `Pockets` only; changes no heights) and `NAGARA_API float DistanceToPath(const FNagaraTerrain& T, const FVector2D& Local, int32* OutPath = nullptr);`

- [ ] **Step 1: Write the failing tests** in `NagaraPathsTests.cpp`, flags like `NagaraHillsTestFlags`, on levels 1, 3, 4 and 8, seeds 1 to 10 (same helpers as `NagaraHillsTests.cpp`):
  - `Nagara.World.Paths.Deterministic`: `Generate(seed, level)` twice gives equal `Paths` points and `Pockets`.
  - `Nagara.World.Paths.MainRoute`: exactly one path has `bMain`; its first point is within 20 m of the start site and its last within 20 m of the goal site.
  - `Nagara.World.Paths.Winding`: along the main path, summed absolute heading change per 300 m of length is at least `Spec.MinTurnDegPer300m`; the path stays inside `IsPlayable` and 60 m from the outline.
  - `Nagara.World.Paths.Branches`: branch count (non-main paths with `Pocket >= 0`) is within `BranchesMin..BranchesMax`; every pocket's `Radius` is 20 to 35 m; at least one branch has `JoinsPath >= 0` (a loop) on levels 1 and 8.
- [ ] **Step 2: Run them.** `build_and_test.ps1 -Tests Nagara.World.Paths`. Expected: build error or FAIL (the types do not exist).
- [ ] **Step 3: Implement `BuildPaths`** in `NagaraTerrainPaths.cpp`: the main route is a Catmull-Rom spline through jittered waypoints between the start and goal sites, rejecting waypoints that leave the playable land; branches leave random main-route points at 60 to 120° and end in a pocket placed on playable land at least 80 m from other pockets; loops end at a point on another path. Random stream from `Seed`, `Level` and a constant, like `HillRng`.
- [ ] **Step 4: Implement `DistanceToPath`** (nearest segment, returns the path index through `OutPath`).
- [ ] **Step 5: Run the tests.** Expected: all four PASS on all level/seed pairs. Fix the generator, not the thresholds.
- [ ] **Step 6: Commit** ("Terrain: path network (main route, branches, pockets)").

---

### Task 2: Carve the valleys and saddles

**Files:**
- Modify: `NagaraTerrainPaths.cpp`, `NagaraTerrain.cpp` (the `Generate` order, around the `PlaceHills(T, HillRng)` call at line 1216), `NagaraTerrain.h`, `NagaraTerrainValidate.cpp` (soundness rules), `NagaraPathsTests.cpp`

**Interfaces:**
- Consumes: Task 1's `Paths`, `Pockets`, `DistanceToPath`.
- Produces: `void CarveValleys(FNagaraTerrain& T, FRandomStream& Rng);` in `NagaraTerrain`. It sets each sample's height from the distance `D` to the nearest path: the path's own ground height on the floor (`D` under `HalfWidth`), flat across the pocket disc, then a rise to `HillRise` (random per hill within the spec range) over a wall steeper than the climb limit, then scenery beyond. It fills `Saddles` (centre points) and leaves walkable ramps (under 35°, 6 to 10 m wide) at about `SaddleShare` of the walls. Runs only when `Spec.bClosedWorld`.

- [ ] **Step 1: Write the failing tests.**
  - `Paths.ValleyFloor`: at every 10th main and branch point (outside pockets and junctions) `ClassifyGround` is `Walk` across `HalfWidth`, and `2 * HalfWidth` is 12 to 30 m.
  - `Paths.WallsHold`: for path points not within 15 m of a `Saddles` entry, ground 40 m to each side is at least `HillRiseMin` (15 m) above the path and `ClassifyGround` is `Wall` somewhere between.
  - `Paths.Saddles`: `Saddles.Num()` is within 15% to 25% of the wall-hill count (spec: one in four to six); `FindWalkPath` crosses each saddle; saddle width is 6 to 10 m.
  - `Paths.Reachable`: `FindWalkPath` finds every pocket and the goal from the start.
  - `Paths.EndsKept`: start and goal sites stay flat pads and at least 60 m inside the outline after carving.
  - `Paths.Seeds`: seeds 1 to 100 on levels 1, 3, 4 and 8 have `Validate(T).IsEmpty()`, no `FindTrapPockets`, and `CountSeparateRoutes(T) >= 2` (counts reported with the existing "seeds 1-100" log style; the pass threshold is set after the first run and written in the CHANGELOG).
  - `Paths.Timing`: `Generate` on level 1 takes under 5000 ms.
- [ ] **Step 2: Run them.** Expected: FAIL.
- [ ] **Step 3: Implement `CarveValleys`** and call it in `Generate` after `BuildPaths` and `ShapeOutside`, before `PlaceHills` and `Erode`. With `bClosedWorld`, `PlaceHills` places hills only on the walls (small and medium on the wall and the rim, large for the screening wall) so the carved shape stays dominant; the existing `Hills.*` and other tests keep running on the open generator (`bClosedWorld = false`) unchanged; every `Paths.*` test sets `Spec.bClosedWorld = true` itself.
- [ ] **Step 4: Update `Validate`** so a pocket or the goal that is not reachable, or a path point on a wall, fails with a new message ("pocket N unreachable", "path crosses wall"). Add those two messages to the comment in `NagaraTerrain.h`.
- [ ] **Step 5: Run the whole suite** (`build_and_test.ps1 -Tests Nagara`). Expected: all tests pass, including the old ones. A failing old test is explained in the CHANGELOG, not weakened.
- [ ] **Step 6: Commit** ("Terrain: carved valleys, hills and saddles around the paths").

---

### Task 3: Previews, the map in the running game, and the owner's look

**Files:**
- Create: test `Nagara.World.Paths.Previews` (in `NagaraPathsTests.cpp`, writes only when `NAGARA_PREVIEWS=1`)
- Modify: `NagaraTerrainActor.cpp` only to read the new data for the ground (a worn-dirt tint along `Paths`, nothing else; no new textures here), `CHANGELOG.md`, `Docs/OpenChecks.md`

- [ ] **Step 1: Write `Paths.Previews`.** With `NAGARA_PREVIEWS=1`, write a top-down PNG for each of seeds 1 to 10 on levels 1 and 4 into `Saved/MapPreviews/2026-11-17-paths/` (height as grey, paths red, pockets yellow, saddles blue; `FImageUtils::PNGCompressImageArray`). Without the variable, it passes and writes nothing.
- [ ] **Step 2: Run it**, shrink the images to 1024 px with `shrink_shots.ps1`, look at six of them with the `visual-scout` agent. Check for a straight route, a maze look, valleys all the same width.
- [ ] **Step 3: Add the launch switch `-NagaraClosedWorld`** (read in the generator's `BeginPlay` like `-NagaraOldGround`; sets `Spec.bClosedWorld = true`) so the closed map can be generated, checked and photographed on the existing map without changing the open world. Then rebuild the v2 map and the navmesh if the map script changed anything (`NAGARA_WORLD_V2=1 run_game.ps1 -Script phase5_world_map.py`, then `-Nav /Game/Maps/Lvl_ForestWorldV2 -Dynamic`; never run the map script without the variable). Compile Blueprints.
- [ ] **Step 4: Map check** on levels 1 to 4 (seed 1234, 1080p) plus `-NagaraShot` tours into `Saved/Screenshots/2026-11-17-valleys/`. Expected: every stage passes. Say plainly what fails, including frame rate and `VideoMem`. Run any enemy-AI stage several times.
- [ ] **Step 5: Show the owner** (at most 6 shots and 4 previews, with one line each). Do not start part 2 until the owner says so.
- [ ] **Step 6: CHANGELOG** (verified, failed, not verified) and `Docs/OpenChecks.md` (new C-numbers for anything skipped: aimed shots of saddles and walls, level 5 to 7 coverage, the 100-seed pool rebuild, the Hills tests' new switch), then commit.

---

## Self-review
- **Spec coverage:** path network (Task 1), carving, saddles and the verification list for part 1: reachability, no walls across paths, no pits, two routes (Task 2); previews and the owner's look (Task 3). Stretches, hide test, pop-in test, texture layers, waterfalls and side-quest pockets are parts 2 to 5 and are NOT in this plan; the spec's build order puts them after the owner has seen part 1.
- **Open items for the builder:** the spline method, the valley and wall profile curves, the exact waypoint jitter, and the wall-hill count that `SaddleShare` is measured against (all proposed numbers are spec fields).
- **Rebuilding the 100-seed pool** is owed (added to OpenChecks in Task 3), because the ground generator changes.
