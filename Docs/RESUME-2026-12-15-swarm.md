# RESUME HERE: swarm of 2026-12-15

Read this first after a usage-limit stop. Newest log line is at the bottom. Update it after every step.

## How to resume
1. `git worktree list`, then `git log --oneline -5` and `git status --short` in each folder below.
2. `python D:/AI/GridShare/gs.py list` (a rental costs 22 INR/h: stop it with `gs.py stop <id>` if no UniRig job is running).
3. Helpers do not survive a closed session. Their committed and uncommitted work stays in their folders; restart only the unfinished ones, from this table.
4. One Unreal at a time. Codex works in D:/AI/Game: never edit there.

## Parts
| Part | Folder / branch | State |
|---|---|---|
| Lead: raider swing fix, death fix, merge, checks | D:/AI/Game_claude, claude/enemy-swing-reach | in progress |
| Breath (dodge + sprint stamina) | D:/AI/Game_wt/breath, claude/swarm-breath | code done 4711f97, reviewed; NOT compiled. Check `Nagara.Combat.Breath` tests, CombatCheck Breath* rows, HUD look |
| Boss phase 2 + looter adds | D:/AI/Game_wt/boss, claude/swarm-boss efb7a60 | code written, NOT compiled or run. Tests `Nagara.Boss`; -NagaraCombatCheck -NagaraBossOnly; MapCheck BossFight rows; manual: die twice in the hall. Left out: death kneel D1, real animations, potion refill on second wind |
| Side missions (bounty, trial, rescue, cache hunt) | D:/AI/Game_wt/missions, claude/swarm-missions | code written, NOT compiled or run. Lead: add `NagaraMissionCheck` to CheckSwitches in Combat/NagaraCLI.h; tests `Nagara.SideMission`; run Lvl_ForestWorldV2 with -NagaraWorld=1 -NagaraMissionCheck. Gaps: shrine ring is a debug circle (missing in Shipping), captive is a cylinder, sites not matched to the Keep or Stone Circle, no map icons |
| Boss body, raider shield, looter pack models | D:/AI/Game_wt/models, claude/swarm-models b0b9b16; FBX + previews in its Downloads/Blender/Swarm (git-ignored) | made in Blender; NOT imported or seen in Unreal. Import with Nagara/Tools/Python/swarm_import.py (never run) |
| UniRig on rented GPU | instance a1bec6bf, /workspace/UniRig; results D:/AI/Blender/Meshy/UniRig_test | helper running |
| Feature ideas | Docs/Design/2026-12-15-feature-brainstorm-PROPOSED.md | done; OWNER PICKS before anything is built |

## Next steps, in order
1. Build, run CombatCheck and the world 1 fight check; read the `NAGARA_SWING` lines (Verbose LogNagaraEnemy) to see why swings miss; fix in ANagaraEnemy only (not Variant_*); repeat the checks (C106: seeds 7 and 42, three times each).
2. Confirm the death fix in the game (C111).
3. Merge breath, then missions, then boss into the lead branch; build and test after each one.
4. Import the models, look at them in the game.
5. Remove plugin junctions in Game_claude/Nagara/Plugins (junctions only, not their targets) before deleting the worktree.

## Open questions for the owner
- Which brainstorm ideas to build (recommended: opening boon, combat sound, valley states).
- May camps and fog differ between visits? Placeholder script-made sounds or a free pack? May lost gear be won back once?

## Log
- Codex's pass committed as 2f1f262 (not pushed).
- Swing trace instrumentation added to NagaraEnemy.cpp; first build in Game_claude finished with exit code 0 (it was started before the death fix).
- Death now returns to the same world: 127b1dc, not compiled or run.
- Models helper finished (b0b9b16). Boss body 2.25 m, 39.6k tris, Mannequin bones; shield, sack, hood, hook blade. Self-reported weak spots: flat skin, tube-like limbs, crude sack and hood.
- Helper left stray previews in C:/Downloads/Blender/Swarm; its delete was blocked, so the owner decides.
- Second build + CombatCheck with swing logging started; log copies to the job tmp folder, otherwise %TEMP%/nagara_check.log.
- Lead looked at the model previews. Boss body REJECTED for the game: mannequin-like tubes, upright not hunched, visible gaps at the hips, jagged mask; far from the owner's picture. Do not import it as the boss look; keep the script only as a size/rig stand-in. Shield and hook blade are good enough to try in the game; hood and sack need rework. Real boss look = Meshy asset bible file 03 (paid, owner's decision).
- Side missions helper finished; lead review next.
- Side missions reviewed and fixed by the lead on its branch (switch registered, no free reward). CombatCheck with swing logging was running at this point.
- Boss helper finished (efb7a60); lead review next.
- Boss map hook reviewed: second wind returns the boss to its saved seat. Dry-run merges checked; nothing merged yet. First CombatCheck with swing logging still running.
- Build with the death fix: OK. CombatCheck 62/62 (one run). It logged no swings: `-LogCmds="A B"` loses its quotes through run_game.ps1. Use `-ini:Engine:[Core.Log]:LogNagaraEnemy=Verbose` instead.
- World 1 MapCheck started with swing logging (seed 7, -NagaraWorld=1); log copied to Nagara/Saved/mapcheck_swing_7.log when done. It also covers C111.
- MapCheck seed 7: 26/29, same three rows failing as Codex's last run (Layout 5427 ms, Sightlines 28.3%, Perf). Perf was worse (start/middle/goal 30/24/18 fps vs 28/29/30), one run while other jobs may have been using the PC: repeat on a quiet PC.
- C111: hero died in world 2 and came back to world 2 (before the fix it would have changed world). Finishing world 1 still goes on to world 2: owner to decide (plan says back to camp).
- SWING CAUSE FOUND: facing is fine; the sweep began at the hand, which a lunge carries past a close hero. Fixed with SwingSweepStart + test Nagara.Combat.EnemySwingSweep. Build, test and MapCheck seeds 7 and 42 started; logs go to Nagara/Saved/mapcheck_fix_<seed>.log. Remaining C106 repeats after the merges.

### Owner decisions, 2026-12-15 (evening)
- BUILD NOW: opening boon (idea 1) and combat sound (idea 2). Also do the helpers' leftover next steps.
- Music too. Use sounds and music from the Fab library, NOT script-made ones. (Free or already owned only; nothing bought without asking.)
- Target is 60 FPS (was 30).
- Map build time may exceed 5 s: load fully up front so play does not drop frames.
- GridShare: stop the rental whenever no task needs it; start it only for a task.
- Still unanswered: what happens after finishing world 1 (camp or world 2).

### Round 2 (helpers, all branched from claude/swarm-integration = lead branch + Breath + missions + boss; NOT compiled together yet)
| Part | Folder / branch |
|---|---|
| Integration (lead builds and tests this next) | D:/AI/Game_wt/missions, claude/swarm-integration 4d77079 |
| Opening boon | D:/AI/Game_wt/breath, claude/swarm-boon |
| Combat sound + music code (sound files come from Fab, lead fetches) | D:/AI/Game_wt/boss, claude/swarm-sound |
| Leftovers: shrine ring, captive, map icons, mission sites, boss kneel, potion refill, hood + sack models | D:/AI/Game_wt/models, claude/swarm-polish |
| 60 FPS + full loading | lead, after integration is tested |

- Swing fix build OK, Nagara.Combat tests 19/19; MapCheck seeds 7 and 42 running.
- No combat or music packs exist on this PC. Only useful local audio: 3 loops in Content/SpatialAudioToolsSplinesandMetasoundBlenders/MetaSounds/DemoWaves.
- MapCheck seed 7 with the swing fix: GPU CRASH (DXGI_ERROR_DEVICE_HUNG, nvlddmkm 153) 7 s after the map was built, before any fight. Card has 4 GB and many desktop apps were using it. Repeat on a quiet PC; if it repeats, investigate.
- AUDIO: the owner's Fab library (fab.com/library, Chrome is signed in) already holds 138 audio packs. Picked: Free Realistic Sword Sound Effects Pack; METALLIC 50 Impact; General Whoosh SFX; Damage Vocalizations (Male); Human Vocalizations; Deadly Creatures Pack 1 (boss); Battle Drum Loops; Free Action RPG Music Pack (4 combat + 6 exploration); Ambient Music Forest Vol. 1; Free City & Nature Sounds; Free Modular Magic SFX. Save to D:/AI/Game/Downloads/Fab/Audio/<pack>/.
- Codex handoff written: Docs/HANDOFF-CODEX-2026-12-15.md (copy at D:/AI/Game/HANDOFF-CODEX-2026-12-15.md). Audio prepared: 58 files. Sound code merged into claude/swarm-integration.
- STOPPED at the usage limit. Current state: the UPDATE section at the top of Docs/HANDOFF-CODEX-2026-12-15.md. Next: rebuild after 880dd1c.
