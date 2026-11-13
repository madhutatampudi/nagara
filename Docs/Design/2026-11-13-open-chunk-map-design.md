# Open chunk map — design

**Date:** 2026-11-13 · **Status:** APPROVED by the owner on 2026-11-13, with the size increased ("yes, bigger") · **Phase:** 5 (procedural generation), second pass

## Intent

The owner does not want a straight map made of boxed rooms. Each level should be **one large, continuous map** that feels big, is divided into chunks, and is procedurally generated, so no two loops look the same and there is more than one way through.

## What the owner decided

- One continuous map per level, not a chain of rooms.
- Built from chunks, procedurally generated.
- Not straight: paths wind and fork.
- It must feel **pretty big**, not small.
- Approach A (open chunk grid) over winding paths between clearings (B) or true generated terrain (C).

## Approaches considered

| | Approach | Trade-off |
|---|---|---|
| **A (chosen)** | Open grid of chunks with no walls between them; natural barriers on some edges make routes wind and fork. | Reuses the existing generator, pickups, fights and loop. Terrain was added later the same day: see Terrain. |
| B | Irregular clearings joined by curving trails. | More organic than rooms, but still funnels the player along paths. |
| C | Hills and valleys generated from noise. | Most open, but Unreal cannot build its landscape at runtime; needs custom terrain meshes; highest frame-rate risk; the project brief postpones fully procedural terrain. |

## Design (my calls unless marked as the owner's)

### Size
- Chunk: 30 m × 30 m (unchanged).
- Level 1: **20 chunks wide × 32 long = 600 m × 960 m, 640 chunks** (raised from 12 × 20 at the owner's request). The current run is 7 rooms, about 210 m end to end.
- The hero sprints at 7 m/s, so a straight dash end to end is about 2 minutes 20 seconds; a real run with fights and detours should take 30 to 45 minutes. If that proves too long for one loop, the size is a setting.
- Width, length and chunk size are settings on the generator.

### Shape
- The player starts in the middle of one short edge. The goal landmark is near the far short edge.
- No walls between chunks. The outer edge is a dense wall of tall trees and rock.
- **Barriers** (rock ridges, thick tree lines, fallen trunks, ruined walls) close about 35% of the edges between chunks. They are placed so every chunk stays reachable and there are always at least two separate routes from start to goal. Gaps and loops are deliberate.
- A worn path wanders from the start to the goal as a hint, not a corridor. It is never the only way.

### Chunk types (chosen by the seed)
| Type | Share | Contents |
|---|---|---|
| Forest | ~45% | Trees, undergrowth rocks; three densities so it does not look uniform |
| Clearing | ~12% | Open ground, sometimes a pickup |
| Ruin | ~9% | Broken walls, pillars, floor slabs; cover and climbing-free |
| Raider camp | ~8% | 2 to 3 raiders asleep until the hero comes close; reward when cleared |
| Trap ground | ~6% | Spike plates and swinging logs across the natural gaps |
| Cache | ~3% | Reward guarded by spikes |
| Secret | 4 per level | Rare reward sealed behind a cracked wall inside a ruin |
| Puzzle | 4 per level | Push-block and pressure plate opening a walled cache |
| Elite ground | 4 per level | A warden; one always stands between the last chunks and the goal |
| Start, Goal landmark | 1 each | As now; the goal's flame is tall enough to see from far away |

Difficulty rises with distance from the start. Fights are **open-field**: no gates lock the hero in (gates made sense for rooms, not for open ground). Enemies give up the chase beyond about two chunks.

### Finding your way
- The goal's flame and a light beam are visible across the map.
- The HUD map becomes a window of the chunks around the hero, revealing as you explore, with a marker pointing toward the goal.

### Levels and the loop
- Reaching the goal starts **level 2**: a new seed, slightly larger and harder. Power-ups carry over between levels.
- Dying returns to level 1 as the next loop, with power-ups lost (unchanged; the story reason stays undecided).

### Performance plan
- Geometry stays instanced; trees get collision only near paths and fights.
- Enemies and traps exist only within about three chunks of the hero and are removed again when far away; their defeated or collected state is remembered.
- The navmesh rebuilds only around the hero (navigation invokers), not for the whole 600 m × 960 m at once.
- Target: 60 FPS or better on High at 1080p anywhere in the level, generation under 2 seconds.

## Terrain: tiered highlands (APPROVED by the owner on 2026-11-13, option A)

Chosen over smooth noise hills (slopes everywhere make fights, traps and pathfinding unreliable) and flat ground with scenery (terrain would add nothing to play). This supersedes "the ground stays flat" and replaces most rock-ridge barriers with real terrain.

My calls within option A:
- **Three height levels:** low, mid and high ground, 4 m apart. Regions of one level span several chunks, so the map reads as valleys and plateaus rather than a staircase.
- **Cliffs and ramps:** where neighbouring chunks differ in level there is a cliff face, unless a ramp or worn slope joins them. Ramps are placed so every chunk stays reachable and there are still at least two routes to the goal.
- **Gentle roll:** the ground within a chunk undulates by about half a metre. Fights, traps and puzzles sit on levelled pads.
- **Water:** one or two rivers wander across the low ground, with pools. Shallow water is waded slowly; deep water blocks like a cliff. No swimming. Crossings are fords, fallen trunks and old stone bridges. (Wading-only was proposed with option A and not objected to; treat as accepted unless the owner says otherwise.)
- **Enemies** do not enter deep water; they path around or wait.
- **Lookouts:** the start is on low ground and the goal on high ground, so its flame is visible from far off; high chunks give views over the map.
- **Build method:** terrain is generated as meshes with collision at runtime, because Unreal's landscape cannot be created during play. If this needs the engine's Procedural Mesh plugin enabled, that is a plugin change and I will ask first.

Extra verification: no chunk cut off by cliffs or deep water in 1,000+ layouts; ramps walkable by the hero and by enemies; nothing spawned inside a cliff or under water; frame rate with terrain at start, middle and goal.

## The Nagara on the horizon (APPROVED by the owner on 2026-11-13, option A)

- In every forest level the Great Tree's enormous silhouette stands far off in the mist, always in the same compass direction, and the goal lies toward it. The player does not reach it yet.
- It is deliberately distant and hazy: the tree's fate (survives, wounded, changed) is OPEN canon, so nothing about its condition may be readable.
- It is scenery only: no collision, no gameplay, no claim about what the tree is.
- Later, once the owner decides the tree's fate: the last level of a run reaches the Nagara's outer edge as a handcrafted area (option B). The full ruined city as a level (option C) waits for the story of the fall.

## Goals
- A level that feels large and explorable, different every loop.
- Every chunk and reward reachable; at least two routes to the goal.
- Same seed, same level.

## Non-goals (this pass)
- Caves, swimming, and terrain beyond three levels. (Hills, cliffs and water moved into this pass: see Terrain.)
- The Nagara as a playable place (only its distant silhouette is in this pass). New enemies have their own design: `2026-11-13-enemy-roster-design.md`.
- Saved progression.

## Anti-goals
- A corridor with scenery: if one route is obviously the only one, it has failed.
- Empty space: a big map with nothing to find in most chunks.
- A frame-rate drop from size.

## Verification
- Unit tests: 1,000+ generated layouts all connected with two or more routes; same seed gives the same level; type shares within range.
- Run check over several seeds: generation time, reachability of goal and rewards from the start, a real fight and reward, enemy spawn and removal by distance, frame rate at start, middle and goal, death into the next loop, goal into level 2.
- Screenshots looked at, including one from above.

## What stays
The pickups, power-ups, loop subsystem, HUD, traps, puzzle pieces, enemies and their attack behaviour, the textures and materials, and `-NagaraSeed`. The seven-room layout code is replaced; the handcrafted `Lvl_ForgottenForest` is untouched.

## Left to the builder
Exact barrier meshes and tree counts, the path-wandering algorithm, enemy spawn and removal distances, and how the HUD map window scrolls.

## Built on 2026-11-13: what differs from this design

- **Not done:** the gentle roll of the ground within a chunk. The ground is flat within each tier. It needs runtime terrain meshes.
- **Different:** the whole navmesh builds in about 6 seconds after the level appears, so navigation invokers were not needed. Enemies and traps are still streamed around the hero.
- **Different:** all tree trunks have collision, not only those near paths. Frame rate allowed it.
- **Added:** cliffs can be dropped down (never climbed), giving one-way shortcuts.
- **Kept:** the seven-room generator and its map were left in place rather than replaced.
- **Open:** frame rate must be re-measured on a quiet machine (see `CHANGELOG.md`).
