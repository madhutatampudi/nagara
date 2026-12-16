---
name: humanoid-character-builder
description: Use when creating or improving humanoid game characters in Blender for Unreal Engine 5 - robot heroes, zombies, bosses - with a Mannequin-compatible rig, expressive faces/personality, and a hand-crafted (not generic AI) look. Includes a Blender script that blocks out rigged characters.
---

# Humanoid Character Builder (Blender -> UE5)

Builds "humanized" characters for the Robot vs Zombie crowd-runner:
1. **Humanoid body + rig** - UE5 Mannequin bone names, so Mannequin animations retarget.
2. **Personality & faces** - readable emotions and one quirk per character.
3. **Hand-crafted look** - deliberate shape language, asymmetry and restraint, never generic AI art.

Cards: `reference/characters.md`. Generator: `scripts/build_humanoids.py`.

## Workflow
1. Read `reference/characters.md`. For a NEW character, add its card there first (same format).
2. Add it to `CHARACTERS` in the script: `kind` robot|zombie, `height`, `head`, `chest_w`, `hip_w`, `limb_r`, `arm_scale`, `quirk` (bent_antenna, dented_visor, uneven_eyes - add new ones in `build_body`), `colors` hex.
3. Build:
   - Blender open with the Blender MCP addon running: execute
     `import runpy; ns=runpy.run_path(r"<skill>/scripts/build_humanoids.py", run_name="lib"); ns["run"](only=["SK_Bolt"])`
     (make a new scene first so the user's scene is untouched).
   - Headless: `blender --background --python scripts/build_humanoids.py -- --only SK_Bolt,SK_Sunny --export //export/`
   - Blender not on PATH -> ask once for the blender.exe path and record it in the project's GAME_NOTES.md.
4. Verify with ONE small viewport screenshot (front view), not many.
5. Finish the model:
   - Robots: keep rigid parts, refine shapes and panel bevels, 5-8k tris.
   - Zombies: Remesh (voxel ~0.02) + Decimate or sculpt, then Ctrl+P > With Automatic Weights. 2-4k tris.
   - Faces: robots = separate face material (visor + emissive eyes) driven by UE params; zombies = shape keys JawOpen, Snarl, BlinkL, BlinkR.
6. Export/import with `blender-to-ue5-pipeline`.

## Humanize rules (check every character)
- **Rig:** Mannequin names, T-pose, feet on ground, origin between feet; joints where a human's are. Fix toy-proportion clipping in the IK Retargeter, not the bones.
- **Personality:** one-line personality + one visible quirk; idle pose shows it (confident chest up, zombie head forward with one shoulder dropped); 4 emotions minimum: neutral, determined/angry, happy, hurt.
- **Not AI-looking:** heroes = rounded squares/circles, zombies = lumpy, droopy, down-pointing shapes; one intentional asymmetry per character; palette from the style bible only; consistent bevel size and roughness; no noisy micro-detail, text or logos. AI images are concept only - shapes are decided in Blender.

## Rules
- Original characters only. Same style sentence and palette for the whole cast.
