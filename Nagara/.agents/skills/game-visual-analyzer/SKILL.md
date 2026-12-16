---
name: game-visual-analyzer
description: Use when given screenshots, gameplay videos or store images of a game to identify its art style, camera, HUD, mechanics, VFX and palette and turn them into a buildable game spec.
---

# Game Visual Analyzer

Turn reference visuals (screenshots, video frames, store images) into a structured, buildable game design spec. The goal is to *understand* why a game looks and plays the way it does, then describe an ORIGINAL game in the same genre - never a copy of characters, logos or exact layouts.

## Step 1 - Gather frames
- Images: Read each one.
- Video: extract frames with ffmpeg (`ffmpeg -i in.mp4 -vf fps=1 frames/f_%03d.png`), then Read 6-12 key frames: menu, early level, mid level, boss, fail/win, shop/upgrade.
- Label every frame with the moment it shows.

## Step 2 - Identify, layer by layer
For each layer write what you SEE and what it MEANS for implementation (Unreal Engine 5 + Blender).
1. **Genre & core loop** - e.g. crowd runner: run -> gates (+/x/-) -> shoot -> boss -> coins -> upgrade.
2. **Camera** - angle (e.g. behind, ~35 deg down), FOV feel, follow behaviour, shake on hits. Give UE5 Spring Arm length/rotation estimates.
3. **Art style** - toy/clay, low-poly, cel-shaded, realistic; shading, outlines, proportions, material look.
4. **Palette** - 5-8 dominant hex colors (Python + PIL k-means if available); player vs enemy vs reward vs danger colors.
5. **Characters & enemies** - silhouette, size vs player, count on screen, animation states (run, shoot, hit, ragdoll).
6. **Level layout** - track width, lanes, obstacle types, gate rhythm, level length.
7. **HUD / UI** - every element's position, font/icon style, safe zones.
8. **VFX & feedback** - muzzle flash, hit sparks, coin burst, number popups, slow-mo.
9. **Meta & monetisation** - upgrades, skins, ads, rewards.

## Step 3 - Output
Write `game_spec.md`: core loop, camera numbers, art direction (style sentence + palette table), entity list (size, HP, speed, behaviour), level rules, HUD map (ASCII sketch), VFX/SFX list, and "make ORIGINAL" notes (characters, names, logo, UI skin).
Then hand off to `game-asset-prompt-builder` and `humanoid-character-builder`.

## Rules
- Mark guesses with (est.). Keep numbers concrete.
- Never reproduce another game's characters, logo or UI art.
