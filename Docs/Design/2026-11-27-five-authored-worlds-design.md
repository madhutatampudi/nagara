# Five hand-built open worlds: cliffs, rock, caves, placed by hand (design, PROPOSED)

**Date:** 2026-11-27 · **Status:** direction APPROVED by the owner on 2026-11-27 (asked for it; chose "5 for the whole world"); step 0 built · **Phase:** 5 (world)
**Replaces parts of:** `2026-11-14-handmade-pieces-map-design.md` (approved), `2026-11-17-closed-world-paths-design.md` (the "open world stays unchanged" update) and the seed-pool goal (OpenChecks C2). Names of places are PLACEHOLDER, not lore.

## Why (the owner's words, 2026-11-27)
- "the map should be more complex with cliffs, rock, caves, handcrafted"
- "instead of having so many map generation possibilities ... just have 5 possible map generations for one world"
- "everything should be handpicked and placed; make the map look complex, right now it is still basic"
- "use the ENV project for reference, and other game-dev docs on how to generate proper maps; make it lively"
- "use any tool or plugin or texture we already have ... you can download more"

What the screenshots show today (2026-11-27 shot tour, seed 7): wide grass plains with evenly spread trees; canyon walls that read as smooth boxes; rocks dropped one at a time instead of in formations; nothing to enter, climb into or find behind a cliff.

## Decision this records (owner, 2026-11-27)
- The open world no longer comes from an unlimited seed. It is **one of five fixed, hand-built layouts**.
- This reverses the earlier core rule "everything is generated from the seed; no handmade maps" (closed-world-paths anti-goals) and the non-goal "caves you can enter" (handmade-pieces design).
- Story mode (`Lvl_Mission1`) already uses a fixed route and is not changed by this design. Endless mode is still to be designed.

## References (principles only; we copy no game's map, landmark or art)
| Source | What we take |
|---|---|
| Electric Dreams Env (Epic sample; part of it is already imported) | Rock in **formations**: several cliff and boulder meshes overlapped, rotated and half-buried as one mass; scree and boulders at cliff feet; moss on top faces; trees growing from ledges; dense ground clutter |
| Risk of Rain 2 | Moved from generated 3D terrain to **premade stages** because generated 3D maps were not memorable for a small team; runs still vary through enemies, items and toggled elements |
| Dead Cells | The big layout is fixed and designed by hand; the computer only fills and varies it |
| Breath of the Wild | Triangle hills of different sizes that hide what is behind them and offer over-or-around choices |
| Ghost of Tsushima | Something to draw the eye about every 30 seconds of walking; few plant types per area so each area is memorable |

## What a layout is
Each of the five layouts is a **data file** written by Claude (one file per layout), loaded at the start of a run:
1. **Base terrain:** designed hills, ridges, valleys, plateaus and river courses at exact positions and sizes (the existing terrain features, now placed by hand instead of by the seed), plus one erosion pass, baked once.
2. **Set pieces at exact positions, rotations and scales:**
   - **rock formations:** 3–8 cliff and boulder meshes assembled as one mass (the Electric Dreams look), with scree at the foot;
   - **caves** you can walk into (see below);
   - **waterfalls**, ruins, shrines, bridges, landmark trees;
   - **paths:** the main trail and side trails, drawn as lines.
3. **Zones drawn by hand:** areas with their own plant list and density (meadow, dense forest, mossy hollow, rocky slope), and areas kept clear (paths, clearings, camera space around caves).
4. **Slots:** places for camps, elites, caches and shrines. The run decides which slots are active and what they hold, so runs still differ.

**Honest limit of "hand-placed":** landmarks, cliffs, caves, ruins, waterfalls, paths and zones are placed by hand. The roughly 560,000 grass, flower and small-plant instances per level cannot be; they are scattered by rule **inside the hand-drawn zones**, the same for every run of that layout.

## What varies between runs
- Which of the five layouts is played (an option to pick one may come later).
- Which slots hold camps, elites, caches and loot, and the enemies in them.
- Nothing about the land itself: the same layout always looks the same, so it can be checked and polished.

## Caves
- The terrain is a height field, so it cannot hold a roof or an overhang. A cave is a **mesh assembly** (cave shell plus rock formation), set into a hillside. The terrain under its footprint is lowered so no ground pokes through the walls.
- **Size for the third-person camera:** inside at least 7 m wide and 4.5 m high (the C44 shots already show the camera clipping into geometry).
- Collision on all faces, navmesh inside (enemies can follow), light inside (torch, glowing cracks or a sky opening), and each cave ends in a slot (cache or shrine).
- Start from the existing kit (`SM_Nagara_Cave_Grotto_A`, `SM_Nagara_Cave_Temple_A`, `SM_Nagara_CliffOverhang_A`, `SM_Nagara_RootArch_A`), then add owned Fab packs (below).

## Engine approach
- **Chosen: keep the existing terrain, streaming, navmesh and check pipeline**, and replace "generate from seed" with "load layout N". Everything tested so far (map check, ford, camps, navmesh settling, memory measurement) keeps working.
- **Rejected: rebuilding the worlds in Unreal Landscape with World Partition.** Hand-sculpting is natural there, but it throws away the terrain system, streaming, navmesh setup, every map-check stage and the memory tuning, and it starts over on a 4 GB card. Not worth it for five layouts.
- **Fixed layouts allow baking:** the heavy world build (terrain, instance lists) can be computed once in the editor and loaded at run time. That is expected to bring world build time well under 5000 ms (closes C62).
- **Placing by eye:** the Dev Pin panel (F8/F9) prints exact coordinates. The owner can stand somewhere, press F9 and say "a cave here"; the coordinate goes straight into the layout file.

## Assets
- **Reuse one shared kit across all five layouts** so textures are loaded once (video memory is already over budget, C61).
- **Already in the project:** Electric Dreams curated set (quarry cliffs, mossy boulders and rocks, small stones, hornbeams, ferns, grasses), Fab cliffs, rocks, waterfalls, the Handcraft kit.
- **Owned on Fab, to download (needs the owner's logged-in Fab account):** Underground Tunnel, Sharp Cliff, Massive Nordic Coastal Cliff, Free Sample Realistic Rock Set (Limestone Rock Strata), Ancient Temple Jungle Roots, Forest ground rock group, Rock Pack Vol 01, Lichen Rock Cluster, Mossy Forest Roots. Each is checked for size and licence before import.
- **Reference project:** the full Electric Dreams sample is no longer on disk. Re-downloading it (free, Epic launcher) lets Claude measure its rock formations (mesh counts, scale and rotation ranges, how pieces overlap) instead of guessing.
- **Texture size:** 2K in game for shared kit textures, matching what fits in 4 GB; sources stay 4K where offered.

## Build order (each step built, checked and shown to the owner before the next)
0. **Framework:** layout file format and loader; a run picks layout 1–5 instead of a random seed; `-NagaraWorld=N` for checks; the map check runs per layout.
1. **Rock formation and cave kit:** formation builder (place a formation by one line in the layout file), two caves walkable end to end with camera and navmesh, owned Fab packs imported.
2. **Layout 1 (Highland), fully built:** terrain, formations, caves, waterfalls, paths, zones, slots. Shots and map check, then **owner review**.
3. **Layouts 2–5**, one at a time, each reviewed.
4. **Checks and tests rework:** tests that loop over 100 random seeds are replaced by tests over the five layouts; new map-check stage that walks into each cave.

## Verification
- Unit tests: each layout file loads and is valid (paths connected, slots flat and dry, caves reachable, no trap pockets); determinism.
- Map check per layout: walk start to goal, frame rate at least 28 at start, middle, goal and inside a cave, video memory under budget, build time under 5000 ms.
- Screenshots of every formation, cave and landmark for the owner; `visual-scout` for the codes in `game-map-asset-fixer`.

## Answered by the owner (2026-11-27)
- **Five layouts for the whole open world** (not five per biome level). Biome variety comes from the layouts' own biomes and zones.

## Step 0 as built (2026-11-27)
- `World/NagaraWorlds.h/.cpp`: the table of five layouts and the rules (first pick, next on goal, another on death).
- Terrain seeds hand-picked from the survey test `Nagara.World.Layouts.SeedSurvey` (run with `-NagaraSurvey`; 40 seeds per biome): 1 Highland Valley (seed 1, 0.872), 2 Wetland Pools (17, 0.866), 3 River Steps (25, 0.893), 4 Deepwood Gorge (30, 0.862), 5 Highland Pass (12, 0.868). Names are PLACEHOLDER.
- `UNagaraRunSubsystem::BeginWorld`: `-NagaraWorld=N` forces a layout; `-NagaraSeed=N` keeps the old raw-seed path for reproducing old checks; otherwise a layout is picked. Goal reached: next layout. Death: a different layout.
- Run difficulty still rises by level; the layout only fixes the land. Camps and sites are still the terrain's own, so they are the same per layout for now (slot variation comes with the layout data files in step 1-2).
- Layout data files (formations, caves, zones, slots) start in step 1 with the first formations.

## Risks
- **Video memory** (C61 already over by up to 57 MB). Shared kit, 2K in game, baked instance lists; measured per layout.
- **Cave camera** clipping; mitigated by the size rule and a camera check stage.
- **Five fixed layouts get familiar.** Mitigated by slot variation, landmarks per layout and, later, more layouts.
