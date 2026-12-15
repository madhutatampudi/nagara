# Handoff to Codex: NAGARA swarm, 2026-12-15 (about 22:40)

Claude may stop at its usage limit. This file is enough to continue without it.
Detailed log: `D:/AI/Game_claude/Docs/RESUME-2026-12-15-swarm.md`. Rules: `CLAUDE.md` at the repo root.

## UPDATE at the stop (read first; it overrides anything below)
- Claude hit its usage limit. No Claude helper, build or Unreal run is active.
- First combined build (D:/AI/Game_claude, without sound) FAILED on two errors in NagaraBoss.cpp: locals `Mesh` and `Owner` hid class members. Both renamed in 880dd1c. NOT rebuilt: start there. More errors may follow.
- claude/swarm-polish (D:/AI/Game_wt/models, d5b9f83) is committed and clean: shrine ring, map marks, captive, boss kneel, potion refill, hood and sack script. Its helper was stopped while still tuning the hood and sack. Not reviewed, not merged, never compiled.
- UniRig: the rental was stopped, see `gs.py list`. Its example skeleton ran; skinning was never confirmed, the hero was never tried, and no result files were saved. Assume the install is gone. To retry: `gs.py launch <id>`, run D:/AI/GridShare/setup_unirig.sh, and first install the missing system library libXrender (an import error in setup.log). Hero inputs are ready in D:/AI/Blender/Meshy/UniRig_test/inputs.

## What the owner asked for
- Make the game better: new features and models. Approved: opening boon, combat sound, music.
- Sounds and music from the owner's Fab library, not script-made. Buy nothing.
- Target 60 FPS. Map building may take longer than 5 s: load fully first so play does not stutter.
- Rented GPU (GridShare): stop it whenever no job needs it. One instance at most.
- World 1 only. Story belongs to the owner.

## Where everything is
| What | Folder | Branch | State |
|---|---|---|---|
| Codex's own folder | D:/AI/Game | codex/world1-visual-combat-pass (2f1f262) | Claude changed no tracked files here after that commit |
| Claude lead; the only worktree with plugins, so BUILD HERE | D:/AI/Game_claude | claude/enemy-swing-reach | swing fix, death fix, plus merged Breath, side missions, boss phase 2 and boon. Combined build was RUNNING when this was written: result unknown |
| Everything merged | D:/AI/Game_wt/missions | claude/swarm-integration | same features + sound code |
| Sound code | D:/AI/Game_wt/boss | claude/swarm-sound | written, merged into integration, never compiled |
| Boon | D:/AI/Game_wt/breath | claude/swarm-boon | written, merged, never compiled on its own |
| Leftovers (shrine ring, map icons, captive, boss kneel, potion refill, hood and sack models) | D:/AI/Game_wt/models | claude/swarm-polish | helper was still working: read RESUME-polish.md and `git log` there |

No branch has been pushed. Nothing has been merged into Codex's branch.

## Proven in the running game
- CombatCheck 62/62 (death fix build). Nagara.Combat unit tests 19/19 (swing fix build).
- World 1 MapCheck, seed 7, before the swing fix: 26/29. Seed 42, with the swing fix: 26/29.
- Always failing: Layout time (the owner has now waived the 5 s limit) and Sightlines (28.3% of views past 100 m, limit 20%).
- Death returns to the same world: seen once, in world 2.

## NOT proven
- The swing fix in a real fight. Cause was measured: a lunge put the hand 166 cm ahead with the hero at 71 cm, and the sweep started at the hand. It now starts at the body (`NagaraEnemyRules::SwingSweepStart`). Seed 42 had no enemy swing at all, so it tested nothing.
- Breath, side missions, boss phase 2, boon, sound: never run; possibly do not compile together.

## Next steps, in order
1. In D:/AI/Game_claude: `powershell -File Nagara/Tools/build_and_test.ps1 -Tests Nagara`. Fix compile errors. Then `git merge claude/swarm-integration` (adds sound) and repeat.
2. Import audio: 58 prepared WAVs are in D:/AI/Game/Downloads/Fab/Audio_prepared (made by Nagara/Tools/Audio/prep_fab_audio.py). Set `NAGARA_AUDIO_SRC` to that folder and run Nagara/Tools/Python/import_audio.py through `run_game.ps1 -Script import_audio.py`. Then listen: sounds were picked by file name, nobody has heard them in the game.
   - Missing: HeroHurt, HeroDeath, OutOfBreath, footsteps, UI clicks, forest ambience. Missing sounds are silent, not errors. For ambience use AMB_Nature in Content/SpatialAudioToolsSplinesandMetasoundBlenders/MetaSounds/DemoWaves. Good voice packs in the Fab library (Human Vocalizations, Damage Vocalizations) come only through the Epic launcher.
   - Credits: "100 RPG Fantasy SFX Pack" is Creative Commons Attribution. Add it to the game's credits. Check each pack's licence line on Fab.
3. Checks, one Unreal at a time:
   - CombatCheck (has new Breath rows), then the same with -NagaraBossOnly.
   - Lvl_ForestWorldV2 with -NagaraWorld=1 -NagaraMissionCheck.
   - MapCheck with -NagaraWorld=1 -NagaraSeed=7 and =42, three times each. New rows: BoonOffered, BoonCarried, BoonReset.
   - For swing details add `-ini:Engine:[Core.Log]:LogNagaraEnemy=Verbose` (a quoted -LogCmds gets lost in run_game.ps1).
4. Raider stall: in seed 42 a raider stood within 3 m of the hero for 8 s and never got within its 1.5 m reach. Probably a wall or step. Log distance, height and speed in the NAGARA_STATE line, then fix.
5. 60 FPS: the cap is `NagaraDefaults::FrameCap` (30) and `ANagaraGameMode::FrameRateCap`; the check goal is in World/NagaraPerfGoal.h. Codex's last profile was about 26 ms GPU per frame at 67% of 1080p; 60 FPS needs 16.7 ms, so raise the cap only together with real GPU savings. Raise the 5000 ms limits in NagaraTerrainTests.cpp and the MapCheck Layout row, and keep the loading screen up until streaming and shaders are ready.
6. Merge claude/swarm-polish when it is finished, then build and test again.
7. Add CHANGELOG and OpenChecks entries for each feature with what was and was not verified.

## Watch out
- GPU crash once (device hung, 7 s after the seed 7 map was built). The card has 4 GB; close Steam, Discord, Teams and browsers before checks.
- D:/AI/Game_claude/Nagara/Plugins contains junctions to D:/AI/Game/Nagara/Plugins. Building there also writes plugin build files into Codex's plugin folders. Never delete that worktree recursively: remove the junctions first.
- The boss body model was rejected (looks like a smooth mannequin). The shield and hook blade are good enough to import; the real boss look is the owner's decision (Meshy, paid).
- Don't edit Source/Nagara/Variant_*.

## Rented GPU (22 INR per hour)
- Check: `python D:/AI/GridShare/gs.py list`. Stop: `python D:/AI/GridShare/gs.py stop <id>`. Balance: `gs.py balance`.
- Job: UniRig test on the hero. Notes: D:/AI/Blender/Meshy/UniRig_test/RESUME.md; setup script copy: D:/AI/GridShare/setup_unirig.sh. UniRig is installed and its example skeleton worked; the example skinning step was running. No hero result yet.
- Never put keys or passwords on that machine.

## Questions waiting for the owner
- After finishing world 1: back to camp (Claude's recommendation) or on to world 2, which is mostly bare? Today it goes to world 2.
- The paid Meshy boss model: yes or no?
