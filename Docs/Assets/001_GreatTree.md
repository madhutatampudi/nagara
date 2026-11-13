# Asset 001: The Great Tree

Status: **BLOCKOUT built in engine, waiting for the owner's review.** Not the final sculpt. Asset 002 does not start until this one is approved (owner's rule: finish and approve one asset before the next).

Source: the owner's asset blueprint of 2026-11-14 and the blueprint sheet image. The sheet's technical numbers are illustrative; the table below is what the owner proposed as modelling targets.

## Targets and what the blockout measures

Second pass, after the owner's review of the first blockout (2026-11-14): thicker solid trunk, wider canopy, fuller crown that starts higher.

| Component | First target | Owner's change | Blockout now |
|---|---|---|---|
| Total height | 120 m | unchanged | 128.7 m to the highest twig (bounding boxes, measured in the running game) |
| Canopy diameter | 180 m | 300 m, as on the blueprint sheet | leaf spread planned at 300 m; 314 m to the tips of bare branches |
| Main trunk diameter | 24 m | thicker and solid: 32 m | a solid core 20 m across with 13 stems pressed around it, about 32 m overall |
| Crown | begins about 60 m up | fuller, begins higher | three layers of clusters, beginning at 42% of the height |
| Largest exposed roots | 8-12 m wide | unchanged | 9 roots, each 8-12 m wide |
| Main visible branches | 12-20 m long | unchanged | 10 limbs, each 12-20 m long; plus 14 great boughs that carry the canopy outward |

At 300 m wide and 120 m tall the crown is a broad umbrella, two and a half times as wide as the tree is high. It cannot also be round; a rounder crown needs a taller tree.

These are modelling targets, not locked world dimensions. The city's scale still has to be tested against them.

## How it is built

`ANagaraGreatTree` (`Nagara/Source/Nagara/World/NagaraGreatTree.*`). The layout is a pure function (`NagaraGreatTree::Plan`), unit tested against the targets for 40 seeds. Every part is its own component, so each can be hidden, replaced or re-dressed alone:

| Blueprint component | Blockout stand-in |
|---|---|
| Main trunk | a scanned trunk stood on end as the solid core, 13 scanned trees enlarged about 20 times pressed around it, leaves hidden |
| Great boughs | 14 scanned trees leaning far outward from below the crown, leaves hidden |
| Primary roots | 9 scanned root clusters, enlarged |
| Secondary roots | 20 smaller root clusters further out |
| Main branches | 10 scanned trunks used as limbs |
| Small branches | the stems' own branches |
| Canopy | 300 small scanned trees as foliage clusters over a broad dome, in three layers |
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

- **The trunk is solid at its heart but still reads as stems grown together**, with gaps showing between the flaring feet of the outer stems. One sculpted trunk with folds, hollows and scars needs the Blender sculpt.
- **The top is about 9 m over the 120 m target** (highest twigs of the boughs).
- **Bark tiling shows** as a repeating block pattern on the stems.
- **Leaf clusters beyond about 110 m from the trunk hang without a visible branch** holding them; bare twigs show under the crown.
- **No separate moss map or decals, no wind, no hand-made LODs** (Nanite is on for every part).
- **No frame-rate measurement** of the tree on its own or inside a level.
- Views exist for front, side, back, top, perspective, hero scale, roots, bark and under the canopy (`Docs/Assets/001_GreatTree/`). The UV and Blender guides of the delivery checklist are not written.

## Story

The tree's fate at the time of the game is open canon. This asset shows a living tree for art review only. It is not placed in the playable level, and the hazy silhouette on the horizon of `Lvl_ForestWorld` is unchanged.
