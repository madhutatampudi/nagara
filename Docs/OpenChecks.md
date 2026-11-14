# Open checks: everything owed, run or skipped

The owner asked for every test, seed run, check and back-test that was skipped or forgotten to be tracked here and done. Read it at the start of each session.
- When a check is run, move it to **Done** with the date and the result, including failures.
- When work skips a check, add it under **Owed** in the same change.

Newest items first within each list.

## Owed

| # | Check | Why it is owed | Command / how |
|---|---|---|---|
| C24 | Triangle hills in the running game: map check on all four biomes, a view across hills from the start (do they hide the way ahead?), screenshots of each size, a large hill's wall and its climbable side, ridges where hills stack, the Wetlands islands; navmesh rebake (Dynamic); Blueprint compile. Then tune the counts (26/9/3 per 100 ha) and shapes against the screenshots | Map pieces task 2 changed the generator only; only unit tests ran | With C21 after task 4: `run_game.ps1 -Check /Game/Maps/Lvl_ForestWorldV2 -Flag NagaraMapCheck` on levels 1–4, `-NagaraShot`, `-Nav ... -Dynamic`, `-run=CompileAllBlueprints` |
| C25 | Seed 64 (level 1) fails the validator after the hills: "site 151 by a wall". The site sits inside a large hill's footprint, and `MoveSitesOffDrops` found no clean spot in 4000 tries. 99 of seeds 1–100 valid (was 100) | The validator rejecting it is the system working, but the cause is a site placed where a large hill's wall drops beside it | Watch the seeds 1–100 line after task 3 (erosion). If more seeds fail this way, keep sites off large hills' walls in `PlaceSites` |
| C21 | The world's outline in the running game: map check on all four biomes, screenshots of the ends and the long edges, the bank and the Wetlands' deep water, a navmesh rebake (Dynamic), and the Blueprint compile | Map pieces task 1 changed the generator only. The actor, border wall, forest band and HUD maps still use the rectangle until task 4 | After task 4 (and again after task 5): `run_game.ps1 -Check /Game/Maps/Lvl_ForestWorldV2 -Flag NagaraMapCheck` on levels 1–4, `-NagaraShot`, `-Nav ... -Dynamic`, `-run=CompileAllBlueprints` |
| C22 | Highland streams under the outline rules (start inside, turn back from the outline, stop short of each other) are tested only on level 1, seeds 1–10: course over 300 m (WaterFlowsDown) and no two waters side by side (WaterSmooth) | Those tests run level 1 only; level 5 (Highland again, 240 m longer) is not covered | Run both checks on level 5 seeds 1–10, or extend the tests to levels 1 and 5 |
| C23 | Look of the outline up close: the fine edge wobble (about ±2 m at a 10 m period), the 30 m bank, the river gorges through it, and the rounded ends behind the start and the goal | Never seen; only unit tests ran | Screenshots with C21 |
| C2 | The seed pool and previews, now across levels 1–8 | Not written yet | Biome plan task 6 (replaces map v2 task 8) |
| C14 | v2 map check has no tile-border stutter stage, and no walk from start to goal on foot | Tile borders are covered by the terrain check (C4 open); the route is checked on the walking grid, not walked | Add both to the v2 map check when the biome passes land |
| C4 | Stutter: render-thread and GPU spikes of 60–120 ms while moving | Open failure; also present with streaming off. Varies from run to run | Re-measure on a quiet machine or in a cooked build; compare with the old level |
| C6 | v2: plants on slopes float or sink a little; a strip of sky shows past the world's edge; sparse, savanna-like forest | Seen in screenshots | Map v2 part 2 |
| C7 | The validator passes all 100 seeds, so the pool will reject nothing | It only checks the ground so far | Overlap and placement checks in part 2 |
| C8 | Marketplace not yet seen in the running level | The screenshot stop landed on a hall | `-NagaraShot` on a seed whose house clearing holds the market |
| C9 | Great Tree (Asset 001): frame rate, and the owner's approval | Still a blockout, about 9 m over its height target, gaps between stem feet | `Test/Lvl_GreatTree` with `-NagaraTreeShot`, plus an FPS reading |
| C10 | Human play test of the open level (v1 and v2) | Only scripted checks so far | The owner, or a long manual session |
| C11 | Hero walking over the v2 bridge or ford crossings | The bridge is not placed yet (part 2) | After part 2 |
| C13 | Intermittent frame-rate dips, each seen once, with 68–83 on every other run: old level seed 7 read 34 FPS at the start; v2 seed 7 read 51 at the goal; v2 Highland seed 1234 read 53 at the goal (then 78) | The first three were seen once each on 2026-11-14 and did not repeat on a rerun; likely machine load, as with C4. A fourth, v2 level 2 seed 7 (middle spot 35, then 51 on a rerun), DID repeat on a rerun: that one is tracked separately as C20 | Re-run Perf whenever it fails once. A failure that repeats on a rerun is not noise: investigate it (see C20) |
| C15 | Deepwood frame rate has little margin: 61–77 FPS with 112,000 instances; one run read 48–53 at all three spots while other programs were busy, then 65–76 on the rerun | Its gorge and denser forest are still to come (biome task 5) | Measure again after task 5; budget the forest if under 60 |
| C17 | Highland seed 14 kept two mountain pits that the pit filling cannot level. **Update 2026-11-15 (map pieces task 1, the world's outline):** seed 14 now validates, and 100 of seeds 1–100 pass. This is a side effect, not a fix. The pits now lie beyond the outline under its bank, where no reached ground can drop into them (most likely; not traced pit by pit). The filling itself is unchanged | Filling a pit to its lowest rim point still does not join it to walkable ground when that rim point is a steep face; hills and erosion (tasks 2–3) may make such pits again inside the outline | Watch the seeds 1–100 line after tasks 2 and 3. If a pit fails again, reshape the ground between it and walkable land, or lower the rim |
| C18 | Highland trees are scanned broadleaf trees drawn narrow and tall (PLACEHOLDER pines); the valley reads as dry savanna rather than picture 3's golden meadow with pines | No conifers or meadow grass assets yet | Asset phase (4K pines, mountain grass) |
| C19 | Wetlands: no reeds and no lily pads yet; the trees standing in shallow water are the ordinary scanned trees with root stand-ins (PLACEHOLDER), not mangrove or swamp species | No reed, lily or swamp-tree assets yet | Asset phase (4K reeds, lily pads, mangrove-type trees) |
| C20 (CLOSED 2026-11-14) | Map check, level 2, seed 7: Perf FAIL at the middle spot with the trees-in-water change (a6be310): 71/35/73 FPS, then 74/51/78 (start/middle/goal, need 60). Isolation, seed 7, one run each: before a6be310 (d149ef1 generator) 14/14 at 76/73/65 and 71/68/75, 53,208 instances; root stand-ins off, trees in water on: 69/65/70, 56,751 instances; trees in water off, root stand-ins on: 70/71/73, 55,296; both on: fail, 59,401 | Cause: the root stand-ins (45% of Wetlands trees, enlarged root_cluster, drawn out to 300 m) added to the trees standing in water. Each alone passes; together they pass the budget. The root mesh is already Nanite (checked), so Nanite is not the fix | Fixed: stand-in chance 45% to 25% and cull distance 300 m to 120 m, as properties `WetlandRootChance` and `WetlandRootCullDistance`; trees in water unchanged. After the fix: seed 7 twice 14/14 at 74/72/81 and 75/71/82 (58,051 instances); seed 1234 14/14 at 72/67/76. See also C13 |
| C16 | Biome transitions: the ground tint and the water colour do not blend across the 250 m band yet (density, tree height, fog and sun do) | Task 1 blends only some things | Blend tint and water within the band in a later biome task |

## Done

| Date | Check | Result |
|---|---|---|
| 2026-11-14 | **C1, C3 and C5 done**: the v2 map check on `Lvl_ForestWorldV2` | Seed 1234: 14/14. Seed 7: 13/14 (goal 51 FPS, C13), then 14/14 on the rerun. FPS with all content in: 68–83 (C3). Navigation settles 0.9–1.5 s after a teleport, inside its cover (C5). Local navmesh paths reach 6/6 sites; camp, reward and memory work on pads; ford wading slows the hero; next level and death loop work |
| 2026-11-14 | **C12 fixed**: old level, seed 7, Ramp stage | Cause found by tracing. The start chunk's Sacred Tree terrace (8.6 m across) covered the foot of the start ramp, so the check began 1.3 m up on the terrace. The tree now takes the first corner clear of every ramp keep-out. Seed 7: 15/15 at 72/72/81 FPS (one earlier run read 34 FPS at the start, C13). Seed 1234: 15/15 |
| 2026-11-14 | Old map check, seed 7 (rerun) | 14/15 again; Ramp FAIL repeats (C12) |
| 2026-11-14 | Combat check | 13/13 passed |
| 2026-11-14 | Route check (`Lvl_ForgottenForest`) | 17/17 passed, 98–100 FPS |
| 2026-11-14 | Run check (6 runs) | 31/31 passed, 101–107 FPS |
| 2026-11-14 | Old map check, seed 7 | 14/15: Ramp FAIL (C12). Perf 73/72/83 FPS |
| 2026-11-14 | Old map check, seed 1234, after the v2 generator changes | 15/15, 74/69/84 FPS. The old level is unaffected by v2 |
| 2026-11-14 | Blueprint compile | 0 errors, 0 warnings, 0 failed to load |
| 2026-11-14 | Unit tests after map v2 task 6 | 39/39 passed |
| 2026-11-14 | Terrain check on `Test/Lvl_TerrainTest` | 4 of 5: Spawn, NavPath, Walk and Fps pass; TileBorders fails (see C4) |
| 2026-11-14 | Old map check, seed 1234, after the buildings | 15/15 at 62–75 FPS |
