# Map generation v2: one continuous world — design

**Date:** 2026-11-14 · **Status:** APPROVED by the owner on 2026-11-14 ("build from there"). Size, deep water and swim numbers are Claude's defaults the owner may still change · **Phase:** 5 (procedural generation), third pass
**Replaces** the grid, tier and water parts of `2026-11-13-open-chunk-map-design.md`. Owner feedback: `2026-11-14-map-generation-v2-requests.md`.

## Why
The owner played `Lvl_ForestWorld` and says it "looks like we just placed random cubes and expect the player to feel it's a map". The clunkiness pulls the player out of the world. The level must feel like **one completely generated place**: smooth to walk through, no visible squares, nothing clipping, rarely blocked. Player experience comes first.

## Today (what this replaces)
- `NagaraMapLayout`: a 32 × 20 grid of 30 m square chunks. Each chunk has one of three flat height tiers 4 m apart, a type, and open, ramp, ridge, cliff or blocked edges.
- `NagaraMapGenerator::BuildGround`: one box per chunk; cliff faces along square edges; water is a whole chunk with a flat plane and an invisible wall.
- This is the source of the cube look, the square water and the blocked routes. Clipping comes from props of one chunk crossing into a neighbour that knows nothing about them.
- **Kept:** content and fight logic (camps, wardens, traps, caches, puzzles, secrets, pickups), the per-area streaming of enemies and pickups with remembered state, navigation invokers, the loop and death flow, the HUD map, buildings and models, the `-NagaraMapCheck` run.

## Goals
1. **One continuous landscape:** a smooth height map with hills, valleys, plateaus, gentle slopes and occasional steep rock faces. No visible grid anywhere.
2. **Organic regions about 300 m across** (owner: chunks 10 times bigger, not squares). Each region has a character (forest, clearing, ruin, camp...). Region borders are irregular and blend (tree density, ground colour, props), and are never walls.
3. **Easy to walk:** most of the map can be walked. Barriers exist only as landmarks and to shape routes, never as dead ends.
4. **Natural water:** rivers follow valleys with curved banks; lakes fill basins. Water depth varies smoothly: shallow edges are waded, deep middles are swum (part 3).
5. **Nothing clips:** buildings, trees, rocks, camps and paths all reserve space on one shared map before placing.
6. **A fixed set of 100 checked maps** (owner's choice A). The game picks from a list of 100 seeds that passed every check. More can be added later (owner: "we can add more variants later").
7. **Swimming** (part 3): the hero swims in deep water and cannot fight while swimming. A stamina limit leads to drowning. Enemies follow into water.

## Non-goals
- Caves, overhangs, climbing.
- Enterable buildings.
- Unreal's Landscape system, or baked levels per map (option 2 was rejected: disk size, rebake time, slow to add variants).
- Mobile tuning beyond keeping the budgets sane.

## Anti-goals (a failure even if it technically works)
- Any straight, square or grid-aligned shape the player can see: ground steps, water edges, cliff lines, tree rows.
- Being stopped by an invisible wall, or walking into a dead end with no visible reason.
- Large empty stretches with nothing to find.
- Stutters while the world loads around the hero, or a frame rate under 60 (720p, this PC).
- Trees or props through buildings, floating, or buried.

## Approaches considered
| | Approach | Trade-off | Outcome |
|---|---|---|---|
| 1 | **Generate the ground at load time** from the seed: height map, then mesh tiles that stream around the hero | 100 maps cost almost no disk space; improving the generator improves all maps; ground looks simpler than Landscape unless the material is worked on | **Chosen by the owner** |
| 2 | Bake 100 Landscape levels in the editor | Best ground quality; gigabytes on disk, hours to rebake on every change, slow to add variants | Rejected |
| 3 | Edit a Landscape at runtime | The engine does not support it in a shipped game | Dropped |

## Design

### Size (Claude's call, a setting; the owner may change it)
- Level 1: **1.2 km × 1.8 km**, about 24 regions averaging 300 m across. Today's level is 600 m × 960 m.
- A straight sprint from start to goal takes about 4 to 5 minutes; a real run takes 30 to 45 minutes, as before.
- Later levels may grow a little, as today.

### Pipeline (all deterministic from the seed)
1. **Regions:** scatter about 24 seed points with minimum spacing, then build Voronoi cells. Warp the borders with noise so no edge is straight. Assign each region a type using the existing type mix, with difficulty rising with distance from the start. The start is low ground on one end; the goal is a high, visible place on the far end.
2. **Height map:** a grid sampled every 2 m (pure data, in `NagaraMapLayout`). Layers:
   - broad noise for hills;
   - a height per region, blended smoothly across region borders, giving valleys and plateaus (the old tiers become soft and 2 to 12 m apart);
   - river valleys carved along paths that run downhill;
   - lake basins in low regions;
   - flattened pads where fights, camps, buildings and puzzles go.
3. **Walkability:** slopes the hero and enemies can climb (under about 35°) are walkable. Steeper faces are rock cliffs, dressed with the existing cliff meshes. Ridges are rare landmark spines with several passes.
4. **Water:** a water surface height per river and lake. Depth = surface − ground, and it changes smoothly. Under about 60 cm the hero wades, slowed as today. Deeper, the hero swims (part 3); until part 3 lands, deep water stays blocked. Bank meshes follow the shoreline curve. Fords, fallen trunks and the Blender bridge are placed where the river is narrow.
5. **Occupancy map:** one grid, sampled every 50 cm, holding every footprint (buildings, camps, pads, paths, water, trees, rocks). Placement order: goal/start/landmarks, then buildings and camps, then paths, then trees, then rocks and undergrowth. Each item reserves its footprint plus a margin and is skipped if it overlaps. Trees snap to the ground and stay off steep slopes and paths.
6. **Paths:** worn dirt trails between region centres and points of interest, following the gentlest slope. They are what makes the map read as a place, and they guide the player without walls.
7. **Mesh tiles:** the height map is cut into 100 m tiles (an internal streaming unit the player never sees, with seamless shared edge vertices). Each is a `UDynamicMeshComponent` (engine GeometryFramework module; no plugin change) with collision. Level of detail: full detail near the hero, simplified further out; distant tiles always visible so the horizon is continuous. Ground material: blend grass, dirt, rock and mud by slope, height and wetness, so it looks natural.
8. **Streaming:** the existing activate/deactivate logic moves from 30 m chunks to the 100 m tiles. Enemies, traps and pickups still exist only near the hero, with remembered state. The navmesh still builds around the hero only.

### The 100 maps
- `NagaraMap::Validate` grows into a score. Hard fails:
  - an unreachable point of interest;
  - fewer than two separate routes to the goal;
  - more than 5% of land region area unwalkable;
  - any overlap in the occupancy map;
  - a point of interest on a slope or under water.
- Soft score: route length, variety of region types, spacing of fights, share of the map that is open.
- A unit-test-style tool runs seeds until 100 pass, then writes them to `Config/NagaraMapSeeds.txt` with their scores. The game picks only from this list. `-NagaraSeed=N` still works for any seed.
- For each of the 100, a top-down picture of the height map and regions is saved to `Saved/MapPreviews/`, so they can be looked over at a glance.
- Adding variants later: run the tool again and add the new seeds.

### Swimming (part 3)
- **Movement:** the hero enters `MOVE_Swimming` when the water at its position is deeper than about 1.2 m. The movement component decides this from the height map and water surface, not from water volumes. Swim speed is about half of running speed. Getting out is a smooth walk up the bank.
- **No fighting** while swimming: attacks and blocks are refused, and any ongoing combo is cancelled.
- **Breath:** a stamina bar shows while swimming and drains (about 20 s of breath). When it is empty the hero loses health steadily until it reaches land or dies. Breath refills quickly on land.
- **Enemies follow:** water areas get a "swim" navigation area (slower cost). Enemies swim after the hero but cannot attack while swimming, so the hero leaving the water is the moment of danger.
- Exact numbers are tuning and can be changed by the builder.

## Build order (each part built, verified and shown to the owner before the next)
1. **Ground and layout:**
   - regions, height map, water shapes (deep water blocked for now), mesh tiles and material, streaming, the validator and the 100-seed tool;
   - content kept working by placing the existing point-of-interest code on region pads.
2. **Placement:** the occupancy map, trails, trees and props on slopes, buildings on pads, and clipping checks.
3. **Swimming:** movement, breath and drowning, no combat in water, enemies swimming.

## Verification (on top of the project's standard)
- **Unit tests:**
  - the same seed always gives the same map;
  - region borders are not straight;
  - the validator rejects broken layouts;
  - the 100-seed list all pass.
- **`-NagaraMapCheck`,** updated:
  - walk start to goal on several of the 100 seeds;
  - sample reachability;
  - no overlaps;
  - a frame rate of 60 or more at start, middle and goal;
  - no stutter over 50 ms while crossing tile borders.
- **Screenshots:**
  - from the hero's view: no visible squares, water edges look natural, no trees in buildings;
  - top-down previews of a sample of the 100 maps.
- **Swimming (part 3):** swim, drown, no attacks in water, and an enemy follows into a lake. Run several times, because it involves enemy AI.

## Left to the builder
- noise settings;
- exact tile size and level-of-detail distances;
- the Voronoi warping method;
- mesh simplification;
- the material blend;
- the exact swim numbers;
- how the HUD map draws regions instead of squares.

## Risks
- **Runtime collision cooking for mesh tiles may hitch.** Mitigation: cook on load behind the loading screen, or keep collision simple near the hero only.
- **Generation time for 1.2 × 1.8 km at 2 m spacing (540,000 samples) must stay under about 3 s.**
- **Navmesh around the hero on rolling ground may lag a sprinting hero.** Measured in the map check.
