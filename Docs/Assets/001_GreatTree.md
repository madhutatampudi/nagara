# Asset 001: The Great Tree

Status: **BLOCKOUT built in engine, waiting for the owner's review.** Not the final sculpt. Asset 002 does not start until this one is approved (owner's rule: finish and approve one asset before the next).

Source: the owner's asset blueprint of 2026-11-14 and the blueprint sheet image. The sheet's technical numbers are illustrative; the table below is what the owner proposed as modelling targets.

## Targets and what the blockout measures

| Component | Target | Blockout |
|---|---|---|
| Total height | 120 m | 121.5 m, measured in the running game |
| Canopy diameter | 180 m | leaf spread planned at 178 m; 204 m to the tips of bare branches |
| Main trunk diameter | 24 m | nine stems grown together over roughly 24 m; **not one solid trunk** (see Gaps) |
| Largest exposed roots | 8-12 m wide | 9 roots, each 8-12 m wide |
| Main visible branches | 12-20 m long | 10 limbs, each 12-20 m long |

These are initial targets, not locked world dimensions. The city's scale still has to be tested against them.

## How it is built

`ANagaraGreatTree` (`Nagara/Source/Nagara/World/NagaraGreatTree.*`). The layout is a pure function (`NagaraGreatTree::Plan`), unit tested against the targets for 40 seeds. Every part is its own component, so each can be hidden, replaced or re-dressed alone:

| Blueprint component | Blockout stand-in |
|---|---|
| Main trunk | 9 scanned trees enlarged about 24 times and leaned together, leaves hidden |
| Primary roots | 9 scanned root clusters, enlarged |
| Secondary roots | 20 smaller root clusters further out |
| Main branches | 10 scanned trunks used as limbs |
| Small branches | the stems' own branches |
| Canopy | 110 small scanned trees as foliage clusters over a broad dome, in two layers |
| Moss | part of the bark material (upward faces and patches) |
| Bark details | the scanned bark maps, tiled again for close-up detail |
| Collision | one post for the trunk, a low block along each primary root |
| Optional platforms | not built |

Models are Poly Haven scans (CC0). Review map: `Content/Maps/Test/Lvl_GreatTree` (`Tools/Python/phase5_great_tree_map.py`).

## Materials

Follows the owner's texture blueprint through `M_NagaraBark` and `M_NagaraFoliage` (`Tools/Python/phase5_model_materials.py`):

| Map | Resolution used |
|---|---|
| Bark base colour, bark normal | 4K |
| Bark roughness and AO (one packed map) | 2K |
| Roots | 4K colour and normal, 2K roughness/AO |
| Leaves colour, normal, cut-out | 2K |
| Moss | no separate map: generated in the bark material |

Colour: trunk graded to aged dark brown with grey undertones, grooves to deep brown, moss dark green, leaves rich forest green with a different shade per cluster. Nothing glows.

## Gaps against the blueprint

- **The trunk is a braid of stems with daylight between them, not one sculpted 24 m trunk** with folds, hollows and scars. That needs the Blender sculpt.
- **Bark tiling shows** as a repeating block pattern on the stems.
- **The canopy is thin in places** and bare twigs show through.
- **No separate moss map or decals, no wind, no hand-made LODs** (Nanite is on for every part).
- **No frame-rate measurement** of the tree on its own or inside a level.
- Views exist for front, side, back, top, perspective, hero scale, roots, bark and under the canopy (`Docs/Assets/001_GreatTree/`). The UV and Blender guides of the delivery checklist are not written.

## Story

The tree's fate at the time of the game is open canon. This asset shows a living tree for art review only. It is not placed in the playable level, and the hazy silhouette on the horizon of `Lvl_ForestWorld` is unchanged.
