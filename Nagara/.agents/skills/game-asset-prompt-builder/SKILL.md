---
name: game-asset-prompt-builder
description: Use when turning a game spec or visual reference into a style bible, per-asset cards, AI image/3D generation prompts, Blender modeling briefs and Unreal Engine 5 import settings for characters, enemies, bosses and props.
---

# Game Asset Prompt Builder

Make every asset share one visual identity across AI tools, Blender and UE5.

## Step 1 - Style bible first
Write `style_bible.md` (see `humanoid-character-builder/reference/characters.md` for the project's current one):
- One style sentence reused in EVERY prompt.
- Palette table (hex) with roles: player, enemy, reward, danger, environment.
- Proportion rule (toy look: head ~1/3 of height).
- Budgets: hero 5-8k tris, enemy 2-4k, boss 10-15k, prop <1k; textures 512-1024.
- Negative list: no realistic skin, no gore, no text/logos.

## Step 2 - Asset card per entity
```
NAME / ROLE (player, enemy, boss, pickup, obstacle)
PERSONALITY + QUIRK (one line each)
SILHOUETTE (readable at 100 px)
COLORS (hex from palette)
IMAGE PROMPT: <style sentence>, <subject>, front 3/4 view, T-pose, plain white background, full body, centered
TURNAROUND PROMPT: same + "character turnaround sheet, front, side, back"
BLENDER BRIEF: base shapes, rig (Mannequin-compatible humanoid or custom), face system
UE5 IMPORT: skeleton/retarget, material (Default Lit, roughness ~0.35), LODs, collision
ANIMATIONS: idle, run, attack, hit, death (ragdoll)
```

## Step 3 - Bosses and variants
- Bosses: unique silhouette, one signature attack, a movement pattern, a weak-point color.
- Enemy variants: change ONE axis at a time (size, build, accent, weapon).

## Step 4 - Consistency check
Compare images side by side for palette, proportions, material. Attach the approved hero image as a reference in later prompts if the tool supports it.

## Rules
- Original designs only. Same style sentence everywhere. One texture atlas / simple materials for mobile.
- Humanoid characters: build them with `humanoid-character-builder`.
