# Next plan: road to release (PROPOSED)

**Date:** 2026-12-08/09 · **Author:** Game Director agent · **Status:** PROPOSED. The owner approves the order and each milestone. Nothing here is started.
**Agreed order (owner):** packaged build → game shell → Phase 6 progression (SaveGame, equipment, relics + survivors, Diablo-style gear tiers + sets) → Phase 7 boss and story → release prep.
**This plan keeps that order with one proposed exception** (milestone M2, the world 1 vertical slice). The owner decides it (06, decision 1).

---

## 0. Where we really are (short; details in 01)

- **Built and checked:**
  - combat (light/heavy/charged, block, perfect block, dodge, posture, finishers, 4 Astras, hit-stop, blood, trails);
  - one enemy class (raider plus elite tuning), attack tokens;
  - five fixed open-world layouts, with world 1 the focus;
  - branching trails, the hill city and temple with the boss hall;
  - loot core (5 slots, 5 tiers, 13 affixes, 3 legendaries, 2 sets, stash, keep-one on death, echo of the fallen);
  - story Act I route on `Lvl_Mission1`; title, pause, death, boon and moves screens;
  - UE 5.9 port verified.
- **Not built:**
  - any boss;
  - side missions as playable content (sites and markers only);
  - the cave dungeon;
  - relics (boons stand in); survivors beyond 4 trait lines;
  - Breath stamina (decided 2026-11-30);
  - hard lock-on;
  - a packaged build since 28 Nov;
  - a settings menu (not confirmed; verify);
  - audio beyond placeholders (not confirmed).
- **Where the last 10 days went:** about 14 look, texture and VRAM rounds on world 1 and the city, plus the port. **The world looks better; the game has no end.** A player today can walk to a beautiful temple and find an empty room.

---

## 1. The plan in one line

**Make world 1 a complete loop first (enter → trails → side missions → climb → boss → loot → die or win → next visit), ship that as a packaged build the owner can hand to a friend, then widen.**

---

## 2. Milestones

### M0: Packaged build and branch hygiene (NOW)

- **Goal:** a 5.9 packaged `Nagara.exe` that starts from the title, plays world 1 to the temple, and quits. It proves the game exists outside the editor.
- **Scope:**
  - merge decision for `ue59`;
  - `-DisableAdaptiveUnity` builds of both targets;
  - cook and package;
  - smoke test (title → world 1 → fight → death → title);
  - VRAM in the packaged build (it was +500 MB over budget in November, C70).
- **Exit check:**
  - the packaged exe runs 20 min without a crash;
  - world 1 City stage at 30 FPS;
  - VRAM peak noted;
  - OpenChecks C98 item 4 closed.
- **Risks:** third-party plugin cooking (parked MCPAuto and DLSS help); the unity-build name clash (GAME_NOTES); the 7 plugins that `-unattended` leaves unloaded may fail cooking.
- **Size:** 1-2 sessions.
- **Why first:** every later milestone should be judged in a packaged build. Editor-only numbers have misled before (the stale packaged exe, 2026-12-07).

### M1: Game shell gaps (small)

- **Goal:** a stranger can start, configure, play, pause, die, retry and quit without help.
- **Scope:**
  - audit the existing screens against `2026-11-17-game-shell-ux-design.md`;
  - add the missing ones, expected to be settings (graphics preset, resolution, Reduced Motion, key rebind view, volume sliders), a loading screen with tips, and credits (CC-BY credit for the Forest ground rock group is owed, GAME_NOTES);
  - gamepad navigation through every screen.
- **Exit check:**
  - a scripted shell tour (every screen opened and closed by input);
  - an owner play from a cold start without the editor.
- **Risk:** scope creep into a "nice" menu. The look stays the owner's HUD style, no new art.
- **Size:** 2-3 sessions.

### M2: World 1 vertical slice (proposed exception: boss pulled ahead of Phase 6 polish)

- **Goal:** world 1 has a beginning, middle and end.
- **Scope, in this order:**
  1. **Combat prerequisites:** hard target lock; a per-attack data struct on enemies (tell, active, recovery, damage, guard break; enemy doc §4); `FinisherHealthShare` per enemy class.
  2. **Grave-Claw Scuttler, phase 1** (A1, A2, A3, A4, tether, intro, seal doors) on the placeholder model, with a `BossFight` check stage.
  3. **Phase 2 + transition + adds + desperation**, then loot, the back door and the second-wind lamp (05 §12).
  4. **Side missions, minimum set** (04): bounty at the Keep, shrine trial at the stone circle, rescue, cache hunt with clues. The cave stays a sealed door.
  5. **Breath stamina** (decided, not built), because boss tuning depends on dodge cost.
- **Exit check:**
  - the owner plays a cold world 1 visit, 30-45 min, from the title to a boss kill or death, and says whether it is fun;
  - `BossFight` check 5/5;
  - map check world 1 3 seeds;
  - 30 FPS in the hall.
- **Risks:**
  - boss animation quality on a placeholder rig;
  - fun is unknown until played (that is the point of doing it now);
  - temptation to polish looks again: **look work is frozen in M2 except boss-hall readability.**
- **Size:** 8-12 sessions (guess).
- **Why the exception:** progression (Phase 6) has nothing to be tuned against without a hard fight at the end. Loot odds, gear caps and set bonuses are all guesses until a boss tests them. In Hades and Dead Cells the first boss existed long before their meta systems were final.

### M3: Phase 6 progression (agreed, trimmed)

- **Goal:** a reason to come back after a run ends.
- **Scope (trimmed; see §4 cuts):**
  - **SaveGame:** extend `NagaraProfile` with story checkpoint, survivors, unlocked worlds, temple lamps (a version bump);
  - **equipment:** keep what is built; add item bases with makers for the 5 slots (looks via material switch only, no new meshes yet);
  - **relics:** 4 relics (Survey Cord, Call-Reed, Root Lever, Record Stylus), with charges refilled at shrines;
  - **survivors:** the camp with 4 NPCs (Torvan, Maren, Ysa, Haddu PLACEHOLDER), each giving one service;
  - **sets:** the 2 built.
- **Exit check:** a profile with 5 runs behind it plays visibly differently from a fresh one (owner judgement plus a scripted save round trip); unit tests on save versioning.
- **Risk:** the PROPOSED item doc is about 4x what this milestone can carry. Building it all is the most likely way this project misses release.
- **Size:** 8-10 sessions.

### M4: Phase 7 story and second world

- **Goal:** the story frame (Story Mode chapter 1 to its boss) and world 2 to world 1's standard.
- **Scope:**
  - Story Mode chapter 1 (6 approved missions; the Forest Guardian boss built on the Scuttler framework);
  - world 2 places, trails and missions;
  - owner-approved lines only; TTS scratch voice (Backlog item) once lines exist.
- **Exit check:** chapter 1 playable start to finish; world 2 map check; owner play.
- **Risk:** story decisions block building. The owner's open questions (06) are on the critical path.
- **Size:** 12-20 sessions.

### M5: Release prep

- **Goal:** a build that can be given to people.
- **Scope:**
  - Meshy final art for the hero, the boss and the top 10 visible props;
  - audio pass;
  - performance on a second machine;
  - crash reporting to a local log (no backend);
  - credits;
  - a store page if the owner wants one (owner decision: there are no online services, so this is the store's own page only).
- **Exit check:** 3 outside players finish world 1 without help; no crash in 10 hours of play.
- **Size:** 10+ sessions.

---

## 3. What to stop doing now

1. **Stop the world-look rounds** (texture rounds 1-10b) until M2 exits. Remaining look items go to a list (OpenChecks C95-C97). The shot_score lawn metric has been "not met" for 6 rounds. More rounds of the same approach are not converging.
2. **Stop starting new art kits** (BossHall kit is the last one) until the boss has played once. A themed hall with no fight in it is the riskiest kind of work: it may need to change once the fight exists (sight lines, pillar positions, tell readability on the floor).
3. **Stop adding PROPOSED breadth** (new relics, legendaries, abilities) until M3 picks from what exists.

## 4. What to cut (or defer past release)

| Cut | Why | Saves |
|---|---|---|
| Worlds 3-5 at release (keep the layouts in code; ship worlds 1-2) | Each world costs places, trails, missions, look; the five-world rotation needs all five finished to work | the largest cost in the project (guess: 30+ sessions) |
| The cave dungeon level (`Lvl_Cave_Highland`, shuffled rooms) | A second level type, second boss, own camera checks; the hill city already gives world 1 its dungeon climax | 6-10 sessions |
| 9 new abilities (Echo Edge … Seed Satchel) | 4 Astras are enough for world 1-2; abilities need clips | big |
| 5 story legendaries of 8 | They depend on NPCs and spare/kill choices that do not exist | medium |
| 4 crafting materials + camp economy | A second currency layer before the first is tested | medium |
| General status system (beyond Shaken and Marked) | The boss avoids it; items that need it wait | medium |
| Endless mode | Not designed | |

## 5. First 3 concrete next tasks

1. **Packaged 5.9 build and smoke test** (M0).
   - Build both targets with `-DisableAdaptiveUnity`, cook, package, and run title → world 1 → temple → death → title.
   - Record VRAM at the City stage.
   - Close C98 item 4 or log what failed.
2. **Hard target lock + per-attack data + per-enemy finisher share** (M2 step 1).
   - Built and tested on the existing elite in `Lvl_CombatArena`.
   - Extend CombatCheck: lock holds a target moving 9 m/s across the arena; an elite finisher with share 0.15 takes 15%.
   - Small, testable, and it improves every fight, not only the boss.
3. **Boss phase 1 on a stand-in body** (M2 step 2).
   - Use the elite mesh scaled 1.45x before the placeholder model is ready, so the fight is tested before the art.
   - Tether, A1, A2, A3, A4, sealing doors and a `BossFight` check.
   - The owner plays phase 1 and says "fun / not fun" before phase 2 is built.

---

## 6. Critical review

**Assumptions I challenge**
- **"Shell before boss."** The agreed order treats the boss as Phase 7 content. But the boss is the *test* of combat, loot and death rules. Building Phase 6 first means tuning gear against fights that do not exist. The exception in M2 is the most important call in this plan.
- **"Five worlds at release."** The owner approved five layouts (2026-11-27). Fifteen days later, one world is about 70% done and the other four are terrain only. At this pace the five-world release lands far beyond "ASAP" (owner's word, 2026-11-17). Two finished worlds beat five thin ones. Risk of Rain 2 shipped with fewer stages in early access and added more later; the stage count was never the reason it worked.
- **"More texture rounds will close the look gap."** Ten rounds moved the metrics a little and the owner still sees gaps. The real fix is the Meshy and final-art pass (already planned) plus focused set dressing at the 5-6 places players stop at. The whole 1800 x 1200 m map does not need it.
- **The death rule (a different world on death).** It was decided before bosses and side missions existed. It makes both unlearnable: a player never meets the same boss twice in a row. The second-wind lamp (05) is a patch; the owner may want a bigger rethink (06, decision 3).

**Alternatives weighed for the overall plan**

| Plan | Fun soonest | Risk | Solo cost | Verdict |
|---|---|---|---|---|
| A. Agreed order exactly (shell → Phase 6 → boss) | late: no end to play until Phase 7 | progression tuned blind | same total | Safe on paper, risky in practice |
| **B. Slice-first (chosen):** packaged → shell → **world 1 slice incl. boss** → Phase 6 trimmed → story → release | soonest: the owner plays a whole loop in M2 | Phase 6 arrives later | same total, less rework | **Recommended** |
| C. Content-wide: build all 5 worlds' places, then systems | none until very late | the biggest | the highest | Rejected |

**Pre-mortem (it is mid-2027 and the game has not shipped; why?)**

| Failure | Prevention in this plan |
|---|---|
| Endless look polishing | Look freeze in M2; places-first dressing rule |
| Every PROPOSED doc built in full | Cut list (§4), owner signs it |
| Story decisions blocking builds | 06 lists them with a recommendation each; M4 can start with placeholders |
| The 4 GB laptop as the only test machine | A second-machine test in M5; scalability presets |
| Bosses unlearnable, players quit | The death-rule decision (06) |
| The packaged build broken at the end | M0 now, and a packaged build at each milestone exit |

**Unknowns:**
- session sizes are guesses;
- whether settings and audio exist was not verified (no time to read the shell code);
- whether the owner wants a public release or a personal one (it changes M5).
