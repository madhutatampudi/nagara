# Items and loot: looks, stories, effects and asset specs (PROPOSED)

**Date:** 2026-12-01 · **Status:** PROPOSED. Nothing is built from this document. Names are PLACEHOLDER.

**Owner's ask (2026-12-01):** a semi-complex loot system; item designs and how they look; the assets and textures described, not built; buffs and debuffs and their use cases; how items help players; and every item should have a purpose in the story.

**Companion documents:**
- abilities and the status catalogue (Burning, Marked, Exposed and the rest): `2026-12-01-abilities-vfx-animation-PROPOSED.md` §4;
- enemies and factions: `2026-12-01-enemy-factions-and-roster-PROPOSED.md`;
- people: `Nagara/Narrative/2026-12-01-characters-and-story-PROPOSED.md`.

---

## 0. What is already built (this document adds content, not a new system)

The loot core is working code (`Combat/NagaraLoot.h`, tasks 1-3 and 5 done):
- **5 slots:** Weapon, Armour, Helm, Amulet, Ring.
- **5 tiers:** Common (grey), Magic (blue), Rare (gold), Legendary (pale gold, white core), Set (teal-white). The colours were approved 2026-11-30.
- **13 affixes in 3 paths:**
  - **Guardian:** health, poise, block reduction, perfect-block window;
  - **Astra-weaver:** Astra charge, Astra damage, potion healing;
  - **Duelist:** damage, crit chance and damage, lifesteal, dodge cost, move speed.
- **3 legendary powers:** Executioner's Oath, Breaker's Weight, Astra Weave.
- **2 sets of 4 pieces** (Armour, Helm, Amulet, Ring); bounties always drop a missing set piece.
- **Saving and screens:** a profile save, a gear screen, a stash chest, a death keep-one pick, the echo of the fallen holding the run's gold.
- **Drop sources:** Normal, Elite, Bounty, Cache, Boss, with odds per source.
- **4 consumables:** health potion, Astra elixir, herb pouch, ration. **5 run pickups:** Health, Astra charge, Might, Swiftness, Ward.

Items are named only by tier and slot today ("RARE HELM"). **What is missing is what this document fills in:** item bases with looks and stories, set and legendary identities, relics, crafting materials, and the asset specs.

**The approved relic canon still holds:** relics are the forest specialists' tools, grouped by their kind of work (Story Bible §2A.5). Why they carry power is OPEN.

---

## 1. The idea that ties loot to the story: **every item has a maker**

Every item was made by one of five makers. The maker decides its **look** (materials, colours, shapes), its **affix leaning** (which path it rolls most from) and its **story line** (one sentence a keeper can read). This makes loot a way to read the world. A pile of Salt Company gear means a Company crew died here, and a kingdom piece in Ash Vow hands means someone took it from the dead.

| Maker | Look (material language) | Leans to | Story line style | Dropped by |
|---|---|---|---|---|
| **Kingdom craft** (the specialists and the Great City's smiths) | Black obsidian plate, royal gold inlay, carved wood, woven cord; flowing leaf and root line-work | Guardian | A household or specialist mark: "Made in the forge of the third courtyard" | Caches, ruins, bosses, the Rootborn's works |
| **Salt Company** | Oil-blacked outsider steel, riveted, crude; red glass; chains; beast-plate trophies | Duelist (raw damage, crit) | A tally mark and a price | Raiders, Breakers, Hook Haulers |
| **Ash Vow** | Ash-grey leather, violet lamp-moss stains, hook-blades, count-mark ash lines | Duelist (dodge, speed) | A name on the roll, or a crossed-out one | Hush Knives, Reciters, Ash Sworn |
| **Tollkeeper** | Mixed outsider and forest cloth, painted household signs, patched and repaired many times | Mixed; often gold find and potion healing | A ledger entry: who paid, who didn't | Toll Guards; trade with Tamo |
| **Rootborn-grown** | Bark, heartwood, thorn, foxfire glow (colour per enemy decision 6.1) | Guardian (poise, health); **never Astra**, because whether the forest is a source of Astra is OPEN | No words. Haddu: "Grown, not made." | Rootborn, the Old Thornback |

**Story use:** Haddu (relic and record reading) reads a maker's line on any Legendary or Set item. Gathering every line from one maker opens a **codex page** about them. This is the "story records" permanent progression (APPROVED as a permanent unlock type).

---

## 2. Tier visual language (how rarity looks on the model itself, not only the beam)

| Tier | On the model | Material parameter | Drop beam (built) |
|---|---|---|---|
| Common | The maker's plain base; worn edges | `Wear` 0.7 | grey |
| Magic | One added detail: a cord wrap, an etched line | `Wear` 0.4, `DetailMask` on | blue |
| Rare | Gold inlay lines appear (kingdom) or polished edges (other makers) | `InlayMask` on, `InlayColour` gold | gold |
| Legendary | **A unique silhouette** (its own mesh) and a soft glow in its inlay | own mesh; `Emissive` 2, pale gold, white core | pale gold |
| Set | A shared **set motif** on every piece (shape repeated), teal-white inlay | `SetMotif` decal plus teal-white inlay | teal-white |

**One master material, `M_Gear_Master`.** It takes BC/N/ORM plus `Wear`, `InlayMask`, `InlayColour`, `DetailMask`, `Emissive`, `SetMotifTex`. Rarity is then a *material instance switch on the same mesh* for Common through Rare, which is cheap. Only Legendaries and Set pieces need their own meshes.

---

## 3. Item bases by slot (looks, stories, textures)

**Weapon slot.** The black greatsword is canon (Story Bible §2A.1) and must stay the hero's sword. **Proposed:** weapon-slot items are **fittings** for the black sword: a hilt, a crossguard, a grip wrap and a pommel. They change its look and stats; the blade itself never changes. This needs the owner's OK (decision 9.1).

### 3.1 Weapon: sword fittings

| Base | Maker | Look | Story line (example) | Leans |
|---|---|---|---|---|
| **Courtyard Hilt** | Kingdom | Gold-wire grip, a carved wooden crossguard shaped like two leaves | "Re-gripped for a levy archer's son, who never came to collect it." | Guardian |
| **Tally Guard** | Salt Company | A riveted steel crossguard, a chain-wrapped grip, red glass in the pommel | "Paid for in timber. Three loads." | Duelist |
| **Hook Pommel** | Ash Vow | Ash-grey wrap, a hook-blade pommel spike, a violet moss stain | "Taken from the Company. Returned with interest." | Duelist |
| **Ledger Wrap** | Tollkeeper | Painted cord in four household colours, knotted many times | "Toll for the river ford, paid in kind." | mixed |
| **Thornheart Grip** | Rootborn | A heartwood grip with a living thorn crossguard that has grown around the blade's base | (no words) | Guardian |

**Asset spec:**
- one modular attach socket set on the sword (`socket_guard`, `socket_grip`, `socket_pommel`);
- fittings 1-3k tris each; textures 1K BC/N/ORM, 2K for Legendaries;
- the blade keeps its own material.

### 3.2 Armour (chest)

| Base | Maker | Look | Story line |
|---|---|---|---|
| **Levy Coat** | Kingdom | Quilted forest-weave coat with obsidian scale plates over the chest; gold cord lacing | "Issued for the renewal year's levy. Never worn to a fight." |
| **Haul Jack** | Salt Company | Oil-black leather, steel bands, a cargo-hook ring at the hip | "Belonged to a hauler. He has stopped needing it." |
| **Hush Wrap** | Ash Vow | Layered grey wrap, violet-stained, the count-mark painted on the left breast | "Counted." |
| **Patch Coat** | Tollkeeper | Many repairs, two cultures' cloth, a household sign stitched on the back | "Mended eleven times. Each mend is a toll." |
| **Bark Mantle** | Rootborn | Bark plates grown together like shingles, moss in the joints | — |

**Asset spec:** armour drives a skinned mesh on the hero's skeleton.
- Use the existing per-body clearance work (05a93db), so armour fits both bodies.
- 8-15k tris; 2K BC/N/ORM; a cloth sim only on Legendaries (budget).

### 3.3 Helm

| Base | Maker | Look | Story line |
|---|---|---|---|
| **Watch Band** | Kingdom | A gold-banded leather circlet that leaves the forehead mark visible (the mark is APPROVED canon and must stay visible) | "Watch post four." |
| **Breaker Mask** | Salt Company | The beast-skull plate helm-mask (enemy doc 2.3), red glass eyes; the hero wears it pushed up, so his face shows | "The cat it came from is still angry." |
| **Moss Hood** | Ash Vow | A grey hood with a violet-pasted edge | "Seen in the dark by those meant to see it." |
| **Ferryman's Hat** | Tollkeeper | A wide woven hat with a painted brim | "Kept the rain off the ledger." |
| **Crown of Twigs** | Rootborn | A woven ring of living twigs that grows tiny leaves over time (a vertex-colour bloom parameter that grows with kills) | — |

**Rule:** no helm covers the forehead mark. It is a key identity clue (2.3) and a camera read.

### 3.4 Amulet

| Base | Maker | Look | Story line |
|---|---|---|---|
| **Renewal Token** | Kingdom | A small gold disc stamped with a covenant renewal year, on a cord | Each token shows a different year: a quiet record of renewals |
| **Tally Chit** | Salt Company | A stamped tin chit on a chain | "Good for one crate." |
| **Ash Vial** | Ash Vow | A tiny vial of count-ash | "For the brow, on the day." |
| **Toll Token** | Tollkeeper | An old trade-road token (Tamo carries one; 3.6 of the characters doc) | "Passage, paid long ago." |
| **Seed Locket** | Rootborn | A hollow nut holding a living seed that glows faintly | — |

### 3.5 Ring

| Base | Maker | Look |
|---|---|---|
| **Route Knot** | Kingdom (scouts) | A cord ring knotted with a route (each one unique: the knot pattern is randomised on drop) |
| **Signet of Weight** | Salt Company | A heavy steel ring with a scale stamped on it |
| **Count Ring** | Ash Vow | A grey ring with a single notch |
| **Kin Ring** | Tollkeeper | A ring of four twisted wires, one per household |
| **Root Ring** | Rootborn | A living root that has grown into a ring |

**Rings and amulets: asset spec.**
- They show on the hand or chest only in close-ups and the gear screen, so they are small: 300-800 tris, 512² textures.
- Their icons do the work: 256² renders on a dark cloth background, with a three-point light and the tier rim colour.

---

## 4. Sets (2 built, named and storied; 2 more proposed)

Each set belongs to one path (approved 2026-11-30), has a story owner, a repeated motif, and 2- and 4-piece bonuses. The first two keep the bonuses already designed (`2026-11-28-highland-missions-loot-cave-design.md`).

### 4.1 The Gatekeeper's Watch (built "guard set") · Guardian · Kingdom

- **Story:** the kit of a levy watch post's keeper, the posts the Husk Archers now stand on (enemy doc 2.1). Wearing it, the hero is dressed like the people the archers grew from. **Haddu's codex line, when complete:** "The post was never relieved."
- **Motif:** a gate-and-lantern mark in teal-white inlay on every piece.
- **Pieces:** Watch Coat (armour), Watch Band (helm), Lantern Token (amulet), Post Ring (ring).
- **2 pieces:** +block reduction (built). **4 pieces:** a perfect block staggers all nearby enemies (built).
- **Story use (PROPOSED):** Husk Archers hesitate for 0.5 s before their first shot at a hero wearing the full set. It is a quiet, unexplained beat, and it fits the "guardians cannot tell friend from foe" rule: *almost*. This needs the owner's OK, because it touches recognition (decision 9.3).

### 4.2 The Keeper's Lamp (built "Astra set") · Astra-weaver · maker unknown

- **Story:** found in the keepers' underground archives, but **Haddu says it is not his order's work**, and he cannot read its maker's line. Like Astra Weave (5.3), it is a small mystery item. This keeps open whether the specialists knew Astra (OPEN, §2A.5). **Codex line:** unreadable until the owner decides what Astra is.
- **Motif:** a small flame inside a ring.
- **Pieces:** Lamp Coat, Reading Circlet, Lamp Pendant, Wick Ring.
- **2 pieces:** +Astra charge (built). **4 pieces:** Astras cost no energy for 3 s after a kill (built).
- **Story use:** Haddu studies it and is visibly unsettled that he cannot place it. No line about the hero.

### 4.3 The Company's Due (new) · Duelist · Salt Company

- **Story:** the outfit of the Factor's best Breaker, who never paid off his debt. **Codex line:** "Weight carried. Weight owed."
- **Motif:** a stamped scale.
- **Pieces:** Breaker's Haul Jack, Breaker Mask, Tally Chain, Signet of Weight.
- **2 pieces:** +15% damage to enemies with full posture. **4 pieces:** every 5th hit on the same enemy makes it **Exposed** (abilities §4) for 3 s.
- **Drops from:** World 1 and World 5 bounties.

### 4.4 The Crossing (new) · mixed path · Tollkeeper

- **Story:** pieces from four households who held the ford together. You get them by trading with Tamo and from Tollkeeper bounties, *or* when Grandmother Oru tears out the ledger page (characters doc 3.9): she gives one piece as thanks. **Codex line:** "All four paid. None counted."
- **Motif:** four twisted strands.
- **Pieces:** Patch Coat, Ferryman's Hat, Toll Token, Kin Ring.
- **2 pieces:** +20% gold found, and tolls cost half. **4 pieces:** each different status the hero applies to an enemy (Marked, Exposed, Slowed...) grants **Fleet** for 3 s, so variety is rewarded.

---

## 5. Legendaries: each one is a story

The three built powers each get an owner and a look. Five more are proposed, each tied to a story beat. **Story legendaries** (5.4-5.8) drop from a specific place or choice, not at random. They are the "purpose in the story" items the owner asked for.

| # | Legendary (slot) | Power | Story origin | Look |
|---|---|---|---|---|
| 5.1 | **Executioner's Oath** (amulet) | built: an execution refills 25% Astra and heals 8% | The oath-cord of the levy's last captain, who swore to finish every fight he started | A braided gold and black cord with a small obsidian blade bead; the bead glows on executions |
| 5.2 | **Breaker's Weight** (weapon: a pommel) | built: heavies +60% posture damage, lights −15% damage | A Salt Breaker's pommel weight, forge-welded from a door ring (enemy doc 2.3) | A huge riveted pommel ball on a chain stub; red glass inset |
| 5.3 | **Astra Weave** (ring) | built: an Astra within 1 s of a perfect block is free (6 s cooldown) | Unknown maker: Haddu cannot read it. A deliberate small mystery item | An emerald thread woven through a ring of plain cord; **the only loot with emerald**, which flags it as strange |
| 5.4 | **The Factor's Tally** (amulet) | each kill adds a tally notch; at 10 notches the next hit deals +200% damage and resets | Dropped by the Factor (enemy doc 3.1). If the hero *spared* him, he hands it over instead and says "Count for me." | A tin chit board on a chain, notches scratched in |
| 5.5 | **The Roll's Last Page** (helm slot: a page tucked in a band) | enemies at full health are **Marked** when the hero first sees them | From the Assessor (enemy doc 3.2), spared or not. Read by Haddu: one name on it is crossed out and rewritten (the chapter 3 mystery step) | A torn vellum page in a leather band, with an ash count-mark |
| 5.6 | **Tav's Cut Knot** (ring) | a perfect dodge makes the next attack a guaranteed crit (Keen) | From Tav (characters doc 3.8). Spared: he gives it to Ysa, and she gives it to the hero. Killed: Ysa finds it and keeps it, and the hero only gets it if he asks her. A choice with weight | A scout's knotted cord ring with one cut strand |
| 5.7 | **Heartwood of the Old Thornback** (armour) | taking a hit grows 1 bark stack (max 5, −4% damage taken each); dodging sheds them | From the chapter 1 boss (enemy doc 3.3) | A breastplate of living heartwood that visibly thickens with stacks (a vertex bloom parameter) |
| 5.8 | **Oru's Ledger Page** (amulet) | gold picked up heals 1% per 10 gold | Given by Grandmother Oru when the Tollkeepers' kin are brought home (characters doc 3.9) | A folded ledger page in a waxed pouch, with four household seals |

**The rule for story legendaries:** each can be earned only once per profile, from its story moment. A player who misses the moment (for example by killing instead of sparing) gets the item another way or a different one, never nothing. The choice changes *how* it is gained and what is said, not whether the player is punished.

---

## 6. Relics (the specialists' tools: APPROVED canon, content PROPOSED)

Relics are run items (approved 2026-11-16): they **change how moves work**, not plain stats. They come from bosses (pick 1 of 3), elites, secrets and side quests, with a pool per world. Each is a tool from one of the four specialist branches (APPROVED organisation).
- **Colour rule:** effects are gold (abilities doc §6.3) until the owner decides whether relics carry Astra.
- **Charges:** each relic has charges, refilled at shrines (run currency, approved 2026-11-16).

| Relic | Branch | Look (the tool) | Active (charges) | How it changes the hero's moves | Story purpose |
|---|---|---|---|---|---|
| **Survey Cord** | forest workers | A brass-weighted knotted cord on a wooden reel | Surveyor's Line trip-cord (abilities 3.7), 2 charges | Heavy attacks drag a short cord that **Trips** the first enemy hit | The first relic of chapter 1 (approved 2026-11-25 as "a plain forest worker's survey tool") |
| **Call-Reed** | scouts | A reed whistle wrapped in scout cord | Scout's Call-Reed lure (abilities 3.8), 3 charges | Perfect dodges also lure the attacker's nearest ally away for 2 s | Ysa recognises the cord-wrap: her mother's route-keepers made these |
| **Smoke Bowl** | healers (under scholars) | A small bronze censer bowl, blackened inside | Healer's Smoke Bowl (abilities 3.9), 2 charges | Potions also cure Spore-sick and Burning | Maren knows the herb mix and can refill it at camp |
| **Root Lever** | forest workers | An iron-shod wooden lever, worn smooth | Prises up a slab: a 4 m line of ground pops up as cover for 6 s (1 charge) | Vajra Breaker cracks leave the ground raised as low cover | The tool that opened the flooded stores' channels (chapter 1 mission 3 puzzle) |
| **Weir Key** | forest workers | A big bronze key with a water-wheel bow | Opens and closes specialist water gates; in combat, a 3 s **water burst** that clears Burning and pushes enemies | Dodging through water leaves a slowing wake | Opens shortcuts in the River Steps (World 3) |
| **Record Stylus** | scholars | A bone stylus in a wax tablet case | Writes a mark on an enemy: **Marked** for 10 s (3 charges) | Executions on Marked enemies drop extra gold | Haddu's order's tool. With it, Haddu can finish reading the half-written record (chapter 1 mission 3) |
| **Lantern Hook** | scholars (underground keepers) | A hooked iron lamp pole | Sets down a lantern: a 10 m warm light for 60 s, which **reveals** hidden caches and Hush Knives | Lantern Seam (abilities 3.3) lasts twice as long | The cave resource (the "ghee lamp" idea of the 2026-11-30 brainstorm, made a relic) |
| **Watch Horn** | protectors | A curved horn with a gold mouthpiece | One blast: allied survivors on escort gain **Steadfast**; enemies within 8 m are **Shaken** | Blocking a heavy blow sounds a faint note that briefly Shakes the attacker | The same horns lie broken at the Husk Archers' posts. Bringing one whole back to Torvan, he hangs it at the camp gate |
| **Splint Frame** | protectors (field medics) | A folding wooden splint frame | Revives the hero once at 30% when killed (consumed) | — | A deliberate "second chance" relic. Rare, from secrets only |
| **Seed Satchel** | forest workers | A satchel of labelled seed pockets | Plants a quick thorn hedge (4 m) that blocks a path for 10 s | Coil Step's coil becomes a thorn line that Slows *and* damages | Nesh plants the leftover seeds in her garden: a camp improvement |

**Relic synergies (semi-complex, the build-craft layer):**
1. **Cord + Lever:** the trips from the Survey Cord happen on the Root Lever's raised ground, which knocks enemies off ledges.
2. **Stylus + Watch Horn:** the horn Shakes; Shaken enemies can be Marked for free.
3. **Weir Key + Smoke Bowl:** the water burst spreads the smoke into a 2× area.

Synergies are discovered in play, and Haddu notes each one found in the codex.

**Asset spec for relics:**
- shown in hand during the active animation, and as a pickup on a pedestal;
- 1.5-4k tris; 1K BC/N/ORM;
- a gold-only emissive mask for the active glow;
- icons at 256².

---

## 7. Consumables (4 built, re-skinned with makers; 5 proposed)

| Item | Status | Maker / story | Effect | Look |
|---|---|---|---|---|
| Health potion | built | Maren's tincture | heals (built) | A stoppered clay bottle, a red-brown liquid, a cord seal |
| Astra elixir | built | Maker OPEN: its origin depends on what Astra is (§2A.5), so no NPC brews it yet; it is found, not crafted | Astra charge (built) | A thin glass vial, emerald-bright liquid (allowed: it feeds the hero's Astra) |
| Herb pouch | built (placeholder effect) | Nesh's garden | **New:** cures Spore-sick and Burning, plus Fleet 10 s | A cloth pouch with a herb sprig sticking out |
| Ration | built | camp food | heals over time | Flatbread wrapped in a leaf, tied with grass |
| **Weapon oil** | new | Torvan's | the blade **Burns** on hit for 20 s, and gives off light in caves | A small tin flask; the blade's edge glows orange-gold (not emerald) |
| **Count-ash** | new (Ash Vow, looted) | taken from the Ash Vow | for 15 s, Ash Vow enemies treat the hero as one of them unless he attacks (a stealth tool) | A small vial of grey ash; the hero smears a line on his brow over the mark |
| **Salt cake** | new (Salt Company, looted) | Company trail food | +poise for 30 s (Steadfast against one stagger) | A greyish hard cake in waxed paper with a stamped mark |
| **Toll token** | new (Tollkeeper) | traded from Tamo | pays one toll without gold (Tollkeeper mechanic, enemy doc §4) | A stamped bronze token |
| **Foxfire sap** | new (Rootborn) | gathered from Rootborn | throw: a 5 m patch where Rootborn lose track of the hero for 6 s | A sap-sealed seed pod, glowing faintly |

Each consumable *teaches* something: count-ash teaches the Ash Vow's ways, the salt cake the Company's life, the foxfire sap the Rootborn. That is the world-building inside items.

---

## 8. Materials and the camp economy (where items go after a run)

Four crafting materials, one per faction. Each is spent with one camp NPC. Loot then feeds the hub and the hub feeds loot, which gives the "one more run" pull.

| Material | From | Spent with | On |
|---|---|---|---|
| **Salt-steel scrap** | Salt Company enemies, Company crates | Torvan | re-tempering gear: reroll one affix, or raise a Rare's values (the "gold re-temper at the sanctum" approved 2026-11-30 is the same action at the temple) |
| **Lamp-moss** | Ash Vow enemies, the Wetland spore beds | Maren | potions: more charges, stronger healing, the Spore-sick cure |
| **Heartwood** | Rootborn | Haddu | relic upgrades (a third charge, improved synergies) and reading legendaries |
| **Toll tokens** | Tollkeepers, trade | Tamo | buying a chosen base from a list, rerolling a set piece's slot |

**Gold** (built) stays the run currency, and the echo of the fallen keeps it (built).

**Whether materials survive death is an owner decision (9.5).** Profile-wide materials would be a carried-home meta-currency, and the 2026-11-16 loot decision **rejected** exactly that (option B). The 2026-11-28 change reversed only the rejection of rarity gear. Two ways:
- **Run-only:** materials are lost on death like gold. At the end of a run, the camp NPC turns what was carried home into one service (a reroll, a potion charge). This keeps the approved rule. **Recommended.**
- **Profile-wide:** materials survive death. This reverses an approved decision, and the owner must say so.

Toll tokens are one item with two uses: spend one at a crossing (§7), or trade a handful to Tamo.

---

## 9. For the owner (each with my recommendation)

1. **Weapon slot = fittings for the black sword** (hilt, guard, grip, pommel), not other swords? **Recommended: yes.** It keeps the canon sword and still gives weapon loot.
2. **Every item has a maker,** with a codex page per maker read by Haddu? **Recommended: yes.** This is the main story-integration idea.
3. **The Gatekeeper's Watch makes Husk Archers hesitate?** It touches the OPEN question of recognition. **Recommended: yes, as an unexplained 0.5 s hesitation only.**
4. **Story legendaries (5.4-5.8)** given by NPC choices? **Recommended: yes.** Spare-or-kill choices then change what you get and what is said, never whether you get something.
5. **Four crafting materials, one per faction and NPC?** **Recommended: yes, as run-only** (§8). Making them survive death would reverse the approved 2026-11-16 rejection of a carried-home meta-currency (option B), and that is the owner's call.
6. **Count-ash (a stealth consumable)** may need a simple stealth system (enemies ignore the hero). **Recommended: later**, after the Ash Vow enemies exist.
7. **Astra-linked items have no maker yet** (the Keeper's Lamp set, Astra Weave, the Astra elixir), because whether the specialists or the forest knew Astra is OPEN. **Recommended:** keep them as "maker unknown" until the owner decides what Astra is.

---

## 10. Asset and texture production list (for later)

| Group | Count | Mesh budget | Textures | Notes |
|---|---|---|---|---|
| Sword fittings (5 bases × 4 parts) | 20 | 1-3k tris | 1K BC/N/ORM | one shared atlas per maker (5 atlases of 2K) saves memory |
| Armour bases | 5 | 8-15k | 2K | skinned to the hero skeleton; clearance per body |
| Helm bases | 5 | 2-6k | 1K | forehead mark always visible |
| Amulets and rings | 10 | 0.3-0.8k | 512² | icon-led |
| Set pieces (4 sets × 4) | 16 | per slot | 2K | own meshes, set motif decal `T_SetMotif_<set>` 512² |
| Legendaries | 8 | own meshes | 2K | emissive inlay mask |
| Relics | 10 | 1.5-4k | 1K | gold emissive mask |
| Consumables | 9 | 0.2-1k | 512² | held-in-hand version plus pickup |
| Icons | ~80 | — | 256² PNG | one render rig in Blender: dark cloth background, 3-point light, a tier rim |
| Master materials | 2 | — | — | `M_Gear_Master` (tier switches), `M_Relic_Master` (gold glow) |

**How they get made:** modelled in Blender with the house kit scripts (as `build_highland_kit.py`), baked with `bake_and_pack_ue5.py` (now baking each asset alone), imported by a `gear_import.py` like `highland_kit_import.py`, and mounted on sockets. Texture memory is the constraint (the 4 GB GPU; the packaged build is already 0.5 GB over budget, C70), so the 1K and 512² sizes above are deliberate.
