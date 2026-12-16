---
name: nagara-lighting-lookdev-audit
description: Enforces AAA dark mythic lighting contrast, volumetric atmosphere, hero framing, and visual screenshot auditing over numeric scripts for NAGARA: The Forgotten Yuga in UE 5.9 and Blender 4.x.
---

# NAGARA Lighting, Look-Dev & Visual Audit Standards

## 1. Kill the `shot_score.py` Trap
- **Never** declare a visual pass "complete" solely because a math script (`shot_score.py`) reports `Target met: Yes`.
- After every texture, material, or lighting change, visually inspect the actual rendered viewport screenshot (or Blender Cycles preview) against target reference art for:
  1. **Shadow Contrast:** Deep dark pockets vs. crisp warm sunlit/firelit highlights (never flat grey-green ambient wash).
  2. **Silhouette Readability:** Player, boss, and shrine silhouettes separate cleanly from walls/backgrounds.
  3. **Roughness Breakup:** No plastic glare on dry stone; damp crevices and tarnished gold catch grazing light.
  4. **Zero Visible Tiling & Grounding:** No repeating grid patterns; assets melt into the floor via RVT.

## 2. Dark Mythic Lighting Recipes (60 FPS Safe)
- **Exterior Forest & Highlands:**
  - `DirectionalLight`: Low angle, warm sun key, **Contact Shadows ON** (crisp micro-shadows in grass and stone carvings).
  - `SkyLight`: Dim, cool overcast fill so shadows stay deep and atmospheric.
  - `ExponentialHeightFog`: Volumetric Fog ON (`Scattering Distribution ~0.86`), low ground mist + distance fog starting at 70–90m to veil distant ridges.
  - `PostProcessVolume` (Unbound): Filmic ACES contrast, subtle AO, restrained bloom so only Astra emerald or cyan fungi glow softly.
- **Interior Temples & Boss Arenas:**
  - Eliminate pitch-black ceiling voids with subtle cool bounce fill and an overhead volumetric skylight shaft aimed at the arena center.
  - Place heavy carved obsidian/stone fire bowls (`SM_Brazier_Bowl`) with warm flickering amber `PointLights` (`CastShadows = false` except 1–2 hero lights) grazing the carved walls and pillars.
  - Frame open doorways with roots/vines/pillars to cut flat white daylight bleed, and add subtle rim/Fresnel separation on bosses.

## 3. Direct Editor Control Workflow
- Use **Unreal MCP** (`Edit -> Plugins -> Unreal MCP`, Auto Start Server) to inspect and tune live lights, fog, and materials directly in UE 5.9.
- Use **Blender MCP** to preview procedural PBR materials under an overcast HDRI + grazing rim light before baking final ORM maps.