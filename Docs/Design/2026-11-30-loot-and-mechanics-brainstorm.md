# Loot, loot items and game mechanics: brainstorm (PROPOSED, for the owner to pick)

Date: 2026-11-30. Owner: "brainstorm more ideas to make the game mechanics better, the loot and loot items, and also finish the combat system".

**Status:** ideas only. Nothing here is built, and nothing here is canon. All names are PLACEHOLDERS.

**Already settled, not re-opened here:**
- Loot (2026-11-28 design `2026-11-28-highland-missions-loot-cave-design.md`): relics and boons; Diablo-style gear with 5 slots, 5 tiers, 13 affixes, 3 legendary powers, and 2 sets from bounties; the stash is safe; one piece is kept on death; 5 mission kinds; a shuffled cave with a boss.
- Combat (`combat-souls`): hit timing on the blade, and finishers earned through a perfect block, a guard break or a posture break.

Each section gives a few options, a recommendation (**Rec**), and why. The pick list is at the end.

---

## 1. A colour clash in the settled loot table (needs a fix whatever else is picked)

The loot design gives **Set = green** and **Legendary = orange**. The art direction (`Docs/ArtDirection.md`) reserves **emerald for the player, Astras and interactable cues**, and **red for danger**.

- A green loot beam would read as an Astra or an interactable. An orange beam in a fight reads close to an enemy telegraph.
- **Options:**
  - (a) Set = **teal-white**, Legendary = **pale gold with a white core**, Rare = **gold**.
  - (b) Set = **violet**, Legendary = **white-gold**.
  - (c) Keep the table and accept the clash.
- **Rec (a):** teal and white fit the misty world; gold stays the bright accent; nothing collides with emerald or red.

## 2. Loot that changes how you fight, not only numbers

The anti-goal of the loot design is "bigger numbers with nothing to choose". The new combat gives hooks that gear can play with: posture, perfect blocks, executions and Astras.

**Legendary powers built on the new combat (pick 3 for the first round):**

| Idea | What it does | Plays into |
|---|---|---|
| Executioner's Oath | an execution refills 25% of Astra energy and heals 8% | earned finishers |
| Breaker's Weight | heavy attacks deal +60% posture damage; light attacks -15% damage | posture break |
| Mirror Guard | a perfect block sends a short shockwave that adds 30 posture to everyone within 4 m | perfect block |
| Chain of Ruin | an execution fills 35% of the posture of every enemy within 6 m | finishers in groups |
| Astra Weave | an Astra cast within 1 s of a perfect block costs no energy (6 s cooldown) | Astras + parry |
| Ghost Step | a perfect dodge (late dodge) leaves an afterimage that draws attacks for 1.5 s | dodge |

**Three "paths"** to give the 13 affixes a shape, so a build is a choice:
- **Guardian:** block reduction, poise, perfect-block window.
- **Astra-weaver:** Astra charge and damage, potion healing.
- **Duelist:** crit, dodge cost, move speed.

Each set belongs to one path. A Rare rolls most of its affixes from one path.

- **Rec:** Executioner's Oath, Breaker's Weight and Astra Weave as the first three legendaries, plus the three paths.
- **Why:** each one makes the player change *how* they fight: chase executions, go heavy, or parry into Astras. Each is easy to read in a tooltip.

## 3. Loot moments (Diablo feel)

- **Tier sound and beam:** each tier drops with its own sound, rising in pitch and weight. Legendaries get a short slow-motion beat and a pillar of light (in the §1 colours).
- **"Weighing" the item:** walk over an item to see a compact compare card: green arrows up, red arrows down, against what is worn. One button equips it.
- **Bad-luck protection everywhere:** after N drops with no Rare, the next Rare is guaranteed. The design already does this for sets.
- **Rec:** all three. The compare card matters most: it removes inventory busywork.

## 4. The Grand Temple as the heart of the world (ties the new props to a mechanic)

The temple is now one walkable temple full of **cold clay lamps** and standing brass lamps (built 2026-11-30). Proposed:

- **Lighting the lamps is the meta-progression.** Each world 1 milestone lights one lamp: a mission kind cleared for the first time, the cave boss, a set completed. Lit lamps flicker for real (light, a warm glow on the stone), and each grants a small permanent blessing: +2% health, a potion slot, one more stash row.
- The temple fills with light as the player progresses: a visible record of the journey, and a reason to come back to it.
- **Gold sink (gold is counted today but buys nothing):** at the sanctum pedestal, offer gold to reroll one affix on an item ("re-temper"), with a cost that rises each time.
- **Rec:** both. They need no new art: the lamps exist, and the light is a point light plus emissive.
- **Note:** the "survivors at a refuge" canon (Story Bible §2A.5) could set the refuge at the temple terrace. That is a **story decision for the owner**.

## 5. Exploration that pays

- **Astra as a key:** vines and cracked walls the Vajra Breaker Astra can break, hiding caches and short cuts. The ruins already have broken walls and vines.
- **Carved medallion trails:** a gold-rimmed medallion on a ruin marks a hidden cache within 30 m, which teaches the player to read the world. The keep and the temple already carry medallions.
- **Lore stones:** short readable carvings (PLACEHOLDER text) at landmarks; collecting all of them in a world lights a temple lamp (§4).
- **Rec:** Astra as a key, plus medallion trails. They reuse what is built and reward the open-world trails.

## 6. Finishing the combat system (next slices, after the finishers)

Owner priorities so far: finishers and hit timing (done), then more combos, blood, and stronger impact reactions.

| Slice | Options | Rec |
|---|---|---|
| **Stamina / commitment** | (A) none: posture is the only meter. (B) Souls stamina for attacks, dodges and blocks. (C) "Breath" for dodge and sprint only | **C:** keeps the commitment of the dodge without the stop-start of full stamina; heavy swings stay committed through their animation |
| **Hit reactions** | directional flinches from the existing `EW_MM_HitReact_*` clips (front, back, left, right), stronger on heavies and posture breaks; enemies stagger back a step on a heavy | **Build next:** no download needed, and the owner asked for "stronger impact reactions" |
| **Enemy variety** | a shield raider (needs a guard break or a flank), an archer (telegraphed shot, a red glint), an elite with a two-phase pattern | shield raider first: it uses the guard-break rule that is already built |
| **Blood / impact VFX** | Niagara procedural splashes (no download), or a Fab pack (needs the owner's OK) | Niagara, in the Astra overhaul pass the design already plans |
| **More combos** | a heavy finisher after L L, a sprint heavy, a block-cancel | one new string per path from §2 (Guardian: shield bash after block) |

## 7. Death and the run loop

- **Echo of the fallen (option):** where you die, a faint echo holds the run's gold. Reach it on the next visit to the same world to take it back; die again first and it is gone. This is the souls bloodstain; it softens the loss of gold, not of gear.
- **Rec:** optional; the owner decides. It changes the feel of death, which is a design call.

## 8. Consumables (4 exist today)

Ideas that fit the world:
- **Weapon oil:** the blade burns for 20 s: +fire damage and a light in caves.
- **Incense:** a perfect block slows time briefly for 30 s.
- **Ghee lamp:** a carried light for the cave, which can be set down.
- **Rec:** the ghee lamp, if the cave is dark (it gives the cave a resource to manage); the weapon oil for variety.

## 9. The Raiders' Keep as a mission (place 1)

- The keep's sealed door is the dungeon door for later. For now:
  - the **bounty target** waits in the gate passage;
  - the half-raised **portcullis** drops behind the player when the fight starts and rises when the target dies;
  - the bounty's set piece is in a chest at the sealed door.
- **Rec:** yes. It uses what is built and makes the place a set-piece fight.

## 10. Ideas from the reference video (2026-11-30, PROPOSED; all buildable in C++ for free)

Every asset in the owner's reference video was paid. These are the ideas behind them, which cost nothing to build:

- **Pulse flash on a kill blow:** a short black-and-white screen flash when a finisher or a heavy blow kills, to mark the moment. It is a post-process blend, and needs a reduced-motion setting.
- **One last chance per fight:** at very low health, a single quick-time prompt (time slows, press the shown key) saves the hero once per battle. The death screen stays for the second time.
- **Per-area light:** each place (temple, keep, forest) sets its own light and fog as the hero enters, blended over a few seconds. This builds on the world 1 light pass (`-NagaraOldLight`).
- **Plants that move as you pass, things that break:** grass and bushes bend away from the hero and enemies; crates and pots break on a hit. Breakables partly exist (`Physics/`).
- **A boss with phases:** teleport, a ranged wave, a leaping strike, and a second phase with a weather change and a short cut-in.
- **Dismemberment:** a tone decision for the owner. It also needs cut meshes for every enemy, so it is the most expensive idea here.


---

## Pick list for the owner

1. **Loot colours:** (a), (b) or (c) from §1.
2. **The first 3 legendary powers** from §2, and whether to use the three paths.
3. **Temple lamps** as meta-progression, and the gold re-temper (§4); where the survivors' refuge is (a story call).
4. **Exploration:** Astra as a key, medallion trails, lore stones (§5).
5. **Combat:** the stamina option (A/B/C); start the hit-reaction slice; the first new enemy (§6).
6. **Echo of the fallen:** yes or no (§7).
7. **Consumables** to add (§8).
8. **The keep** as the first bounty arena (§9).
9. **From the reference video** (§10): which of the pulse flash, last chance, per-area light, moving plants, boss phases.
