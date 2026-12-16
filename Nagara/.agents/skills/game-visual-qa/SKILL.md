---
name: game-visual-qa
description: Use when checking screenshots or recordings of your own game build or Blender models against the spec: art consistency, readability, HUD layout, VFX feedback, humanized characters, and mobile performance red flags.
---

# Game Visual QA

Review your own build like a playtester and art director, against `game_spec.md`, `style_bible.md` and the character cards.

## Step 1 - Capture
- UE5: `HighResShot 1` console command or Movie Render Queue; phone screen recording for device tests.
- Blender: viewport screenshots front/side/3-4 of each character next to each other (the Blender MCP screenshot tools work too).
- Video -> frames with ffmpeg at 1 fps; capture at the real phone aspect ratio (portrait).

## Step 2 - Score each frame 1-5
1. **Readability** - player vs enemy clear in <0.5 s; gate numbers legible at phone size.
2. **Style consistency** - palette, materials, bevel size, proportions match the bible.
3. **Humanized characters** - humanoid proportions read correctly, face/emotion readable, quirk visible, not generic-AI looking (intentional asymmetry, clean shapes, limited palette).
4. **HUD** - inside safe zones, no overlap with action, thumb-reachable.
5. **Feedback** - hits, kills, coins, gates all have VFX + popups.
6. **Clutter & camera** - enough track visible ahead; particles not hiding the path.
7. **Performance flags** - transparency overdraw, many dynamic shadows, huge textures on tiny props, too many skeletal meshes (suggest instancing / vertex animation for crowds).

## Step 3 - Report
Write `qa_report.md`: issue table (frame, issue, severity, concrete fix in UE5/Blender terms) and the top 3 fixes first. Re-run after fixes.

## Measure before judging (shot_score.py)
Run it when a look change needs a verdict ("is the ground better / closer to the reference?"), before and after a fix. Numbers support your eye, they never replace it: still look at the shots (shrunk).
```
"C:\Program Files\Python313\python.exe" D:\AI\Game\Nagara\Tools\VisualQA\shot_score.py --shot after.png --before before.png --ref ref.png --crop-hud [--json out.json]
```
Each of `--shot/--ref/--before` also takes a folder (pairs by file name). `--crop-hud` masks the HUD corners.
- **p5/p50/p95, rms_contrast** - value range. p5 ~0 and `crushed` > 0.15 = black holes; `clipped` > 0.02 = blown highlights; rms 0.15 flat, 0.25+ punchy.
- **palette, pal_dist** - top 6 colours; CIEDE2000 distance to ref (under 8 close, over 20 off-palette). `d_sat`/`d_warmth` show too colourful / too cold vs ref.
- **detail_ground / var_ground** - texture richness of the ground band (bottom 40%, centre 60%). Ref-level (~0.35 edge density) is rich; under ~0.2 reads smooth.
- **tiling** - autocorrelation peak in the ground; over ~0.3 shows visible repeats.
- **lawn** - share of ground that is flat green; over ~0.3 is a green carpet, ref scenes sit under 0.05.
- **ssim, hist_lum, hist_hue** - similarity to ref; ssim is structure only (low weight, different scenes score ~0.15).
- With `--before`, "toward ref" says closer/farther per metric. Judge the pattern, not one number.
