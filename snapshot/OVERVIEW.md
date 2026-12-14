# NAGARA: The Forgotten Yuga (working title): overview

_Snapshot of branch `ue59` (latest build). Refreshed after each round of changes. Names of places, enemies and items
in the build are PLACEHOLDER unless the story bible marks them APPROVED CANON._

## What it is

A single-player, offline, third-person action roguelite set in an original world inspired by Indian mythology
(no real deities as characters or enemies, no retold epics). Unreal Engine 5.9, C++. PC (Windows) first; Android
and iOS later. Sword combat with combos, blocking, perfect blocks and dodges, plus mythic abilities called Astras.

Current production focus (owner decision 2026-12-09): **world 1 only**, built as a vertical slice (milestones
M0 -> M1 -> M2). Worlds 2-5 exist as layouts but are not being dressed.

## Core loop (as built today)

1. Title screen -> choose a world (world 1 is the focus).
2. The open world is generated from a fixed per-world layout and trail seed (the same map every visit; the run
   seed only changes loot).
3. Explore the trails, side sites (skeleton shrine, camps, hill city), fight raider groups, pick up loot and gear.
4. Reach the level goal -> next, harder level of the same loop, keeping health and run power-ups.
5. Death -> death screen -> a new loop starts (run rewards lost; what is kept between runs is still being settled).
6. Boss: a temple hall boss (Grave-Claw Scuttler, PLACEHOLDER name), phase 1 built.

The brief's full loop (persistent sanctuary base between runs, permanent upgrades) is planned, not built yet.

## Controls (from the in-game Moves & Controls screen, `UI/NagaraMovesScreen.cpp`)

| Action | Keyboard & mouse | Gamepad |
|---|---|---|
| Move / camera | WASD / mouse | Left stick / right stick |
| Sprint | Left Shift | Click left stick |
| Light attack | Left click | X |
| Heavy / charged break (hold) | Right click or F | Y (hold) |
| Block / perfect block | Q or middle mouse | LB |
| Dodge | Space | B |
| Cast / switch Astra | E / keys 1-4 | RB / D-pad |
| Interact / talk | R | Y near prompt |
| Quick item: next / use | Q / G (see note) | D-pad right / up |
| Full map | Tab | (from pause menu) |
| Gear screen | I | (from pause menu) |
| Moves screen | H | (from pause menu) |
| Pause | Esc | Menu |

Note for review: the moves screen lists Q as Block, while the controller code comments say Q cycles quick items.
One of the two is stale; worth checking in the game.

## Current features (built and checked in the running game; see CHANGELOG for each verification)

- **Combat:** light string (x4), heavy string, charged break, rising finisher; block and perfect block (gold-flash
  tells), red unblockable tells, posture, executions; dodge with i-frames; hard target lock; hit timing, hit
  reactions, per-weight impact; four Astras (Vajra Breaker, Serpent's Reach, Divine Bastion, Vajra Storm:
  PLACEHOLDER names) with blade trails.
- **Enemies:** armed raiders (blade and sword swings), an enemy coordinator that limits how many attack at once,
  elites with finishers; boss phase 1 with a boss health bar.
- **World:** procedural open world (`Lvl_ForestWorldV2`): carved valleys, ridges ("spines") and saddles, natural
  relief, river, branching trails, side sites, hill city with a temple hall, skeleton shrine; fog and ground mist;
  streaming and prop culling for a 4 GB GPU. Five world layouts exist; world 1 is the slice.
- **Loot:** relics, gear with tiers and sets, quick-slot items.
- **UI:** title, world choice, HUD with minimap, full map, pause, gear, moves, settings, death screen, loading screen.
- **Hero:** Meshy-made hero on a custom skeleton with retargeted animation, foot lock, cast poses.
- **Packaged build:** Windows Development package runs (`Build/Windows/Nagara.exe`, see PERFORMANCE.md).
- **Playtest logging (new in this snapshot):** local log of deaths, quits and stuck spots (see PLAYTEST.md).

## Known gaps

- No human playtest yet (owed: OpenChecks C100, 20-minute hand play of the packaged build).
- Art is a mix of placeholder kits and stand-ins (Meshy final art comes later).
- Audio is minimal.
- Pillars not written yet (PILLARS.md, Duet drafts, owner approves).
