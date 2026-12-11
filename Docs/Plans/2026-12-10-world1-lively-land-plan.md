# World 1 lively land: build plan (2026-12-10)

Design: `Docs/Design/2026-12-10-world1-lively-land-design.md` (APPROVED 2026-12-10: shallow wading lakes, rocky spines 20-45 m +
2-3 peaks to ~150 m, built after the lively-look pass). World 1 only (plan data `NagaraWorldPlans.cpp:MakeWorld1Plan`). The
terrain of world 1 is fixed (TerrainSeed 1); only the trail seed varies per visit, so most fixes are DATA in the plan.
One Sonnet helper at a time, owner gate = shots. Every task: build clean, `Nagara.World.Plan.*` + `LandmarkTrails` tests,
then the listed check. Commit per task.

## Generation order today (NagaraTerrain.cpp `Generate`, ~1398-1531)
regions + 4-octave Perlin hills -> outline -> `ApplyHighland` (ridged walls 60-120 m on both long sides) -> `ShapeOutside`
(45-63 deg bank) -> `PlaceHills` (plan ridges = triangle-hill chains, knolls, hilltop, hollows) -> erosion -> `CarveRivers` ->
`AddLakes` (returns early for planned worlds) -> bed softening -> goal knoll -> `FillTrapPockets` x3 -> gorge islets -> sites,
pads -> `BuildScenicLandmarks` (planned waterfall: `BuildPlannedWaterfall`) -> `PlanTrailNetwork` (routes + grades treads) ->
`FillTrapPockets` until none -> `ApplyCityTerraces` (last).

## Owner 2026-12-11 additions
- Build order: task 3 (sightline check, baseline) -> task 1 -> gate A -> 4 (natural relief) -> 2 -> 5 -> 6 -> 7 -> 8.
- Keep the grass/fern fade 25-38 m (no pop-in ring). Trees get a cull distance only where ridges now hide them (measure in task 8, no flat 60-90 m tree cull).
- Fog start stays ~65 m (already in 70-90 m spirit). VideoMem stays under 3.6 GB (today ~2.3 GB peak).

## Tasks
1. **Spines (data + rule).** New landform kind `Spine` (or a `bSpine` flag on Ridge) in `NagaraLandPlan.h`; rule in
   `NagaraTerrainHills.cpp`: along the crest polyline, a cross profile (smooth base, 40-70 m half-width) times a sharpened
   ridged-noise crest (2-3 octaves, crest jaggedness ~15-25%), height from data. World 1: ridges 1, 2, 4 become spines 25-45 m
   (today 10-22 m). **Ridge 3 (the hill city's) keeps its shape east of x 0.66 (city + paused expansion zone: city axis
   x 0.72, y -0.136 .. +0.0, +-90 m)**; its west end may become a spine. Each spine keeps at least one saddle <= 25 deg where a trail
   needs to cross (check `Plan.Trails` connectivity and NavReach). Pure-rule unit test: crest height, flank slope range, saddle.
   Shots: 3 views from the trunk trail. Gate A (owner looks).
2. **Skyline peaks (data).** `TArray<FNagaraPlannedPeak>` (fractions, height, radius) outside the outline; 2-3 peaks to ~150 m
   added on top of ApplyHighland's walls (north-east behind the city, south-west, far east). No effect inside the outline.
3. **Sightlines check.** Pure function `NagaraTerrain::LongestOpenRay(T, FromLocal, Dir, MaxCm)` (eye 170 cm, step 200 cm, open =
   line above ground). Map-check stage `Sightlines`: 40 points along the trunk x 16 directions. **Owner 2026-12-11 (stricter): FAIL if more
   than 20% of ground rays run past 100 m, or any ray > 400 m**, except named vistas (city approach, waterfall view, city summit,
   start look-out). Report the share of rays > 100 m as the main number; record the before value first. Log the worst 5 rays with positions. Fix by adding knolls /
   extending spines in the plan data and, from task 4, by the natural relief, re-run until PASS on seeds 1234/7/42.
4. **Natural relief everywhere (owner 2026-12-11, REPLACES trail berms).** No raised walls along the trails: the player must be
   free to leave the path and explore. Instead the whole outline gets real-world landforms at several scales: rolling hills
   (5-25 m, 80-250 m across, domain-warped so they are not round blobs), knolls and saddles, drainage gullies and small dry
   valleys that run downhill toward the rivers, side spurs off the spines, broken ground (1-3 m bumps) and the odd rock step.
   Most ground stays walkable (< 35 deg) so every pocket can be reached; steep bits are local (gully banks, rock steps).
   Trails follow the land (they bend round hills and drop through saddles) instead of the land being shaped around trails;
   treads are still graded. Hills, not berms, block the views, so what is behind them can be culled / dropped to low mips.
   Keep: sites, pads, landmark footprints, water, city band flat as today; FillTrapPockets after. Tests: slope histogram
   (share > 35 deg small), Plan.Trails connectivity, NavReach, Sightlines share falls. Shots from on AND off the trail.
5. **Lakes (2, shallow wading).** Replace the early return for planned worlds with `AddPlannedLakes`: plan hollows get `bLake`,
   radius 4000-7000 cm, a 10-15 m shelf at 25-35 cm water depth (wadeable), then a 2-3 m deep middle (blocked: > 40 cm). Water
   surface = rim spill height - 30 cm; fills `WaterSurface` like rivers so the water mesh, wet band and nav already work. World 1:
   hollow (0.33, 0.02) and hollow (0.58, -0.12) — check the second against the city ridge and the river; move it in data if it
   clashes. Shore pass: ferns/reeds-like plants from the existing plant sets, 3-6 big rocks, one trail end per lake as a viewpoint.
   Tests: shelf depth <= 40 cm within 10 m of the shore; nav reaches the shelf. Shots. Gate B.
6. **Waterfalls (2 more) + mist.** `FNagaraLandPlan::Waterfall` -> `TArray Waterfalls` (keep the first's numbers); 2 new where a
   spine meets a lake or the river (drop >= 10 m), carved by `CarveWaterfall`, drawn by `AddWaterfallFeature`. Mist: give the
   fog-card material the instanced-static-mesh usage flag and bring the dropped mist cards back at each pool, plus one small
   local fog volume per pool (measure cost). Shots. 
7. **Path framing.** In the generator: at each trail bend (> 35 deg) and fork, one large tree or rock 5-8 m off the outside of the
   bend if the spot is clear (uses the existing `Clear` rules); landmarks get one viewpoint marker spot.
8. **Verify + owner gate C.** 200-seed survey, map check world 1 seeds 1234/7/42 (Paths, NavReach, City*, Sightlines, VideoMem <=
   +60 MB vs the lively-look baseline, FPS 30), generation time <= +0.5 s, shots from 6 fixed viewpoints before/after,
   CHANGELOG, OpenChecks, GAME_NOTES (new data fields).

Risks: spines block trails (saddles + NavReach catch it); lakes flood a site or the waterfall pool (data moves); berms make pits
(FillTrapPockets already runs after); the hill city's ground (protected zone, City stages in the map check catch it).
