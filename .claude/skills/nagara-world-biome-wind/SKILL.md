---
name: nagara-world-biome-wind
description: Enforces enclosed valley-and-ridge terrain generation, 60-90m sightline blocking, 100-seed deterministic HISM foliage scattering, spline path clearance, waterfalls, and unified WPO wind mechanics for NAGARA: The Forgotten Yuga (UE 5.9).
---

# NAGARA World Generation, Foliage & Wind Standards

## 1. Enclosed Terrain & Sightline Blocking (No Flat Fields)
- **Never** generate wide, pancake-flat plains where distant tree trunks are visible across the map.
- Combine multi-octave Perlin/Simplex hills with **Ridged Multifractal Noise** (15–35m tall rocky ridges) to divide the world into interconnected valley pockets (Spawn Valley, Camp Basins, Shrine Clearings, River Canyon, City Approach) with **60–90m max ground sightlines**.
- Route `WalkingPath` splines in **S-curves** around hills and through ridge passes, keeping `IsLocationTooCloseToPath` active so trails stay walkable while rocks and ferns hug the edges.
- Mark terrain and large cliff walls with `bUseAsOccluder = true` so Hardware Occlusion Culling hides distant trees behind hills.

## 2. 100-Seed Deterministic 3-Tier HISM Scattering
- Drive all procedural scattering in `ANagaraBiomeManager` from the pre-checked pool of **100 deterministic seeds** (`FRandomStream`)—never unconstrained random.
- Scatter **3 stacked foliage tiers** via HISM (NEVER banana-leaf or lettuce-clump placeholders; use lightweight alpha-masked crossed-card feathery ferns, grass tufts, and tall canopy trunks):
  - **Tier 1 (Ground turf/ferns/fungi/debris):** `SetCullDistances(1500, 2500)` (or `2200–3600` for open grass) + `DitherTemporalAA` fade.
  - **Tier 2 (Rocks/bushes/roots):** `SetCullDistances(3000, 4500)`.
  - **Tier 3 (Canopy trees):** `SetCullDistances(6000, 9000)` + `CullDistanceVolume` for static camp/ruin props past 50–70m.
- Carve deep valley basins below `WaterLevel` for lakes and attach `ANagaraWaterFeatureActor` waterfalls (UV-scrolling translucent water ribbons + Niagara mist/foam driven by `User.FlowVelocity`, zero baked water geometry).

## 3. Unified Wind Mechanics (`MPC_GlobalWind` — Zero CPU Cost)
- Drive all trees, grass, banners, vines, and ambient drifting leaves/pollen (`NS_AmbientWindDebris`) from a single `MaterialParameterCollection` (`MPC_GlobalWind`: `WindDirection`, `WindStrength`, `GustFrequency`, `GustStrength`).
- **Trees:** 3-level hierarchical WPO wind (Vertex Color or Pivot Painter 2.0: R = Trunk Sway, G = Branch Bend, B = Leaf Flutter). Disable WPO on distant LODs (`World Position Offset Disable Distance`).
- **Grass:** Pan a low-frequency `WorldAligned` gust noise across `AbsoluteWorldPosition` along `WindDirection` to create rolling wind waves across valleys.

## 4. Sightline Self-Check
- Validate generated heightmaps with a Python raycast check (`check_sightlines.py`) along `WalkingPath` splines (fail if >20% of eye-level rays exceed 100m unobstructed), and verify in UE 5.9 with `Stat InitViews` and `FreezeRendering`.