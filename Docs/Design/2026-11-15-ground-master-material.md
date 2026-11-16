# Ground master material (design)

**Date:** 2026-11-15. **Status:** PROPOSED, for the owner's review. Nothing here is built or tested.
**Builds to:** `Docs/Plans/2026-11-15-map-pieces-part2-ground-material.md` (five layers per biome) and
`Docs/Design/2026-11-14-handmade-pieces-map-design.md` sections 6 and 8.
**Scope:** design only. No code, script or asset was changed. One trial repack of `dry_ground_01` was written to the
session scratch folder to prove the packing commands; nothing was written into the project.

Anything marked **UNVERIFIED** was not confirmed in engine source or in the running game.
Tints and colour values are **PROPOSED start values**; the look is the owner's and the art director's call.

---

## 1. Verdicts

### 1.1 Channel packing: yes, two textures per layer
- Each layer becomes **`DH`** (colour RGB, height in alpha) and **`NRA`** (normal X in R, normal Y in G, roughness in B,
  AO in A; normal Z rebuilt in the shader). Metallic is dropped.
- A layer goes from 4 textures and 4 samples (D, N, ARM, H) to 2 and 2. Memory per layer at 2K falls from 14.0 MB to
  11.2 MB, and height comes free with the colour sample, which the height-aware blend needs anyway.
- Repacking is done with **ffmpeg, which is already installed** (`ffmpeg 9.0.2`, on PATH through WinGet). No download.
  The two commands in section 2.3 were run on `dry_ground_01` and the output channels were checked pixel for pixel.

### 1.2 Distance blending and anti-tiling: yes, but only Ground A and Ground B get a second sample
- Ground A and Ground B cover the open land where tiling shows. Each gets a far sample of `DH` only (colour), rotated
  37 degrees and at about 4.3 times the near tile size, blended in by camera distance.
- Rock, Earth and Wet get no second sample: they cover small or broken areas where a repeat does not read.
- Large-scale variation comes from one small noise texture sampled twice (two scales). It replaces the procedural
  `Noise` node in today's material, which costs far more instructions than two samples.

### 1.3 Slope masking: vertex colour R alone for the mask; the vertex normal only picks the projection
- R and the vertex normal come from the same numbers. `PrepareMasks` computes the slope from central differences over
  the neighbouring samples (`NagaraTerrainActor.cpp` lines 153-157), and `VertexAt` builds the normal from the same
  differences (lines 239-241). Cell size is 200 cm (`NagaraTerrain.h` line 21). Adding the normal's Z to the mask adds
  instructions and no information.
- R stays the authority, so pieces can paint rock later without the shader overriding them. The edge is sharpened by
  the height-aware blend, not by a second slope term.
- Rock uses a **one-plane pick**, not a three-way blend: top-down when the slope is under about 45 degrees, otherwise
  the X-facing or Y-facing side plane, whichever the normal faces more. 2 samples instead of 6.
  Reason for the top-down case: rock starts at 26 degrees and is full at 40. At those angles a side projection
  stretches 1.6 to 2.3 times; a top-down projection stretches 1.1 to 1.3 times. Side projection is only right on walls.
- Far tiles are built at `FarStep = 4` (8 m triangles beyond 250 m, `NagaraTerrainActor.h` lines 41-46), so the mask is
  coarser there. That is acceptable at that distance.

### 1.4 Runtime Virtual Texture: works as is in engine source, but do not use it; build the fallback
**Verdict: works without an engine change. Needs a small C++ change in `ANagaraTerrain::MakeComponent`. Not recommended
on this budget.** Not tested in the running game.

Evidence, UE 5.8 source at `D:\UE\UE_5.8\Engine\Source\Runtime`:
- The dynamic mesh proxy opts in: `GeometryFramework/Private/Components/BaseDynamicMeshSceneProxy.cpp` line 73,
  `bSupportsRuntimeVirtualTexture = true` ("Dynamic meshes can write to runtime virtual texture if they are set to do so").
- It emits RVT batches on both draw paths: the dynamic path in `DrawBatch`, lines 488-500 (`bRenderToVirtualTexture = 1`),
  and the static path in `DrawStaticElements`, lines 628-643.
- The proxy reads the component's list: `Engine/Private/PrimitiveSceneProxy.cpp` lines 527-546, from
  `UPrimitiveComponent::RuntimeVirtualTextures` (`Engine/Classes/Components/PrimitiveComponent.h` line 909).
  `WritesVirtualTexture()` is `bSupportsRuntimeVirtualTexture && RuntimeVirtualTextures.Num() > 0`
  (`Engine/Public/PrimitiveSceneProxy.h` line 817).
- The RVT pass does **not** require static draw commands. `Renderer/Private/VT/RuntimeVirtualTextureRender.cpp`,
  `GatherMeshesToDraw`: static batches at lines 1725-1767; then lines 1769-1782, when a primitive has no static
  meshes it calls the proxy's `GetDynamicMeshElements` and keeps the batches flagged `bRenderToVirtualTexture`
  (filter at line 1618). The engine comment there reads "assume dynamic mesh batches if no static were supplied.
  For now at least", so treat this path as new.
- Primitives are registered per RVT by `Renderer/Private/VT/RuntimeVirtualTextureSceneExtension.cpp` lines 82-103.
- Rebuilding a tile dirties its area automatically: `Renderer/Private/PrimitiveSceneInfo.cpp` lines 2249-2264
  (`FlushRuntimeVirtualTexture`).
- Virtual texturing looks already on: `r.VirtualTextures` defaults to 1 (`Engine/Private/Texture.cpp` lines 66-70) and
  `Nagara/Config/DefaultEngine.ini` does not set it. **UNVERIFIED** in the running project. If it is off, turning it on
  is a project-wide setting and needs the owner.

What it would take: an RVT asset, a `RuntimeVirtualTextureVolume` in the level sized to the largest level, a
`RuntimeVirtualTextureOutput` node in the ground material, and in `MakeComponent`, before `RegisterComponent`,
add the asset to `RuntimeVirtualTextures` and set `VirtualTextureRenderPassType` to `Always`. The default is
`Exclusive` (`PrimitiveComponent.h` line 932), which can hide the ground from the main pass
(`PrimitiveSceneProxy.cpp` lines 1324-1339).

Why not:
- **Memory.** Each physical pool defaults to 64 MB (`Engine/Classes/VT/VirtualTexturePoolConfig.h` line 64). Colour
  only is one DXT1 layer; colour, normal and roughness is two layers (`Engine/Private/VT/RuntimeVirtualTexture.cpp`
  lines 376-398 and 443-498). So 64 MB or more, plus page tables, on a card where a biome's whole ground set is 56 MB.
  Whether two layers share one pool is **UNVERIFIED**.
- **Frame cost.** Every page is drawn with the full five-layer ground shader. Tiles change detail as the hero moves,
  and each change flushes that tile's pages. `r.VT.MaxUploadsPerFrame` is 2 in game
  (`Engine/Private/VT/VirtualTextureScalability.cpp` lines 11-16), so pages will also arrive visibly late.
  Every rock pixel also pays the page-table lookup and feedback write.
- **The ground shader would need a second code path.** Camera distance is meaningless in the page-rendering view, so
  the far blend and the distance gates would need `RuntimeVirtualTextureReplace` nodes.
- **The fallback gives the same result for about 4 MB and one to three samples per rock pixel** (section 7).

---

## 2. Texture sets

### 2.1 Layout
Source: `Downloads/PolyHaven/<id>/<id>_{diff_4k.jpg, nor_dx_4k.png, arm_4k.png, disp_4k.png}`.
Measured on `dry_ground_01`: diff is 8-bit JPG; nor is 16-bit RGB; arm is 16-bit RGBA; disp is 16-bit grey with alpha.
The packed files are 8-bit, which is what the compressed formats hold anyway.

| Asset | R | G | B | A | Source |
|---|---|---|---|---|---|
| `T_<id>_DH` | colour R | colour G | colour B | height | diff + disp |
| `T_<id>_NRA` | normal X | normal Y (DirectX, as supplied) | roughness | AO | nor_dx R,G + arm G,R |
| `T_GroundMacro` (one, shared) | blob mask | hue variation | brightness | fine jitter | generated |

Destination: `/Game/World/Textures/Ground/<id>/`. This replaces the plan's four assets per set (`D, N, ARM, H`; 72
assets) with two per set (36 assets) plus the macro texture. The plan's Task 1 check line changes to match.

### 2.2 Import settings

| Asset | `compression_settings` | `srgb` | Sampler type in material | Other |
|---|---|---|---|---|
| `T_<id>_DH` | `TC_DEFAULT` (BC3/DXT5 because of the alpha) | True | Color | `max_texture_size = 2048`, `lod_group = TEXTUREGROUP_WORLD`, streaming, mips |
| `T_<id>_NRA` | `TC_BC7` | False | Linear Color | same. **Not** `TC_NORMALMAP`, and no green flip |
| `T_GroundMacro` | `TC_BC7` | False | Linear Color | 256 x 256, mips, no size cap needed |

- BC7 for `NRA` because BC3 would put normal X, normal Y and roughness through one 5:6:5 colour block. BC7 is the
  same size (8 bits per texel).
- Which sampler type the material compiler accepts for a non-sRGB `TC_BC7` texture is **UNVERIFIED**; Linear Color is
  expected. If the compile complains, the message names the right one.
- Height in the alpha of an sRGB texture is read linearly (alpha is never gamma-decoded).

### 2.3 Where the packing is done
In `part2_ground_import.py`, before the import, by calling ffmpeg through `subprocess` (standard library, so the
editor's Python can do it). Packed PNGs go to `Downloads/PolyHaven/_packed/<id>/` (git-ignored like the rest).

Tooling found on this machine:
- Editor Python (`D:\UE\UE_5.8\Engine\Binaries\ThirdParty\Python3\Win64\Lib\site-packages`): pip and setuptools only.
  No Pillow, no numpy.
- System Python 3.13: no Pillow. My `find_spec` check reported numpy present; the coordinator's check says absent.
  It does not matter: numpy alone cannot read a JPG or PNG.
- ffmpeg: installed. Used below. No install, no download.
- Fallback if ffmpeg is ever missing: a headless Blender script (Blender's Python has numpy).

Commands, run and checked on `dry_ground_01` (about 3 s and 4 s):

```text
ffmpeg -v error -y -i <id>_diff_4k.jpg -i <id>_disp_4k.png -filter_complex
  "[0:v]format=gbrp[c];[1:v]format=gray[h];[c][h]alphamerge,format=rgba"
  -frames:v 1 <id>_DH.png

ffmpeg -v error -y -i <id>_nor_dx_4k.png -i <id>_arm_4k.png -filter_complex
  "[0:v]format=gbrp,extractplanes=r+g[nr][ng];[1:v]format=gbrp,extractplanes=r+g[ao][ro];[ng][ro][nr][ao]mergeplanes=0x00102030:gbrap,format=rgba"
  -frames:v 1 <id>_NRA.png
```

Check done at pixel (1000, 2000): diff (62,55,47) and disp 88 gave DH (62,55,47,88); nor (124,152,·) and arm
(AO 102, roughness 237) gave NRA (124,152,237,102). Both outputs are 4096 x 4096 RGBA.

`T_GroundMacro`: the script writes a 256 x 256 uncompressed TGA with the standard library only (tiling value noise,
four independent channels, R and G low frequency, B medium, A high) and imports it. No external tool.

Layer average colours (needed by section 7): `ffmpeg -i <id>_diff_4k.jpg -vf scale=1:1:flags=area -f rawvideo
-pix_fmt rgb24 -` gives three sRGB bytes; the script converts them to linear. This command is **UNVERIFIED** (not run).

**No-repack alternative and its cost:** import D, N and ARM as they are (DXT1 + BC5 + DXT1 = 11.2 MB per layer, the
same memory) and take 3 samples per layer instead of 2, with no height map. Adding height is a fourth texture
(2.8 MB) and a fourth sample. That is 15 to 20 samples for what the packed set does in 10. Not recommended.

### 2.4 Memory at 2K with mips
A 2048 x 2048 texture at 8 bits per texel is 4.19 MB, 5.59 MB with mips.

| | Packed (this design) | As supplied (D DXT1, N BC5, ARM DXT1, H BC4) |
|---|---|---|
| Per layer | 2 x 5.59 = **11.2 MB** | 2.80 + 5.59 + 2.80 + 2.80 = 14.0 MB |
| Per biome, 5 layers | **55.9 MB** | 69.9 MB |
| Riverlands (`grass_path_2` is both Ground B and Earth: 4 unique sets) | 44.7 MB | 55.9 MB |
| Macro texture | 0.09 MB | n/a |

One biome's set is in use per level. The 18 sets on disk are 201 MB packed if all were loaded at once; they are not.
The streaming pool is 1000 MB and the texture pool 2121 MB (`Nagara/Saved/Logs/Nagara.log`, 2026-11-15).

---

## 3. Material settings

`M_NagaraGroundV2`, built by `Nagara/Tools/Python/part2_ground_material.py`.
- Surface, Opaque, Default Lit. Metallic not connected.
- **`tangent_space_normal = False`.** The graph outputs a world-space normal. The terrain mesh supplies normals from
  the height field; whether it supplies usable tangents is **UNVERIFIED**, and this removes the question.
- Every `TextureSample` node in the graph uses `sampler_source = SSM_WRAP_WORLD_GROUP_SETTINGS` (shared wrap).
- Layer textures are `TextureObjectParameter` nodes feeding Custom nodes, so a layer whose weight is zero is not
  sampled at all (a real branch). This is the main saving: most ground pixels have no rock, path or wet.

---

## 4. Parameters

| Group | Name | Type | Default | Meaning |
|---|---|---|---|---|
| 01 Ground A | `A_DH`, `A_NRA` | texture | forest_floor | main ground |
| 01 Ground A | `A_Tile` | scalar | 300 | near tile size, cm |
| 01 Ground A | `A_TileFar` | scalar | 1300 | far tile size, cm |
| 01 Ground A | `A_Tint` | vector | (1,1,1) | multiplies colour |
| 02 Ground B | `B_DH`, `B_NRA`, `B_Tile` (300), `B_TileFar` (1300), `B_Tint` | | | variety ground |
| 02 Ground B | `B_Threshold` | scalar | 0.5 | macro mask level where B starts |
| 02 Ground B | `B_Softness` | scalar | 0.25 | width of the A-to-B transition in mask units |
| 03 Rock | `R_DH`, `R_NRA`, `R_Tile` (500), `R_Tint` | | | rock on slopes |
| 03 Rock | `R_TopCos` | scalar | 0.70 | normal Z above which rock is projected top-down (about 45 degrees) |
| 04 Earth | `E_DH`, `E_NRA`, `E_Tile` (300), `E_Tint` | | | pads and paths |
| 05 Wet | `W_DH`, `W_NRA`, `W_Tile` (350), `W_Tint` | | | near water |
| 05 Wet | `W_LayerStrength` | scalar | 1.0 | how much of vertex B becomes the wet layer |
| 05 Wet | `W_Darken` | scalar | 0.65 | colour multiplier at full wet |
| 05 Wet | `W_Roughness` | scalar | 0.35 | roughness at full wet |
| 05 Wet | `W_SheenStrength` | scalar | 0.6 | how far roughness moves to `W_Roughness` |
| 06 Blend | `HeightBlend` | scalar | 0.6 | 0 = plain fade, 1 = fully height-driven edges |
| 06 Blend | `NormalStrength` | scalar | 1.0 | scales detail normals |
| 07 Distance | `FarStart` | scalar | 1500 | cm; far sample starts blending in |
| 07 Distance | `FarEnd` | scalar | 6000 | cm; far sample fully in |
| 07 Distance | `DetailCull` | scalar | 15000 | cm; beyond this no `NRA` is sampled |
| 08 Macro | `MacroTex` | texture | T_GroundMacro | |
| 08 Macro | `MacroTile1` | scalar | 6000 | cm, medium scale |
| 08 Macro | `MacroTile2` | scalar | 23000 | cm, large scale |
| 08 Macro | `MacroTintLow`, `MacroTintHigh` | vector | (0.90,0.92,0.88), (1.08,1.05,0.98) | colour variation on A and B |
| 08 Macro | `ShadeLow`, `ShadeHigh` | scalar | 0.88, 1.08 | brightness variation on everything |
| 09 Quality | `UseFarSamples` | static bool | True | off = no far samples (cheap tier) |
| 09 Quality | `UseGroundB` | static bool | True | off = Ground A only |

`MacroTex`, `MacroTile1`, `MacroTile2`, `B_Threshold` and `B_Softness` also go into a shared material function,
`MF_NagaraGroundMacro` (inputs: world XY; outputs: `M1`, `M2`, `BMaskRaw`, `Jit`), so the rock materials in
section 7 compute the same pattern.

---

## 5. Node graph, in build order

Names on the left are the script's variables. "Custom" means a `MaterialExpressionCustom`; its code is in 5.9.

### 5.1 Inputs
1. `WP` = `WorldPosition` (absolute). `XY` = ComponentMask RG of `WP`.
2. `Nv` = `VertexNormalWS`.
3. `VC` = `VertexColor` (R rock, G earth, B wet, A height; unchanged).
4. `Dist` = `Distance(WP, CameraPositionWS)`.
5. `Far` = `saturate((Dist - FarStart) / (FarEnd - FarStart))`. Under `UseFarSamples` = False, `Far` is constant 0.
6. `DetailOn` = `1 - step(DetailCull, Dist)` (1 near, 0 far). Build as `If` or `saturate((DetailCull - Dist) * 1000)`.
7. `XYrot` = `XY` rotated 37 degrees: `float2(dot(XY, (0.7986, -0.6018)), dot(XY, (0.6018, 0.7986)))` (two
   `DotProduct` nodes and an `AppendVector`).

### 5.2 UVs and their gradients
For each UV, also make `DDX(uv)` and `DDY(uv)` nodes; Custom nodes need them because they sample inside a branch.

| UV | Expression |
|---|---|
| `UV_A` | `XY / A_Tile` |
| `UV_Af` | `XYrot / A_TileFar` |
| `UV_B` | `XY / B_Tile` |
| `UV_Bf` | `XYrot / B_TileFar` |
| `UV_E` | `XY / E_Tile` |
| `UV_W` | `XY / W_Tile` |
| `P_R` | `WP / R_Tile` (float3; the rock node picks its plane and takes its own gradients) |

### 5.3 Macro (function `MF_NagaraGroundMacro`)
8. `M1` = `TextureSample(MacroTex, XY / MacroTile1)`, Linear Color, shared wrap.
9. `M2` = `TextureSample(MacroTex, XYrot / MacroTile2)`, Linear Color, shared wrap.
10. `BMaskRaw` = `M2.r + (M1.r - 0.5) * 0.3`.
11. `Jit` = `(M1.a - 0.5) * 0.15`.
12. `wB0` = `saturate((BMaskRaw - B_Threshold) / B_Softness + 0.5)`. Under `UseGroundB` = False, constant 0.
13. `ColourVar` = `lerp(MacroTintLow, MacroTintHigh, M2.g)`.
14. `Shade` = `lerp(ShadeLow, ShadeHigh, M1.b)`.

### 5.4 Samples
All through Custom `LayerSample(Tex, UV, DX, DY, W, Def)` except rock.
`NRAdef` = constant `(0.5, 0.5, 0.8, 1.0)` (flat normal, rough, no occlusion).

| # | Result | Texture | UV | Gate `W` | `Def` |
|---|---|---|---|---|---|
| 15 | `A_n` | `A_DH` | `UV_A` | `1 - Far` | 0 |
| 16 | `A_f` | `A_DH` | `UV_Af` | `Far` | 0 |
| 17 | `A_nra` | `A_NRA` | `UV_A` | `DetailOn` | `NRAdef` |
| 18 | `B_n` | `B_DH` | `UV_B` | `wB0 * (1 - Far)` | 0 |
| 19 | `B_f` | `B_DH` | `UV_Bf` | `wB0 * Far` | 0 |
| 20 | `B_nra` | `B_NRA` | `UV_B` | `wB0 * DetailOn` | `NRAdef` |
| 21 | `E_dh` | `E_DH` | `UV_E` | `VC.g` | 0 |
| 22 | `E_nra` | `E_NRA` | `UV_E` | `VC.g * DetailOn` | `NRAdef` |
| 23 | `W_dh` | `W_DH` | `UV_W` | `wW0` = `VC.b * W_LayerStrength` | 0 |
| 24 | `W_nra` | `W_NRA` | `UV_W` | `wW0 * DetailOn` | `NRAdef` |
| 25 | `R_dh` | `R_DH` | Custom `RockSample(Tex, P_R, Nv, Jit, R_TopCos, VC.r)` | `VC.r` | 0 |
| 26 | `R_nra` | `R_NRA` | same node type | `VC.r` | `NRAdef` (inside the node) |

27. `A_dh` = `lerp(A_n, A_f, Far)`. `B_dh` = `lerp(B_n, B_f, Far)`.

### 5.5 Weights (height-aware)
Custom `HeightBlend(hBase, hTop, w, S)` returns the top layer's weight; it is exactly 0 at `w` = 0 and 1 at `w` = 1.
28. `wB` = `HeightBlend(A_dh.a, B_dh.a, wB0, HeightBlend)`. `h1` = `lerp(A_dh.a, B_dh.a, wB)`.
29. `wE` = `HeightBlend(h1, E_dh.a, VC.g, HeightBlend)`. `h2` = `lerp(h1, E_dh.a, wE)`.
30. `wW` = `HeightBlend(h2, W_dh.a, wW0, HeightBlend)`. `h3` = `lerp(h2, W_dh.a, wW)`.
31. `wR` = `HeightBlend(h3, R_dh.a, VC.r, HeightBlend)`.

### 5.6 Base colour
32. `cAB` = `lerp(A_dh.rgb * A_Tint, B_dh.rgb * B_Tint, wB) * ColourVar`.
33. `c` = `lerp(cAB, E_dh.rgb * E_Tint, wE)`.
34. `c` = `lerp(c, W_dh.rgb * W_Tint, wW)`.
35. `c` = `lerp(c, R_dh.rgb * R_Tint, wR)`.
36. `c` = `c * Shade * lerp(1, W_Darken, VC.b)`. Connect to Base Color.

### 5.7 Roughness and AO
37. `top` = `lerp(lerp(lerp(A_nra, B_nra, wB), E_nra, wE), W_nra, wW)` (float4; rock is kept apart for the normal).
38. `rough` = `lerp(top.b, R_nra.b, wR)`; then `rough` = `lerp(rough, W_Roughness, VC.b * W_SheenStrength)`. Connect to Roughness.
39. `ao` = `lerp(top.a, R_nra.a, wR)`. Connect to Ambient Occlusion.

### 5.8 Normal
40. Custom `GroundNormal(Nv, top.rg, R_nra.rg, wR, Jit, R_TopCos, NormalStrength)` returns a world-space normal.
    Connect to Normal.

### 5.9 Custom node code
Sampler note: a `TextureObject` input named `Tex` gives the node `Tex` and `TexSampler`. That costs one sampler per
distinct texture: 10 layer textures. To share one instead, replace `TexSampler` with
`View.MaterialTextureBilinearWrapedSampler` (the engine's shared wrap sampler; spelling as in the engine).
That name is **UNVERIFIED** in 5.8. Both ways are under the limit (section 6).

**`LayerSample`** — output float4. Inputs: `Tex` (texture object), `UV` (float2), `DX` (float2), `DY` (float2),
`W` (float), `Def` (float4).
```hlsl
float4 r = Def;
BRANCH
if (W > 0.004)
{
    r = Tex.SampleGrad(TexSampler, UV, DX, DY);
}
return r;
```

**`RockSample`** — output float4. Inputs: `Tex`, `P` (float3, world position / `R_Tile`), `N` (float3), `Jit` (float),
`TopCos` (float), `W` (float), `Def` (float4; 0 for DH, `NRAdef` for NRA).
```hlsl
float3 a = abs(N);
float3 dx = ddx(P);
float3 dy = ddy(P);
float2 uv; float2 gx; float2 gy;
if (a.z > TopCos + Jit)          // gentle slope: from above
{
    uv = P.xy; gx = dx.xy; gy = dy.xy;
}
else if (a.x > a.y)              // wall facing X
{
    float s = N.x < 0 ? -1.0 : 1.0;
    uv = float2(P.y * s, -P.z); gx = float2(dx.y * s, -dx.z); gy = float2(dy.y * s, -dy.z);
}
else                             // wall facing Y
{
    float s = N.y < 0 ? 1.0 : -1.0;
    uv = float2(P.x * s, -P.z); gx = float2(dx.x * s, -dx.z); gy = float2(dy.x * s, -dy.z);
}
float4 r = Def;
BRANCH
if (W > 0.004)
{
    r = Tex.SampleGrad(TexSampler, uv, gx, gy);
}
return r;
```

**`HeightBlend`** — output float. Inputs: `hBase`, `hTop`, `w`, `S` (all float).
```hlsl
return saturate(w * (1.0 + 2.0 * S) - S + (hTop - hBase) * S);
```

**`GroundNormal`** — output float3. Inputs: `N` (float3), `TopRG` (float2), `RockRG` (float2), `wR`, `Jit`, `TopCos`,
`Strength` (float).
```hlsl
float2 t = TopRG * 2.0 - 1.0;            // layers projected from above: U = +X, V = +Y
float3 dTop = float3(t.x, t.y, 0.0);
float2 r = RockRG * 2.0 - 1.0;
float3 a = abs(N);
float3 dRock;
if (a.z > TopCos + Jit)
{
    dRock = float3(r.x, r.y, 0.0);
}
else if (a.x > a.y)
{
    float s = N.x < 0 ? -1.0 : 1.0;
    dRock = float3(0.0, r.x * s, -r.y);  // U = Y * s, V = -Z
}
else
{
    float s = N.y < 0 ? 1.0 : -1.0;
    dRock = float3(r.x * s, 0.0, -r.y);  // U = X * s, V = -Z
}
float3 d = lerp(dTop, dRock, wR);
return normalize(N + d * Strength);
```
The sign of the green channel against world +Y is **UNVERIFIED** (DirectX normals with V = +Y). If bumps look
inverted front to back in the first screenshot, negate `t.y` and `r.y` in this node.

---

## 6. Sampler and sample counts

Samplers (limit 16):

| Source | With the shared sampler in Custom nodes | With `TexSampler` per texture |
|---|---|---|
| Macro `TextureSample` x2 (shared wrap) | shared | shared |
| 10 layer textures in Custom nodes | shared | 10 |
| **Total** | **1** | **11** |

Texture samples per pixel:

| Feature | Samples | When taken |
|---|---|---|
| Macro variation | 2 | always |
| Ground A near colour | 1 | nearer than `FarEnd` |
| Ground A far colour | 1 | beyond `FarStart` |
| Ground A normal, roughness, AO | 1 | nearer than `DetailCull` |
| Ground B (near colour, far colour, NRA) | 0 to 3 | only where the macro mask puts B |
| Earth (DH, NRA) | 0 or 2 | only where vertex G > 0 |
| Wet (DH, NRA) | 0 or 2 | only where vertex B > 0 |
| Rock (DH, NRA) | 0 or 2 | only where vertex R > 0 |
| **Worst pixel** (every mask set, inside the far blend band) | **14** | rare |
| Typical open ground, near (A only, or A and B) | 4 to 6 | most of the screen |
| Typical open ground, in the far blend band | 5 to 8 | |
| Far ground beyond `DetailCull` | 3 to 5 | |
| Cheap tier (`UseFarSamples` and `UseGroundB` off) | 4 typical, 8 worst | fallback if the frame rate does not hold |

Today's material takes 10 samples on every pixel plus a three-octave procedural noise. This design takes fewer
samples than today on most of the screen and 14 only where four masks overlap. I consider up to 8 on typical
pixels safe for this GPU. That is a judgement, not a measurement; section 9 says what to measure.

---

## 7. Fallback for rock and cliff bases (replaces RVT)

**Idea:** the generator writes one small texture at load holding what the ground shader already knows per vertex.
Rocks and cliffs read it by world position and fade their lowest part into the ground's colour.

**`GroundMap` texture**, written by the terrain actor:
- One texel per height sample: `NumX` x `NumY` (901 x 601 for level 1). Format `PF_FloatRGBA`. No mips. Clamp. Bilinear.
- R = rock mask, G = earth mask, B = wet mask (the same numbers as the vertex colours), A = ground height in cm,
  relative to the terrain actor's Z. Half-float steps are about 2 cm at these heights.
- Size: 901 x 601 x 8 bytes = **4.3 MB**. Written once per level.
- Creation through `UTexture2D::CreateTransient` and a locked mip is the expected route; **UNVERIFIED** in 5.8.

**Material Parameter Collection `MPC_NagaraGround`** (global, so no per-material work for these):
`GroundMapOrigin` (terrain actor location, XYZ), `GroundMapSize` (level size X, Y in cm), and the biome's five layer
average colours times their tints: `AvgA`, `AvgB`, `AvgRock`, `AvgEarth`, `AvgWet`.

**Material function `MF_NagaraGroundBlend`**, called at the end of the rock and cliff master material.
Inputs: `BaseColor`, `Roughness`, `NormalWS`, `GroundMap` (texture object). Parameters: `BlendHeight` (40 cm),
`BlendBreakup` (0.3), `GroundRoughness` (0.85).
1. `uv` = `(WP.xy - GroundMapOrigin.xy - (0, -GroundMapSize.y / 2)) / GroundMapSize.xy`. (Local Y runs from
   -SizeY/2, `NagaraTerrain.h` line 240.) Add half a texel; exact offset to be settled against a test rock.
2. `g` = `TextureSample(GroundMap, uv)`. 1 sample.
3. `h` = `WP.z - (GroundMapOrigin.z + g.a)`: height of this pixel above the ground under it.
4. `k` = `saturate(1 - h / BlendHeight - (luminance(BaseColor) - 0.5) * BlendBreakup)`.
5. Ground colour: call `MF_NagaraGroundMacro` (2 samples) for `wB0`, `ColourVar`, `Shade`; then
   `lerp(lerp(lerp(lerp(AvgA, AvgB, wB0) * ColourVar, AvgEarth, g.g), AvgWet, g.b), AvgRock, g.r) * Shade`.
6. Keep the rock's own grain: multiply the ground colour by `luminance(BaseColor) / max(luminance(mean), 0.05)`,
   clamped to 0.5..1.5; `mean` is a per-material vector parameter (the rock texture's average colour).
7. Outputs: `lerp(BaseColor, groundColour, k)`, `lerp(Roughness, GroundRoughness, k)`,
   `normalize(lerp(NormalWS, (0,0,1), k * 0.5))`.

Cost: 3 samples per rock pixel (1 if the macro call is dropped, at the price of up to about 10% colour mismatch),
4.3 MB, no render passes. It matches the ground's colour and large-scale variation, not its exact pebble pattern.
In the 40 cm blend band that reads as dirt gathered against the rock.

The scanned rocks use the glTF import's `M_Default` and its instances
(`/Game/World/Models/_Masters`; `phase5_model_materials.py` line 134 leaves rocks alone). They need a new master,
for example `M_NagaraRock`, that ends in this function, and a script step to re-parent the rock and cliff instances.
That is a separate task from the ground material and can follow it.

---

## 8. Per-biome instances

`MI_Ground_<Biome>`, parent `M_NagaraGroundV2`. Layer sets are the plan's table. Tile sizes are cm per repeat.
Tints are **PROPOSED** neutral starts: all (1,1,1), so the first screenshots show the scans as they are and the
owner or art director sets the tints from there. Near tile sizes assume each scan covers roughly 2 to 3 m of real
ground; the real scan sizes are **UNVERIFIED**, so adjust after the first close-up screenshot.

| Parameter | Highland | Wetlands | Riverlands | Deepwood |
|---|---|---|---|---|
| Ground A set | dry_ground_01 | mud_forest | leafy_grass | forest_floor |
| `A_Tile` / `A_TileFar` | 300 / 1300 | 320 / 1400 | 280 / 1200 | 380 / 1650 |
| Ground B set | sparse_grass | muddy_tracks | grass_path_2 | brown_mud_leaves_01 |
| `B_Tile` / `B_TileFar` | 280 / 1200 | 400 / 1700 | 300 / 1300 | 320 / 1400 |
| `B_Threshold` / `B_Softness` | 0.50 / 0.25 | 0.55 / 0.20 | 0.50 / 0.30 | 0.45 / 0.25 |
| Rock set | rock_face_03 | mossy_rock | river_small_rocks | rock_wall_08 |
| `R_Tile` | 600 | 520 | 350 | 600 |
| Earth set | rocky_trail | rocky_trail | grass_path_2 | forrest_ground_01 |
| `E_Tile` | 320 | 320 | 300 | 320 |
| Wet set | brown_mud_02 | brown_mud_02 | coast_sand_01 | roots |
| `W_Tile` | 350 | 350 | 300 | 400 |
| `W_Darken` / `W_Roughness` / `W_SheenStrength` | 0.70 / 0.40 / 0.5 | 0.60 / 0.30 / 0.7 | 0.75 / 0.40 / 0.5 | 0.65 / 0.35 / 0.6 |
| All `*_Tint` | (1,1,1) | (1,1,1) | (1,1,1) | (1,1,1) |
| `MacroTintLow` / `MacroTintHigh` | defaults | defaults | defaults | defaults |

- `forest_floor` keeps the 380 cm tile it has in today's material.
- Far tile sizes are about 4.3 times the near size and not a whole multiple, so the two repeats never line up.
- `rocky_terrain_02` (Highland scree) is not in the five layers. Adding it means a sixth layer: 2 more samples where
  it shows and 11.2 MB. Left out, as the plan allows.
- Wetlands has the highest sheen because its flats must read wet. "Wet, not plastic" is a judgement for the
  owner's screenshot review.

---

## 9. C++ changes (named only; none made)

For the ground material itself: **none**. `BiomeGroundMats` already exists and is used
(`NagaraMapGenerator.cpp` line 2623). Vertex colours and `PrepareMasks` stay as they are.

For the rock-base fallback (section 7):
- `ANagaraTerrain::Build`: after `PrepareMasks()`, call a new `BuildGroundMap()` that fills the texture from
  `RockMask`, `DirtMask`, `WetMask` and `Terrain.Height`. Add a getter for the texture.
- `ANagaraMapGenerator::BuildWorldV2`: after `Terrain->Build(T)`, write `GroundMapOrigin`, `GroundMapSize` and the
  biome's five average colours into `MPC_NagaraGround`. The colours need a per-biome array on the generator, filled
  by the same script step that wires `BiomeGroundMats`.
- `ANagaraMapGenerator::FlushBatches`: for rock and cliff batches, use a dynamic material instance with the
  `GroundMap` texture set. Keep these instances in a `UPROPERTY` array and clear it on every rebuild; the plan's
  Task 0 suspects leaked dynamic instances between loops, so this must not add to that.

Optional, measure before keeping:
- `ANagaraTerrain::MakeComponent`: `SetMeshDrawPath(EDynamicMeshDrawPath::StaticDraw)` for ground tiles. The default
  is `DynamicDraw` (`BaseDynamicMeshComponent.h` line 615), which rebuilds mesh batches every frame for every view.
  Static draw caches them. This helps draw-thread time, not pixel cost. Whether it interacts badly with tile
  rebuilds is **UNVERIFIED**.

Only if the owner chooses RVT against this advice:
- `ANagaraTerrain::MakeComponent`: add the RVT asset to `RuntimeVirtualTextures` and set
  `VirtualTextureRenderPassType = Always`, both before `RegisterComponent()`.

---

## 10. Risks and what must be measured in the running game

| # | Risk | Measure |
|---|---|---|
| 1 | Pixel cost. Levels 2 to 4 already read 27 to 63 FPS, so the ground has no slack | Map check at 1080p, levels 1 to 4, seeds 1234 and 7, old material against new. `stat gpu` base pass time. If it does not hold, switch `UseGroundB` and then `UseFarSamples` off and re-measure |
| 2 | Branches in Custom nodes may not skip the samples on this driver, or may cost more than they save | Shader complexity view and base pass time with all masks forced on against off |
| 3 | Instruction count is unknown until it compiles | The script logs sampler and instruction counts (plan Task 2) |
| 4 | The rock plane pick leaves a visible line where the chosen plane changes | Slope and cliff screenshots. The jitter breaks the line up; if it still reads, blend two planes on rock only (2 more samples, rock pixels only) |
| 5 | Normal green direction (section 5.9) | Low-sun screenshot of Ground A; bumps must light from the sun's side |
| 6 | BC7 sampler type; the shared sampler name in Custom nodes | Material compile log |
| 7 | Vertex colours may pass through a colour-space conversion in the dynamic mesh proxy (`BaseDynamicMeshSceneProxy.cpp` line 50). UNVERIFIED. Today's material already depends on the same values | Compare a path edge's width before and after |
| 8 | Video memory | `stat streaming` per biome; expect about 56 MB of ground textures. Plan Task 0 (14 GB over budget on loop 2) is a separate leak and must be fixed first or it hides this number |
| 9 | Tiling from a high point | High-point screenshot per biome, as the plan asks |
| 10 | Wetlands flats look plastic | Owner's screenshot review; `W_SheenStrength` and `W_Roughness` |
| 11 | 8-bit height in DH alpha bands on smooth layers (mud, sand) | Close screenshot of a wet-to-ground edge |
| 12 | Rock-base blend: half-texel offset, 2 cm height steps, colour mismatch | A test boulder on flat ground and one on a 30 degree slope |
| 13 | Far tiles (8 m triangles) carry coarser masks | Screenshot of a rocky hill at 300 m |

Owed and not covered here: the biome seam blend (OpenChecks C16), clutter underfoot, rocks breaking through, gully
tinting. All are already recorded in the plan as later parts.

---

## 11. Changes this design makes to the approved plan (for the owner)
- Task 1 imports 2 packed textures per set (36 assets) plus one macro texture, not 4 per set (72).
- Task 1 gains a packing step that calls ffmpeg (already installed).
- "Each ground layer is sampled at two scales" becomes Ground A and Ground B only.
- "Triplanar" becomes a one-plane pick, top-down on slopes under about 45 degrees.
- Rock and cliff base blending is a new, separate task (section 7); it is not in the plan today.
