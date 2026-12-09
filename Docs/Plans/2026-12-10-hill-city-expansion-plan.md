# Hill city expansion: bigger city, stairs on the climb, 4K street (plan, 2026-12-10)

Owner feedback 2026-12-10: "the city layout is ok but it could be better and big, add more detailed textures; there is just
plain ground and no stairs while walking to the temple."
Owner choices (2026-12-10): **Large city (300+ x 160 m)**, **mix of stairs and paved ramps**, **4K on the street + detail pass**.
Amends the approved design `Docs/Design/2026-12-01-world1-hill-city-temple-design.md` (A1 footprint 200 x 110 m). Everything
not listed here stays as approved: quiet climb, 2-4 enemies on the street, walk-in rule, boss hall, back gate.

## Targets
- Footprint about 320 x 160 m (long axis up the slope), city wall follows it (~900 m, broken sections as today).
- Climb ~55-60 s at 4.5 m/s: ~250 m of street, 4 switchback turns, climbing ~40 m (market -> summit) instead of 26 m.
- Street 4-6 m wide. Steep parts (> 1:6) are stair flights of 6-10 steps (rise 0.18-0.2 m, tread 0.45-0.5 m) with 3-4 m
  landings; gentle parts are paved cobble ramps (<= 1:8). Retaining walls on the downhill side of each leg; balustrade or
  parapet stubs at the turns. No leg is bare ground.
- 55-60 house shells (adds two-storey and terraced row houses), 2 side lanes with dead ends, 2 plazas: a mid-climb plaza
  (well or small shrine, a breather) and the temple forecourt (bigger, framed by colonnade stubs).
- Textures: street, stairs and plazas on 4K cobble / stone-step sets (CC0, Poly Haven: needs a DOWNLOAD, owner OK asked);
  detail normals close up; decals for cracks, moss in joints, puddles, grime at wall bases. House walls stay 2K.
- Budgets: video memory peak <= 2.8 GB (now ~2.2 GB; real cap ~2.9-3.0 GB), 30 FPS on the climb, Layout build time no worse
  than +0.5 s. If VRAM goes over: 4K only on stairs + forecourt, ramps back to 2K (report, owner decides).

## Tasks (one Sonnet helper at a time; owner gate = look at pictures)
1. **Terrain + feasibility.** New city footprint and terraces in `FNagaraLandPlan::City` / `NagaraTerrainCity.cpp` (market,
   4 street levels, mid plaza, forecourt, summit ~+40 m). Keep 140 m spacing to other places and the trail end at the market.
   Run Nagara.World.Plan.* + LandmarkTrails + the 200-seed survey; re-export heights (`nagara.ExportCityHeights`).
   Output: top-down height picture + numbers. **Gate A.**
2. **Kit additions (Blender, poi_city_kit):** street stair flights (6/8/10 steps, 5 m wide, with cheek walls), landing slabs,
   paved ramp segments, retaining wall runs (straight, corner, stepped), parapet/balustrade stubs, plaza well/shrine,
   colonnade stubs, 2 two-storey houses + a row-house piece. `poi_check` (stair rise, headroom, hulls). Renders. **Gate B.**
3. **Layout:** `city_layout_data.py` + `build_poi_city_layout.py`: 4 turns, stairs on steep legs, ramps on gentle, plazas,
   lanes, 55-60 houses, wall + gates + breaches, 4-6 street spawn spots (2-4 used per run), boss adds unchanged.
   `POI_CHECK CITY PASS`; renders market / mid plaza / summit / top. **Gate C.**
4. **Textures:** download (after OK) and pack 4K sets for street/stairs/forecourt; detail normal + decals in the city
   materials (`poi_import.py` city_materials); keep the temple MIs. Shots + VRAM. Folded into gate D.
5. **Import + game:** `poi_city_import.py` -> DA_World1City, `BuildHillCity` placement (the boss hall dressing stays in the
   temple frame), navmesh, map check seeds 1234/7/42 (City walk time, CityHall, CityFight, CityBackDoor, CityWall,
   VideoMem, FPS), shots along the climb. CHANGELOG, OpenChecks, design doc amended. **Gate D (owner plays).**

Order note: starts after the running boss-hall dressing helper finishes (both edit `BuildHillCity`; one editor at a time).
Import rule (2026-12-10): run material/import scripts with UnrealEditor-Cmd `-run=pythonscript ... -AllowCommandletRendering`
(never `run_game.ps1 -Script`, which is -nullrhi and deleted M_POIStone once).
