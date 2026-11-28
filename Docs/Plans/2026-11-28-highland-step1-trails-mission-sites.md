# Highland step 1: trails step 2 and mission site slots — implementation plan

> **For agentic workers:** REQUIRED SUB-SKILL: Use superpowers:subagent-driven-development (recommended) or superpowers:executing-plans to implement this plan task-by-task. Steps use checkbox (`- [ ]`) syntax for tracking.

**Goal:** In world 1 (Highland Valley), dress the branching trails with rock clusters at bends and forks instead of the old wall lining, and turn the trail ends into the five mission sites (bounty, rescue, cave, shrine trial, two cache hunts), marked with placeholders.

**Architecture:** Two pure rule functions, both unit-tested: one finds where rock clusters go (`NagaraTerrain::TrailRockClusterSpots`), the other assigns mission kinds to trail ends and finds cache spots (`NagaraMissions::AssignSites`). The map generator calls them only for layouts flagged `bMissions` (world 1), places the meshes, and logs a `NAGARA_MISSIONS` line. A new `-NagaraTrailShot` tour takes screenshots for the look review.

**Tech Stack:** UE 5.8 C++, Unreal Automation tests, existing `ANagaraMapGenerator` instance helpers.

**Spec:** `Docs/Design/2026-11-28-highland-missions-loot-cave-design.md` (sections "Design 1" and "Design 2", the trail-end assignment only; mission gameplay is step 3). Also `Docs/Design/2026-11-28-branching-trails-design.md` step 2.

## Global Constraints

- World 1 only: worlds 2-5 must build exactly as before (same instance count for the same seeds).
- Story mode and `-NagaraSeed` raw-seed worlds are untouched (they have no trails: `Spec.Trails.Seed == 0`).
- Names are PLACEHOLDER; no story text.
- Build time and video memory of world 1: measured before and after; more than 10% worse stops the step.
- Build with the editor closed. Run game commands from PowerShell (`Tools/build_and_test.ps1`, `Tools/run_game.ps1`), not Git Bash.
- Every new test is seen failing once before it passes.
- Do not edit `Source/Nagara/Variant_*`.

## Review Focus

1. A trail seed where only 1 side-quest end is placed (as C71 saw in world 2): all five mission kinds must still get a site through the fallback. Covered by the 50-seed test in Task 2.
2. A rock cluster on the tread, in water, or across a clearing's mouth would block walking or the navmesh. Covered by the spot rules tested in Task 1 and by MapCheck NavReach in Task 5.
3. A cache spot that can't be reached (on a ledge or behind the outline). Covered by the walk check in Task 2.
4. Same trail seed gives a different result (non-determinism makes bugs unrepeatable). Covered by determinism tests in Tasks 1 and 2.
5. Worlds 2-5 changed by accident. Covered by the instance-count comparison in Task 5.

---

### Task 0: Baseline numbers

- [ ] **Step 1:** Build and run the unit tests: `Tools/build_and_test.ps1 -Tests Nagara`. Expected: build clean, all tests pass (96 of 96 last time). Record the count.
- [ ] **Step 2:** Run `Tools/run_game.ps1 -Check /Game/Maps/Lvl_ForestWorldV2 -Flag NagaraMapCheck -Extra "-NagaraWorld=1"` twice, and once with `-NagaraWorld=2`. From the log, record the world 1 Layout `built in N ms`, `N instances`, the VideoMem peak, and world 2's instance count and its `NAGARA_TRAILS` line, so the same seeds can be compared after. Do not type while a check runs (C72 item 3).
- [ ] **Step 3:** Write the numbers in the plan's notes at the bottom of this file.

### Task 1: Rock-cluster spots (pure rule)

**Files:**
- Modify: `Source/Nagara/World/NagaraTerrain.h` (beside `PlanTrailNetwork`, around line 489)
- Modify: `Source/Nagara/World/NagaraTerrainTrails.cpp`
- Test: `Source/Nagara/Tests/NagaraTrailsTests.cpp`

**Interfaces:**
- Produces:
```cpp
enum class ENagaraRockSpotKind : uint8 { Bend, Fork };
struct FNagaraRockClusterSpot
{
	FVector2D Local;          // cluster centre, terrain local cm
	FVector2D Outward;        // unit vector from the tread towards the cluster
	float Radius = 0.f;       // cm, 150..300
	ENagaraRockSpotKind Kind = ENagaraRockSpotKind::Bend;
};
namespace NagaraTerrain
{
	NAGARA_API TArray<FNagaraRockClusterSpot> TrailRockClusterSpots(const FNagaraTerrain& T, int32 MaxSpots = 40);
}
```

Rules (values to use):
- **Bend:** at trail point i, the heading change between the chord from the point about 12 m before to i and the chord from i to the point about 12 m after is over 35 degrees. Keep the sharpest point of each run of such points. The cluster goes on the **outside** of the bend, at `HalfWidth + 150..350` cm from the centre line.
- **Fork:** for every trail with `Parent != INDEX_NONE`, one spot on each side of the branch, about 8 m along it from `Points[0]`, at `HalfWidth + 250` cm.
- **Every spot:** `SampleTrailEdgeDistance >= 100` (off every tread); dry (`SampleWaterDepth <= 0`); slope at most 35 degrees; `SampleEdgeDistance >= 1500` (inside the outline); at least `EndClearingRadius + EndClearingBlend` from every trail end's last point; at least 1500 cm from any other spot; at most `MaxSpots`. When there are more candidates, forks come first, then bends from sharpest to gentlest.
- Empty when `T.Trails` is empty.

- [ ] **Step 1: Write the failing test** `Nagara.World.Trails.RockClusters`. Build world 1's terrain exactly as `Nagara.World.Trails.Network` does, for trail seeds 1, 2, 3 and 3333. Assert for each:
  - `Spots.Num() >= 4 && Spots.Num() <= 40`;
  - every spot has `SampleTrailEdgeDistance(T, S.Local) >= 100.f`, `SampleWaterDepth(T, S.Local) <= 0.f` and `SlopeDegAt(T, S.Local) <= 35.f`;
  - all pairs are at least 1500 cm apart;
  - no spot is within `EndClearingRadius + EndClearingBlend` of any trail end;
  - at least 80% of branches (`Parent != INDEX_NONE`) have a `Fork` spot within 1500 cm of their `Points[0]`;
  - calling it twice gives identical spots (determinism);
  - for a terrain with trails off (`Spec.Trails.Seed = 0`), the result is empty.
- [ ] **Step 2: Run it and confirm it fails:** `Tools/build_and_test.ps1 -Tests Nagara.World.Trails.RockClusters`. Expected: compile error (`TrailRockClusterSpots` not declared).
- [ ] **Step 3: Implement `TrailRockClusterSpots`** in `NagaraTerrainTrails.cpp`. Use `FRandomStream(T.Spec.Trails.Seed * 977 + 13)` for the offsets and radii (150-300 cm).
- [ ] **Step 4: Run** `Tools/build_and_test.ps1 -Tests Nagara.World.Trails`. Expected: 5 of 5 PASS.
- [ ] **Step 5: Commit:** "Trails: rock-cluster spots at bends and forks (rule + test)".

### Task 2: Mission site assignment (pure rule)

**Files:**
- Create: `Source/Nagara/World/NagaraMissionSites.h`, `Source/Nagara/World/NagaraMissionSites.cpp`
- Test: create `Source/Nagara/Tests/NagaraMissionSitesTests.cpp`

**Interfaces:**
- Consumes: `FNagaraTerrain::Trails` (`FNagaraTrail::End`, `Points`), `NagaraTerrain::SampleWaterDepth`, `SlopeDegAt`, `SampleEdgeDistance`, and the walk check `ValidateTrails` uses for "ends reachable" (reuse that function; expose it in `NagaraTerrain.h` if it is file-local).
- Produces:
```cpp
enum class ENagaraMissionKind : uint8 { Bounty, Rescue, Cave, CacheHunt, ShrineTrial };
struct FNagaraMissionSite
{
	ENagaraMissionKind Kind = ENagaraMissionKind::Bounty;
	FVector2D Local;                  // centre of the site
	int32 TrailIndex = INDEX_NONE;    // the trail it ends (caches: the nearest trail)
	FVector2D ClueLocal;              // caches only: the point on the nearest trail where the clue stone stands
};
namespace NagaraMissions
{
	NAGARA_API TArray<FNagaraMissionSite> AssignSites(const FNagaraTerrain& T, int32 TrailSeed);
	NAGARA_API FString Validate(const FNagaraTerrain& T, const TArray<FNagaraMissionSite>& Sites); // empty = valid
	NAGARA_API const TCHAR* KindName(ENagaraMissionKind Kind);   // "Bounty", "Rescue", "Cave", "CacheHunt", "ShrineTrial"
	NAGARA_API FString Describe(const TArray<FNagaraMissionSite>& Sites); // one log line
}
```

Rules:
- `FRandomStream Rng(TrailSeed * 31 + 7)`.
- **Dungeon ends** (in trail index order): `Rng` picks one for the Cave and one for the Bounty. If there is only one dungeon end, it becomes the Cave, and the Bounty takes the fallback below.
- **Side-quest ends:** `Rng` picks one for the Rescue and one for the ShrineTrial.
- **Fallback for a missing kind:** use the `Site` trail end (`ENagaraTrailEnd::Site`) farthest from the start that isn't already used and whose site is a `Clearing` or `Camp` chunk. A Rescue prefers a `Camp`. If none is left, `Validate` reports the missing kind.
- **Caches (2):** try up to 600 random points. Each must be:
  - 4000 to 12000 cm from the nearest trail centre line, measured exactly over the trail points, because `TrailCentreDistance` stops at 40 m;
  - dry, with a slope at most 30 degrees, and `SampleEdgeDistance >= 1500`;
  - reachable by the walk check;
  - at least 6000 cm from every other site, trail end and camp site.

  `ClueLocal` is the nearest trail point.
- `Validate` checks: exactly one each of Bounty, Rescue, Cave and ShrineTrial, and two CacheHunt; no two sites closer than 6000 cm; the Cave sits on a `Dungeon` end.

- [ ] **Step 1: Write the failing tests:**
  - `Nagara.World.Missions.Assign`: world 1's terrain as in the trails tests, trail seeds 1..50. For each: `Validate(T, Sites).IsEmpty()`; `Sites.Num() == 6`; each cache is 4000-12000 cm from the nearest trail and reachable.
  - `Nagara.World.Missions.Determinism`: the same seed gives identical sites, and seed 1 and seed 2 differ.
  - `Nagara.World.Missions.Fallback`: copy a seed-1 terrain, change one `SideQuest` end to `None`, and `Validate` is still empty (the fallback filled it).
- [ ] **Step 2: Run and confirm they fail:** `Tools/build_and_test.ps1 -Tests Nagara.World.Missions`. Expected: compile error.
- [ ] **Step 3: Implement** `NagaraMissionSites.cpp`.
- [ ] **Step 4: Run** `Tools/build_and_test.ps1 -Tests Nagara.World`. Expected: all PASS. If any of the 50 seeds has no dungeon end, fix the trail planner (raise the dungeon tries or the reach) instead of the test, and keep that seed in the test.
- [ ] **Step 5: Commit:** "Missions: assign the five mission kinds to world trail ends (rule + tests)".

### Task 3: Dress world 1 (generator)

**Files:**
- Modify: `Source/Nagara/World/NagaraWorlds.h` and `.cpp` (`FNagaraWorldLayout`: add `bool bMissions = false;`, true for layout 1 only)
- Modify: `Source/Nagara/World/NagaraMapGenerator.h` and `.cpp` (`BuildWorldV2` around line 3285; scenic-trail dressing around line 3729)
- Test: `Source/Nagara/Tests/NagaraWorldsTests.cpp`

**Interfaces:**
- Consumes: Task 1 `TrailRockClusterSpots`, Task 2 `AssignSites` and `Describe`.
- Produces: `const TArray<FNagaraMissionSite>& ANagaraMapGenerator::GetMissionSites() const` (empty unless world 1), for step 3's mission actors and the HUD.

- [ ] **Step 1: Write the failing test** `Nagara.World.Layouts.MissionsWorld1Only`: `NagaraWorlds::Get(1).bMissions` is true, and layouts 2-5 are false.
- [ ] **Step 2: Run** `Tools/build_and_test.ps1 -Tests Nagara.World.Layouts`. Expected: compile error, then FAIL once the field exists with its default.
- [ ] **Step 3: Implement:**
  - **In `BuildWorldV2`:** when the current layout has `bMissions` and `T.Trails.Num() > 0`, set `MissionSites = NagaraMissions::AssignSites(T, TrailSeed)` and log `NAGARA_MISSIONS <Describe> [missions valid | <problem>]`. Otherwise clear `MissionSites`.
  - **In the dressing:** when `MissionSites` isn't empty, skip `AddMountainPassDressing` for the scenic trails (the lining), and call the two new functions below.
  - **New `void AddTrailRockClusters(const FNagaraTerrain& T)`:** each spot gets 3-7 rocks from the current world's rock list (fall back to `RockMeshes`).
    - One large rock, 150-260 cm tall, placed `Radius * 0.3` outward. The rest are 40-120 cm, scattered within `Radius`.
    - Each rock is sunk 15% of its height, with random yaw. Large rocks collide; small rocks don't.
    - Seed: `T.Spec.Trails.Seed * 613 + 71`.
  - **New `void AddMissionSiteMarkers()`:**
    - Each site gets a PLACEHOLDER marker: a 300 cm upright rock from the formation rock list, at the site's edge facing the trail.
    - Each cache gets `AddCairn` at `ClueLocal` (the clue stone) and a small rock pile at the cache.
    - The real mission actors replace these in step 3.
- [ ] **Step 4: Run** `Tools/build_and_test.ps1 -Tests Nagara`. Expected: all PASS, the build count + new tests. Then run `CompileAllBlueprints`. Expected: 0 errors.
- [ ] **Step 5: Commit:** "World 1: rock clusters at trail bends and forks, lining removed, mission site markers".

### Task 4: `-NagaraTrailShot` tour

**Files:**
- Modify: `Source/Nagara/World/NagaraMapGenerator.h` and `.cpp` (next to `bClosedShots`, line 406 and the tour around line 567)

- [ ] **Step 1: Implement** a `bTrailShots` tour (`-NagaraTrailShot`), built the same way as the `-NagaraClosedShot` tour, using the same capture and folder (`-NagaraShotDir`).
  - **Stops, 6 s each:** the sharpest Bend spot, the first Fork spot, each of the 6 mission sites, and one cache's clue stone.
  - **Camera:** 12 m back from the target along the trail, 4 m up, looking at it.
  - Exit when done. The tour is skipped when `MissionSites` is empty.
- [ ] **Step 2: Run** `Tools/run_game.ps1 -Check /Game/Maps/Lvl_ForestWorldV2 -Flag NagaraTrailShot -Extra "-NagaraWorld=1 -NagaraShotDir=D:/AI/Game/Nagara/Saved/Review/trails_w1"`. Expected: 9 PNGs, and the log has `NAGARA_MISSIONS ... [missions valid]`.
- [ ] **Step 3: Commit:** "Trail shot tour for the look review".

### Task 5: Verify and report

- [ ] **Step 1:** Run `MapCheck -NagaraWorld=1` three times (enemy AI and C65). Expected: Paths, Streaming, Perf (≥28 fps), NavReach (all sites), NavLag, Ford, NextLevel, DeathLoop and VideoMem PASS. Layout build time and VideoMem must be within 10% of the Task 0 numbers; the known 5000 ms limit is still failing (C71). Camp may flake, so count its passes.
- [ ] **Step 2:** Run `MapCheck -NagaraWorld=2` once. Expected: the same instance count and the same `NAGARA_TRAILS` line as in Task 0 (world 2 unchanged).
- [ ] **Step 3:** Shrink the 9 shots (`shrink_shots.ps1`, max 1024 px) and give them to `visual-scout`, with the codes SCALE, FLOAT, CLUTTER, STYLE and GAP, plus this question: "do the rock clusters look placed by hand, not in a line?". Fix FLOAT or SCALE problems and rerun the shots once.
- [ ] **Step 4:** Add a CHANGELOG entry (what was verified and what wasn't), update `Docs/OpenChecks.md`: C71 step 2 done, new open items, and add a row for any skip. Set the branching-trails design's step 2 status to built (world 1 only).
- [ ] **Step 5:** Commit: "Highland step 1 verified: checks, shots, changelog".
- [ ] **Step 6:** Show the owner the shots and the numbers, and wait for their OK before step 2 (loot).

## Notes (filled in while building)

- Baseline (Task 0, 2026-11-28): build clean; unit tests `Nagara` 96 of 96 (66.7 min).
  - World 1, random trail seeds, twice: 14/15 each. Layout FAIL is the known 5000 ms limit (C71): 6125 ms / 647,031 instances, then 5557 ms / 649,007. VideoMem peaks: 2877 / 3106 MB, then 2906 / 3075 MB.
  - World 1, pinned (`-NagaraWorld=1 -NagaraSeed=192511744`): 5673 ms, 647,031 instances (the same count as its random run), VideoMem 2879 / 3107 MB, 14/15. The same seed's build time varies about 8% from run to run.
  - World 2, pinned (`-NagaraWorld=2 -NagaraSeed=59659967`), twice identical: L1 Layout PASS 3302 ms, 357,306 instances, `NAGARA_TRAILS trails seed 59659967: trunk 1, branches 7, sub-branches 9, deeper 0; ends: 12 sites, 2 side-quest and 2 dungeon PLACEHOLDERS; 5095 m [trails valid]`. (Its next level, L2, fails the 5000 ms limit at 5508-5792 ms, also C71.)
  - Task 5 compares on these pinned seeds: trail seeds change on every visit.
