# World 1: lively land (mountains, valleys, lakes, waterfalls, paths) — APPROVED

**Date:** 2026-12-10 · **Status:** APPROVED by the owner 2026-12-10 (decisions at the end). It was PROPOSED, needing the owner's OK before building (it changes the approved world 1 land plan,
`Docs/Design/2026-11-17-closed-world-paths-design.md` and map gen v2). Owner request 2026-12-10: "upgrade world generation
(mountainy ridges, valleys, lakes, waterfalls and pathways) ... I want the map to feel lively".
Look items (grass ring, fog, culling, VRAM) are in the separate "lively look" pass and are not part of this design.

## What world 1 has today (audit 2026-12-10, source only)
- 1.8 x 1.2 km, a hand-made land plan (`NagaraWorldPlans.cpp:35-90`): 20-point outline, one river, ONE waterfall (12 m drop
  into a pool dish), 4 ridges built as chains of triangle hills, 2 knolls, a hilltop, 2 hollows, Watchtower, StoneCircle,
  Waterfall landmarks, the hill city on the east ridge. Rolling hills are 4-octave Perlin (9 m).
- Highland biome: `ApplyHighland` already raises ridged-noise walls 60-120 m along both long sides; `ShapeOutside` adds a
  45-63 deg bank past the outline, with a cliff/boulder rim kit.
- No lakes (`AddLakes` returns early for planned worlds). No waterfall mist. No sightline check.
- Trails: cost-grid network (trunk start -> goal, branches to depth 3, up to 16 ends: sites, side-quest and dungeon clearings,
  landmarks, city); graded into the ground and painted as dirt; trees kept 4.4 m off, rocks at bends, ferns on verges.
- No swimming: water deeper than 40 cm is blocked.

## Proposal
1. **Rocky spines instead of soft hill chains.** The 4 plan ridges become ridged-noise spines (2-3 octaves, sharp crests,
   20-45 m above the valley floor, 40-70 m wide at the base) along the same plan lines, so their faces pass the rock-slope mask and
   read as rock, not grass bumps. The outer frame keeps ApplyHighland's walls but gets taller peaks in 2-3 places (up to ~150 m) so
   the skyline isn't a flat rim.
2. **Valleys and sightlines.** Trails and the river run in valley floors: the corridor along each trunk/branch is lowered
   2-6 m against its sides (blend 25-40 m) so walking feels enclosed. New check `Sightlines`: from 40 points along the trunk at
   eye height, rays in 16 directions; fail if any ray runs > 400 m above ground, except named vistas (hill city from the
   approach, waterfall view, summit). Fix by a knoll or spine raise at the ray's mid point.
3. **Lakes (2).** Fill the 2 plan hollows to a spill level: lakes about 80-140 m across. Owner choice below: shallow
   (wade, <= 40 cm except a fenced-off deep middle) or deep (needs swimming, a separate feature). Shores get the wet band,
   reeds/ferns and a few big rocks; trails touch each lake once (a view point / side-quest end).
4. **Waterfalls (3 total).** Keep the plan waterfall; add 2 where a spine drops into a lake or the river (drop >= 10 m), using
   the existing `AddWaterfallFeature` (cliff walls, chute, foam rings) plus mist: fix the dropped mist cards (missing
   instancing flag) and a small local fog volume at the pool. No new actor class.
5. **Paths.** Keep the trail network; add the goal (the flame/temple) as an explicit trail end; a framing pass puts a large
   tree or rock 5-8 m off the trail at bends and forks so each turn has a "frame"; landmarks get one designed view point each.
6. **Protected:** the hill city footprint plus its paused expansion zone (about 320 x 160 m), start area, mission sites.

## Budgets and checks
Generation time no worse than +0.5 s; video memory +<= 60 MB (lake/waterfall meshes, mist); 30 FPS. Checks: Nagara.World.Plan.*,
LandmarkTrails, 200-seed survey, map check seeds 1234/7/42 (Paths, NavReach, City stages, VideoMem, FPS), new Sightlines check,
shots from 6 fixed view points before/after.

## Owner decisions needed
- Lakes: shallow wading lakes (recommended now) or deep lakes with swimming (adds the swim feature first, several sessions).
- How dramatic: spines 20-45 m + 2-3 peaks to ~150 m (recommended) or gentler (10-25 m spines, no new peaks).
- Order: after the lively-look pass (recommended), or before it.

## Owner decisions (2026-12-10)
- Lakes: **shallow wading lakes** (deep middle not enterable); swimming stays a later feature.
- Mountains: **rocky spines 20-45 m + 2-3 peaks to ~150 m**.
- Order: **after the lively-look pass** (combat feel -> lively look -> this land design).
