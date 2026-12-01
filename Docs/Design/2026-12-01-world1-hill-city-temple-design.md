# World 1: the abandoned hill city and the great temple (design)

**Date:** 2026-12-01 · **Status:** APPROVED by the owner 2026-12-01 (builder check done). Names are PLACEHOLDER.
**Replaces:** the Grand Temple part of `2026-11-29-world1-dungeon-places-design.md` (place 5). The other places in that doc (Keep, caves, watchtower) are unchanged.
**Owner's words (gate A, 2026-12-01):** "add more details to the temple and make it more big and have back entrance and have some extensions and small buildings ... I want multiple buildings and more massive"; "like a big city and settlement ... temple should be on top of the mountain and there should be market down the hill; the market should be broken down, rusted and moss spreading on them"; "there are no vendors, it should be empty"; "it should feel abandoned and there should be no one near the temple, and inside there should be a big boss fight"; "30 sec walk at normal walking speed"; approach B.

## 1. Intent

At the far east of world 1, on the highest ridge, stands a dead hill city. You enter through a broken market at the foot of the hill, climb a winding street through empty houses, and reach the great temple on the summit. Nobody is there, not even enemies near the top, so the climb is quiet and strange, broken only by a couple of enemies on the way up. Inside the temple waits the big boss fight, with a few enemies joining it. After the boss, a back entrance lets you out the far side.

The point is the contrast: a long, eerie, empty climb with the temple always in view, then the fight.

## 2. Goals

- A compact ruined hill city that reads as one place: market at the bottom, houses up the slope, temple on top.
- The **market** is broken: collapsed stalls and awnings, rusted metal (scales, pots, carts, hooks, chains), torn cloth, moss over everything.
- The **temple** is bigger and more detailed than today's, with:
  - a front entrance (the existing stair, porch and doorway, scaled up);
  - a main hall big enough to be a boss arena (section 6);
  - a back entrance out of the hall;
  - extensions (side wings or porches) and small shrines around it on the summit.
- About a **30 s walk** at the normal run speed (4.5 m/s) from the market's edge to the temple doors: about **135 m of street**, about **100 m in a straight line**, climbing about **25-30 m**.
- The temple is seen from far across world 1's east, and from every part of the climb.
- It runs on the 4 GB laptop at the 30 FPS cap.

## 3. Non-goals (this design)

- **The boss itself.** No boss exists in the game yet. The boss (who or what it is, its moves, health bar and loot) is a separate design that comes after this one. This design only builds the arena it will fight in and a placeholder trigger point.
- No vendors, no people, no shops, no dialogue in the city.
- No enterable house interiors (section 5 says what you can enter).
- No new enemy types: the climb and the fight's helpers use the existing raider and elite.
- Worlds 2-5 are untouched.

## 4. Anti-goals (a failure even if it works)

- **Copy-paste look.** The owner has said the world reads as copy-pasted and AI-made. Repeated kit pieces must not read as repeats: vary rotation, damage, height, moss and which pieces are broken; no two neighbouring houses the same.
- **A busy or lively feel.** No camps, banners or lit braziers in the city; only a couple of enemies on the whole climb.
- **Blocky shapes.** Walls and houses are built from stacked, chipped blocks and real profiles, not single boxes (the kit rule from the places plan).
- **Real deities.** The temple stays empty of any deity (the sanctum pedestal stays empty).
- **A slideshow.** If the city drops world 1 below 30 FPS or over its video memory, it is not done.

## 5. Layout (proposed; the builder refines it on the real ground)

```
                [back entrance]
            .-----------------------.
  shrine    |  TEMPLE (summit)      |    shrine
            |  sanctum              |
            |  BOSS HALL (arena)    |
            |  porch, front doors   |
            '----------+------------'
                 temple terrace + stair           ~ +25-30 m
                       |
          houses   switchback street   houses
                       |
          houses  ---- small square ---- houses   ~ +12 m
                       |
        MARKET (broken stalls, carts, awnings)   ~ 0 m  <- trail arrives here
```

- **Where:** the temple keeps the spot in the places design: ridge 3's crest at map fraction (0.72, -0.16), facing south. The city fills the south slope below it, and the trail arrives at the market.
- **Street:** one main street that switchbacks up the slope (2-3 turns), with steps and ramps, 4-6 m wide so the camera and a fight fit. One or two short dead-end side lanes so it is not a corridor.
- **Market:** an open, roughly level square at the bottom, about 30-40 m across: rows of broken stalls, a fallen awning or two, carts, a dry well or fountain.
- **Houses:** about 20-30 house shells lining the street in 3-4 sizes, one or two storeys. **Walk-in rule (my call):** you can step into open doorways and broken corners (shallow, 2-4 m), but there are no full interiors; most doors are blocked by rubble. Reason: rooms the player can't use cost memory and build time.
- **City wall (owner, 2026-12-01: "a big wall, broken, torn and worn down, around the whole POI"):** a massive ruined wall rings the whole city, market to summit, following the footprint's edge up and down the slope (about 500 m long; **owner-approved change 2026-12-01: about 600 m**, the footprint is now 200 m long). My calls:
  - about **8-12 m tall** where it still stands, with towers or bastions at the corners and turns; long stretches are worn down to stumps, cracked, leaning or fallen outward in rubble slopes; moss and vines heavy;
  - a ruined **main gate** at the bottom where the trail arrives, opening straight into the market;
  - a **back gate** on the summit's far side, where the path from the temple's back entrance leaves the city;
  - **3-5 breaches** where the wall has collapsed and you can climb in over the rubble, so it is not one forced door; elsewhere the wall blocks (collision), and its top cannot be walked;
  - from outside the city, the broken wall line with the temple rising behind it is the view you approach.
- **Summit:** a walled terrace around the temple with 2-4 small shrines and the temple's extensions. The back entrance opens onto the far side of the summit, with a path down.

## 6. The temple

- Built from the existing temple model and kit (`build_poi_temple.py`, `poi_kit.py`): same Nagara style, weathering, moss and vines.
- **Bigger:** today it is about 32 m tall. Target about 40-45 m to the tower top (my call; the owner said "bigger, massive"), so it dominates the hill.
- **More detail:** more carved bands, more small towers in the shikhara cascade, more pillars, statue niches (no deities), cracked and fallen pieces.
- **Boss hall (arena):** the pillared hall grows into an open arena: a clear floor about 25 x 25 m (my call, to fit the hero's dodge and a large boss) with pillars around the edge, not in the middle, and 8 m or more of headroom. The sanctum sits behind it.
- **Back entrance:** a doorway at the back of the hall, closed until the boss falls (placeholder trigger; the boss design wires it), opening onto the summit's far side.
- **Extensions:** side porches or wings on the hall, plus the 2-4 small shrines on the terrace.
- **Split:** the temple is no longer one 583k-triangle model. The main body is one unique model; the extensions, shrines and repeated details (pillars, statue niches, small towers) are separate kit pieces the game can draw cheaply.

## 7. Approaches (owner picked B)

- **A. One giant model.** Everything in one Blender model. Easy to place, but nothing can be reused, video memory goes up a lot (already over budget, C70), and every change rebuilds the whole thing. Rejected.
- **B. A hand-made layout from a kit (CHOSEN).** Build a kit of ruined city pieces in Blender, lay the city out by hand once on the hill, export the layout, and have the game place the pieces in world 1. Repeats draw cheaply; it is the same every run (a fixed landmark); the kit serves the Keep and other ruins later.
- **C. A town the game builds each run.** Same kit, arranged by code differently each run. More variety but much more work, and the most likely to look copy-pasted. Rejected.

## 8. How it is built (decided and my calls)

**Kit (Blender, `poi_kit.py` extended):**
- House shells in 3-4 sizes (whole, half-fallen, roofless), doorways, stairs and ramps, terrace and retaining walls, street paving and rubble.
- Market: stall frames (whole, collapsed), awnings (torn cloth), carts (whole, broken), hanging scales, pots and jars, hooks and chains, a dry fountain or well.
- Temple extensions, small shrines, statue niches, pillars.
- City wall: straight, corner and slope-stepped sections (whole, worn to a stump, cracked, leaning, collapsed with a rubble slope), towers/bastions (whole, broken), the main gate and the back gate (ruined).
- Every piece passes the existing `poi_check.py` rules (stair rise, headroom, door clear, collision hulls, slot names, pivot at ground level).

**Materials:** the existing role materials (Stone, Rock, Gold, Wood, Cloth, Ivy), plus a new **Rust** role for the market's metal (my call: rusted iron with moss; replaces the clean Iron look in the city). At most 6 slots per mesh. Moss heavy on everything in the market.

**Layout file:** the city is laid out in Blender by hand. Each placed piece is written to a layout file (piece name, position, rotation, scale) relative to the city's origin. The game reads that file.

**In the game (C++, world 1 only):**
- The city is a world 1 landmark (as planned for the other places): the ground is shaped to fit it (terraces for the market, the street's levels and the summit), it is a trail end, and nothing else is placed on its footprint.
- The placement code spawns the temple model plus the kit pieces from the layout file, using instanced meshes for repeats.
- **Enemies (owner, 2026-12-01: "a couple of enemies on the way to the boss fight, inside the boss fight"):** the random camps and encounters never spawn inside the city's footprint (overrides the places design's "temple gets a raider group by chance"). Instead the city has its own fixed spawn spots along the street: **2-4 enemies on the whole climb** (my call: in ones and twos, at street turns, existing raider/elite; which spots are used changes per run). **Enemies inside the boss fight** (adds that join it) belong to the boss design; this design leaves 3-4 marked spawn points around the hall's edge for it.
- Navmesh covers the street, market, summit and boss hall.

**Lighting and mood:** quiet, faded, a little mist on the summit; no fire, no banners. The temple's interior lighting is set for the fight (readable floor).

## 9. Constraints

- **Performance:** 4 GB laptop, 30 FPS cap; world 1 video memory is already near or over budget (C70, C85). Repeats must be instanced; textures are the shared role sets (no new 4K sets except Rust). The FPS and video-memory stages of the world 1 map check are the judges.
- **Build time:** world 1's layout build time is already over its 5000 ms limit (C85). The city must not add more than about 300 ms (my call); the layout file is read once, not computed.
- **Owner gates:** the owner approves each step's renders before the next (standing rule).
- **Placeholder names:** every name in the city is a placeholder, not lore.

## 10. Order and gates

1. Kit pieces for the market, houses and city wall; Blender renders. **Gate 1.**
2. The bigger temple with the boss hall, back entrance, extensions and shrines; renders. **Gate 2.**
3. The city laid out on a copy of the real hill shape in Blender; renders from the market, mid-climb and the summit, and a top view. **Gate 3.**
4. Unreal import, materials (with Rust), and a preview map walk. **Gate 4.**
5. World 1 placement: ground, layout loading, trail end, navmesh; in-game walk and checks (section 11). **Gate 5** (the owner plays it).
6. Then the boss design (separate).

## 11. How we know it's done

- Owner OK at each gate.
- `poi_check.py` passes for every piece and the temple (stairs, headroom, doors, collision).
- World 1 map check passes, with FPS at 30 and video memory within budget, layout build time not worse than about +300 ms.
- A scripted walk from the market to the temple doors takes 25-35 s at the run speed, with no stuck spots, and reaches the boss hall's floor.
- Navmesh reaches the market, a mid-street point, the summit and the boss hall.
- Only the city's own 2-4 climb enemies spawn inside its footprint, and no random camps (checked over several seeds).
- The wall blocks except at the two gates and the breaches (scripted walk along it).
- Screenshots looked at: the wall and main gate on approach, market, mid-climb, summit, inside the hall, the city from 300 m.

## 12. Builder rules (my calls, after the builder check)

- **Ground is fixed per world:** world 1 always uses terrain seed 1 (`NAGARA_RUN world 1 of 5 ... terrain seed 1`); only the trails change per run. So the hill is the same every run, and Gate 3 lays the city on an export of world 1's real heights.
- **Re-shaping the ridge is allowed:** the city's footprint is an oriented rectangle (about 150 x 110 m, long axis up the slope), not a circle. **Owner-approved change 2026-12-01 (option A1):** the footprint is about **200 x 110 m** (market to temple centre 142 m, 58 m behind it); the market moved 17 m down the axis. Reason: the grand temple (22 m front stair, 87 m terrace with back steps) did not fit the 68 m summit shelf of the 160 m footprint. Ground: market level 33 m, a 40 m hillside the switchback street climbs, a +18.75 m forecourt at the temple stair's toe, a 22 m ramp under the stair, the summit +26 m from 104 m on. Inside it, and in a blend band around it, the ground is re-shaped into terraces (market, 2-3 street levels, summit). If the natural rise is under 25 m, the summit is raised. The spot may move up to 40 m (the places design's rule) and keeps the 140 m spacing; the trail ends at the market edge. The rest of world 1 and worlds 2-5 are unchanged.
- **Budgets (hard caps, checked by the world 1 map check):**
  - video memory: the city adds at most **150 MB** at its peak (measured against today's world 1 run on the same machine);
  - the temple's main body: at most **800k triangles** (Nanite); each kit piece at most **60k**;
  - instances: at most **3,000** kit instances for the whole city;
  - the Rust texture set is **2K**, not 4K; no other new textures;
  - layout build time: at most **+300 ms**.
- **Boss hall support:** the hall is part of world 1 (not a separate level). The back entrance is a small door actor (closed: blocking; open: walkable) with an `Open()` call, so the boss design can open it later; until then it stays closed. Whether the front doors seal during the fight, and whether the player may leave mid-fight, belong to the boss design.
- **Rust material:** built like the existing role materials (world-projected, moss on upward faces and from the `POI_Mask` vertex colour), from the existing metal/iron set tinted rust-brown with orange streaks.

## 13. Left to the builder

- Exact house count, street turns and lane positions, as long as the walk time and the walk-in rule hold.
- How the ground is shaped to fit (terraces vs blending), as long as worlds 2-5 and the rest of world 1 are unchanged.
- The layout file format.
- Exact sizes of kit pieces.
