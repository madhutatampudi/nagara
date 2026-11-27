# Five world looks, world picker, loading screen, packaged build (design, APPROVED 2026-11-28)

**Owner's request (2026-11-28):** "each biome map should look different in the world generation and map have world specific textures for each map"; "use what we have, go ahead with your table"; downloads of world- or biome-specific textures allowed; "make it human generated"; a start menu option to launch each map; a proper loading screen; a fully runnable game with an .exe; commit everything.

## Approaches (for the looks)
1. **Per-world look sets on the existing generator (chosen).** One ground material instance per world, per-world tree, plant and rock lists (soft references on the map's generator, so only the chosen world's set loads), and a per-world light and density table in C++. Keeps the terrain, streaming, navmesh and every check.
2. Five hand-built Unreal Landscape maps. Rejected in the five-worlds design (throws away the pipeline, too heavy for a 4 GB card).
3. Download a new pack per world first. Rejected for now by the owner ("use what we have"); downloads only where a world still reads like another.

## The five looks (owner-approved table; values PROPOSED for review)
| World | Ground | Trees | Rock | Plants | Light |
|---|---|---|---|---|---|
| 1 Highland Valley | wild grass, uncut grass | island trees | Sharp cliff, Icelandic boulders | wild grass, lupins, poppies | warm gold, low fog |
| 2 Wetland Pools | fallen leaves, moss | hornbeams | Nordic cliff, mossy boulders | ferns, taro | low green mist |
| 3 River Steps | forest floor, gravel | palms, small trees | Sharp cliff, Rock Pack | tall grass, elderberry | clear and cool, high sun |
| 4 Deepwood Gorge | mossy and pine floor | hornbeams + island trees | Nordic cliff, mossy boulders | beech and lady ferns | dense teal fog |
| 5 Highland Pass | rocky floor, gravel | sparse small trees | Sharp + Nordic cliffs, Rock Pack | wild and tall grass | cold thin haze |

Claude's call: world 4 uses hornbeams with island trees instead of the great/sacred trees (those are one-off landmark models).

## How it is built
- `NagaraWorlds`: `FNagaraWorldLook` table and `ApplyLook` (pure); the generator applies it wherever it reads a biome profile. Unit test `Nagara.World.Layouts.LooksDiffer`: no two worlds share a look.
- Generator: `WorldAssets` (per world ground + mesh lists), swapped in for the level build only; story mode unchanged.
- `Tools/Python/world_looks.py` builds `MI_Ground_World1..5` and sets `WorldAssets` on `Lvl_ForestWorldV2`.
- **World picker:** OPEN WORLD opens a page with the five worlds, RANDOM WORLD and BACK; the choice goes to `UNagaraRunSubsystem::ChooseWorld`. Under the existing rules a death still sends the player to a different world, and the goal leads on to the next.
- **Loading screen:** `UNagaraLoadingScreenSubsystem` sets up a Slate screen for the engine's movie player on every map load (name, destination, spinner, a controls tip). The open world builds inside BeginPlay, which runs before the load completes, so the screen covers the build too. Auto-completes; never a manual stop.
- **Packaged build:** Development, Win64, into `D:\AI\Game\Build` (git-ignored). Cook only the reachable maps plus the folders loaded by path at runtime.

## Not in this pass (need the owner)
- Fab plugins MotionLLM Assistant and Handy Action Base, the new AI NPC library items: Epic launcher downloads plus plugin changes.
- DLSS: NVIDIA download and plugin. The Dev Pin debug panel the owner described already exists (F8 toggle, top right under the minimap).
