---
name: nagara-hero-animation
description: >-
  Use when fixing the Eternal Warrior hero animation in Nagara (Unreal Engine 5.8, C++, third-person action roguelite), including hand-keyed polish, hand clipping into the body, stiff retargeted clips, and root motion for attacks.
---

# Nagara Hero Animation

Use when fixing the Eternal Warrior hero animation in Nagara, Unreal Engine 5.8, C++, single-player third-person action roguelite. This covers hand-keyed and handmade-feeling animation, hand clipping into the body, stiff retargeted clips, and root motion for attacks.

## Nagara facts to start from

- Hero is the Eternal Warrior, Meshy model, in `Nagara/Content/Characters/EternalWarrior/`. Assets include `EW_Hero_Body`, `EW_Hero_Body_Skeleton`, `EW_Sword`, `M_EW_Body`, `M_EW_Sword`, `Anims/`, and `Rig/RTG_Mannequin_to_EW`.
- Retargeted clips exist (45 rebuilt after a retargeter fix), but clips were never watched in game lighting, hit reactions `MM_HitReact_*` were not retargeted, block and the 4 Astra casts have no animation, and the owner reports stiff animation and the hand clipping into the body.
- Scripts in `Nagara/Tools/Python/hero_*.py` cover import, material, retarget, and retargeted anims. Read `Game/CLAUDE.md` and `Game/Docs/OpenChecks.md` (check C46) before touching anything.
- Work one approved phase at a time. Research first, report back, and get the user to approve fixes before editing any Nagara file. Never claim a fix works without seeing it in the running game and in a screenshot.

## Diagnose before fixing

- Watch each clip in game lighting, not only in the editor preview. Check idle, walk, run, jump, dodge, block, light attack, heavy attack, finisher, and hit reaction.
- For hand clipping, check the retarget pose first. A mismatched retarget pose (A-pose vs T-pose) is the commonest cause of twisted arms and wrists, per `character-mapping-blender-unreal`.
- Check the IK Rig chains by hand after auto chain creation, especially left and right arms, fingers, pelvis, knees, and feet. Check the Retarget Root is the pelvis.
- Check for unapplied scale, leaf bones, twist bones mapped into chains, and a stale Physics Asset after any skeleton change. Regenerate the Physics Asset after a skeleton change.
- Check root motion per action. Locomotion usually stays in place for control, while committed actions such as attacks, vaults, and climbs use root motion. Decide this per action, not per project, per `game-feel-and-player-movement`.

## Make it handmade, not retargeted-generic

- Start from the retargeted clip as a base pose, then hand-key the fixes in Sequencer or Control Rig. Do not ship a raw retarget as finished.
- Add anticipation, follow-through, and settle to every attack. Enemy wind-ups stay longer than the player wind-up, because the wind-up tells the player to block or dodge, per `combat-feel-and-encounter-design`.
- Fix the wrist, elbow, and shoulder chain for the hand clip. If the hand still intersects the torso at rest, adjust the retarget pose and the arm chain, not only the mesh.
- Tune blend times per transition. Blends that are too long feel mushy, and blends that are too short look poppy. Cancel windows in attack animations decide how responsive combat feels more than animation length does.
- Keep foot planting honest. Check feet for float, sink, and sliding on walk, run, and dodge. Fix it with stride warping, matched playback rates, or IK, and re-check after every retarget change.

## Research first

- Search Epic documentation for IK Rig retargeting and root motion in UE 5.8, plus Unreal forums and Game Anim articles on AAA third-person combat animation, before proposing a fix.
- Verify every UE 5.8 menu path and setting against the installed engine at `D:\UE\UE_5.8` and the project files. Do not write a setting from memory if the editor shows something different.
- Report findings as a short table per clip: clip name, what is wrong, likely cause, proposed fix, and what to watch in the game to verify it.

## Verify in the game

- Run the project checks named in `Game/CLAUDE.md`, including the hero QA check, and record passed, failed, and not verified separately.
- Take a close-up screenshot in game lighting after each fix. A fix is not done until the clip looks right in the running game.
- Add a `CHANGELOG.md` entry stating what was verified and what was not.
