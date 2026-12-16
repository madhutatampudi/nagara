---
name: nagara-pbr-texture-mastery
description: Teaches AAA PBR texture creation, color harmony, roughness storytelling, Blender 4.x bpy procedural shaders/ORM baking, and UE 5.9 Master Materials for NAGARA: The Forgotten Yuga. Use whenever creating, editing, or auditing any texture, material, shader, or color palette.
---

# NAGARA PBR Texture, Color & Visual Beauty Standards

## 1. Strict Canon Color & Surface Table
Never invent random oversaturated colors. Every surface must obey this PBR hierarchy:

| Material / Surface | Hex Range | Roughness | Metallic | Eye-Pleasing Rules |
| :--- | :--- | :--- | :--- | :--- |
| **Carved Black Obsidian** | `#141619` – `#222428` | `0.25 – 0.45` | `0.0` | Conchoidal chipped edges (`Pointiness`); dusty matte crevices (`0.75`). |
| **Weathered Basalt / Stone** | `#35383A` – `#585E60` | `0.70 – 0.90` | `0.0` | Matte dusty rock; damp streaks/puddles drop to `0.12 – 0.28`. |
| **Wet Waterfall Basalt** | `#1A1C1E` – `#2A2E31` | `0.08 – 0.22` (wet) | `0.0` | Darken wet zones 35–45%; Z-stretched vertical rain gullies. |
| **Tarnished Royal Gold** | `#B88B32` – `#D4A43C` | `0.25 – 0.42` | `0.95 – 1.0` | Temple inlays, pillar collars, filigree, weapon hilts; dark bronze AO in recesses. |
| **Olive Highland Moss** | `#2D3627` – `#465239` | `0.85 – 0.95` | `0.0` | Strictly matte; upward-facing surfaces only (`Z-normal`, slope `< 45°`). |
| **Aged Bone & Porcelain** | `#8E8C82` / `#C8CCC9` | `0.55–0.75` / `0.35–0.50` | `0.0` | Vertical bone striations + grime in joints; fine hairline cracks on masks. |
| **Rusted Iron / Chains** | `#2B2523` – `#4A342B` | `0.60 – 0.85` | `0.75 – 0.90` | Dark oxidized metal with muted rust in links. |
| **Supporting Accents** | Teal `#264549` / Leather | `0.75 – 0.88` | `0.0` | Tattered banners, straps, armor cloth. |
| **Brazier Firelight** | `#E8832A` – `#FFD25A` | Emissive | `0.0` | Warm grazing key/accent light to carve stone reliefs and gold speculars. |
| **Glacial Cyan Fungi** | `#6CE5E8` – `#A8F9F5` | `0.20 – 0.35` | `0.0` | Emissive damp-corner accent for Grave-Claw / Ossuary POIs. |

### Hard Gameplay Color Locks (Zero Exceptions)
- **Glowing Emerald:** Reserved EXCLUSIVELY for the player's **Astra energy** (sword edges, activated shrine mandala, UI hover/selection). NEVER put glowing emerald on idle architecture, foliage, or enemies.
- **Red:** Reserved EXCLUSIVELY for **danger, enemies, and attack telegraphs**.

## 2. How to Make Textures Look AAA (Anti-"AI Slop" Rules)
1. **3-Scale Detail Rule:** Every procedural Blender shader and UE 5.9 Master Material must layer:
   - **Macro (5–15m):** `WorldAligned` noise tinting BaseColor and Roughness to destroy repeating tile grids.
   - **Mid (0.2–2m):** Sculpted stone blocks, Indian-mythic geometric/lotus reliefs, fluted pillar grooves, mortar crevices, and cracks darkened with AO.
   - **Micro (1–10cm):** Mineral grit normal detail and `Pointiness` chipped-edge wear.
2. **Never Put Wall Bricks on Floors:** Floors must use dedicated flagstone/slab materials (`MI_Temple_ArenaFloor`) with wide matte grain (`0.72–0.90`) and damp crevice puddles—never stretched wall brick textures.
3. **Terrain & Ground Blending:**
   - Use `HeightLerp` blending between mud, moss, gravel, and fallen leaves so pebbles/roots poke cleanly through soil.
   - Color-match distant landscape forest-floor albedo to 3D grass so the HISM foliage cull boundary is invisible.
   - Use `WorldAlignedBlend` to auto-paint weathered highland rock on slopes `> 45°` and olive moss on flat tops.
   - Output to **Runtime Virtual Textures (RVT)** so every pillar, boulder, ruin, and shrine blends 30–50 cm seamlessly into the ground.
4. **Foliage Shading:** Always use `Two Sided Foliage` with warm-olive Subsurface Scattering (SSS), upward-blended vertex normals `(0,0,1)`, and `PerInstanceRandom` + macro noise for organic hue/roughness variety.

## 3. Blender 4.x (`bpy`) Baking & UE 5.9 Packing Pipeline
- Always use Object coordinates in Blender to prevent UV seams, then auto-unwrap (`Smart UV Project`, 0.02 margin) before Cycles baking (64 samples, Denoise OFF for technical maps).
- Export at most **3 core maps** (`2K` standard props/weapons, `4K` hero architecture/cliffs only):
  1. `_BC.png` (BaseColor, `sRGB ON`)
  2. `_N.png` (Tangent Space Normal, DirectX `-Y` green channel)
  3. `_ORM.png` (Linear `sRGB OFF`, UE Compression: `Masks` — `R=AO, G=Roughness, B=Metallic`)
  4. `_E.png` (Emissive mask only when required)
- Instance all assets from shared Master Materials (`M_Master_ObsidianArchitecture`, `M_Master_HighlandRock`, `M_Master_Landscape_AAA`, `M_Master_Foliage_AAA`, `M_Master_Weapon`). Never create unique master shaders per asset.