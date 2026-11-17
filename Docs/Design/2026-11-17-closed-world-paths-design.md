# Closed world: paths through rocky hills, with waterfalls and side quests (design, AWAITING OWNER APPROVAL)

Date: 2026-11-17. Nothing here is built. Names, quest content and loot are **PLACEHOLDER**; no story canon is invented.

## Why
The owner asked (2026-11-17) for the map to feel lively and closed, not open: more hills and terrain; walking paths that are a line the hero follows; rocky hills and waterfalls along them; paths that lead to side quests; more ground textures; and hills that hide the far parts of the map so far content is not loaded or drawn, saving memory. Far textures currently fail to load because of the memory limit (C42: the game runs at about 3.1 GB of video memory).
Owner's choice: **A (hard corridors) with some B (a few saddle gaps)**.

## Update 2026-11-17 (owner, later the same day): three modes, one generator
The owner decided the game has three ways to play, all generated from the seed:
- **Open world:** the CURRENT v2 map, unchanged: free roaming, small quests that earn loot. It keeps the open generator (`bClosedWorld = false`).
- **Story mode:** new generated maps where the player travels along a given path (this design's carved valleys, paths and pockets) to follow the one story path.
- **Endless mode (hardcore):** a separate mode chosen from the menu. New generated maps of the same kind, repeating and escalating, with permadeath. Its exact rules are PROPOSED and still to be designed.
So this design now applies to **story and endless maps only**; the open world is not changed by it. Everything in the sections below that says "the world" means a story or endless map. The seed-pool, validator and memory goals apply to all three modes. What death means in the open world is OPEN.

## What exists today (inspected 2026-11-17)
- `NagaraTerrain*` builds the v2 height map at load: outline, hills (26/9/3 per 100 ha), erosion, water bodies, sites. `ANagaraMapGenerator` builds 100 m ground tiles and scatters plants, trees and camps, and `UpdateStreamingV2` activates content by distance from the hero.
- A test checks that one screening hill hides at least 25% of the view (C26). Hiding is only checked; it saves nothing.
- Memory is saved only by distance culling (trees 300 m, undergrowth 65 m). Nothing unloads because a hill is in the way.
- Paths do not exist yet in the v2 world (the old Biome plan and the Living World memory list them as owed).
- Earlier owner choices this REPLACES: "open roaming between areas" (2026-11-16) and "the hero may leave the trail anywhere" (2026-11-15). The pockets of enclosed dense forest, the teal-dark mood and the 30 FPS cap all stay.

## Goals
- The hero walks along a path through carved valleys. Steep rock and hills wall it in; the far world is hidden by the hills.
- A main route (start to goal) and branches that each end in a pocket holding a side quest.
- Waterfalls where a stream drops over a rock ledge beside the path, with wet rock and mist.
- More ground textures, chosen by slope, height, wetness and distance from the path.
- Memory and draw cost proportional to the stretch the hero is in, not the whole map.

## Non-goals
- No new quest content or loot (PLACEHOLDER kinds: camp, elite, hidden shrine). Hunting needs wildlife (later).
- No swimming, no wildlife, no new story canon.
- No packaged-build or menu work (separate roadmap steps).

## Anti-goals (a failure even if it technically works)
- A world that looks like boxes or a maze of straight corridors. Paths must wind and valleys must vary in width.
- Walls that can be seen through, or a valley the hero can fall out of.
- Hidden parts that visibly pop in when the hero turns a corner.
- A path the hero cannot finish (stuck pocket, unreachable goal).
- Handmade or baked maps. Everything is generated from the seed (owner's core rule).

## Approaches considered
1. **Path first, then hills (CHOSEN by the owner).** Generate the path network, then raise the ground around it into hills and cliff walls, leaving the path in a valley. Gives both the closed feel and the memory saving.
2. Keep today's ground and wall the route. Cheapest, but looks tacked on and saves little memory.
3. Stitch handmade rooms. Pieces clip; breaks "generated from the seed".

## Design

### 1. Path network (new, in the pure-data layer, tested without the engine)
- From the start pad, a **main route** is grown to the goal as a smooth curve (spline) that winds: it must turn at least about 120 m of heading change per 300 m, so it is never straight.
- **Branches** (about 3 to 6 per level, a setting) leave the main route and end in a **pocket**: a widened, enclosed clearing 40 to 70 m across, the place for a side quest. A few branches loop back to the main route (a second way round).
- Valley width follows the path: 12 to 30 m of walkable floor, wider at pockets and junctions.

### 2. Carving the world around the paths
- The height map becomes "mass of rock minus valleys": ground height rises with distance from the nearest path, to **rocky hills 15 to 60 m high** a short way out (the Highland and Deepwood get the highest).
- Walls beyond the valley floor are steeper than the walkable limit, dressed with the existing cliff meshes and rocks breaking through.
- **Saddles (the B part):** about one in four to one in six hills gets a low pass, 6 to 10 m wide, that lets the hero cut to a nearby valley. Placed by the generator, always walkable.
- The existing outline, erosion and hill code is reused for the outer ring and the wall surfaces. The old open-plain pieces (broad noise hills inside the world, free meadows) are reduced or removed.

### 3. Waterfalls
- A stream starts high, flows down a side valley and drops over a **rock ledge** (3 to 12 m) next to the path, ending in a pool and a stream that runs beside or crosses the path (ford). Wet-rock decal, mist particle and sound are placeholders until the water phase.
- The water level and depth logic of the existing water bodies is reused. No swimming: pools beside paths are wadeable or blocked.

### 4. Ground textures
- The ground material (`M_NagaraGroundV2`, 17 sets already imported) is extended with these layers: **path dirt** (worn, along the path centre), **rock and scree** (by slope), **wet mud and moss** (by wetness and valley depth), **grass** (by biome), **cliff rock** on walls. More variety comes from the unused imported sets, not new downloads. Any new download needs the owner's word.
- Blend by slope, height, wetness and distance from the path. Keep the "cheap tier" (fewer samples at distance) so cost stays inside the 30 FPS budget (C39).

### 5. Hiding and saving memory
- The world is divided into **stretches** along the path network (about 150 to 250 m of path each, split where hills block sight).
- Only the hero's stretch and its neighbours are fully loaded: trees, plants, rocks, camps, enemies and ground tiles. Others are unloaded, and their ground tile LOD is the lowest the hills leave visible.
- Hills are tall enough that, from any point on a path, no stretch more than one beyond the neighbours is visible except over a saddle. The generator verifies this with a line-of-sight check on the height map: a stretch counts as hideable only if hills block it.
- **No pop-in rule:** a stretch's content is loaded before it can become visible. It loads while still hidden by a hill, using the existing activation margin.
- Textures: the texture streaming pool is capped (project setting; owner's call), and models far from the hero are not drawn, so far textures are never requested.
- Target: video memory peak under the 3.1 GB budget with margin, measured by the existing `VideoMem` check line (C42).

### 6. Side-quest hooks
- Each pocket is a site that the existing camp and elite code can fill (the first side quests, as the Living World memory planned). Reward drops stay PLACEHOLDER (Decisions.md loot structure: run currency, relics from elites and secrets).
- A path's start is marked in the world (worn dirt, a cairn or a lantern post: placeholders) so it reads as leading somewhere.

## Constraints
- Unreal 5.8, C++ at load, deterministic from the seed. 30 FPS cap stays; the check goal is 28.
- Video memory: peak under the budget, and loop 2 must not exceed loop 1 by more than 10% (C42 check).
- The 100-seed pool, the validator and the existing unit tests are updated, not dropped.
- Existing mood (dark teal, fog, light shafts) stays.

## Build order (each part built, verified and shown to the owner before the next)
1. **Path network and carved valleys** (pure-data, unit tests, top-down previews of 10 seeds). Show the previews.
2. **Stretches, hiding and unloading** (streaming by stretch, pop-in check, memory numbers before and after).
3. **Ground texture layers** (path dirt, scree, mud, cliff rock) and screenshots of all four biomes.
4. **Waterfalls and rock ledges** (placeholder effects).
5. **Side-quest pockets** filled by the existing camp and elite code, then a full map check, frame rate and memory on levels 1 to 4.
C42 (video-memory fix and mood) is finished and committed first, so this starts from a clean base.

## Verification (on top of the project standard)
- Validator: every pocket and the goal reachable on foot; at least two ways to the goal on levels where a loop exists; no walkable pit; no point of the path crossing a wall.
- Hide test: from each path point, the share of the world visible must fall below a threshold (to be fixed in part 2, PROPOSED 35%).
- Pop-in test: log any stretch that becomes visible before it finished loading (must be zero).
- Memory: VideoMem line and `NAGARA_MEM` lines on all four levels, two loops.
- Screenshots looked at for each part (paths, walls, waterfall, ground).

## Left to the builder
Spline method, valley profile curves, exact counts and sizes (all PROPOSED numbers above are tunables), mist and wet-rock look, the texture pool size, and the naming of the new classes (the new code goes beside the terrain files, with names that start with `Nagara`).

## Risks
- Hard corridors can feel linear: saddles, loops and pocket variety are the answer, and the owner's play test (C10) decides.
- Unloading while hidden depends on hills being tall enough everywhere; low biomes (Wetlands) may need islands or fog as extra screens (PROPOSED).
- A big change to the ground generator: the 100-seed pool will need to be rebuilt.

## Owner decisions needed
1. Approve this design.
2. Is the texture streaming pool limit (a project-wide setting) allowed? PROPOSED: yes, only if parts 1 to 3 do not reach the memory target by themselves.
