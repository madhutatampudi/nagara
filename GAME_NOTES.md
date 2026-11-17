# NAGARA: working notes (paths, commands, decisions; read before exploring)

## Hero character (started 2026-11-17)
- Source: Meshy zip `D:\AI\Blender\Meshy\Meshy_AI_The_Eternal_Warrior_20261114_texture_fbx.zip` (a figurine: 2.58M triangles, one fused mesh with a plinth and a sword on the back, closed fists, no rig). Owner wants this model and ITS sword as the hero, replacing the UE Mannequin.
- Working files (not in git): `D:\AI\Blender\Meshy\EternalWarrior_work\` (`source\` original, `stage1a_split.blend` body/sword split, `stage1b_body_low.blend`, `stage1c_low_all.blend` = low body 48.5k tris + low sword 6.2k tris, `bake\` 2K body maps and 1K sword maps: basecolor, normal, roughness, metallic, `preview\` renders).
- Stage 1 (clean and lighten) DONE 2026-11-17. Next: stage 2 rig (own skeleton, deform bones only, cape/skirt bones), stage 3 animations (retarget the project's Mannequin animations with the IK Retargeter, hand-key the Astra casts), stage 4 import and replace the Mannequin, sword to the hand_r socket (also closes OpenChecks C44).
- Known flaws: a diagonal wrong-coloured band on the back where the sword was; the pommel tip is slightly short. Normal maps are Blender (OpenGL): flip green on import in UE.
- Do not run heavy Blender while measuring frame rate on this laptop (it throttles).

## Performance
- Game is capped at 30 FPS (`ANagaraGameMode::FrameRateCap`). Launch switches `-NagaraFrameCap=N` (0 = uncapped) and `-NagaraScreenPct=N`. 67% render scale looked 50-70% faster uncapped but is unproven as a default (C45).
- Full unit test run takes about 65 minutes (not 5-10).
- A fresh quiet machine matters: the RTX 3050 Ti laptop throttles (power cap and thermal) after hours of load.

## Skills
- ai-gamedev-skills pack (19 skills) installed globally 2026-11-17; keep improving them from project lessons (see memory).
