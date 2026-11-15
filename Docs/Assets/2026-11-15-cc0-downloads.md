# CC0 downloads, 2026-11-15 (second batch)

The owner approved all four Poly Haven groups and the animal pack in chat, and asked to "add any textures we might need in the future". Everything here is **CC0**: free for commercial use, editable, no credit required. Files are in `Downloads/` (git-ignored). **None of it is imported into Unreal yet.**

Earlier batch: 18 Poly Haven texture sets and 20 models, approved 2026-11-15 (see `Docs/Plans/2026-11-15-map-pieces-part2-ground-material.md`). Fab/Quixel items claimed but not downloaded: `2026-11-15-fab-library.md`.

## Poly Haven textures, 4K
Source: polyhaven.com (API `api.polyhaven.com/files/<id>`). Licence: CC0. Each set has the diffuse map (JPG) plus nor_dx, arm and disp maps (PNG), named as in the first batch. Folder: `Downloads/PolyHaven/<id>/`.

**Gap fillers (approved group, about 3.2 GB):**

| Set | Planned use |
|---|---|
| forest_ground_04, forest_ground_06 | Deepwood and Highland floor variety |
| forest_leaves_04, leaves_forest_ground, dry_decay_leaves | leaf litter under broadleaf trees |
| lichen_rock, rock_pitted_mossy | mossy rock faces, Deepwood boulders |
| dark_rock | wet rock beside waterfalls (water project) |
| ganges_river_pebbles, clean_pebbles | river beds and banks |
| red_laterite_soil_stones | red soil, a ground with an Indian character (PROPOSED) |
| damp_beach_sand | lake shores |
| brown_mud_rocks_01 | Wetlands mud |
| grass_path_3, rocks_ground_01 | worn trails (walking paths) |
| withered_grass | dry meadow, Highland |
| cliff_side, rock_face_04 | cliff faces |
| knotted_pine_bark | conifer bark |

**Future use (owner's open request, picked by Claude):** brown_mud, brown_mud_03, forest_leaves_03, forrest_ground_03, forrest_sand_01, gravel_ground_01, leaf_scattered_gravel, rock_ground, rock_ground_02, rocks_ground_02, rocky_trail_02, dirt_floor, pebble_ground_01, worn_rock_natural_01, dry_riverbed_rock, coast_sand_rocks_02, seaside_rock, japanese_cedar_bark, bark_platanus, jolcham_oak_bark_01. Four are for built places (ruins, shrines, temple floors), if those come: old_stone_wall_02, stacked_stone_wall, rock_embedded_floor, stone_tiles_02.

## Poly Haven models, 2K glTF
Folder: `Downloads/PolyHaven/models/<id>/`. Licence: CC0.

| Group | Models | Size |
|---|---|---|
| Small plants and clutter | moss_01, pine_roots, dead_tree_trunk, dry_branches_medium_01, tree_stump_02, grass_medium_01, celandine_01, dandelion_01, shrub_01, nettle_plant, weed_plant_02, root_cluster_02, single_root, stone_01, bark_debris_01 | about 190 MB |
| Rocks and cliffs | coast_rocks_05, coastal_cliff_02, coastal_cliff_04, namaqualand_cliff_01, namaqualand_cliff_02, namaqualand_boulder_02, namaqualand_boulder_04, sand_rocks_small_01 | about 205 MB |
| Trees (heavy) | fir_tree_01 (510 MB), pine_tree_01 (982 MB), jacaranda_tree (230 MB), island_tree_03 (98 MB), pine_sapling_small, pine_sapling_medium, fir_sapling, fir_sapling_medium (433 MB together) | about 2.25 GB |

**Warning:** the trees are very dense scans. Test one on the laptop (4 GB GPU) before placing many; they may need decimation in Blender or Nanite. The pines and firs answer open check C18 (Highland has no conifers).

## Quaternius Ultimate Animated Animal Pack (placeholders)
- Source: quaternius.com/packs/ultimateanimatedanimals.html (files hosted on the author's Google Drive). Licence: CC0 1.0; the pack's `License.txt` is kept beside the files.
- Folder: `Downloads/Quaternius/UltimateAnimatedAnimals/FBX/`, 12 FBX files, about 40 MB: Alpaca, Bull, Cow, Deer, Donkey, Fox, Horse, Horse_White, Husky, ShibaInu, Stag, Wolf. Each has 12 or more clips (walk, gallop, jump, attack, death and others, per the pack page; not yet opened).
- **PLACEHOLDER:** low-poly and stylised, so they will not match 4K scanned ground. They let the wildlife wandering and fleeing (living world project 4) be built now, and can be swapped later.

## Still missing (no free source found)
Lily pads (C19; reeds are covered by the Fab bulrush and common reed), swamp or mangrove trees, realistic animated animals, birds, butterflies.
