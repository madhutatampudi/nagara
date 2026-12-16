# Resume: souls UI, places, sound, combat flow, rented GPU (Claude, 2026-12-16)

Owner, after playing the UI pass: "much improvement but still feels AI generated; add particles, smoke in the background, dark, like a souls game"; then keep building: sound, more fluid combat, more points of interest ("now we only have a big temple"), brainstorm, use GridShare for textures (Hunyuan3D or another generator) and install UniRig there to rig characters.
- Backup of the uncommitted work before this wave: Nagara/Saved/Backup/pre_souls_20261216.patch. Nothing is committed. Keep Codex out of this folder.
- Server: `python D:/AI/GridShare/gs.py list`; STOP it when idle (24.2 INR/h, balance 334.94 at the start).
- Licence finding: Hunyuan3D 2.x does not cover the EU, UK or South Korea, outputs included (LICENSE section 5c). Do not ship its output without the owner's decision.
## Log
- Owner added (mid-work): Astra VFX must be fully custom and stylized, not free Fab assets, with custom animation, cut-scene cameras and camera shake when an Astra is used. Do after UI and places.
- Server: the 4060 Ti was taken; renting RTX 3060 12 GB (771d6457, 16.5 INR/h) for UniRig.
- 2026-12-16: rented fc5c99b8 (RTX 4070 Ti 12 GB, 35 INR/h, 40 GB disk): ssh -o HostKeyAlias=gridshare-fc5c99b8 -o CheckHostIP=no -p 30005 root@relay.gridshare.in ; setup log /workspace/setup.log. STOP: python gs.py stop fc5c99b8-9d8e-4955-85bb-5493103e6d79
- UniRig installed OK on fc5c99b8. Test running: /workspace/rig.sh, log rig.log, results /workspace/out (skin for our own skeleton, and an auto skeleton).
- Rig test DONE (skin 32 s, auto skeleton 15 s), results in D:/AI/Blender/Meshy/UniRig_test/outputs. Now running /workspace/tiles.sh (SDXL seamless set, log tiles.log, results /workspace/tiles). When ALLDONE: download, then STOP the rental.

## UI souls pass: DONE 2026-12-16 (built, imported, all 9 menus looked at in Saved/Review/souls_2; HUD frame gold still bright)
UI/NagaraGloom (smoke + embers), T_HUD_Smoke*/Veil/Rule/Sigil_* from Tools/UIArt/src/{smoke,souls}_art.py. Tour now shoots every menu.

## Astra VFX plan (custom, no Fab)
Cause of the cheap look: particles are engine cubes/planes with a flat glow, plus tinted Free_Magic. Keep the working CPU pools, gameplay and
numbers; replace what is drawn.
1. Meshes (Tools/Blender/build_astra_fx.py -> /Game/Combat/FX): SM_FX_Spike (faceted vajra crystal), SM_FX_Rock, SM_FX_Crescent (tapered arc, UV along arc),
   SM_FX_Wall (flared shock skirt, polar UV), SM_FX_Ring (flat annulus, polar UV), SM_FX_Bolt (jagged crossed ribbons), SM_FX_Petal (bastion shell plate),
   SM_FX_SerpentHead + SM_FX_SerpentRing (hooded spirit serpent: head + body links), SM_FX_Card (billboard quad).
2. Textures (Tools/UIArt/src/fx_art.py): T_FX_Streak, T_FX_Flame, T_FX_Crack, T_FX_Seal (etched casting circle, same hand as the UI sigils), T_FX_Puff.
3. One material M_FX_Ink (translucent unlit, instanced): dark ink edge, emerald body, pale core; custom data 0 = life, which ERODES the shape instead of fading it.
4. Breaker: blade light gathers, ground splits, crystal spikes erupt along the crack, ink dust. Serpent: spirit serpent lunges and dives.
   Bastion: shell of plates closes like a bud, flares where hit, bursts. Storm: sky darkens, bolts with afterimage, shock wall.
5. Cinematic: Storm = authored camera (low front rise, high look-down, cut behind for the slam), bars, enemies slowed, hero invulnerable, skippable, off with Reduce Motion.
   The three quick Astras keep control: only a push-in, tilt and shake (they are cast every few seconds).
6. nagara.FabVFX then only drives the old look; default off for Astras.
Check: Lvl_CombatArena -NagaraCastClip -UseFixedTimeStep -FPS=30 (stills), -NagaraAstraCheck (damage), then by eye.
- UniRig verified: clean rerun of the hero matches point for point, 0 unweighted, <=4 bones. Looks no better than today's skin (outputs/compare.png): hero NOT changed. No unrigged character is waiting (boss body was rejected; needs a new model). Export FBX without weapon bones and without the glTF "Icosphere" (scripts/clean_fbx.py); transfer with scripts/transfer.py.
- Textures: D:/AI/GridShare/tiles; winners get a 1792 px pass (/workspace/fine.sh, fine.log), then download and STOP the rental. Bronze, iron, earth, ash rejected.
- Places built in World/NagaraWorldPlaces.cpp (Keep, Watchtower, Stone Circle): nagara.GoPlace 1-3, -NagaraShotPlaces. Owed: World tests, MapCheck, MissionCheck.
- OWNER 2026-12-16: when closing GridShare keep almost nothing in their cloud storage (it costs); results and scripts live on this PC. Order: download -> verify sizes -> delete models/venv/pip cache on /workspace -> stop. Rebuild any time with D:/AI/GridShare/setup_unirig.sh (~10 min).
- GridShare DONE: 42 result files checked by md5, /workspace wiped (4 KB left), rental stopped, nothing running. Balance 304.74 INR (session ~30). Pictures: D:/AI/GridShare/tiles (10 winners without _1k; basalt 1792, rest 1536), logs + scripts in server_scripts, pip list in unirig_out.
- Astra art: Tools/UIArt/src/fx_art.py -> Tools/UIArt/FX; Tools/Blender/build_astra_fx.py -> Downloads/Blender/FX (Spike, Spark, Rock, Wall, Front). Next: import + M_FX_Ink, then Breaker in C++.

## Astras: custom VFX DONE 2026-12-16 (built, filmed in arena and forest, Astra check 4/4)
- Base class draws our own meshes (pools Energy/Gold needles, Stone, Ring walls, Crystal, Smoke, Bolt) + SpawnMark decals; materials M_FX_Ink / InkDecal / Obsidian are exposure-proof. Rebuild: delete Content/Combat/FX/M_FX_*.uasset, then astra_fx_import.py (header says how).
- Breaker = force front + obsidian thorns; Serpent = obsidian serpent that dives; Bastion = bud of thorn petals; Storm = lightning, thorn crown, walls; ANagaraAstra_Gather = seal + needles before every cast. nagara.FabVFX default 0.
- Storm cut-scene: 3 shots in ANagaraCharacter::CalcCamera, time 0.42 until the slam, hero untouchable meanwhile (PROPOSED), Dodge skips, off with Reduce Motion or nagara.AstraCine 0. AddCameraKick = directional kick on every Astra.
- Film: -NagaraCastClip -UseFixedTimeStep -FPS=30 -NagaraRecord=name (Saved/Recordings/name).
- Found: first heavy blow froze ~0.8 s (slash arc effect unloaded, loaded again mid-swing): now held in LoadedArcs. Full CombatCheck rerun owed.
NEXT: plan tests -> place photos + MapCheck; sound; combat flow; UI loose ends; CHANGELOG/OpenChecks.

## STOPPED HERE on the owner's request, 2026-12-16 (safe point: last build succeeded, nothing running, no server rented, nothing committed)
Done since the Astras: sound events + hooks, combat flow (LateChain / MoveCancel / DodgeBuffer), heavy-blow freeze, ridge 4 lowered. Details in CHANGELOG, owed checks in C117.
RESUMED the same day. Done: CrowdFinisher check fix, places photographed, World 1 MapCheck and MissionCheck, own textures on the tower and the circle, places proposal.
Moss Cave built, in the game, places check 4/4. Milestone run passed (see CHANGELOG); unit tests 173 of 174 over two runs (LandmarkTrails fails trial seed 38 only). THEN: Waterfall Cave mouth, owner answers on places. NO new landmark or landform (they re-route trails). Always pass -NagaraWorld=1 or the places are not built.
OLD NEXT list (1-4 done): 1) combat check x3 for CrowdFinisher; 2) -NagaraShotPlaces photos, MapCheck, MissionCheck; 3) use D:/AI/GridShare/tiles on the Keep, tower and stones; 4) PROPOSED list of more places for the owner; 5) owner listens to the sounds.
The owner allows renting the GridShare server when it speeds up a job (textures, models, rigging; not Unreal builds).
