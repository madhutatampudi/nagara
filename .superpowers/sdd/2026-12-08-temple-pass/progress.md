# Temple pass, 2026-12-08 (stopped for the UE 5.9 move)

Commits (branch hill-city, not pushed): 1df323a (.gitignore), a9a4b23 (temple MIs), 1967b5a (back door command + check stages), plus the docs commit that holds this file.
Uncommitted state from this work: none. (Other people's uncommitted files exist: DefaultGame.ini, Lvl_ForestWorld/Lvl_Mission1 umaps, graphify-out, and the boss-hall work: Content/World/City/BossHall, Tools/Python/boss_*, poi_boss_import.py.)

## Task status
- 0 Git hygiene: DONE (1df323a). Referencer scan (asset registry, soft+hard): BloodDecals 0 users, DRKR_PXLS_Overlays 0 users. All three folders (+ DRKR __External* folders) ignored; Megaplant_Library never to be committed.
- 1 Data / cause: DONE. See findings.
- 2 Temple materials: DONE (a9a4b23), look only partly better (see below).
- 3 Hall structure and light: NOT STARTED by owner decision (hall dressing goes to a separate pass with new assets).
- 4 Back door: DONE (1967b5a). `nagara.OpenBackDoor` (PLACEHOLDER, NagaraTempleDoor.cpp) and map-check stage `CityBackDoor`.
- 5 Climb fight: DONE (1967b5a). Map-check stage `CityFight` (NagaraMapGenerator.cpp case 20, steps 40-42; `CityBackDoor` is step 50; members `CheckFight`, `CheckContactAt` in the header).

## Files touched
Tools/Python/poi_import.py; Content/World/City/Materials/MI_Temple_Stone, MI_Temple_StoneTrim (new) and re-saved MI_City_*, MI_POI_*, M_POI*; Content/World/POI/SM_POI_GrandTemple (slots re-pointed); Source/Nagara/World/NagaraMapGenerator.cpp/.h, NagaraTempleDoor.cpp; .gitignore; CHANGELOG.md, GAME_NOTES.md, Docs/OpenChecks.md (C94 items 4,5,7).

## Check results (world 1, UE 5.8)
- Build clean. Nagara.World.Plan 12/12.
- Map check: seed 1234 24/25, seed 7 24/25, seed 42 24/25. Failures: Layout (5.7 s / 5.0 s vs 5 s limit, known C94 item 2) on 1234 and 7; VideoMem on 42 ("over budget 260 MB" although the peak was only 2335 MB: GPU budget swings with other apps).
- VideoMem peaks 2377 / 2325 / 2335 MB (loop 1); loop 2 2150 / 2129 / 2173. Before: 2388-2393.
- City walk 31.7 s, average 34.3 ms capped (1234).
- CityFight 3/3: closest approach 0.7 m, hero took 24 / 21 / 12, enemies took 79 / 152 / 82, 1 of 2 killed after 12.8 / 22.8 / 12.9 s. CityBackDoor 3/3.
- Not run: world 2 (no shared MI value changed; the re-saved MI/master assets are script regenerations with the same values).

## Findings
- Temple used shared MI_POI_Stone / MI_POI_StoneTrim / MI_POI_Gold / MI_POI_Door (all POIs). Now Stone -> MI_Temple_Stone (mossy_stone_wall, TileSize 420, Brightness 0.85, PieceVar 0.9, MacroScale1 0.00016, BaseMoss 0.9, MossJoint 1.1, LichenAmount 0), StoneTrim -> MI_Temple_StoneTrim (dark_rock_02, TileSize 360, Brightness 0.8, LichenAmount 0). Defined in `city_materials()` in poi_import.py.
- White speckle cause: the `lichen_rock` texture (white lichen) under MI_POI_Stone; after the swap, the master's sparse-lichen term on up faces (grey-green 0.34) read as white patches under the hall fill, now off.
- Floor and walls are the same slot as far as observed (the floor changed with MI_Temple_Stone; not proven which slot it is). To give the floor its own look, split it in `build_poi_temple.py` (a new slot) and reimport: needs a Blender run.
- Look after (shots in Saved/Review/city_tex/after11, before in after10): walls read as stone blocks but are still dark and small-stoned; floor is dark flagstone with pale stones, still high contrast; stair much mossier and lighter (closer to Screenshot_1), pale blocks a bit bright. Not at the entrence.png level: no large ashlar blocks.
- Hall placement facts: temple model origin = city frame (118 m, 0 m, yaw 0), Z = 30.75 m above the market (city_layout_data.py TEMPLE, TEMPLE_Z), model z = 0 is the hall floor, entrance faces -X. Hall interior in model metres: x 9..39, y -15..15 (HALL = x 7..41, y +-17, walls 2 m thick), HALL_C = (24, 0), ceiling 12.6 m, pillar ring x 10.1..37.9, y +-13.9 (pillars 12 m, width 1.1), great door at the front wall x 7 (half width 2.5, height 7), back door opening in the back wall x 41 at y = 12.75 (half width 2, height 6), side wing openings in the y walls. World: `CityHallCentre` = (113400, -16258.8, 4330.1) cm, the mean of the boss_add points on the arena floor, so hall floor Z is about 4330 cm (identical on seeds 1234/7/42). World placement is `Piece.Local * CityWorld` in `BuildHillCity` (Local from the DA_World1City layout asset; `CityWorld = NagaraTerrain::CityLocalFrame(T) * origin`). Existing lights in the hall are all in `BuildHillCity` (NagaraMapGenerator.cpp): cool fill `AddLight(CityHallCentre + (0,0,500), 70000, ...)` at about line 6435; two warm door-side rims (line ~6456, 5200 lum) and two warm side rims (line ~6457, 8000 lum, RimOut = clamp(0.8 * HallHalf, 300, 950)) at hall-centre +- Side. Use Terrain->GroundZAt on the stair, never CityStreet.Z.

## Next steps on UE 5.9
1. Rebuild (editor closed), re-run `$env:POI_SKIP_MESHES='1'; powershell -ExecutionPolicy Bypass -File Tools/run_game.ps1 -Script poi_import.py` only if MI assets need regenerating (they are committed), then the map check world 1 seeds 1234/7/42; read `%TEMP%\nagara_check.log` (run_game.ps1 output is lost when piped to tail).
2. Task 2 polish (optional): larger ashlar (TileSize 600+ or a different set such as old_sandstone_02 / cobblestone_floor_07 in Downloads/PolyHaven/HillCity_2k: import adds 3 textures, about +16 MB), lower floor contrast, give the floor its own slot in build_poi_temple.py. Look at Hall / TempleDoor / TargetTemple shots again.
3. Task 3: owned by the boss-hall dressing pass with new assets. Do not add lights or kit pieces here.
4. Task 4/5: nothing left except wiring the real boss trigger to `ANagaraTempleDoor::Open()`; keep `nagara.OpenBackDoor` until then.
5. Update C94 in Docs/OpenChecks.md after the 5.9 build if numbers change.
