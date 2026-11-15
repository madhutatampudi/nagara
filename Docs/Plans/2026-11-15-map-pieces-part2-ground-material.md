# Map pieces, part 2: ground material — Implementation Plan

**Goal:** replace the single flat-looking ground with a detailed 4K-sourced material, specific to each biome, that blends by slope, wetness and paths and shows no tiling.

**Spec:** `Docs/Design/2026-11-14-handmade-pieces-map-design.md`, section 6 (Ground detail) and section 8 (Assets). Build order step 2.

**Execution:** native, in this session. The owner moved to part 2 on 2026-11-15 ("go to part 2"). Part 1 tasks 4 and 5 (the game following the outline, then screenshots and the final review) are deferred and recorded in `Docs/OpenChecks.md`.

## Global constraints
- The 18 Poly Haven CC0 sets approved and downloaded on 2026-11-15 are in `Downloads/PolyHaven/<id>/`. Nothing else is downloaded without approval.
- **4K is kept, and the laptop is capped at 2K** per texture through each texture's own `MaxTextureSize`. This is an asset property, not a project setting, so no `.ini` changes. A better PC raises the cap later by re-running the import with a different value.
- 60 FPS on High at 1080p on the dev laptop (RTX 3050 Ti, 4 GB). The ground must not push video memory over budget.
- The terrain mesh's vertex colours stay as they are: R = rock (steep), G = trodden earth (pads and paths), B = wet (near water), A = height 0..1.
- No edits to `Variant_*`. Material work is done by editor Python scripts in `Nagara/Tools/Python/`, as for `phase5_terrain.py`.

## Layers per biome (the material takes five layers)

| Layer | Driven by | Highland | Wetlands | Riverlands | Deepwood |
|---|---|---|---|---|---|
| Ground A (main) | everywhere else | dry_ground_01 | mud_forest | leafy_grass | forest_floor |
| Ground B (variety) | large soft noise | sparse_grass | muddy_tracks | grass_path_2 | brown_mud_leaves_01 |
| Rock | R (slope), projected from the sides | rock_face_03 | mossy_rock | river_small_rocks | rock_wall_08 |
| Earth / path | G | rocky_trail | rocky_trail | grass_path_2 | forrest_ground_01 |
| Wet | B | brown_mud_02 | brown_mud_02 | coast_sand_01 | roots |

`rocky_terrain_02` is the Highland's second rock, used for scree on hill crests where the rock and ground layers meet. It is optional if the sampler budget runs out.

## Review focus
- A **biome seam:** the far end of a level blends into the next biome. In v1 one biome's set covers the whole level. The seam blend is recorded as owed, not hidden.
- **Video memory at 2K:** five layers times three maps, about 80 MB per biome. Measure it in the running game with `stat streaming`.
- **Tiling on open ground** seen from a high point: check it in a screenshot.
- **Rock stretching** on hill walls and cliffs: rock must be projected from the sides (triplanar).
- **Wet sheen on Wetlands flats:** the water table flats must read wet, not plastic.

---

### Task 0: video memory runs out on the second loop
The owner's screenshot showed "Video memory has been exhausted (14,036 MB over budget)" at LEVEL 1, LOOP 2. The ground textures add memory, so this goes first.
- [ ] Reproduce: a map check that plays into a second loop, logging `stat streaming` and the instance counts per loop. Write it as a check stage if none exists.
- [ ] Find what the first world leaves behind (terrain actor, instanced meshes, dynamic material instances).
- [ ] Fix it, and add a check line: video memory and instance count in loop 2 are within 10% of loop 1.
- [ ] Changelog and OpenChecks.

### Task 1: import the ground sets
- **Create:** `Nagara/Tools/Python/part2_ground_import.py`.
- For each of the 18 sets, import Diffuse (sRGB), nor_dx (normal map), arm (masks, not sRGB) and Displacement (masks, not sRGB, single channel). They go to `/Game/World/Textures/Ground/<id>/T_<id>_{D,N,ARM,H}`.
- Set `MaxTextureSize = 2048` on each. Every texture streams, with mips.
- [ ] Run it, and check that 72 assets exist and each reports a 4096 source with a 2048 cap.

### Task 2: the ground material v2
- **Create:** `Nagara/Tools/Python/part2_ground_material.py`, which builds `M_NagaraGroundV2`, plus `MI_Ground_<Biome>` instances for the four biomes.
- **Five layers as texture parameters**, each with D, N and ARM, using shared wrap samplers so the 16-sampler limit is not hit.
- **Blending:**
  - Rock by R, through a height-aware blend (each layer's height map decides which shows through at the edge, so transitions look like real ground, not a fade).
  - Earth by G and wet by B, the same way.
  - Ground B over Ground A by large-scale noise.
- **Rock projected from the sides** (triplanar) where the slope is steep, so hill walls do not stretch.
- **No tiling:** each ground layer is sampled at two scales, the second rotated about 37°, blended by distance. A large-scale colour variation goes on top.
- **Wet:** darker and smoother (lower roughness).
- **Tints and tiling sizes** are per-biome parameters on the instances.
- [ ] The material compiles. Its sampler and instruction counts are logged.

### Task 3: the game picks the biome's instance
- **Modify:** `NagaraMapGenerator.h/.cpp`. Add `BiomeGroundMats`, one per biome like `BiomeWaterMats`, used in `BuildWorldV2`. The current tint path stays as a fallback when an instance is missing.
- Wire the instances onto the generator in `Lvl_ForestWorldV2` by a script step, then rebake the navmesh (map scripts wipe it).
- [ ] A unit test that the generator picks the biome's instance; the build, the unit tests and the Blueprint compile.

### Task 4: look and measure
- [ ] Screenshots, levels 1–4 (one biome each), with the shot tour: the start, a high point and a slope.
- [ ] The map check at 1080p on levels 1–4, seeds 1234 and 7: 60 FPS or better.
- [ ] `stat streaming` video memory per biome.
- [ ] Look at every shot, then send them to the owner.
- [ ] Changelog and OpenChecks (biome seam blend, clutter underfoot, rocks breaking through: owed to the next parts).

## Not in this part
- Clutter underfoot and rocks breaking through (design section 6, last two points) need meshes. Their download list comes after this part, for approval.
- Gully and erosion tinting needs the erosion amount kept per sample; it is recorded as owed.
