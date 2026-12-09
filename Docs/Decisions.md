# NAGARA — Decision Log

Decisions made by the user that change or extend the original brief (`NAGARA_Claude_Code_Project_Brief.md`). The brief itself is left unedited, and **this log takes precedence where they differ.**

| Date | Decision | Replaces / affects | Notes |
|---|---|---|---|
| 2026-11-12 | **PC (Windows) first, mobile port later** | Brief §3 platform "Android and iOS", §13 targets, Phase 8 | The mobile port becomes a later phase after the PC game works. Android and iOS are still final targets. |
| 2026-11-12 | **PC rendering: Lumen + Nanite, port-aware** | Hardware targeting changed from Mobile/Scalable to **Desktop/Maximum** | Nanite meshes keep auto-generated fallback meshes for mobile. Lighting is set up separately for mobile at port time. Scalability presets must reach 60 FPS on a mid-range PC. |
| 2026-11-12 | Primary input: keyboard, mouse and gamepad | Brief §6.4 (touch layout) | The touch-control code stays in place for the port (`bForceTouchControls` to test on PC). |
| 2026-11-12 | Art direction: black, gold and emerald dark mythic fantasy (proposed) | Brief §17 open decision 5 | See `ArtDirection.md`. |
| 2026-11-12 | Phase gates are assessed on PC; phone profiling moves to the mobile port phase | Brief §15 Phase 2 and Phase 8 gates | Follows from PC-first. |
| 2026-11-22 | **Story Mode is built on the handcrafted route `Lvl_ForgottenForest`** (owner's choice; the open world `Lvl_ForestWorldV2` stays the Open World mode) | Story Mode map; menu entry is greyed COMING SOON until built | Story Mode chapter 1 uses the proposed 5 missions (Waking in the ruins, The camp, The sunken shrine, The Forest Guardian as a placeholder boss, Back at camp) and the proposed NPCs (Maren, Torvan, Ysa, Old Haddu, the hooded stranger), approved as working placeholders on 2026-11-22. The camp-as-refuge question and checkpoint banking stay OPEN. Story Mode hub: **a camp at the forest's edge** where the NPCs gather and missions start (owner's choice, 2026-11-22; option 1 of 3). Story Mode opens with **Awakening in the forest** (owner's choice, 2026-11-22): the hero wakes in the ruined forest with no memories and one clear goal. Names and the exact first objective are PLACEHOLDER until approved. Hub, NPCs, loot and character customisation are not yet decided. Placeholder NPC models until the owner has better ones. |
| 2026-12-01 | **Where enemies come from: people and a forest in conflict** (owner chose option C of three: "c") | Story Bible §2A.6 (new), enemy roster origins (were OPEN), `Docs/Design/2026-11-13-enemy-roster-design.md` "Not decided" | Hostile things in the forest are (1) **human factions** with their own motives, who also fight each other, and (2) **guardians the forest grew to protect itself**, which can no longer tell friend from foe. Rejected: A (the dead of earlier loops returning) and B (covenant defenders bound by a broken oath). **Not settled by this:** the cause of the fall; why the guardians cannot tell friend from foe; whether any enemy recognises the hero; why relics carry Astra; whether the forest is a source of Astra. **Canon limits kept:** the trading neighbours are not invaders or the cause of the fall (Phase A), so outsider raiders are post-fall opportunists acting on their own, and the neighbour realm's stance stays OPEN; newcomers as a group are not enemies (some may turn scavenger). Faction details, names and every enemy profile are PROPOSED (`Docs/Design/2026-12-01-enemy-factions-and-roster-PROPOSED.md`). |
| 2026-11-16 | **Loot structure: relics plus survivors** (owner chose option A of three) | Extends brief §4.1 and §10, Story Bible §6.3; rejects a carried-home meta-currency (B) and rarity-tier gear (C) as the structure | **Run:** relics that change how moves work (not plain stat boosts), from bosses (pick one of three), elites, secrets and side quests, with a pool per biome; a small run-only currency spent at shrines mid-run, lost on death (§4.1 unchanged). **Permanent:** Astra upgrade levels, gear and story records, and survivors reunited at a refuge who each give a service. **Story follow-ups decided the same day** (Story Bible §2A.5): relics are the forest specialists' tools, and reunited survivors stay reunited when time returns. **Still OPEN:** why relics carry Astra, why reunions survive the loop and whether survivors remember, the refuge's identity, checkpoint banking, all names and numbers. Not implemented; Phase 6 is not approved. |

## Port-aware rules (so the mobile port stays possible)
1. Game logic never depends on Lumen, Nanite or Virtual Shadow Maps. They only affect visuals.
2. Physics stays capped by the physics budget manager. PC gets higher caps (console variables), and mobile gets lower ones via device profiles later.
3. Hero characters and enemies (skinned meshes, which Nanite doesn't cover) keep traditional LODs.
4. Every gameplay action stays routed through the `Do*` functions, so touch UI can drive it.
5. Profile on PC now. Profile on phones when the port phase starts.

## Performance targets (PC, provisional)
| Hardware | Target | Measured so far |
|---|---|---|
| Mid-range laptop (dev machine: Ryzen 7 6800H, RTX 3050 Ti 4 GB, 16 GB RAM) | 60 FPS at 1080p on "High" scalability (`scalability 2`) | Physics arena: ~110 FPS High, ~63 FPS Epic (`scalability 3`) |
| Minimum spec | To be set after profiling | — |

## Owner decisions, 2026-11-25 ("go with your recommendation")

The owner accepted the recommended option for each open point in the studio round 1 reports (`Docs/Plans/2026-11-25-studio-round1-*.md`). Status: APPROVED by owner. Nothing is built yet; each build step still follows the phase order in the brief.

| Item | Decision | Replaces / affects |
|---|---|---|
| Look | First step is the cheap mood pass (fog density and distance, teal/gold grading with vignette and bloom, sky haze, Astra and marker emissive fix, taller denser trees). No downloads. Pockets, trails and the tree download list come after, and the download needs owner approval first. | `Docs/Design/2026-11-16-dark-forest-look-design.md` (still needs its own sign-off on the pocket layout) |
| Story mission count | 6 missions: Waking in the ruins, The camp, The sunken shrine, The cold courtyard (optional, brings in the angry newcomer survivor), The Forest Guardian, Back at camp. | Replaces the approved 5 in the 2026-11-22 Story Mode entry above |
| First relic | A plain forest worker's survey tool with no Astra link. The Astra and specialist link stays OPEN. | Relic canon, Story Bible §2A.5 (OPEN item unchanged) |
| Forest Guardian | A territorial beast guarding something. Killing it or driving it off is neither good nor evil. | Mission 4 boss (placeholder) |
| Story death | Retry from the last checkpoint, nothing lost. The loop stays a mission 5 reveal. | Story Mode only; Open World run reset is unchanged |
| Return point after death | The camp. | Story Mode |
| Saving | Autosave at checkpoints and on quit, one slot. Starting this needs its own phase approval after the shell work. | Phase 6 (not yet approved to start) |
| Build order | Shell gaps first (pause, death screen with Retry, checkpoints, save), then `Lvl_Mission1`, then NPCs, relic and boss. | Playthrough plan |

Still OPEN (not covered by this decision): checkpoint banking, how Story Mode and Open World relate, objective guidance, the hooded stranger's purpose, the first loop hint, and who teaches the first fight.

## Owner delegation, 2026-11-30 ("chose whats best")

The owner, 2026-11-30, after the overnight report listed the open decisions: "chose whats best i want it be standing not some reguler stuff, some short of attention grabing and keep playes playing for a while".

Claude decided each open point under that delegation. The test for each was: does it make the game stand out and keep players playing?

- **Status:** DECIDED UNDER DELEGATION. The owner can reverse any single row.
- **Story stays with the owner.** Rows marked ⚑ change an approved design and were decided only because of this reply.
- **Process unchanged:** each build still runs its checks. A merge or push still needs the owner's OK.

| Item | Decision | Why | Replaces / affects |
|---|---|---|---|
| Gate A (Grand Temple + its small items) | Passed | It is built and checked. The open look items stay in OpenChecks C82. | World 1 places plan, task 2 |
| Gate B (Raiders' Keep + raider props) | Passed | It is built and checked. The open items stay in C84: prop shots owed, stub crumble profile. | World 1 places plan, task 3 |
| World 1 light | Keep the "clear golden valley" pass | It reads clearer and more striking than the beige haze. `-NagaraOldLight` keeps the old look for comparison. | ⚑ Moves away from the approved 2026-11-28 "warm gold meadow" values (the sun stays warm and low). OpenChecks C83 |
| World 1 ground | Keep the dry-grass pass | A modest gain, and reversible (`NAGARA_GROUND_W1=old`). | `MI_Ground_World1` |
| Animation | Epic's free **Game Animation Sample** is the chosen locomotion source. **Download deferred** until the owner can sign in to Fab on their PC (several GB). Text-to-animation plugins are rejected for now: they need 8 GB+ of VRAM against the laptop's 4 GB. | Free, made for UE 5.8, fits the Mannequin retarget pipeline | `Docs/Research/2026-11-30-fab-animation-shortlist.md` |
| Loot colours | Set = **teal-white**, Legendary = **pale gold, white core**, Rare = **gold**. Common grey and Magic blue stay. | Nothing collides with emerald (player, Astras) or red (danger) | ⚑ Tier colour table in `2026-11-28-highland-missions-loot-cave-design.md` |
| First legendary powers | **Executioner's Oath** (an execution refills 25% Astra and heals 8%), **Breaker's Weight** (heavies +60% posture damage, lights -15% damage), **Astra Weave** (an Astra within 1 s of a perfect block is free, 6 s cooldown). PLACEHOLDER names. | Each changes *how* the player fights, using the new posture, parry and execution systems | Fills the "3 legendary powers" slot of the loot design |
| Affix paths | Three paths: **Guardian** (block, poise, perfect-block window), **Astra-weaver** (Astra charge and damage, potion healing), **Duelist** (crit, dodge cost, move speed). Each set belongs to one path; a Rare rolls mostly from one path. | Gives builds a shape: a choice, not bigger numbers | Loot design affix pool |
| Next big build | **The loot core**, ordered so that the first visible result is a **drop moment**: tier beam and sound, then a compare card on pickup. | Loot is what keeps players playing. The owner asked for world 1 to be "a full loot loop" (2026-11-28) | ⚑ Goes ahead of the paused world 1 land step 1 fix wave in the approved build order (`highland-land`, still owed) |
| Temple lamps as meta-progression; gold re-temper at the sanctum | **Yes, after the loot core** (they need the save profile and milestones the loot core adds) | The temple fills with light as the player progresses: a visible reason to return | New layer on the loot design. **Why** the lamps hold blessings is story: PLACEHOLDER, owner's call |
| Exploration | **Astra as a key** (Vajra Breaker opens cracked walls and vines to caches and short cuts) and **medallion trails** (a gold-rimmed medallion marks a hidden cache within 30 m). Lore stones later. | Rewards leaving the trail and reuses what is built | Living-world and trail work |
| Stamina | **Breath** for dodge and sprint only; attacks stay committed through their animation, with no attack stamina | Keeps the dodge's commitment without souls-style stop-start | ⚑ New combat rule |
| First new enemy | **Shield raider** (needs a guard break or a flank) | Uses the guard-break rule already built | Enemy roster |
| Echo of the fallen | **Yes:** where you die, an echo holds the run's gold. Reach it on the next visit to that world to take it back; die first and it is gone. Gear rules unchanged. | The souls "one more run" pull, without softening the gear loss | ⚑ Extends the approved death rule (stash safe, keep one piece) |
| Consumables to add | **Ghee lamp** (a carried light for the cave) and **weapon oil** (a burning blade for 20 s) | The cave gets a resource to manage; combat gets variety | Items |
| Raiders' Keep mission | The keep is the **first bounty arena**: the target waits in the gate passage, the portcullis drops behind the player and rises when the target dies, and the set piece waits in a chest at the sealed door. | A set-piece fight built from what exists | Bounty mission, Part B placement |

**Still the owner's:**
- **Story:** the refuge's place, why lamps bless, the names.
- **Process:** any merge of `combat-souls` and `world1-places`, and any push.

## Owner delegation, 2026-12-09 ("chose which ever is the best")

From the design round `Docs/Design/2026-12-08-design-round/` (file 20 short list). The owner said to pick the best option, so the recommendations were taken.

| Decision | Choice | Why | Notes |
|---|---|---|---|
| Build order | **Slice-first:** packaged 5.9 build + ue59 merge → shell gaps → world 1 vertical slice (target lock, Grave-Claw Scuttler boss, minimum side missions, Breath) → trimmed Phase 6 → story → release | Loot, gear caps and death rules can't be tuned without a fight at the end; the owner gets a full loop months sooner | ⚑ Changes the 2026-11-17 order (Phase 6 before the boss) |
| Boss origin (world 1) | **A, "the Owing One", sub-choice A1 (a newcomer's child).** The far-end seat is the **Owing Seat**, not a throne. "Grave-Claw Scuttler" is the raiders' nickname. Death beat **D1:** it kneels, the hero gives the last blow, no prompt; the mask falls with seven names inside | It explains every detail of the owner's picture and keeps Phase A's "no throne room" rule | Story: now APPROVED CANON for the boss only. Text in file 12 |
| Dying in the boss fight | **A "second wind" once per visit:** the first boss death returns the hero to the forecourt lamp with nothing lost; the second death follows the normal rules | A boss must be learnable without the gear loss making a retry pointless | ⚑ Amends the 2026-11-27 death rule for this case only |
| Release cut list | **Cut until after release:** worlds 3-5 (layouts stay in code), the cave dungeon level and its boss, the 9 new abilities, 5 of 8 story legendaries, the 4 crafting materials, and statuses beyond Shaken and Marked | A solo team can't finish the full breadth; ship a polished smaller game | ⚑ Changes 2026-11-27 (five worlds at release) and 2026-11-28 (cave) |
| World order | **Fixed order (1 → 2 → ...), each unlocked by its world's boss.** After a death outside a boss fight, the next visit starts at the current world again | Bosses become learnable; knowledge carries, as in Dead Cells | ⚑ Changes 2026-11-27 (unordered worlds, death → a different world) |
| What the fall was | **C, both at once:** the renewal that didn't happen and the specialists' works failing, neither causing the other | Supports the margin-note clue in the boss story; the most layered option | Story: APPROVED CANON (cause of the fall only; details stay OPEN) |
| Boss front doors | **The doors seal during the fight** and reopen on a win or a death | Fairness and camera framing; in the story, the boss barred the doors every night | |
| Boss adds | **Salt Company looters who followed the hero in:** they enter at 55% and 30%, and the boss's sweeps hit them too | Cheap, and it makes the boss read as a character | Amends file 05 §6 (raiders → looters) |
| Hill city side quests | **Allowed as discoveries:** found on the climb and after the boss (Twelve Kilos, Quick, Bread for the Toll), with no fights before the boss | The city stays the climax; story still lives there | Merged list in design round file 20 |

**Still the owner's:** the other design-round items (file 06 #8-28, file 14 #7-20) default to their recommendations, marked PROPOSED, until their milestone.

## Meshy asset bible, 2026-12-09 ("keep current hero, camp yes, choose best for the rest")

From `Docs/Design/2026-12-09-meshy-asset-bible/08-generation-order-and-budget.md` §5. Counts after the answers: P1 78, P2 91, P3 11.

| # | Decision | Choice |
|---|---|---|
| H1 | Hero | **Keep the current Eternal Warrior model and sword for the world 1 slice.** Regenerate in P2 only if it fails the in-game look check. |
| S1 | Camp in the world 1 slice | **Yes.** The 6 camp NPCs (Haddu, Nesh, Old Tamo, Torvan, Maren, Ysa) and 4 camp props move to P1 (about +700 credits). |
| M1 | Credit budget | **Month 1:** calibration, then boss, hall and world 1 enemies. **Month 2:** camp, items, props. Blender stand-ins stay for low-visibility props (barrels, banners, pickups). P1 is about 3,050-3,950 credits (estimate, VERIFY day 1). |
| H2 | Hero ultimate form | After release |
| 9.1 | Weapon loot | Sword fittings (keeps the canon blade) |
| B1 | Salt Company stamp | A balance scale over one tally stroke |
| B2 | Boss height | 225 cm upright; check against the hall doors |
| B3 | Boss source | Crop the owner's picture first |
| E1 | Shield Raider | Added (teaches the guard break before the Breaker) |
| E2 | Hush Knife | Moved to world 2 |
| E3 | World 2 boss | Needs a design pass before any model (open work, not decided) |
| E4 | Thornback in the slice | Yes |
| 6.1 | Rootborn glow | Cyan-teal `#3FE0D0`, matching the boss fungus |
| S2 | NPC looks | Approved, subject to the OpenChecks C99 cross-check with the characters doc |
| I1-I4 | Items | The three legendaries already built; relics 3-4 from the items doc §6; ghee lamp, oil and medallion uses checked against code; the Root-Hook is the boss reward |

## World 1 only, 2026-12-09 ("lets just build the world 1, lets worry about the rest of the worlds later")

| Decision | Choice | Notes |
|---|---|---|
| Build scope | **World 1 only** until the world 1 slice is finished (title → world 1 → hill city → temple boss → back to camp). World 2 and later wait; their layouts stay in code, untouched. | ⚑ Amends the 2026-12-09 cut list, which kept world 2 for release. Whether release ships with one world or two: **revisit after world 1.** |
| Meshy | The world 2 enemies and weapons (11 rows) move out of P2 to "W2 (later)"; the world 2 boss design (E3) waits. | File 08 of the asset bible |
| Build order | Unchanged slice-first order: M0 packaged 5.9 build → M1 shell gaps → M2 world 1 slice (target lock, boss on a stand-in body, side missions). | Design round file 02 |
