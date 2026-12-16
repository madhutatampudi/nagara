---
name: procedural-map-generation
description: Use when designing, implementing or debugging procedural maps, levels, dungeons, terrain or worlds - noise stacks, rule/grammar passes, hand-authored room or chunk libraries (Spelunky, Dead Cells style), Wave Function Collapse, BSP/cellular automata, biome blending, seeds and determinism, chunk streaming, save-as-seed-plus-deltas, difficulty scaling, validation/playability checks, repetition, and performance budgets. Pairs with roguelike-loop-design and level-streaming-and-performance.
---

# Procedural map generation

Senior stance: **procedural generation is a content multiplier, not a content replacement.** The studios that shipped good proc-gen (Spelunky, Dead Cells, FTL, Minecraft, No Man's Sky) used the algorithm, in Motion Twin's words, "in the most restrained way possible" ([Dead Cells](https://www.gamedeveloper.com/design/building-the-level-design-of-a-procedurally-generated-metroidvania-a-hybrid-approach-)) and spent their effort on hand-authored pieces, rules and validation. The algorithm is the easy part.

## Ask first (max 5)
1. What does the generator serve: replayability (roguelike runs), scale (open world), or production cost (small team)?
2. Genre and the movement verbs it must respect (jump height, dash distance, line of sight). Those are the constraints.
3. 2D tiles, 2.5D rooms, or 3D terrain/voxels? Does the map stream as the player moves, or generate per level?
4. Must seeds reproduce **across platforms and versions** (daily runs, shared seeds, multiplayer, replays)?
5. What must be guaranteed every time: reachable exit, key before lock, shop per floor, boss arena, etc.?

## The pipeline that works: noise, then rules, then hand-authored set pieces, then validation
1. **Fixed frame (hand-authored macro structure).** Dead Cells fixes the world map, how levels interconnect and where the progression keys are: "the overall world layout is fixed and designed by hand" ([Bénard, Dead Cells hybrid approach](https://www.gamedeveloper.com/design/building-the-level-design-of-a-procedurally-generated-metroidvania-a-hybrid-approach-)).
2. **Graph / grammar (rules decide topology).**
   - Dead Cells builds a per-biome **concept graph**: entrance and exit first, then special rooms (treasure, merchant), then combat and exploration tiles. The graph sets length, the number of special tiles, how labyrinthine the biome is, and the distance from entrance to the nearest exit (same source).
   - Spelunky generates a **solution path** through a 4x4 room grid first (random left, right or down), assigns room types with guaranteed exits, and fills non-path rooms afterwards ([Darius Kazemi, Spelunky Generator Lessons](https://tinysubversions.com/spelunkyGen/)).
3. **Hand-authored chunks fill the graph.** Dead Cells rooms are hand-designed per biome and purpose, with parameters for entrances, exits and role. Prison rooms aren't reused in the sewers, so each biome keeps a strong identity. The generator tries random rooms until one satisfies the graph node (same source).
4. **Noise for natural variation, inside rules.** Layered noise with octaves, then redistribution, gives elevation; a second noise gives moisture; together they pick the biome ([Red Blob Games: terrain from noise](https://www.redblobgames.com/maps/terrain-from-noise/)). Minecraft uses gradient noise so "blocks and chunks fit with their neighbors", and combines multiple noises to get hills and valleys with real height differences ([Minecraft Wiki: World generation](https://minecraft.wiki/w/World_generation)).
5. **Population pass with budgets.** Dead Cells derives the monster count from combat-tile length (e.g. 1 monster per 5 tiles). Dangerous monsters "count for 10 tiles", and there are per-type placement rules ([Dead Cells](https://www.gamedeveloper.com/design/building-the-level-design-of-a-procedurally-generated-metroidvania-a-hybrid-approach-)).
6. **Validation, then reject or repair** (see the checklist below). Never ship a generator without one.

## Technique cheat sheet (when to use what)
| Technique | Good for | Limits |
|---|---|---|
| Room/chunk libraries + path graph | Platformers, action roguelikes, metroidvanias | Needs lots of authored chunks to avoid déjà vu |
| BSP rooms + corridors | Classic dungeon layouts | Recognisably roguelike: rectangular rooms joined by corridors ([Grid Sage Games mapgen overview](https://www.gridsagegames.com/blog/2014/06/procedural-map-generation/)) |
| Drunkard's walk / tunnelers | Caves, organic mixes of open and narrow areas | Redundant passages; needs cleanup (same source) |
| Cellular automata | Natural caves | Disconnected pockets; flood-fill and connect afterwards |
| Noise stacks | Terrain, biomes, resource distribution | No guarantees about gameplay; needs rules on top |
| **Wave Function Collapse** | Local tile coherence, decorative variation, building facades | See below |
| Engine tools (UE5 PCG framework) | Scattering foliage, rocks and props at world scale, partitioned for World Partition | Authoring-heavy; profile generation cost ([Epic: PCG overview](https://dev.epicgames.com/documentation/en-us/unreal-engine/procedural-content-generation-overview), [PCG GPU processing](https://dev.epicgames.com/documentation/en-us/unreal-engine/using-pcg-with-gpu-processing-in-unreal-engine)) |

### WFC: what it is and its real limits
- WFC is constraint solving: propagate adjacency constraints, collapse the lowest-entropy cell, and backtrack on **contradictions**. With good tilesets backtracking is "rarely necessary", so many implementations skip it and restart instead ([Boris the Brave: WFC explained](https://www.boristhebrave.com/2020/04/13/wave-function-collapse-explained/), [mxgmn/WaveFunctionCollapse](https://github.com/mxgmn/WaveFunctionCollapse)).
- The big limit: "Because WFC only constrains nearby tiles, it rarely generates large scale structures, which can give large levels a homogenous, unplanned look." Use another technique for the large structure and let WFC pick tiles ([WFC explained](https://www.boristhebrave.com/2020/04/13/wave-function-collapse-explained/); see also [constraint-based tile generators](https://www.boristhebrave.com/2021/10/31/constraint-based-tile-generators/)).
- Practical rules: use WFC *inside* a room or region whose topology a graph already decided; cap retries; log the seed on every contradiction; and never rely on WFC to guarantee reachability. Validate it.

## The hardships, and how studios overcame them
### 1. Chaos and no sense of place
- Dead Cells' first full-procedural attempt improved combat freshness but "the level design took a great big hit... illogical, chaotic and left you with no feeling of consistency or immersion." They fixed it with the hybrid fixed-frame, graph and authored-tiles approach ([Bénard](https://www.gamedeveloper.com/design/building-the-level-design-of-a-procedurally-generated-metroidvania-a-hybrid-approach-)).
- In 3D, Hopoo abandoned procedural terrain for Risk of Rain 2: "the level of difficulty needed to make interesting / memorable procedural maps in 3D was too much for our team size". They shipped premade stages with toggled elements and random objects and enemies instead ([Game Developer: Risk of Rain 2](https://www.gamedeveloper.com/design/how-moving-from-2d-to-3d-shaped-the-design-of-i-risk-of-rain-2-i-)).
- **Lesson:** in 3D or for small teams, prefer authored spaces with procedural *population and variation*.
- **If the world is hand-authored and interconnected (Metroid-like), think world first, genre second.** Team Cherry on Hollow Knight: "do you let a genre dictate decisions in your own game? ... I don't think we ever did anything like that. We just said we're going to make an adventure in this big world" (Ari Gibson). Thinking of it as a world makes layout decisions for you: "If you have a big lake, you have a sense of where it should go" (Gibson). In PC Gamer's words, most enemies and rooms "started life on paper"; William Pellen describes an early layout, a central crossroads with areas around and below it, that is still visible in the shipped map ([PC Gamer interview](https://www.pcgamer.com/how-to-design-a-great-metroidvania-map/)). Procedural tools still fit here for population and variation, not layout.

### 2. Repetition (runs that feel the same)
- FTL had nearly 20,000 words of events, yet "one of the most common issues reviewers and players have with FTL is repetition of events". Subset concluded their time might have been better spent "finding ways to make common events more compelling" ([Game Developer mini-postmortems: FTL](https://www.gamedeveloper.com/business/a-mini-postmortem-roundup)).
- Derek Yu warns against relying on the "free value" of randomisation: "In a game with randomized levels, people will keep playing just to see what comes up" ([Spelunky book excerpt](https://www.gamedeveloper.com/design/how-i-spelunky-i-got-its-procedural-hook-actually-got-finished)). Variety has to come from **systems interacting** (his shopkeeper "shopstorm" story), not from more random tiles.
- Fixes:
  - perceptual uniqueness through landmarks and set pieces per run;
  - anti-repeat memory (don't reuse a chunk within N rooms or a run);
  - weight unseen content higher;
  - authored rare events;
  - systemic interactions between enemies, traps and items.

### 3. Seams and biome blending
- Noise is continuous, which is why it tiles across chunks. Seams come from per-chunk RNG or per-chunk normalisation. Always sample noise in **world coordinates**, never chunk-local, and blend biomes by weights (temperature/moisture or distance-to-border), not by hard switches ([Red Blob](https://www.redblobgames.com/maps/terrain-from-noise/), [Minecraft Wiki](https://minecraft.wiki/w/World_generation)).
- For authored chunks, define **edge sockets** (door positions, floor height, tile type) and only connect matching sockets.

### 4. Memory and streaming
- No Man's Sky's GDC talk covers generating planets "continuously in real-time", from voxel data upward, as a small team ([GDC Vault: Continuous World Generation in No Man's Sky](https://www.gdcvault.com/play/1024265/Continuous-World-Generation-in-No)).
- Rules:
  - generate per chunk on worker threads;
  - make each chunk a **pure function of (world seed, chunk coord, version)**;
  - keep a generation-time budget per frame;
  - prefetch along the velocity vector;
  - discard and regenerate instead of keeping everything in memory.
- Combine with grid streaming (see `level-streaming-and-performance`).

### 5. Determinism and cross-platform floats
- Seeded RNG isn't enough. Different compilers and CPUs can round floats differently (FMA contraction, x87, library `sin`/`cos`) ([Gaffer: floating point determinism](https://gafferongames.com/post/floating_point_determinism/)).
  - Box2D reached cross-platform determinism by disabling FMA contraction (`-ffp-contract=off`) and controlling trig functions ([Box2D determinism](https://box2d.org/posts/2024/08/determinism/)).
  - Answers on [gamedev.SE](https://gamedev.stackexchange.com/questions/202475/consistent-cross-platform-procedural-generation) recommend integer or fixed-point math when bit-identical results matter. Treat that thread as community advice; the answers disagree on how much float you can trust.
- Practical rules:
  - one PRNG per subsystem, derived from a hash of (seed, chunk, purpose), so adding a new feature doesn't shift every later roll;
  - never use the engine's global `rand()` or unordered hash-map iteration in generation;
  - **version your generator** and store the version with the seed;
  - test in CI that a set of golden seeds produce identical map hashes on every platform.
- Spelunky's **Daily** challenge (everyone plays the same seed) only works because of this discipline ([Spelunky excerpt intro](https://www.gamedeveloper.com/design/how-i-spelunky-i-got-its-procedural-hook-actually-got-finished)).

### 6. Saving: seed plus deltas
- Save `(generator version, seed)` plus a **delta log** of what the player changed (opened chests, destroyed walls, placed blocks, killed uniques). Regenerate the chunk, then apply its deltas. Keep deltas per chunk so streaming loads only what's needed.
- If you change the generator after launch, either keep the old version's code path for old saves or migrate them. Otherwise old saves silently produce different worlds.

### 7. Difficulty scaling
- Scale by **depth or progress** through parameters the generator reads: enemy budget per tile, elite share, trap density, room size, branching, resource scarcity. Don't scale by just inflating HP. Hades put smaller chambers early in each biome and larger ones later to match escalating fights ([Kotaku](https://kotaku.com/hades-level-design-is-less-random-than-it-seems-1845254545)). The distance fields you already compute for connectivity can drive enemy flee and approach too (Dijkstra maps; see `combat-feel-and-encounter-design`).
- Dead Cells' per-tile monster budget and enemy "weights" are a clean template ([Bénard](https://www.gamedeveloper.com/design/building-the-level-design-of-a-procedurally-generated-metroidvania-a-hybrid-approach-)). It also aimed at "dramatic peaks and relaxing breaks" via an AI-director philosophy borrowed from Left 4 Dead (same source).

## Validation and playability checklist (run on every generated map)
- [ ] **Reachability:** flood fill or pathfind from start to exit using the player's real movement graph (jump arcs, dash gaps), not just tile adjacency.
- [ ] **Lock-and-key order:** every lock's key is reachable without passing that lock.
- [ ] Required rooms present (shop, treasure, boss), with min/max distances respected.
- [ ] No unwinnable spawns: no enemies or hazards within X tiles of the entry; no instant-damage traps on landing spots.
- [ ] Resource floor: minimum healing or currency per floor.
- [ ] Pacing curve: alternate combat with rest (count combat tiles between safe rooms). Left 4 Dead's director does the same at runtime: build up, a 3-5 s peak, then a relax period ([Booth, AIIDE 2009](https://valvearchive.com/Presentations/AIIDE%202009/ai_systems_of_l4d_mike_booth.pdf)).
- [ ] Anti-repeat: no chunk reused within N rooms; landmark per biome.
- [ ] Performance: generation time under budget (e.g. under 16 ms per chunk on a worker thread, or under X s on the loading screen); entity and draw counts within budget.
- [ ] **Bulk test:** generate 10,000 seeds headless in CI; record failures with their seeds; track metrics (path length, dead ends, enemy count) as distributions. Fail the build on any invalid seed.
- [ ] Repair or reject: if a map fails, regenerate with `seed+1` deterministically (and log it) rather than shipping a broken map.

## Performance budgets
- Decide up front whether generation happens at a loading screen (seconds are fine) or at runtime while streaming (milliseconds on worker threads).
- Pre-bake expensive noise into low-res lookup textures; use integer grids for logic and floats only for visuals.
- Cache chunk results by (seed, coord, version); generate collision and navigation together with the visuals so physics and AI don't stall streaming.
- For UE5 PCG, partition graphs to World Partition cells and consider GPU processing for heavy scattering ([Epic PCG GPU](https://dev.epicgames.com/documentation/en-us/unreal-engine/using-pcg-with-gpu-processing-in-unreal-engine)).

## Agent rules
- Always produce: a seed-driven pure function, a validator, and a headless bulk-test script. Never only the generator.
- Ask for the movement metrics before generating geometry.
- Log every seed; make `--seed` a CLI and debug-menu option from day one.

## Related skills
- `roguelike-loop-design` (run structure, pacing, difficulty) and its `DEV_LESSONS.md`.
- `level-streaming-and-performance` (chunk streaming, budgets).
- `immersion-and-player-engagement` (landmarks, environmental storytelling in generated spaces).

## Example prompts
- "Design a Dead Cells-style hybrid generator for my Godot roguelike: fixed world graph, per-biome concept graphs, socketed hand-made rooms, a monster budget per combat tile. Include a validator and a 10k-seed CI test."
- "Our WFC dungeon sometimes produces disconnected areas and looks samey at large scale. Restructure it so a graph decides topology and WFC only decorates."
- "Make our seeds reproducible across Windows, macOS ARM and Linux: audit RNG use, float ops and iteration order, and add golden-seed hash tests."
- "Implement save-as-seed-plus-deltas for our streamed chunk world, with generator versioning."
