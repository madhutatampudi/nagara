# Boss hall kit - progress (2026-12-08, stopped for the UE 5.9 move)

Placeholder names, stand-in meshes. Theme: Grave-Claw Scuttler (ref D:\AI\Game\Docs\Design\ref\boss_grave_claw_scuttler.jpeg).
Blender side is DONE and engine independent. Unreal side was imported ONCE on 5.8 for the first 14 pieces (to be redone on 5.9).

## Files (all committed unless noted)
- Nagara/Tools/Blender/boss_hall_kit.py (pieces + pivot/mount contract in its docstring), build_boss_hall_kit.py (build, POI_CHECK, FBX export),
  boss_hall_lineup.py (renders)
- Nagara/Tools/Python/poi_boss_import.py (FBX -> /Game/World/City/BossHall/<Name>/<Name>, Nanite, UCX, sockets, role materials),
  boss_flame_material.py (M_BossFlame), boss_fungus_material.py (M_BossFungusGlow + MI_Boss_Cloth; NEVER RUN yet),
  boss_hall_preview_map.py (/Game/World/City/BossHall/Lvl_BossHallPreview + POICam_Boss_* cameras; lacks the new pieces)
- FBX: D:/AI/Game/Downloads/Blender/POI/SM_Boss_*.fbx (git-ignored: rebuild with the builder)
- Renders: Nagara/Saved/Review/poi/boss_hall/ boss_walls, boss_floor, boss_chains, boss_torch_lit, boss_mood (old 14 pieces; mood still shows
  the old altar-less set), boss_throne, boss_props (new pieces), boss_dais (old)

## Pieces (tris = Blender; POI_CHECK = PASS for all 23 in the last build)
| Piece | Tris | Status |
|---|---|---|
| SM_Boss_Torch_Wall_A | 828 | done; no collision; SOCKET_Flame (-0.466,0,0.607) m, SOCKET_Light (-0.581,0,0.788); origin = wall mount point |
| SM_Boss_FlameCard + M_BossFlame | 6 | done (Blender+Unreal 5.8). 3 crossed cards 0.35x0.6, no Nanite/collision. Material: additive unlit flipbook of T_Flame_00000_6x6 (a one-shot burst sheet: frames 6..12 ping-pong, cell cropped), colour x alpha. NOT yet seen in a viewport (shot run stalled: editor window not in front) |
| SM_Boss_Brazier_Tall_A | 2154 | done; 1.4 m; hull 1; SOCKET_Flame z 1.27, SOCKET_Light z 1.80 |
| SM_Boss_Banner_Torn_A/B | 744 / 638 | done; no collision; origin = rod centre, hangs down. Dark cloth MI_Boss_Cloth not yet made |
| SM_Boss_Chain_Hang_A/B | 4556 / 3380 | done; Rust slot (rusted); origin at ceiling attach, hangs down 5.7 / 4.7 m |
| SM_Boss_WallRelief_A/B | 1644 / 1918 | done (B cracked, broken corner) |
| SM_Boss_Column_Fallen_A | 2554 | done; 9 hulls |
| SM_Boss_Rubble_A/B | 1824 / 1612 | done |
| SM_Boss_Dais_Altar_A | 2872 | reworked (empty top, 2.8 m top tier, 4.8 m wide); NOT re-imported (5.8 import is the old altar version) |
| SM_Boss_Grate_BackDoor_A | 3552 | done |
| SM_Boss_Throne | 37902 | done in Blender (heavy: chains, roots, bones; Nanite ok); place origin on dais top z 0.66, ~0.3 m toward +X; SOCKET_Light (-0.3,0,1.9). Not imported |
| SM_Boss_Chain_Anchor | 3390 | Blender done; not imported (no collision) |
| SM_Boss_MaskRelief | 596 | Blender done; 1 hull; not imported |
| SM_Boss_Bones_A/B/C | 5036 / 2490 / 5276 | Blender done; no collision; not imported |
| SM_Boss_Fungus_A/B/C + M_BossFungusGlow | 1260 / 2284 / 980 | Blender done (slot "Fungus" = glow caps, Wood stems; B has SOCKET_Light z 0.7); material script written, never run; not imported |

## What landed in Unreal 5.8 (all new files, under Nagara/Content/World/City/BossHall/, UNTRACKED, do not commit: redo on 5.9)
M_BossFlame; meshes (before the theme update) Banner A/B, Brazier, Chain_Hang A/B, Column_Fallen, Dais (old altar), FlameCard, Grate, Rubble A/B,
Torch_Wall, WallRelief A/B; Lvl_BossHallPreview. FBX SOCKET_* became static mesh sockets (Flame, Light) without extra work (C92 data point).
Import log: all 14 fails=0, Nanite on (off for FlameCard), collision 0 on Torch/Banner/Chain/FlameCard.
No shared asset was modified (MI_City_*, MI_POI_* only loaded).

## Recommended lights (placement pass)
- Torch: point light, 2000 K (use temperature), 6 cd, attenuation 600 cm, source radius 5 cm, no shadow, at SOCKET_Light. Dim and low: the cold accent dominates.
- Brazier: 18-25 cd, 2000 K, attenuation 900-1100 cm, no shadow.
- Fungus: point light colour (0.2,1.0,0.7) (teal-green), 2.5-4 cd, attenuation 250-300 cm, no shadow; on Fungus_B and the Throne socket only (not every cluster).
  The glow material itself is EmissiveScale 2.5.

## Left to do
1. After the 5.9 move: run the commands below. 2. Look at M_BossFlame in a viewport (it compiled with no log errors, but unseen); tune
EmissiveScale/FlipFps. 3. Update boss_hall_preview_map.py with Throne/Bones/Fungus/MaskRelief/Anchor, shoot (poi_shot_editor needs an idle PC and the window
in front). 4. Placement pass in the boss hall (needs the NagaraMapGenerator owner). 5. Possible: lower Throne tris, a second MaskRelief variant.

## Resume commands (PowerShell, editor closed, repo root D:\AI\Game\Nagara)
Blender build + checks + FBX export:
  powershell -ExecutionPolicy Bypass -File Tools/Blender/run_poi.ps1 -Build build_boss_hall_kit.py     (expect POI_BOSS_DONE OK; one piece: env NAGARA_BOSS_ONLY=SM_Boss_Throne)
Renders:  powershell -ExecutionPolicy Bypass -File Tools/Blender/run_poi.ps1 -Build boss_hall_lineup.py
Unreal (5.9 engine path in run_game.ps1 / CLAUDE.md must be updated first). Order matters, one editor session or several:
  1. Tools/run_game.ps1 -Script boss_flame_material.py     (deletes and recreates M_BossFlame: run BEFORE the import; the FlameCard slot is then set by the import)
  2. Tools/run_game.ps1 -Script boss_fungus_material.py
  3. Tools/run_game.ps1 -Script poi_boss_import.py          (all SM_Boss_*; env POI_ONLY=a,b limits)
  4. Tools/run_game.ps1 -Script boss_hall_preview_map.py, then UnrealEditor.exe Nagara.uproject /Game/World/City/BossHall/Lvl_BossHallPreview "-ExecCmds=py D:/AI/Game/Nagara/Tools/Python/poi_shot_editor.py" with env POI_SHOT_FILTER=Boss POI_SHOT_WAIT=60
Notes: UnrealEditor-Cmd startup takes minutes when another build/editor is running; do not run it during someone else's C++ build (it hangs loading DLLs).

## Round 2 (5.9) - 2026-12-10
- Step 0 DONE: editor target V8 built clean, committed.
- Step 1 DONE (5.9): ran boss_flame_material.py, boss_fungus_material.py (fixed: delete_all_material_expressions + explicit ComponentMask g/b/a False; compiles clean), poi_boss_import.py -> `BOSS_IMPORT DONE fails=0`, all 23 SM_Boss_* (incl. Dais rework, Throne, Chain_Anchor, MaskRelief, Bones A-C, Fungus A-C), MI_Boss_Cloth on banners. Nothing outside BossHall changed (git status). NOTE: run script logs go to Saved/Logs/Nagara.log (grep "LogPython: NAGARA:"), not stdout.
  Sizes (cm, X x Y x Z): Throne 512x417x446, Dais 574x554x75, Torch 53x21x90, Brazier 132x132x141, Banner A 26x176x374, Grate 38x313x418, MaskRelief 64x255x333, WallRelief A 80x326x401 / B 163x332x419, Column_Fallen 765x575x166. Sockets: Torch Flame(-46.6,0,60.7) Light(-58.1,0,78.8); Brazier Flame z127 Light z180; Fungus_B Light z70; Throne Light(-30,0,190).
- Step 2 DONE (commit "Place the boss hall kit..."): new `BuildBossHall(CityHallFrame)` in NagaraMapGenerator.cpp (called at end of BuildHillCity), hall-local cm frame, Unreal y = -Blender y. 9 torches (+flame cards), banners above 7 side torches, 6 chain+anchor, dais+throne at x 3655, 2 braziers, relief A/B + mask, grate (no collision), column/rubble/bones/fungus off the +-10 m fight square. 9 lights (5 torch groups 2500/800, 2 brazier 6000/1100, throne+fungus cold 600/350,500/280). Flags: -NagaraNoBossHall, -NagaraHallShots (3 extra shots in map check). Existing warm rims untouched so far. Fungus material recoloured pale cyan.
- Step 3/4: map check seed 1234 running (shots -> Saved/Review/boss_hall_5_9/s1234).
- Seed 1234 map check: 25/25 PASS (City, CityHall, CityFight, CityBackDoor, CityWall PASS), VideoMem peak 2405 MB loop 1 / 2088 loop 2. Shots s1234. FOUND: flame cards invisible. Cause: I re-ran boss_flame_material.py after the import, which deletes+recreates M_BossFlame (breaks FlameCard slot); fixed by reimporting FlameCard (POI_ONLY=SM_Boss_FlameCard). RULE: if boss_flame_material.py is rerun, reimport FlameCard. The "Only transparent materials can read scene depth" warning in that script is an intermediate compile only; saved asset compiles clean. Added 4th hall view (Brazier) and moved Throne/ToDoor view stands off the centre line so the hero does not hide the target. Seed 7 running.
- Seed 7 25/25 (VideoMem peak 2408 / 2093 MB). Lights retuned (torch group 4000/900, brazier 12000/1400, throne 1500/500); seed 42 25/25 with retune (VideoMem peak 2405 / 2148 MB, Perf 30/30/30). Shots Saved/Review/boss_hall_5_9/{s1234,s7,s42}/NagaraMap_City_Hall*.png (Hall, _Throne, _ToDoor, _Wall, _Brazier). Hero always hides the view centre in third person. CHANGELOG + OpenChecks C102 written. Step 4 DONE. Open: look by eye, flame close-up, rims, dais vs sanctum passage.
