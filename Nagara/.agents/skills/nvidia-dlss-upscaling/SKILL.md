---
name: nvidia-dlss-upscaling
description: Use when integrating or debugging NVIDIA DLSS (Super Resolution, DLAA, Frame Generation / Multi Frame Generation, Ray Reconstruction), Streamline, the DLSS Unreal Engine plugin or Unity DLSS, NVIDIA Reflex latency, and vendor fallbacks (AMD FSR, Intel XeSS, Unreal TSR). Covers required inputs (motion vectors, depth, jitter, exposure, HUD-less color), modes and costs, artifacts and fixes, UI/settings design, and current NVIDIA licensing obligations.
---

# NVIDIA DLSS and upscaling

Senior stance: **an upscaler is only as good as your motion vectors.** Almost every "DLSS looks bad" bug is really a renderer bug: missing motion vectors, wrong jitter, a wrong mip bias, or UI drawn into the upscaled buffer. Get a clean TAA-ready pipeline first, then add DLSS, FSR and XeSS behind one abstraction.

## Ask first (max 5)
1. Engine and version (UE5 plugin? Unity? custom D3D12/Vulkan)? Target GPUs: NVIDIA-only PC, all PC vendors, consoles?
2. Which features: Super Resolution/DLAA only, or also Frame Generation and Ray Reconstruction (do you ray trace)?
3. Does the renderer already output dense motion vectors for **all** moving things (skinned meshes, particles, animated UVs, vertex animation)?
4. Is this a latency-sensitive game (competitive shooter, rhythm, fast action roguelike)? That decides whether Frame Generation defaults to on or off.
5. Commercial release planned? (That triggers NVIDIA licence obligations below.)

## What each DLSS feature is (current, Nov 2026)

Overview page: [NVIDIA DLSS](https://developer.nvidia.com/rtx/dlss).

- **Super Resolution (SR):** renders at a lower internal resolution and reconstructs at output resolution. **DLAA** is the same network at a 1.0 scaling ratio, used as anti-aliasing.
- **Frame Generation (FG) / Multi Frame Generation (MFG):** inserts AI-generated frames between rendered frames. NVIDIA says MFG generates "up to five frames per rendered frame" on RTX 50-series (Blackwell). DLSS 4.5 adds Dynamic MFG, which adjusts the multiplier per scene ([NVIDIA DLSS get-started](https://developer.nvidia.com/rtx/dlss/get-started), [DLSS 4 announcement](https://www.nvidia.com/en-us/geforce/news/dlss4-multi-frame-generation-ai-innovations/)). Generated frames improve smoothness, **not** input latency, so pair them with Reflex.
- **Ray Reconstruction (RR):** replaces hand-tuned RT denoisers with a network that "generates higher-quality pixels between sampled rays" ([get-started](https://developer.nvidia.com/rtx/dlss/get-started)). Only worth it if you ray trace.
- **Hardware:** SR, DLAA and RR need RTX Tensor-core GPUs; FG and MFG need newer generations. Check the per-generation matrix on the get-started page instead of hardcoding it, because it changes with driver and SDK releases.

## Integration paths
- **Unreal Engine 5:** the official NVIDIA DLSS UE plugin exposes MFG, Dynamic MFG, RR, SR, DLAA, Reflex and NIS ([get-started](https://developer.nvidia.com/rtx/dlss/get-started)). UE's own **TSR** is the vendor-neutral fallback ([Epic: TSR](https://dev.epicgames.com/documentation/en-us/unreal-engine/temporal-super-resolution-in-unreal-engine)).
- **Unity:** DLSS SR is available in Unity 2021.2+ through its plugin ([get-started](https://developer.nvidia.com/rtx/dlss/get-started)). Check your render pipeline's (HDRP/URP) current upscaler support for your Unity version.
- **Custom engine:** use **Streamline**. It's NVIDIA's open-source, cross-IHV framework; you tag resources once, and plugins provide DLSS SR, FG/MFG, RR and Reflex ([Streamline page](https://developer.nvidia.com/rtx/streamline), [repo](https://github.com/NVIDIA-RTX/Streamline)). The Streamline framework is MIT-style licensed, but the DLSS components inside it remain under NVIDIA's RTX SDK licence. Direct NGX integration is documented in the [DLSS SDK](https://github.com/NVIDIA/DLSS) and its [Programming Guide PDF](https://github.com/NVIDIA/DLSS/blob/main/doc/DLSS_Programming_Guide_Release.pdf).

## Required inputs checklist (from NVIDIA's docs)
- [ ] **Render-res input color + output-res color.** "DLSS requires depth, motion vectors, render-res input color and final-res output color buffers" ([Streamline DLSS guide](https://github.com/NVIDIA-RTX/Streamline/blob/main/docs/ProgrammingGuideDLSS.md)).
- [ ] **Motion vectors:** screen-space, "accurate and calculated at 16 or 32 bits per-pixel; and updated each frame" ([DLSS Programming Guide](https://github.com/NVIDIA/DLSS/blob/main/doc/DLSS_Programming_Guide_Release.pdf) §3). They must be dense and include camera motion and dynamic objects; the same MVs serve SR and FG ([Streamline DLSS-G guide](https://github.com/NVIDIA-RTX/Streamline/blob/main/docs/ProgrammingGuideDLSS_G.md)).
- [ ] **Depth** (set `depthInverted` correctly for reversed-Z).
- [ ] **Exposure** if you process in HDR. Without an exposure texture DLSS falls back to auto-exposure ([Streamline DLSS guide](https://github.com/NVIDIA-RTX/Streamline/blob/main/docs/ProgrammingGuideDLSS.md)).
- [ ] **Sub-pixel jitter:** at least 16 phases, 32+ preferred. NVIDIA trained on a **Halton** sequence and recommends it even if your TAA uses another pattern. The minimum phase count rises with the scaling ratio (Ultra Performance 3.0x needs 72) (DLSS Programming Guide §3.7).
- [ ] **Negative mip/LOD bias:** `NativeBias + log2(RenderX / DisplayX) - 1.0 + epsilon`, which gives -2.0 in Performance mode (ratio 0.5) (Programming Guide §3.5). Forgetting this is the classic cause of "DLSS textures look blurry".
- [ ] **Camera constants every frame**, as early as possible, plus a **reset flag on camera cuts** so history doesn't ghost across cuts.
- [ ] **Frame Generation extras:** HUD-less color (scene before UI) plus a UI Alpha or UI Color+Alpha buffer, matching back-buffer size exactly. Reflex must be integrated, and frame pacing goes through `slReflexSleep` rather than your own latency waitable object ([Streamline DLSS-G guide](https://github.com/NVIDIA-RTX/Streamline/blob/main/docs/ProgrammingGuideDLSS_G.md), [Streamline Reflex guide](https://github.com/NVIDIA-RTX/Streamline/blob/main/docs/ProgrammingGuideReflex.md)).

## Modes and real costs
- Scaling ratios per axis, from the guide's table: Ultra Performance 3.0, Performance 2.0, Balanced 1.724, Quality 1.5, DLAA 1.0 ([Programming Guide](https://github.com/NVIDIA/DLSS/blob/main/doc/DLSS_Programming_Guide_Release.pdf)).
- **DLSS isn't free.** The guide's Performance-mode execution-time table for transformer presets J/K at 4K output lists about **5.05 ms on an RTX 3060** and **about 1.06 ms on an RTX 4090**; presets L and M cost more (Programming Guide, execution-time tables). On low-end RTX at 4K, a few ms of DLSS can eat much of what the lower render resolution saved. **Always measure net frame time**, don't assume a speed-up.
- Presets: Streamline's sample sets K for DLAA, Quality and Balanced; M for Performance; L for Ultra Performance. Presets A-D were removed and E/F are deprecated ([Streamline DLSS guide](https://github.com/NVIDIA-RTX/Streamline/blob/main/docs/ProgrammingGuideDLSS.md)). Let the user pick the mode; pick presets yourself after image-quality review.

## Artifacts and fixes
NVIDIA lists where feature tracking fails: small particles, animated or scrolling textures, very thin objects (power lines), objects with missing motion vectors, and large-MV disocclusions such as a road appearing from under a fast car (Programming Guide §3.15).
| Symptom | Likely cause | Fix |
|---|---|---|
| Ghost trails behind particles or projectiles | No MVs for particles / animated UVs | Write MVs for particles; render them after DLSS if they're cosmetic; use a reactive or transparency mask where supported |
| Smearing after camera cut or teleport | History not reset | Set the reset flag on cuts, respawns and level loads |
| Blurry textures | Mip bias not lowered | Apply the guide's formula per mode |
| Shimmering thin geometry | Too few jitter phases / non-Halton | Halton, with phase count per the table |
| UI wobble or garbage in generated frames | UI composited before FG | Provide HUD-less + UI alpha; draw UI at output res after upscaling |
| Swimming skinned meshes | MVs from the current pose only | Compute MVs from previous-frame skinning |
| Wrong colours or exposure pumping | Missing exposure / pre-exposure mismatch | Pass the exposure texture |

## Latency and Frame Generation policy
- Reflex Low Latency mode "synchronizes CPU and GPU pipelines for just-in-time rendering"; Frame Warp late-warps to the newest mouse position ([NVIDIA Reflex](https://developer.nvidia.com/performance-rendering-tools/reflex)).
- Opinionated defaults:
  - FG **off** by default in competitive or twitchy games, with a clear "adds smoothness, not responsiveness" tooltip;
  - FG only when the base frame rate is already decent (roughly 50-60+ fps); generating from 30 fps feels laggy;
  - always expose Reflex On / On+Boost.

## Fallbacks for non-NVIDIA players
- Ship **one upscaler abstraction** with DLSS, FSR, XeSS and TSR/TAAU; the inputs (MVs, depth, jitter, exposure) are essentially shared.
- **AMD FSR 3** (SR + frame generation) is "available here on GPUOpen under the MIT license" ([GPUOpen FSR 3](https://gpuopen.com/fidelityfx-super-resolution-3/), [FidelityFX SDK](https://github.com/GPUOpen-LibrariesAndSDKs/FidelityFX-SDK)). Newer ML-based FSR versions may have different terms and hardware needs; check the current SDK page.
- **Intel XeSS:** binary-only under the Intel Simplified Software License ([repo](https://github.com/intel/xess)).
- **Consoles:** DLSS doesn't apply to current PlayStation/Xbox hardware. Use the platform or engine upscaler.

## Licensing (NVIDIA RTX SDK licence, read from the repo's LICENSE.txt)
Summary only, not legal advice; re-read the [current licence](https://raw.githubusercontent.com/NVIDIA/DLSS/main/LICENSE.txt) before shipping:
- [ ] The DLSS/NGX SDKs are licensed "only for their use in systems with NVIDIA GPUs". Your app must interoperate with NVIDIA hardware (Supplement §1).
- [ ] **Notify NVIDIA before commercial release** via developer.nvidia.com/sw-notification, giving company, title, SDK, platform, ship date and a link (§4).
- [ ] **Attribution:** include NVIDIA marks "on splash screens, in the about box of the application (if present), and in credits for game applications" (§7.1(b)).
- [ ] Don't combine NVIDIA marks with other content without NVIDIA's prior written approval; follow the trademark exhibit.
- [ ] Don't put the SDK under a copyleft licence. Cloud deployment is limited to NVIDIA vGPU environments (§3).
- [ ] Sending game content to NVIDIA is optional; if you do, it grants NVIDIA a licence to use it for DLSS training (§2).

## Example prompts
- "Audit our D3D12 renderer for DLSS readiness: list which of depth, MVs (incl. particles and skinned meshes), jitter, exposure, mip bias and reset-on-cut are missing, with file pointers."
- "Add an upscaler abstraction with DLSS (Streamline), FSR 3 and XeSS, sharing one input struct, and a settings menu with mode, sharpness, FG and Reflex."
- "Our projectiles ghost with DLSS Performance. Diagnose using NVIDIA's artifact list and propose the cheapest fix."
- "Write the pre-launch DLSS compliance checklist (notification, splash, credits, about box) for our Steam release."
