# Loot core: implementation plan (world 1)

**Authority:**
- Design `Docs/Design/2026-11-28-highland-missions-loot-cave-design.md`, approved by the owner on 2026-11-28: Diablo-style gear, 5 tiers, sets from bounties, a safe stash and one piece kept on death. That approval answers the old 2026-11-16 note that loot waits on Phase 6.
- The 2026-11-30 picks in `Docs/Decisions.md` ("Owner delegation"): the loot colours, the first three legendary powers, the three affix paths, and loot as the next build ahead of the paused land step 1 fix wave.

**Goal:** the owner kills an enemy and watches an item drop with a tier beam and sound. They pick it up, compare it with what they wear, and equip it. It feels different, it is saved, and they keep chasing the next one.

**Order (visible early):**
- Rules and save first. They run headless and are tested.
- Then the drop moment, in game.
- Then stats into combat, then screens, legendaries and sets, then tuning.
- Each task ends with its checks and a commit.

## Rules for every task
- **Pure rules** live in `NagaraLoot` (free functions, no world access) and are unit tested (`Nagara.Loot.*`). Every new test is seen failing first.
- **Numbers** sit in a tuning struct (`FNagaraLootTuning`), commented with what they mean. They are PROPOSED until the owner plays them.
- **Names** of sets and legendaries are PLACEHOLDER.
- **No gameplay reaches into the UI.** The HUD reads the bag, the stash and the last drop through getters.
- **Branches:** tasks 1-3 add new files only.
  - Task 4 wires gear stats into combat code that lives on `combat-souls`, so the two branches must be joined first. That needs the owner's OK: ask.

## Task 1: loot rules (pure) and unit tests: `Combat/NagaraLoot.h/.cpp`, `Tests/NagaraLootTests.cpp`
- **Types:**
  - `ENagaraGearSlot`: Weapon, Armour, Helm, Amulet, Ring.
  - `ENagaraGearTier`: Common, Magic, Rare, Legendary, Set.
  - `ENagaraAffix`: the design's 13.
  - `ENagaraAffixPath`: Guardian, AstraWeaver, Duelist.
  - `ENagaraLegendary`: None, ExecutionersOath, BreakersWeight, AstraWeave.
  - `ENagaraDropSource`: Normal, Elite, Bounty, Cache, Boss.
  - `FNagaraGearItem`, a USTRUCT so it can be saved: slot, tier, item level, main stat, affixes (affix and value), legendary, set id and piece, and a unique id.
- **Rules:**
  - `DropChance(source)` and `RollTier(source, rng)`: the design's odds table. Legendaries only from bosses and, rarely, elites; set pieces only from bounties and bosses.
  - `AffixCount(tier)`: Common 0, Magic 1-2, Rare 3-4, Legendary 3, Set 2.
  - `AffixRange(affix, itemLevel)`: the range grows with item level.
  - `PathOf(affix)`. A Rare rolls at least two affixes from one path. No affix repeats on one item.
  - `RollItem(source, itemLevel, rng, ownedSetPieces)`.
  - `PickSetPiece(owned, rng)`: bad-luck protection. Always a piece not yet owned, so 4 bounties complete a set.
  - `MainStat(slot, itemLevel)`.
  - `SumStats(worn)` into `FNagaraGearStats`, with the design's caps: damage +150%, health +200%.
  - `DeathKeep(worn, bag, pick)`: one piece kept, the rest lost.
  - `TierColour(tier)`: grey, blue, gold, pale gold, teal-white. Nothing emerald or red.
- **Tests (the design's Checks):**
  - tier odds within tolerance over 10,000 rolls per source;
  - affix ranges by item level;
  - Rare path rule and no repeats;
  - legendaries only from allowed sources;
  - set bad-luck protection (4 bounty rolls complete a set);
  - death-keep;
  - stat caps;
  - colours avoid emerald and red.

## Task 2: profile save: `Combat/NagaraProfileSave.h/.cpp`
- `UNagaraProfileSave` (USaveGame), slot `NagaraProfile`: version, stash (40), worn (5), bag (20), owned set pieces.
- `UNagaraProfileSubsystem` (game instance): load on start; save on stash change, death, world change and quit.
- **Test:** a memory round trip (`SaveGameToMemory` / `LoadGameFromMemory`) keeps every field, and a newer version number loads safely.

## Task 3: the drop moment (in game, first thing the owner sees)
- **`ANagaraLootDrop`:** a dropped item in the world.
  - A light beam in its tier colour (an emissive column, a point light, a soft ground ring), rising on spawn.
  - A tier sound (PLACEHOLDER from existing sounds until audio).
  - The item name floating above it in the tier colour.
  - It is picked up by walking over it or with the interact key.
- **Drops on enemy death:** the source comes from the enemy's rank (normal, elite, bounty, boss), and the item level from the world level.
- **HUD:** a pickup toast, and a **compare card** while near a drop: its stats against the worn piece, green and red arrows.
- **Check:** a scripted `-NagaraLootCheck` stage.
  - Kill an enemy with drops forced on.
  - A drop exists, with the right tier colour.
  - Walking to it puts it in the bag and the toast shows.
  - Screenshots of the beam and the compare card.

## Task 4: gear stats into combat (needs the branch join)
- The hero's stats component applies `FNagaraGearStats`: damage %, max health, poise, Astra charge and damage, crit chance and damage, lifesteal, block reduction, perfect-block window, dodge cost, move speed, potion healing.
- **Checks:** unit tests for each formula; a CombatCheck stage with gear worn, which measures the damage dealt and taken.

## Task 5: screens and saving
- Inventory (I), stash at a PLACEHOLDER chest by the world start, and the death pick screen (option C). CommonUI, in the owner's HUD style.
- Save triggers as in Task 2.

## Task 6: legendary powers and sets
- Executioner's Oath, Breaker's Weight, Astra Weave (`Docs/Decisions.md`).
- Two sets (Guardian, Astra-weaver), with 2-piece and 4-piece bonuses.
- CombatCheck stages for each power.

## Task 7: tuning with the owner playing
- Drop odds, affix ranges and caps.
- Then the temple lamps (meta-progression) and the gold re-temper, which build on the save profile.
