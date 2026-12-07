# Hill city texture pass: plan (2026-12-07)

Owner ask: make the textures better: richer ground, worn walls/entrances, weathered temple, better depth. This plan fits that ask to how NAGARA is actually built.

## What already exists (don't rebuild it)
- **Ground** is not a Landscape. It's `ANagaraTerrainActor`, a dynamic mesh whose vertex colour carries Rock / Dirt / Wet masks (`NagaraTerrainActor.cpp:414`). The master `part2_ground_material.py` already has distance-based tiling (near/far), a two-scale macro tint (`T_GroundMacro`) and Fab Megascans sets. Trails paint `DirtMask`.
- **City stone** (`poi_import.py stone_master`) already uses world-aligned (triplanar) textures, a vertex-mask moss lerp, upward-facing moss from `VertexNormalWS`, and an AO strength. The textures are Poly Haven 2K **ARM** sets (R=AO, G=Rough, B=Metal), which is the ORM packing the brief asks for.
- **Why the street reads as grass:** the city street, lanes and market are never painted into `DirtMask`, so the terrain shows its default grass there.

## Changes to the brief, and why
| Brief says | Here | Why |
|---|---|---|
| Landscape material + RVT ground blend | Terrain vertex masks + **distance-field base blend** (`DistanceToNearestSurface`) on the stone | There's no Landscape. A distance-field blend needs no RVT page pool (VRAM is the tight resource). RVT stays an option for phase 3 if the DF blend isn't enough. |
| New ORM textures | Keep the 2K ARM sets; no new texture downloads | Already packed; VRAM. |
| 60 FPS | **Owner 2026-12-07: keep 30 FPS.** The cap stays (`ANagaraGameMode::FrameRateCap`); a frame over 33 ms is a fail. | Owner decision. |
| < 3.9 GB VRAM | Hard ceiling 3.9 GB. World 1 now peaks at 3,158 MB with the city. | Leaves about 700 MB; the pass should add under 150 MB. |

## Phase 1: ground and stone (now)
1. **Street ground.** Paint the city street, lanes, market square and temple court from `world1_city_layout.json` into the terrain `DirtMask` (soft edges about 1.5 m) so they read as packed earth and worn paving instead of lawn. Also lightly raise `RockMask` along terrace banks. C++ in `BuildHillCity` / the terrain actor. No new textures.
2. **Stone master upgrade** (`stone_master` in `poi_import.py`), all parameters on `MI_City_*`:
   - **Macro breakup:** sample `T_GroundMacro` in world space at two large scales to vary tint and roughness, so 2K tiling stops repeating across long walls.
   - **Crevice darkening:** stronger AO multiply into base colour, plus a cavity term from the normal map's flatness, so joints and cracks go dark.
   - **Edge wear:** brighten and lower roughness where the world normal changes fast (block edges), kept subtle.
   - **Grounded base:** `DistanceToNearestSurface` < about 0.6 m darkens (damp grime) and adds moss at the base of walls, gates and temple steps, so nothing looks pasted on.
   - **Moss and lichen:** keep the upward-facing moss and add a second, sparse lichen tint (pale grey-green) on tops and ledges.
   - Gold and emerald stay out of the stone (palette rule: emerald only for Astra, red only for danger).
3. **Boss hall:** too dark beyond the floor. Raise the hall fill so walls and pillars read; obsidian stays dark.

**Checks:** build; `Nagara.World.Plan` tests; world 1 map check on 3 seeds (City, CityWall, VideoMem lines); before/after shots at Gate, Midclimb, Summit, Hall and From300m in `Saved/Review/city_tex/`; shader instruction count of the stone master before and after (`stat shadercomplexity` / material stats).

## Phase 2: dressing (owner approved 2026-12-07, runs straight after phase 1)
- Ferns, roots and grass tufts at wall bases, in breaches and along terrace edges; root clusters on the temple plinth. Only meshes already imported (Megascans ferns, Mossy Forest Roots, Ancient Temple Jungle Roots): no downloads.
- HISM per mesh type; street corridor kept clear (layout JSON street polyline, about 2 m clearance); cull distance 40 to 60 m with dithered fade; no collision on small plants.
- Budget: under 20k instances in the city and under 40 MB of extra texture memory.

## Phase 3: depth and light (owner approved 2026-12-07; world 1 only)
- Shadow contrast and height-fog layers for foreground / ruins / far ridge separation; foliage framing at viewpoints. `world_looks.py` has someone else's uncommitted change, so check with the owner before editing it.
- RVT ground blend only if the distance-field base blend in phase 1 isn't enough.

## Verification and profiling (every phase)
- **VRAM:** map check `VideoMem` and `NAGARA_MEM` lines (peak under 3.9 GB, loop 2 no more than loop 1 +10%); `stat streaming` and `r.Streaming.PoolSize` headroom; `memreport -full` once at the summit.
- **Frame time:** `stat unit` / `stat gpu` at the market, midclimb, summit and hall (uncapped, `-NagaraFrameCap=0`); worst stall on the street walk under 0.5 s; Unreal Insights capture of one street walk if any number regresses.
- **Look:** before/after shots looked at; the owner plays it.
- Anything skipped goes in `Docs/OpenChecks.md`.

## Phase 4: world 1 ground layers (owner goal 2026-12-07: "AAA textures, better ground layers, overall look")
World 1's ground still reads as a lawn: `MI_Ground_World1` runs two grasses (wild_grass + golden dry grass patches, `ground_w1_tune.py`), and the targets show a forest floor: soil, leaf litter, twigs, roots and moss, with grass only in the light.
1. **Layer recipe on `MI_Ground_World1`** (parameters first; touch `M_NagaraGroundV2` only if a parameter can't do it):
   - Ground A: lush grass, kept in open sunny areas.
   - Ground B: forest floor (soil + leaf litter + twigs; the imported `forest_floor` set, or the Fab `MossyGrass` set if it reads better), placed by the existing large noise. Larger share than the dry-grass patches had; crisp height-blended edges.
   - Earth (vertex G): trails, street, camps: `forest_path`, with a soft worn edge.
   - Wet (vertex B): `moist_fallen_leaves` near water, darker and glossier.
   - Rock (vertex R): slope rock, kept.
   - Stronger macro variation (two scales) so no area repeats; layers tiled at sizes that never line up.
2. **Close-up detail:** if the master has no micro-detail normal, add one near the camera (inside `DetailCull`) using an existing texture, so the ground at the hero's feet has grain. Report the instruction count before and after.
3. **Ground cover (the AAA tell):** check the existing near-camera plant scatter on world 1. Add or raise grass clumps in the light, and ferns, leaf litter and fallen twigs in the shade and along trail edges, so the path edge transitions instead of cutting. HISM, short cull (25 to 40 m) with fade, no collision. Only already-imported meshes.
4. **Keep it reversible:** extend `ground_w1_tune.py`'s OLD/NEW pattern (env `NAGARA_GROUND_W1=old` restores).
5. **Checks:** before/after shots at the world 1 review stops (Loop1 start, middle, camp, ford, goal) plus the city gate; VRAM peak under 3.9 GB; no frame over 33 ms at the 30 FPS cap; the map check on 3 seeds.

## Outcome (2026-12-07, owner: "stop here" after round 8)
- Rounds 1-8 committed on hill-city (99db73b .. d392ccb). Review page: https://claude.ai/artifact/YUcbvkADQSL8Jt3S3jX3mR
- Hit: cobble/gravel street, damp leafy forest floor (ambientCG), patchy textured stone moss, real ferns in shade, mist/shafts, red VRAM warning gone on seeds 1234/42, 30 FPS held.
- Missed: Loop1_middle lawn 0.26 (target < 0.20) and detail 0.23 (target > 0.30); one of the two remaining fern meshes reads as banana/lettuce leaves; seed 7 goes 37 MB over the engine VRAM budget at the City stage.
- Learned: the real VRAM cap is the GPU budget Windows reports (about 2.9-3.0 GB on the 4 GB 3050 Ti), not r.Streaming.PoolSize. The owner kept PoolSize=1100 (DefaultEngine.ini) although it buys nothing.
- Next if resumed: drop the banana-like fern mesh (quick test, no download) or get a proper 1K fern (download needs the owner's OK); fix seed 7's City-stage overage.
