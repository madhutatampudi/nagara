# Gameplay systems: loops, combat, progression, economy, difficulty (PROPOSED)

**Date:** 2026-12-08/09 · **Author:** Game Director agent · **Status:** PROPOSED. Numbers are **starting values** for tuning, not facts.
**Labels:** **[BUILT]** in code and checked; **[DECIDED]** owner-approved or delegated but not built; **[NEW]** proposed here.
Sources: `Combat/*.h` tunables, `Docs/Decisions.md`, the 11-28 missions/loot design, and the 12-01 PROPOSED docs.

---

## 1. Loops

| Loop | Length | What the player does | Reward | State |
|---|---|---|---|---|
| **Micro** | 5-30 s | read a tell → block, parry or dodge → punish → break posture → execute | hit-stop, posture break, execution, Astra energy | [BUILT] |
| **Meso** | 5-12 min | follow a trail branch → find a place or mission → clear it → open the chest | gear drop with tier beam, boon, gold | sites [BUILT]; missions [DECIDED] not built |
| **Visit (macro)** | 30-45 min (target, guess) | enter world 1 → 2-4 missions in any order → climb the hill city → boss → back door → goal | boss loot, boon, stash send, lamp | city [BUILT]; boss [NEW] (05) |
| **Meta** | across visits | stash builds, sets complete, survivors reunite, lamps light, worlds unlock | new options, not just bigger numbers | stash/sets [BUILT]; the rest [DECIDED]/[NEW] |

**Natural stopping point:** the boss kill (or the goal). Death also ends a visit.
**Reason to return:** the stash piece you kept, the gold your echo holds, the unfinished set, the next world.

**Proposed visit pacing (world 1, ~40 min):**
- 0-3 min: start and stash, first fight on the trunk trail.
- 3-25 min: 2-4 side missions (each 4-8 min) plus caches. Trail forks make the order the player's choice (autonomy).
- 25-30 min: hill city climb (2-4 climb enemies; quiet).
- 30-35 min: boss.
- 35-40 min: loot, back door, goal.

Sawtooth difficulty: missions rise within the visit (the shrine trial's third wave and the bounty are the mid peaks); the climb is the release before the boss peak.

---

## 2. Combat

### 2.1 Hero moves [BUILT unless marked]

| Move | Numbers today | Note |
|---|---|---|
| Light combo | attack speed x1.2; blade-trace hits | |
| Heavy / charged heavy | charge section 0.33-0.80 s, release by 1.3 s | |
| Block | move x0.45 while blocking | |
| Perfect block | **0.22 s window**; enemy stagger 1.5 s; +15 Astra | Gear can add up to +120 ms (loot cap) |
| Dodge | 0.45 s, drive 0.28 s at 1,100 cm/s, **i-frames 0.02-0.35 s**, cooldown 0.3 s | |
| Post-hit i-frames | 0.35 s | |
| Execution / finisher | range 2.8 m, cone 140°, hit-stop 0.14 s, i-frames | |
| Astras (4) | 25 energy / 6 s each (abilities doc), Vajra Storm full gauge | Energy 100 max, start 50, +5 hit, +6 block, +15 perfect block, +1.5/s |
| **Breath** [DECIDED] | [NEW numbers] 100 Breath; dodge costs 25; sprint 12/s; regen 35/s after 0.6 s idle; empty = no dodge for 1.0 s | Dodge and sprint only; attacks stay free (decision 2026-11-30). 4 dodges back to back, then a gap: the commitment without Souls stop-start |
| **Hard lock** [NEW] | toggle; keeps the target framed; switch target with flick/mouse wheel | Prerequisite for the boss (05 §8) |

### 2.2 Posture and finishers

- **[BUILT]** Enemy posture 100. It drains at 12/s after 2 s. Blocked hits feed 1.5x. A break lasts 2.5 s and opens a finisher.
- **[NEW]** A per-class `FinisherHealthShare`: normal enemies 1.0 (a kill), elites 0.5, bosses 0.15. Today a finisher always kills, which makes elites trivial once broken.
- **[NEW]** Hero guard: no posture bar for the hero (keeps the HUD simple). A guard break comes only from red tells (`GuardBreakStunTime` 1.0 s) [BUILT].

### 2.3 Astras

- **[BUILT]** Vajra Breaker (cone, Shaken), Serpent's Reach (crescent, Marked), Divine Bastion (dome), Vajra Storm (ultimate).
- **[NEW] rule:** Astras do 60% damage to bosses and full posture. Astras are the posture tool, not the damage tool. This keeps the sword central (2A.1 identity).
- **Upgrades:** the three ranks per Astra in the abilities doc become the **meta Astra levels** (approved permanent unlock type "Astra upgrade levels", 2026-11-16). They unlock by **milestones** (first boss kill, 3 shrine trials), not by currency.

### 2.4 Enemy roles (the roster to ship worlds 1-2)

| Role | Enemy | State | What it asks of the player |
|---|---|---|---|
| Filler melee | Raider | [BUILT] | block and punish |
| Elite melee | Elite raider | [BUILT] (tuning) | posture break |
| Guard | **Shield raider** | [DECIDED] first new enemy | guard break (heavy/Astra) or flank |
| Ranged | **Husk Archer** (PROPOSED name) | [NEW] 2nd | close the gap, use cover; 1 archer fires at a time |
| Flanker | Hush Knife | [NEW] 3rd, world 2 | camera awareness |
| Boss | Grave-Claw Scuttler | [NEW] (05) | everything above |

- **Order:** shield raider → archer → boss → flanker.
- **Why archer before flanker:** a ranged enemy changes every existing fight, because the player must close distance or use cover. A flanker mostly adds difficulty.
- **Mix rule (enemy doc §3):** difficulty comes from mixes and fewer safe windows, not raw HP.

---

## 3. Progression

### 3.1 Run (lost on death)

- **Gear worn and in the bag** [BUILT] (5 slots, bag 20).
- **Boons** [BUILT] (shrine trial and boss pick 1 of 3).
- **Relics** [DECIDED] (move-changers with charges). Ship **4** first (Survey Cord, Call-Reed, Root Lever, Record Stylus; 12-01 items doc).
  - Charges refill at shrines for gold.
  - Carry at most 2 relics per run, so choosing matters.
- **Consumables** [BUILT]; gold [BUILT].

### 3.2 Profile (kept)

- **Stash** 40 [BUILT].
- **Keep-one on death** [BUILT].
- **Echo of the fallen** (gold) [BUILT].
- **Sets owned** [BUILT].
- **Survivors reunited** [DECIDED, canon]: each gives one service at the camp. Proposed services:
  - Torvan: re-temper (reroll one affix);
  - Maren: +1 potion carried;
  - Ysa: shows the trail ends of the current visit on the Tab map at start;
  - Haddu: reads Legendary/Set lines (codex).
- **Temple lamps** [DECIDED]: each lamp is lit by a **milestone**, not bought. Milestones: first boss kill, first set complete, each survivor reunited, 3 shrine trials. Each lamp gives one permanent option, for example:
  - +1 boon choice (3 → 4);
  - start with 60 Astra;
  - one free second wind per visit (05 §12).
- **Astra ranks** [NEW, via milestones].
- **Codex** [NEW].

### 3.3 Gear power curve

- Item level = world level of the drop [BUILT].
- **Caps** [BUILT design]: gear damage at most +150%, health at most +200%.
- **Proposed target:** a well-geared world 1 visit 5 is about **1.8x** the hero's damage of visit 1. That is an S-curve: fast for the first 3 visits (Commons to Magic/Rare), then slow (sets and legendaries change play, not numbers).
- **Anti-goal kept (11-28):** world 1 must not become trivial after 3 runs. World level raises enemies +20% HP and +10% damage per level [BUILT rule direction].

---

## 4. Exploration rewards

| Reward | Where | State |
|---|---|---|
| Caches with clue stones | 40-120 m off a trail | [DECIDED] |
| Medallion trail (a gold medallion marks a cache within 30 m) | world 1 | [DECIDED] |
| Astra as a key (Vajra Breaker opens cracked walls and vines) | 2-3 per world | [DECIDED] |
| Lore stones / codex objects | places | [NEW, later] |
| Viewpoints that reveal the Tab map around them | 3 per world (watchtower, circle hill, city wall towers) | [NEW]: cheap, rewards climbing to places the player can already see |

**Rule:** every trail end gives something. A dead-end clearing with nothing in it teaches players to stop exploring (Ghost of Tsushima's "something every ~30 s of walking").

---

## 5. Economy (sinks and faucets)

**Problem found:** gold is counted and kept by the echo, but **nothing spends it** (11-28 design: "spending it is later"). A currency with no sink is noise. The 2026-11-16 decision already says what it is for: a **run-only currency spent at shrines**.

| Faucet (gold per visit, guess) | Amount |
|---|---|
| Normal enemy | 3-6 (about 30 kills: ~135) |
| Elite / bounty target | 25 / 60 |
| Cache | 40-80 |
| Mission chest | 50-100 |
| Boss | 150 |
| **Total per full visit** | **about 500-700** |

| Sink (at a shrine or the stash) | Cost |
|---|---|
| Refill relic charges | 30 per charge |
| Buy a potion | 40 (max 2 per shrine) |
| Reroll a boon offer | 60 |
| Re-temper one affix (Torvan, at camp, when reunited) | 100 / 200 / 300 by tier |
| Send one piece to the stash mid-run (at a shrine, once) | 120 |

- **Balance target:** a full visit earns enough for about 3-4 meaningful purchases, and the player must choose.
- **Echo:** the gold left at the death spot is recoverable once. A second death loses it.
- **No meta-currency:** keeps the 2026-11-16 rejection of a carried-home currency. Lamps are milestone-based.

---

## 6. Difficulty

- **World level** [BUILT direction]: enemy HP +20% and damage +10% per world level. Tells **never** shorten.
- **[NEW] optional "Vows"** (later, after release): toggled challenge modifiers for better loot odds, Hades Heat style. Deferred; noted so the loot table keeps room for it.
- **Accessibility:** Reduced Motion [noted in abilities doc]; [NEW] a "longer tells" assist (+20% tell time). It is cheap with the per-attack data struct and helps on the laptop's 30 FPS.

---

## 7. Roguelite structure: what persists on death

| Kept | Lost |
|---|---|
| Stash (40), the one kept piece | Worn gear and bag (except the one kept piece) |
| Sets owned, codex, lamps, Astra ranks | Boons, relics and their charges |
| Survivors reunited (canon) | Consumables |
| Echo gold (one chance) | Gold carried (goes to the echo) |
| Unlocked worlds | The current world: **death sends you to a different layout** [BUILT] |

**Death rule challenge:** see Critical review. Recommended change (06, decision 3): after a death, the **next visit is the same world** if the player died in that world's boss fight or with an unclaimed echo. Otherwise a new world as today.

---

## 8. Critical review

**What is weak or generic today**
1. **Combat has one enemy.** All tuning (perfect block window, tells, posture) is tuned against one melee raider. Every new role (shield, archer) will expose assumptions, for example a 0.22 s perfect block against arrows. Roles must come before more gear affixes.
2. **Gear affects numbers more than play.** 13 affixes, 10 of them plain stat bumps. Only the 3 legendaries and 2 set 4-piece bonuses change how you fight. Diablo works because builds change skills; ours has 4 Astras and no skill modifiers yet. Relics (move-changers) are the real build layer, and they are not built. **So relics should come before more affixes or tiers.**
3. **Gold has no sink.** See §5.
4. **The death rule fights learning.** A different layout after death means the player never retries the place they failed (boss, bounty, shrine). Dead Cells and Hades restart from a hub but keep the *sequence* the same, so learning carries. Here the layout changes but the fights inside are the same kinds, so the cost is mostly to bosses and named places.
5. **"Diablo tiers" and "relics change moves" are two build systems.** The 11-16 decision rejected tier gear; the 11-28 change brought it back. Both now exist on paper. Risk: two half-built systems. **Proposed division:** gear = numbers and slot identity; relics = move changes; sets and legendaries = the bridge. Kept in this doc.

**Alternatives weighed (stamina)**

| Option | Feel | Cost | Verdict |
|---|---|---|---|
| No stamina (today) | dodge spam beats everything | 0 | weak for bosses |
| Souls stamina (attacks, block, dodge) | deliberate, but stop-start; bad at 30 FPS on a laptop where input feels heavier | medium | rejected (also rejected 2026-11-30) |
| **Breath for dodge and sprint only (decided)** | spam limited, offence free | small | **keep**, numbers in §2.1 |

**Alternatives weighed (meta progression)**

| Option | Replay pull | Risk | Verdict |
|---|---|---|---|
| Currency meta (Hades darkness, Dead Cells cells) | strong | reverses the 11-16 decision; grind | rejected |
| **Milestone meta (lamps, Astra ranks, survivors)** | medium-strong, story-linked | fewer "always progressing" moments | **chosen** |
| Gear only | weak once the stash is full | | not enough alone |

**Pre-mortem**

| Failure | Prevention |
|---|---|
| "Every fight feels the same" | archer and shield before more loot; mix rules |
| "Loot is just numbers" | relics first; every Rare+ offers a trade-off (11-28 anti-goal) |
| "I lost everything and the game sent me somewhere else" | the death-rule change; the second wind |
| "Too much to learn" | statuses limited to Shaken and Marked; 4 relics; each new system taught by one mission (shrine trial teaches boons) |
| "Gold meaningless" | shrine sinks |

**Real games:** Hades (milestone and story meta, Death Defiance), Dead Cells (fixed biome order, runes as permanent keys: our Astra-as-key), Sekiro (posture), Diablo (tier beams, set chase with bad-luck protection; we keep the beams, avoid the affix-spreadsheet endgame).

**Unknowns (guesses):** all gold numbers; Breath numbers; the 1.8x power target; the visit length (no full visit has been played end to end).
