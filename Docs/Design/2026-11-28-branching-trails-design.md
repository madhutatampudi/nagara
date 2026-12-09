# Open worlds: a branching trail network from one start

**Date:** 2026-11-28 · **Status:** APPROVED by the owner 2026-11-28 with **new trails on each visit** (answer to the one question below). **Step 1 BUILT 2026-11-28. Step 2 BUILT 2026-11-28 for world 1 only** (owner's Highland Valley focus; worlds 2-5 keep their lining and have no clusters), awaiting the owner's look. Names of places are PLACEHOLDER.
**Owner's sketch:** `2026-11-28-branching-trails-owner-sketch.png` (one starting point, a trunk that splits into many paths and sub-paths; ends marked "ransom side quest", "small group of enemies", "cave and underground dungeon mission").
**Part of:** the "paths: the main trail and side trails" layer of `2026-11-27-five-authored-worlds-design.md` (step 2). It comes before the packaged build (C70) in the roadmap.

## What the owner asked (2026-11-28)
- "Right now it is just one path and the rocks are placed in a straight line. I don't want it like that."
- One starting point, many paths leading to different sub-paths, "more lively, not one straight path".
- **Open worlds only.** Do not change story Mission 1. **Placeholders only** at the branch ends for now.

## What the open worlds have today (read from the code, 2026-11-28)
- **No main trail at all.** `CarvePath` runs only in story mode and fixed-route checks. The five open worlds have only 1-2 short scenic trails, from the nearest site to a waterfall, lookout or ridge (`PlanScenicLandmarks`).
- Those scenic trails get the same rock lining as the story path: `AddMountainPassDressing` puts a wall piece on each side about every 2.8 m. That is the "rocks in a straight line".
- Camps, caches, ruins, elites, start and goal sit at sites with no trail between them.

## Proposal
1. **Trail planner (pure rules, no actors):** `NagaraTerrain::PlanTrailNetwork` builds a tree rooted at the start site:
   - **Trunk:** start to goal, winding through 4-6 jittered waypoints rather than a straight line. Width about 5 m.
   - **Branches:** 5-7 off the trunk, alternating sides, at uneven spacing. Width about 3.5 m.
   - **Sub-branches:** 1-2 off most branches, as in the sketch. Width about 2.5 m.
   - Each piece is chained from short `FindWalkPath` legs, which follow walkable ground and fords, so long trails do not hit the existing 42-point limit.
2. **Branch ends:**
   - Every existing site (camp, cache, ruin, elite, scenic landmark) is joined to the nearest trail, so nothing sits stranded off-trail.
   - **New placeholder ends:** 2 for side quests and 2 for dungeon entrances per world. Each is a flat clearing, about 12 m across, marked with a standing stone and a PLACEHOLDER label in the Dev Pin panel. No story text and no cave is built yet.
3. **Rocks no longer lined up (open worlds only):** trails are guidance on open ground, not walled corridors. Rock goes in irregular clusters (2-4 boulders and scree) at some bends and forks, with gaps of 15-40 m, and never as a continuous wall. Story mode and `-NagaraSeed` worlds keep today's dressing, so old checks stay comparable.
4. **Dressing by size:**
   - Trunk: walkway stones and verge plants.
   - Branches: dirt and verge plants.
   - Sub-branches: trodden dirt only.
   - This keeps the build-time and memory cost down; see Budget.

## The one question for the owner (answered 2026-11-28: reshuffled on each visit)

**Owner's choice: new trails on each visit, on the same land.** The trail seed comes from the run's seed; the land, sites and checks stay fixed per world. Because every visit is new, the network is checked on every build (`NAGARA_TRAILS` log line) and the unit test runs 4 trail seeds on each of the 5 worlds.

**Should the trail network be the same every time you play a given world, or reshuffled on each visit?**
- **Recommended: the same per world.** It matches the approved five-worlds rule (the land is fixed per layout), you can learn and judge each world, and it can be polished and checked. Runs still differ through which ends hold camps, enemies and loot.
- Reshuffled: more variety, but every run has to be checked for broken paths, and no world can be polished by hand.

## Budget (a known risk)
World build time already fails at 5.2-6.1 s against a 5 s limit (C62/C69), and world 5 is over its video-memory budget (C69). Before dressing is added, the cost of one existing scenic trail will be measured (ms and instance count). The design caps each world at 1 trunk, 7 branches and 10 sub-branches. If the cap is still too costly, the sub-branches lose their dressing first.

## Build steps (each shown to the owner before the next)
1. **Planner and picture:**
   - the planner, its unit tests, and a top-down image of world 1's network next to the owner's sketch;
   - carved and dirt-painted trails only: no new rock and no placeholder stones yet;
   - **owner OK before step 2.**
2. Placeholder ends, joined sites, rock clusters at bends and forks, and the lining removed in open worlds. Shots of world 1, then worlds 2-5.
3. Checks and cleanup: `CHANGELOG.md` and `OpenChecks.md`.

## Verification
- **Unit test `Nagara.World.Trails.*`:**
  - the network is a tree rooted at the start, at least 2 levels deep;
  - the goal is on the trunk;
  - every end is reachable and the ends are at least 60 m apart;
  - the same world and trail seed always give the same network, and another trail seed gives another network on the same land (sites unchanged);
  - seen failing once before passing.
- **The existing `Nagara.World.Layouts.*` tests still pass:** closed layout, two separate routes, no trap pockets.
- **`MapCheck -NagaraWorld=1..5`:**
  - NavReach to every branch end;
  - Perf at least 28 FPS;
  - VideoMem and build time no worse than today.
- **Pictures:** a top-down shot and in-game shots of a fork, a sub-branch and a placeholder end, checked with `visual-scout`.

## Not in this design
- Story Mission 1 (owner: leave it).
- Real side quests, dungeons or caves: placeholders only.
- Showing trails on the minimap (later, if wanted).

## Step 1 as built (2026-11-28)
- **Code:** `World/NagaraTerrainTrails.cpp` (`PlanTrailNetwork`, `SampleTrailEdgeDistance`, `DescribeTrails`), `ValidateTrails` in `World/NagaraTerrainValidate.cpp`, spec `FNagaraTrailSpec` in `NagaraTerrain.h`. Generate calls the planner after the scenic landmarks and before the last pit filling. Off (seed 0) for story mode and raw-seed checks.
- **How it plans:** a weighted path search (8 directions) on a 4 m grid. Smooth noise makes the cheapest way curve; slope, wading and running beside an earlier trail cost extra. Trails keep 6 degrees and 20 cm inside the walking limits. The trunk winds through 4 side-to-side waypoints; a waypoint in a dead-end pocket is cut out. Each end then walks to the cheapest point of the network; joining a branch instead of the trunk costs extra per level, so most ends branch off the trunk.
- **Ends:** 2 dungeon and 2 side-quest PLACEHOLDER clearings per world (a dungeon one beside a steep face, which grading leaves alone), plus every site not already on the trunk.
- **Ground:** one distance map of the nearest trail per height sample, then one grading sweep; the grade along a trail is held under 22 degrees and level inside a clearing. Dirt is painted on the tread; trees, plants, stones, cliffs and spires keep off the trails.
- **Tests (`Nagara.World.Trails.*`, 4 of 4, plus `Terrain.Timing`):** all 20 networks (5 worlds x 4 trail seeds) valid and the land validator still passes; trails add 75-136 ms to generation. Seen failing first (too few branches, dungeon faces lost, steep points at a clearing's edge and on a dry river bank), then fixed.
- **Pictures:** `2026-11-28-branching-trails-W1-S3333.png` to `-W5-S3333.png` (pale yellow trunk, orange branches, red sub-branches, pink side-quest and cyan dungeon ends, green start, gold goal; black dots are small hilltops).
- **Not yet (after step 1):** step 2, in-game shots of a fork and a clearing, NavReach to every branch end. Known look issue: a few short sub-branches to nearby sites run close together (world 3).

## Step 2 as built (2026-11-28, world 1 only)
- **Plan:** `Docs/Plans/2026-11-28-highland-step1-trails-mission-sites.md` (Highland step 1). On only where the layout has `bMissions` (layout 1).
- **Rock clusters:** `NagaraTerrain::TrailRockClusterSpots` (pure rule, `World/NagaraTerrainTrails.cpp`): one beside each branch where it leaves its parent (8 m along, or 12 m when 8 m falls in an end's clearing), then the outsides of bends sharper than 35 degrees over 12 m chords, sharpest first. Never on a tread, in water, steeper than 35 degrees, within 15 m of the outline or another spot, in an end's clearing or on a site's pad; at most 40. Each is 3-7 rocks, one large and colliding, set back from the tread.
- **Lining removed:** the cliff and scree lining along the scenic trails is dropped in world 1.
- **Ends and sites:** the placeholder ends hold the side missions (`NagaraMissions::AssignSites`): see `2026-11-28-highland-missions-loot-cave-design.md`. PLACEHOLDER markers stand at each mission site and cache until the mission actors come (step 3 of that design).
- **Shots:** `-NagaraTrailTour` (bend, fork, four mission sites, two caches, a clue) into `Nagara/Saved/Review/trails_w1b/`, looked at with `visual-scout`.
- **Not yet:** NavReach by navmesh to the ends, sites and caches; the owner's look; worlds 2-5 (not in the current focus).
