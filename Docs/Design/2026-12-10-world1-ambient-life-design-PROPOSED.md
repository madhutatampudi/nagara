# World 1 ambient life (PROPOSED, 2026-12-10)

Status: **PROPOSED**, needs the owner's OK. New scope: the 2026-11-17 paths design ruled out wildlife and the world 1 slice
does not list it. Answers the owner's "I want the map to feel lively" (2026-12-10) and the living-world vision (2026-11-15:
"ground, paths, water, wildlife"). Slot: **after the lively-look pass, before or beside the lively-land build.**
Source of the idea: `Docs/Research/2026-11-15-nature-world-research.md` item 7 ("butterflies, fireflies and falling leaves
first, then birds, then deer and foxes").

## What the player sees
| Life | Where | Behaviour | Count near the player |
|---|---|---|---|
| Butterflies (2 colours from the palette, never emerald) | Trail edges, flower patches, clearings in light | Flutter loop round an anchor; scatter up and away when the hero comes within 3 m, settle back after 8 s | 20-40 |
| Dragonflies | Over the river, lakes and the waterfall pool | Dart between 3-4 hover points over the water; vanish when the hero wades in | 6-12 |
| Fireflies (cyan-white, not emerald) | Hollows, mist bands, the shrine sites, under the canopy | Slow drift and blink; brighter in shade and fog | 40-80 |
| Falling leaves | Under tree clusters | Slow spinning fall, then gone | 30-60 |
| Bird flocks (silhouettes) | Sky above the trunk trail and the hill city | Slow circles high up, 5-12 birds a flock, 2-3 flocks | 10-30 |

Big animals (deer, fox): **not in this pass.** The only CC0 animated animals we have (Quaternius) are low-poly and would
clash with the 4K look (the owner dropped a kit for reading blocky). Defer to Meshy with the final art.

## How it is built (fits the pipeline: no hand-placed actors, no hand-made Niagara)
- **Placed by the generator**, like plants: anchors picked from the land (trail edges, water, hollows, tree clusters, sites),
  seeded, so the same seed gives the same life. Streams with the cells the plants already use.
- **No CPU per creature.** Each kind is one instanced mesh set with a small material. All motion is in the material
  (world position offset: flutter, drift, fall, circle, wing flap) driven by time and a per-instance random number.
- **Flee without code per creature:** one material parameter collection with the hero's position, updated once a frame
  from C++. The butterfly and dragonfly materials push instances up and away inside the flee radius.
- **Meshes and textures are ours:** wing and body cards modelled and painted by a Blender script (original shapes, 512 px
  atlases). Falling leaves reuse the existing `T_Leaves_2x2` atlas from the footstep pack (`A_Surface_Footstep`).
- **No shadows from small life** (butterflies, dragonflies, fireflies, leaves, far birds). Moving geometry that casts
  shadows forces the virtual shadow maps to redraw every frame.
- World 1 only at first (`CurrentWorld == 1`), with a `nagara.AmbientLife 0/1` switch for checks.

## Budgets (separate from the land build's +60 MB)
- Video memory: **≤ 12 MB** (five 512 px atlases plus tiny meshes).
- GPU: **≤ 0.3 ms** at 1080p on the test machine. Overdraw stays low (opaque or masked cards, no big translucent sheets).
- CPU: one material parameter update a frame. The streaming work rides on the plant cells.
- Still 30 FPS in the map check on seeds 1234, 7 and 42.

## Tasks (one helper, after the look pass)
1. Blender script: wing, body, leaf and bird cards and atlases. Import them, then build the five WPO materials and the
   parameter collection with a material script (UnrealEditor-Cmd, `-AllowCommandletRendering`).
2. Generator: anchor rules per kind, instanced sets per cell, the hero-position update and the CVar. Pure-rule unit
   tests for the anchor picking (counts, never in walls or under water except dragonflies over it).
3. Verify: map check on 3 seeds (FPS, video memory within budget), a clip walking the trunk trail through a meadow and
   past the river, a scatter test (hero walks into butterflies). The owner looks at the clip.

## Owner question
Build ambient life after the look pass (butterflies, dragonflies, fireflies, falling leaves, bird flocks; no deer or fox
until the Meshy art), or leave it for later?
