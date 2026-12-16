---
name: game-map-asset-fixer
description: Use when a UE5 game's map, level or environment assets look bad, broken or badly AI-generated - wrong scale, stretched or default textures, floating or overlapping meshes, style mismatch, clutter, unreadable path. Identifies problems fast (data first, a few small screenshots second) and fixes them in batches.
---

# Game Map Asset Fixer (UE5)

Think like a senior environment artist + technical artist: find the CATEGORY of each problem quickly, fix whole categories in batches, verify from the same camera angles. Cheap first, images last.

## Problem taxonomy (always label issues with these codes)
| Code | Problem | Usual fix |
|---|---|---|
| SCALE | wrong size vs player (player unit ~1.4-1.8 m) | uniform rescale to the kit grid |
| STRETCH | stretched / blurry texture, non-uniform scale | uniform scale, world-aligned or triplanar material, fix UVs |
| DEFMAT | default/checker/WorldGrid/missing material | assign kit master material instance |
| FLOAT | floating or sunk into ground | snap to floor (End key / script) |
| ZFIGHT | duplicate or overlapping meshes flicker | delete duplicate, offset 1-2 cm |
| GAP | seams/holes between track or wall pieces | grid snap (100/400 cm), pivot fix |
| STYLE | asset doesn't match toy style (realistic, noisy, off-palette) | replace or re-material with palette MI |
| CLUTTER | too many props, path unreadable | remove/move props off the run line |
| LIGHT | black areas, blown out, no contact shadows | lightmap UVs/resolution, skylight, AO |
| HEAVY | too many tris/draws for mobile | LODs, merge actors, instancing (HISM) |

## Workflow (keep to this order - it saves credits)
1. **Read project notes first**: `GAME_NOTES.md` in the project root (style, palette, kit grid, known issues). Never re-explore what is already written there.
2. **Data audit (no images)**: run `scripts/ue_level_audit.py` inside the UE editor (Output Log > `py "<path>/ue_level_audit.py"`, or through the unreal-mcp connection). It writes `Saved/LevelAudit/summary.txt` + `actors.csv`. Read ONLY `summary.txt`. It already flags SCALE, STRETCH, DEFMAT, FLOAT, ZFIGHT, HEAVY candidates.
3. **Few small screenshots**: the user (or unreal-mcp) captures 4-6 shots of the level from fixed spots: start, mid track, gate area, boss arena, player-camera view. Shrink them: `powershell -File scripts/shrink_shots.ps1 -Dir <shots folder>` (max 1024 px JPG). Never read full-size screenshots.
4. **Visual identification**: hand the small shots + style notes to the `visual-scout` subagent (cheap model). It returns a short issue table using the codes above. Merge with the audit flags into `map_fix_list.md`, grouped by code, worst first.
5. **Fix in batches by category** (one category per pass, fastest wins first): DEFMAT -> SCALE/STRETCH -> FLOAT/ZFIGHT/GAP -> CLUTTER -> STYLE -> LIGHT -> HEAVY.
   - Prefer scripted batch fixes (UE Python / unreal-mcp) over clicking one actor at a time.
   - STYLE replacements: rebuild in Blender using the style bible (`game-asset-prompt-builder`) as modular kit pieces, export with `blender-to-ue5-pipeline`.
6. **Verify**: re-capture the SAME camera spots, shrink, one visual-scout pass. Update `GAME_NOTES.md` (what was fixed, kit rules learned).

## Environment kit rules (toy crowd-runner)
- Grid: track tiles 400 cm wide x 400 cm long, walls/props snapped to 50 cm.
- One master material `M_ToyEnv` (Color, Roughness ~0.4, optional world-aligned noise) + MIs per palette color; no photo textures on hero surfaces.
- Texel density consistent (about 256-512 px per meter for mobile).
- Run line (center lanes) stays clear: props only on the sides, below shoulder height of units.
- Contrast: track light (#D9DCE8), units saturated, enemies green/purple, danger red.

## Credit rules
- Data before pixels; summary before CSV; shrink every image; max 6 images per pass.
- One level/area per session task; finish, verify, write notes, then `/clear`.
- Never open .uasset/.umap or Intermediate/Saved/DerivedDataCache folders.
