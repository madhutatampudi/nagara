# World 1 foliage, ground, wind and lighting

Target is native 1920×1080 at 60 FPS on an RTX 3050 Ti, with peak RHI memory below 3.8 GB. Use the fixed World 1 route and keep the waterfall and bridge in the test. World 1 has a generated dynamic-mesh terrain and an existing HISM map generator. Extend those entry points. The existing foliage cards already have masked Two Sided Foliage, atlas opacity and temporal fade. The existing lighting profile already has a 14° warm sun, contact shadows and a ground-mist layer.

## 1. M_Master_Foliage_AAA

- Start from the card atlas contract in [cards_import.py](../Tools/Python/cards_import.py). Keep albedo sRGB, normal as Normal, and ORT as linear Masks. The atlas ORT is a foliage-specific pack. Use R as AO and G as roughness. Use a dedicated thickness mask or a constant when thickness data is absent.
- In the pixel graph, mix `PerInstanceRandom` and world-aligned noise sampled on a 15–30 m scale. Lerp subtle moss-green and olive tint multipliers and clamp the resulting roughness to 0.45–0.85. Multiply the atlas alpha by the temporal coverage derived from `PerInstanceFadeAmount`. Apply a muted warm-olive transmission tint to thickness for Subsurface Color.
- For grass cards, transform the foliage normal from tangent to world, then use `normalize(lerp(NormalWS, float3(0,0,1), UpBlend))` with tangent-space normals disabled. Start at 0.55 for grass and 0.25 for ferns. Preserve the leaf tangent-normal path for trees.
- Batch low turf/clover, mid grass/weeds, and tall fern cards in the map generator. Use deterministic per-instance yaw, a slight size range, and one shared footprint mask. Cull ground cards with `SetCullDistances(2200, 3600)`, using instance fade for the opacity transition. Treat exposed root meshes as sparse static props. Compare the boundary against the existing 25–38 m fade in a walk-through because that range was used to correct visible pop-in.

## 2. M_Master_Landscape_AAA

The playable World 1 pass uses the existing height-aware ground material with moss, damp leaf litter and packed earth. The trail pass adds two grass heights on dry shoulders and bridge approaches using the existing HISM card batches. Three-tier coverage and the RVT material graph remain part of the full upgrade.

Use the procedural terrain's vertex masks as the broad material weights. Use height-aware blending within those transitions with independently authored height channels. ORM is linear with AO in R, roughness in G and metallic in B. Wire a separate height texture or pack height in alpha. Apply the same blend weights to Base Color and all ORM channels. Normalize the blended normals.

```hlsl
// Inputs: the broad layer weight, linear height for each layer, and a 0–1 contrast control.
float edge = lerp(0.35, 0.08, saturate(Contrast));
float weight = smoothstep(-edge, edge, 2.0 * BlendWeight - 1.0 + HeightB - HeightA);
return weight;
```

- Blend soil, moss, gravel and leaf litter. Fade detail normals by view distance. Keep low-frequency world-aligned color throughout and color-match the mid-distance forest floor to the average of the near grass cards under the same lighting.
- Use `dot(VertexNormalWS, float3(0,0,1))` and a smooth 42–48° transition for slope rock. Sample before perturbing the normal.
- Ground writers emit surface attributes and world height into separate compatible RVTs. Register the terrain tile components as writers and size the RVT volumes from the playable bounds. Prop readers blend over their bottom 30–50 cm using the sampled height and a mesh base mask. Use the Virtual Texture Feature Switch to keep a non-RVT path. Profile page residency before extending coverage. [Epic RVT setup](https://dev.epicgames.com/documentation/unreal-engine/runtime-virtual-texturing-in-unreal-engine)

## 3. MPC_GlobalWind and M_Master_Tree

The World 1 world subsystem loads `/Game/World/Materials/MPC_GlobalWind` and publishes a normalized world-XY direction, strength, gust frequency in Hz, and gust strength. Call `SetWind` on weather changes. Advect the gusts on the GPU using material Time, which avoids per-frame collection writes. Use pre-offset world position for the gust domain. [Epic MPC documentation](https://dev.epicgames.com/documentation/unreal-engine/using-material-parameter-collections-in-unreal-engine)

The World 1 hornbeam slot overrides now use shared trunk and branch offsets with leaf-only flutter. The current meshes use height from the instance pivot and distance from the trunk for their weights. Tree WPO ends at 52 m and grass WPO ends at 29 m. [Hornbeam material authoring script](../Tools/Python/build_world1_tree_wind.py)

```hlsl
// GustNoise: world-space low-frequency noise sampled in the graph at
// (WorldXY - WindDirection.xy * Time * TravelCmPerSec) / GustPatchCm.
float pulse = 0.5 + 0.5 * sin(6.2831853 * Time * GustFrequency);
float gust = saturate(WindStrength + GustStrength * GustNoise * pulse);
return float3(WindDirection.xy, 0) * BladeTipMask * BladeTipMask * gust * BendCm;
```

Use two tree masters (masked two-sided leaves, opaque bark) sharing a wind material function. Add trunk, branch and leaf offsets. Authored RGB vertex channels contain trunk rise, branch-tip weight and leaf-edge flutter. Use a shared stable tree phase for branch and trunk. Add a branch pivot phase offset, and use a much faster, lower amplitude at leaves. Preserve zero masks at trunk roots and branch pivots. Start with conservative WPO bounds and disable distant evaluation per component/LOD. [Epic WPO bounds](https://dev.epicgames.com/documentation/unreal-engine/unreal-engine-material-properties#worldpositionoffset)

```hlsl
// Inputs: seconds, stable instance phase in radians, authored RGB masks and unit world wind direction.
float slow = sin(Time * 1.05 + Phase) * Masks.r * 10.0;
float branch = sin(Time * 2.35 + Phase - 0.65) * Masks.g * 6.0;
float leaf = sin(Time * 12.0 + Phase + LeafPhase) * Masks.b * 2.0;
return float3(WindDirection.xy, 0) * Gust * (slow + branch + leaf);
```

For `NS_AmbientWindDebris`, keep one camera-following emitter with world-space GPU particles so existing motes do not stick to the camera. Start with 32–64 particles and small non-shadowed sprites. Feed Niagara from the same four wind settings when they change. Share the drift speed and world direction with the material gust field, and fade at volume edges.

## 4. Lighting and profiling gates

Tune the existing World 1 light profile last. Compare the current warm 14° sun and contact shadows with blade-level shadowing enabled. Adjust cool skylight fill, then measure volumetric fog separately with the current ground-mist baseline. Keep foliage and atmosphere captures at the same exposure and camera.

1. Use the Development package at native 1920×1080 with VSync off. Select 60 or uncap for profiling. Record actual screen percentage and frame cap because the existing MapCheck holds 30 FPS.
2. Warm PSOs and texture streaming before logging. Run the same route twice across the start, shaded forest, bridge, waterfall, hill city and corridor. Capture transitions through 22–36 m in both directions.
3. Record `Stat FPS`, `Stat Unit`, `Stat GPU` and `Stat RHI`. Require 60 FPS at 1080p and peak RHI memory below 3.8 GB. Track p95 frame time against 16.67 ms, GPU, Game and Draw times, and OS budget headroom. Run a loop reset to check memory residency.
4. Compare the baseline with each stage in sequence. Isolate masked foliage overdraw, VSM and contact shadows, WPO, RVT page uploads, Niagara, Lumen and volumetric fog. Use `ProfileGPU` for representative captures. Retain the lowest-cost foliage density and WPO distance that pass the visual check.

Run World 1 with `-NagaraTraceFrames` to log the frame number, wall-clock frame time and player position for each frame of 50 ms or longer. In MapCheck, use `NAGARA_CITYWALK` for the temple approach and its worst frame excluding the check's own screenshot and teleport frames. The default scripted comparison uses 1080p output at 67% internal resolution. Set `-NagaraScreenPct=100 -NagaraFrameCap=60` for native-resolution validation.

The C++ publisher, [collection authoring script](../Tools/Python/build_global_wind.py), and [card master authoring script](../Tools/Python/build_foliage_aaa.py) are included. Run the collection script first. Run the card script with `UnrealEditor-Cmd.exe Nagara.uproject -run=pythonscript -script=<absolute path to build_foliage_aaa.py> -unattended -AllowCommandletRendering -d3d12` so the material compiler has a renderer. The script clones the current atlas graph and adds the macro color, roughness and wind inputs. World 1's card draw path uses separate grass and fern instances when available and the requested 22–36 m fade endpoints. Three-tier ground cover, final normal tuning, terrain RVT and ambient Niagara remain open.
