---
name: nagara-world-occlusion
description: Enforces enclosed valley-and-ridge terrain generation, sightline blocking, occlusion, and VRAM culling/streaming rules for NAGARA: The Forgotten Yuga (world generator in NagaraTerrain / NagaraMapGenerator). Use for any terrain, sightline, culling, fog or VRAM work on the open map.
---

> **NAGARA note (owner, 2026-12-11) - these override the numbers below:**
> - Sightlines: map-check stage `Sightlines` FAILS if more than 20 % of ground rays from the trunk trail run past 100 m, or any ray > 400 m; named vistas (city approach, waterfall view, city summit, start look-out) are excluded.
> - Grass/fern cards keep their 25-38 m fade (a 15-25 m fade brings back the pop-in ring the owner removed). Trees are culled only where ridges hide them (measured), not a flat 60-90 m cull.
> - Fog start ~65 m (set in the lively-look pass). Frame target today is 30 FPS; VideoMem must stay under 3.6 GB (peak ~2.3 GB on 2026-12-10).
> - `ANagaraBiomeManager` and `CullDistanceVolume` do not exist here: culling lives in `NagaraMapGenerator` cull tiers. Terrain changes go in plan DATA (`NagaraWorldPlans.cpp`) per `Docs/Plans/2026-12-10-world1-lively-land-plan.md`. Hill city ridge 3 east of x 0.66 is protected.
> - Engine is UE 5.9 (the text below says 5.8). Unreal MCP is often offline: use the map check, `NAGARA_CHECK` lines and screenshots instead.

# Skill: NAGARA World Generation, Occlusion & Sightline Guard

## Hardware & Visual Target
- **Strict Budget:** RTX 3050 Ti, 4 GB VRAM cap (keep `Stat RHI` safely under 3.6–3.9 GB), 60 FPS at 1080p.
- **Core Rule:** Never generate wide, flat open plains where distant trees are visible across the map. Every zone must be broken into semi-enclosed valleys and pockets separated by 15–35m hills and rocky ridges.

## Mandatory Terrain & Sightline Rules
1. **No Flat Fields:** Combine multi-octave Perlin/Simplex hills with Ridged Multifractal Noise so terrain walls naturally block ground-level sightlines beyond **60–90 meters**.
2. **S-Curve Pathways:** Route `WalkingPath` splines around hills and through ridge passes—never straight 200m sightlines. Keep `IsLocationTooCloseToPath` active while hugging hill slopes with boulders and trees.
3. **Terrain as Occluder:** Ensure Landscape and large cliff meshes have `bUseAsOccluder = true` so Hardware Occlusion Culling automatically hides trees and camps behind hills.
4. **VRAM-Saving Culling & Streaming (Not Just Draw-Call Hiding):**
   - Small HISM ground cover (ferns/grass): `SetCullDistances(1500, 2500)` + `DitherTemporalAA` fade. (NAGARA: see note, 25-38 m.)
   - Mid-size rocks/bushes: `SetCullDistances(3000, 4500)`.
   - Forest trees: `SetCullDistances(6000, 9000)` (hills block views past this range). (NAGARA: only where measured hidden.)
   - Static camp/ruin props: unload small/medium props past 50–70m.
   - Textures: Channel-packed ORM (`sRGB OFF`), and safe `r.Streaming.PoolSize` so occluded areas drop to low mipmaps.
5. **Horizon Blending:** Set `ExponentialHeightFog` distance fade around 70–90m so only distant mountain/temple silhouettes peek above ridges.

## Mandatory Self-Verification Workflow (Never Code Blind)
Before declaring a map generation pass complete:
1. **Sightline Check:** the map-check `Sightlines` stage (20+ points along the trunk trail). Fail per the NAGARA note.
2. **Engine Check:** `Stat InitViews` (occluded primitives high, visible static mesh elements low), `Stat RHI` / `Stat Streaming` (no "Video memory has been exhausted"; VideoMem row in the map check), and a screenshot by eye: no distant tree trunks across flat ground.
