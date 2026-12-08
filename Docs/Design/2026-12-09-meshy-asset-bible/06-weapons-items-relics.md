# 06. Weapons, items, relics, consumables, chests and pickups

**Status:** PROPOSED asset specs. **Names are PLACEHOLDER.**
- The loot system is built: 5 slots, 5 tiers, 3 legendary powers, 2 sets, 4 consumables, 5 run pickups (items doc §0).
- **Relics are the specialists' tools** (APPROVED). Why they carry power is OPEN.
- **The relic effect colour is gold** until the owner decides about Astra.

**Where the other weapons are:**
- the hero's greatsword, scabbard and sword fittings: **02**;
- every enemy weapon: **04**;
- the boss's claws and ball: **03**.

**Release scope** (Decisions.md, 2026-12-09): worlds 1-2, **4 relics, 3 legendaries**.

**VERIFY:**
1. **Which 3 legendaries ship.** The cut removes "5 of 8 story legendaries". This file assumes the three **built** powers survive (Executioner's Oath, Breaker's Weight, Astra Weave). Confirm with the main session.
2. **The relic table** in items doc §6 was read only to its first row (Survey Cord). Relics R3 and R4 below are **slots** to be matched to that table, not new names.
3. **Ghee lamp, weapon oil and "medallions"** came from the task list. They were not found in the files read, so check what they do in code or design before generating.

## Defaults for small items
- **Meshy:** text-to-3D (or image-to-3D for hero items); triangle remesh to the target; PBR 1K (2K for Legendary and Relic).
- **Pivot** at the bottom centre. Scale in real cm.
- **Icons:** 256² renders on dark cloth with a three-point light and the tier-colour rim (items doc §3.5). Render them in UE from the final mesh.
- **Negative:** the shared negative (01 §5.4) + `emerald green` (except the Astra items) + `gems, glowing aura, magic runes, religious symbol, ritual offering`.
- **Image prompt:** the subject (each item's look), then the **PROP-SHEET** block, then IMAGE-NEGATIVE.

---

## 1. Relics (4 for release) · the specialists' tools

**Rules:**
- A relic is a **working tool**, worn by real use, with no jewels or runes.
- It must read as a tool in the hand at 3 m and on a pedestal at 8 m.
- Each has a small **gold** highlight (relic effects are gold): a brass part or a gold-leafed mark. **The glow is VFX, never the mesh.**
- **UE:** `hand_r_relic` socket on the hero for the use animation; pickup display on the relic stand (07, SM_Prop_RelicStand).

### R1. SM_Relic_SurveyCord · P1 · forest workers
- **Approved:** the first relic of chapter 1, "a plain forest worker's survey tool" (2026-11-25).
- **Look:**
  - a **wooden reel** (oiled teak `#4A3220`, 14 cm across, with a turned handle) wound with **knotted hemp cord** (`#9C8A66`);
  - knots every hand-span, some dyed in faded ochre and indigo (distance markers);
  - **a brass plumb weight** (`#B08A42`, 6 cm, pear-shaped, worn bright) hanging from 20 cm of loose cord;
  - fingerprints rubbed into the reel's sides;
  - a small carved worker's mark on the handle (a decal, not a religious sign).
- **3D prompt:**
  ```
  Wooden survey reel 14 cm wide with a turned handle, wound with knotted hemp cord, some knots dyed faded ochre and indigo, a pear-shaped brass plumb weight hanging on a short loose cord, oiled teak worn smooth by hands, dark mythic fantasy, weathered realistic PBR, game prop, single object, no hand, no base, no background
  ```
- **Image subject:** the look above, with the cord's knots legible as distance markers. Callouts: the plumb weight, the reel side, a dyed knot.
- **Settings:** 3k tris, 2K. The loose cord is a separate 2-bone strip or a UE cable.
- **Variant:** `MI_SurveyCord_Charged` (the brass catches a gold rim light; VFX-driven).

### R2. SM_Relic_RootHook · P1 · root-workers (the Rootkeepers' kind of work; PLACEHOLDER division name)
- **Story:** the one tool left in the Owing One's tool roll in the sanctum (file 12 §6). PROPOSED as the boss's relic reward; the Game Director decides if the boss gives one.
- **Look:**
  - the **same tool family as the boss's claws**, but whole and cared for: a curved iron root-hook, 38 cm, with a notch on the inner curve for gripping roots;
  - a **heartwood handle** (`#6B4A2B`) bound with copper wire;
  - **lightly** rusted, oiled; kept wrapped;
  - a thin gold-leaf band at the collar (the relic gold).
  - When the player compares it with the claws, it says: *this is what they were.*
- **3D prompt:**
  ```
  Curved iron root hook tool 38 cm with a notch on the inner curve, heartwood handle bound with copper wire, thin gold band at the collar, lightly rusted and oiled, well cared for, dark mythic fantasy, weathered realistic PBR, game prop, single object, no hand, no base, no background
  ```
- **Settings:** 2.5k tris, 2K. It also sits in SM_Sanctum_ToolRoll (03).

### R3. SM_Relic_SLOT3 · P2 · "the turning survey instrument" (VERIFY)
- **Source:** side quest file 11 (around line 205): a survey tool on a stand that **keeps turning** and "stops turning when it comes off the stand" (the "tools still turn" thread).
- **Match:** it may be the items doc's second relic. Match it to items doc §6.
- **PROPOSED look if it is new:**
  - a bronze sighting instrument (`#7A5A32`) the size of a hand-lamp: two nested rings and a pointer arm on a wooden base peg;
  - a worn gold pointer tip;
  - green verdigris in the grooves.
- **3D prompt:**
  ```
  Small bronze surveying instrument, two nested rotating rings and a pointer arm on a wooden base peg, verdigris in the grooves, worn gold pointer tip, dark mythic fantasy, weathered realistic PBR, game prop, single object, no base platform, no background
  ```
- **UE:** the rings are separate meshes for the rotation.
- **Owner check:** this must not read as an astrolabe or a religious instrument.

### R4. SM_Relic_SLOT4 · P2 · (match items doc §6)
- No name is invented here.
- **Template:** `[branch]'s [plain work tool noun], [material: wood/bronze/iron/cord], [one sign of long use], [one small gold part], dark mythic fantasy, weathered realistic PBR, game prop, single object, no hand, no base, no background`.
- **Branch candidates** (the four specialist branches, APPROVED organisation). Use whichever branch the table's relic belongs to:
  - forest workers: survey and cutting tools;
  - root-workers: hooks, augers, binding pegs;
  - knowledge keepers: a stylus, a record press, a seal roller (no text);
  - the fourth branch.

---

## 2. Legendaries (3 for release; VERIFY the three)

Each has its **own mesh** (tier rule, items doc §2), with soft pale-gold glow on its inlay (`#F2E2B0`, white core; an emissive mask).

### L1. SM_Leg_ExecutionersOath (amulet) · P2
- **Story:** the oath-cord of the levy's last captain.
- **Look:**
  - a **braided cord of gold and black threads** (`#A9803A` and `#15171A`), 50 cm loop;
  - one small **obsidian blade-shaped bead** (4 cm, chipped edge) at the front;
  - two gold end-caps;
  - the bead glows on executions (an emissive mask on the bead's edge).
- **3D prompt:**
  ```
  Braided necklace cord of gold and black threads with a single small chipped obsidian blade-shaped bead and two small gold end caps, dark mythic fantasy, weathered realistic PBR, game prop, single object, laid flat, no base, no background
  ```
- **Settings:** 800 tris, 1K. A gear-screen close-up mesh; it shows on `chest_amulet` in close-ups only.

### L2. SM_Leg_BreakersWeight (sword pommel fitting) · P2 (needs decision 9.1)
- **Story:** a Salt Breaker's pommel weight, forge-welded from a door ring.
- **Look:**
  - a **huge riveted iron pommel ball** (9 cm) with an iron door ring welded through it;
  - a short chain stub;
  - one **red trade-glass** inset (`#9E1B14`);
  - pale-gold glow in a single filed groove.
- **3D prompt:**
  ```
  Oversized riveted iron sword pommel ball 9 cm with an old iron door ring welded through it, short chain stub, one red glass inset, a filed groove around it, dark mythic fantasy, weathered realistic PBR, game prop, single object, no blade, no base, no background
  ```
- **Settings:** 1.5k tris, 2K; snaps to `socket_pommel` (02).

### L3. SM_Leg_AstraWeave (ring) · P2
- **Story:** an unknown maker; Haddu cannot read it. **The only loot with emerald.**
- **Look:** a ring of **plain undyed cord** (`#CBB994`, 2.2 cm), knotted, with **one emerald thread** (`#1FAF63`, emissive `#3CFF8F`) woven through it.
- **3D prompt:**
  ```
  Simple finger ring of plain undyed knotted cord with a single bright green thread woven through it, dark mythic fantasy, realistic PBR, small game prop, single object, no hand, no base, no background
  ```
- **Negative:** do **not** add emerald to the negative for this one item.
- **Settings:** 500 tris, 1K; the emerald thread is an emissive mask.

---

## 3. Set jewellery and maker amulets and rings

**Set pieces, own meshes, with the teal-white set motif `#BFEDE6`: P2.**
- **SM_Set_LanternToken** (Gatekeeper's Watch amulet): a bronze disc with a gate-and-lantern mark.
- **SM_Set_PostRing** (Gatekeeper's Watch ring): a bronze band with a tiny gate.
- **SM_Set_LampPendant** (Keeper's Lamp amulet): a dark-bronze ring with a small flame shape inside.
- **SM_Set_WickRing** (Keeper's Lamp ring): a twisted wick-cord ring with a bronze bead.
- 300-800 tris, 512² textures.
- Prompt pattern:
  ```
  [object] small jewellery game prop, [material], [motif], worn by use, dark mythic fantasy, realistic PBR, single object, no base, no background
  ```

**Maker bases (Common to Rare via material instances): P2** for Kingdom, Salt Company, Ash Vow and Rootborn; **P3** for Tollkeeper. From items doc §3.4-3.5:

| Amulets | Rings |
|---|---|
| SM_Amulet_RenewalToken (a gold disc stamped with a year mark, as a decal) | SM_Ring_RouteKnot (a knotted cord) |
| SM_Amulet_TallyChit (a stamped tin chit on a chain) | SM_Ring_SignetOfWeight (heavy steel, a scale stamp) |
| SM_Amulet_AshVial (a tiny grey vial) | SM_Ring_CountRing (grey, one notch) |
| SM_Amulet_SeedLocket (a hollow nut, faint glow) | SM_Ring_RootRing (a root grown into a ring) |
| SM_Amulet_TollToken (P3) | SM_Ring_KinRing (P3, four twisted wires) |

---

## 4. Consumables

The 4 built consumables are **P1**: they are in the slice's loop.

### C1. SM_Item_HealthPotion · P1
- **Look:**
  - a small **round clay flask** (`#8E5A3A` terracotta, 12 cm) with a narrow neck;
  - a **wax-sealed cork** (`#B8A070`) tied with red-brown cord;
  - a herb sprig tucked under the cord;
  - the liquid is not visible (no glass, no glowing liquid);
  - glaze drips at the shoulder.
- **3D prompt:**
  ```
  Small round terracotta clay flask 12 cm with a narrow neck, wax-sealed cork tied with red-brown cord, a dried herb sprig tucked under the cord, glaze drips on the shoulder, dark mythic fantasy, weathered realistic PBR, game prop, single object, no base, no background
  ```
- **Settings:** 1k tris, 1K.

### C2. SM_Item_AstraElixir · P1 (Astra item: emerald allowed)
- **Look:**
  - a **slim dark-glass vial** (`#15171A` glass, 10 cm) in a bronze cage of thin wire;
  - an emerald glint inside (an emissive mask on an inner cylinder, `#3CFF8F`, low);
  - a bronze stopper.
- **3D prompt:**
  ```
  Slim dark glass vial 10 cm held in a cage of thin bronze wire, bronze stopper, a faint green liquid visible inside, dark mythic fantasy, realistic PBR, game prop, single object, no base, no background
  ```
- **Settings:** 1k tris, 1K.

### C3. SM_Item_HerbPouch · P1
- A small **leather pouch** (`#5A3E28`) tied with a drawstring, with dried leaves and stems poking out of the top; a herb stain on the leather. 800 tris.

### C4. SM_Item_Ration · P1
- A **bundle wrapped in a banana-type leaf** (dried, `#6E6A3A`), tied with twine, with a flatbread edge showing. 600 tris.
- **Negative extras:** `sandwich, modern packaging`.

### C5. SM_Item_GheeLamp · P2 (VERIFY its use)
- A **plain small clay oil lamp** (8 cm, a shallow dish with a pinched spout), soot on the spout, an oil stain.
- **Not a ritual object.** No offerings, flowers or icons.
- The flame is Niagara. 500 tris.
- **3D prompt:**
  ```
  Small plain clay oil lamp, shallow round dish with a pinched spout, cotton wick in the spout, soot on the spout and an oil stain on the rim, dark mythic fantasy, weathered realistic PBR, game prop, single object, no flame, no base, no background
  ```

### C6. SM_Item_WeaponOil · P2 (VERIFY its use)
- A **squat ceramic oil jar** (9 cm, dark-brown glaze `#3A2A1E`) with a cloth stopper and an oily rag tied round the neck. 700 tris.

---

## 5. Chests and caches

### SM_Chest_Common · P1
- **Look:** a **kingdom storage chest**, 80 × 50 × 50 cm, of dark teak with bronze corner straps (`#7A5A32`) and a simple hasp; a carved leaf band on the lid; moss on the lid; one cracked plank.
- **Separate:** the lid (`SM_Chest_Common_Lid`) for the open animation. Pivot at the hinge line.
- **3D prompt:**
  ```
  Wooden storage chest 80 cm, dark teak planks with bronze corner straps and a simple hasp, a carved leaf band along the lid, moss on the lid, one cracked plank, dark mythic fantasy, weathered realistic PBR, game prop, single object, closed, no base, no background
  ```
- **Settings:** 3k tris, 2K.
- **Variants:** `MI_Chest_Rare` (gold inlay mask on the leaf band) and `MI_Chest_Set` (teal-white inlay).

### SM_Chest_Boss · P1
- **Look:** a larger chest, 110 × 60 × 60 cm, in black obsidian-stone panels set in a bronze frame (`#15171A` and `#A9803A`); a heavy ring pull on the front; a knotted-rope relief on the lid (it matches the Owing Seat's knot band: a hall object).
- **Separate:** the lid. 5k tris, 2K.

### SM_Crate_Company (cache) · P1 (shared with 07)
- A Salt Company **crate**: rough pine slats (`#9A7A50`), oil-black iron corners, **chalked tally** strokes (a decal), the stamp `DM_Company_Stamp`, and a rope handle; a pry-bar dent. 2k tris.
- **Variant:** `_Open` (the lid off, straw inside).

### SM_StashChest · P2
- The camp stash chest (built feature): an old chest **mended by Torvan** with new iron straps over old bronze. 3k tris.

---

## 6. Pickups and run currency

**Rule:** pickups are **physical objects**, with the colour beam as VFX (tiers are built). Each sits on the ground at 15-25 cm scale and must read from 8 m by silhouette.

| ID | Pickup | Look | Pri |
|---|---|---|---|
| SM_Pickup_Health | Health | a small clay healing jar, the potion's little cousin, with a red-brown cord | P1 |
| SM_Pickup_AstraCharge | Astra charge | a **shard of dark glass with an emerald core** (an Astra item: emerald allowed), 10 cm | P1 |
| SM_Pickup_Might | Might | a **bronze weight** (a market weight, bell-shaped) with a cord loop | P1 |
| SM_Pickup_Swiftness | Swiftness | a **feather-and-cord charm**: three grey feathers bound to a bead | P1 |
| SM_Pickup_Ward | Ward | a **small woven-cane disc** (a palm-sized shield) with a bronze boss | P1 |
| SM_Pickup_GoldPile | gold (run currency) | a scatter of **square-holed bronze-gold coins** with a torn cloth purse | P1 |
| SM_Pickup_GoldCoin | a single coin (spray) | a square-holed coin, 2.5 cm | P1 |
| SM_Item_Medallion | medallion (VERIFY: bounty token?) | PROPOSED: an **oval bronze medallion** stamped with a worker's mark, on a cord | P2 |

- Pickups are 300-1.5k tris, 512²-1K. The text-to-3D prompt pattern is `[look], small game prop, dark mythic fantasy, weathered realistic PBR, single object, no base, no background`.
- **Negative extras:** `floating, glowing orb, crystal, gem` (except Astra, which may glow).
- **The echo of the fallen** (the gold echo) is VFX on the hero's silhouette. No Meshy asset.

---

## ID | priority (this file)

| ID | Pri |
|---|---|
| SM_Relic_SurveyCord | P1 |
| SM_Relic_RootHook | P1 |
| SM_Item_HealthPotion | P1 |
| SM_Item_AstraElixir | P1 |
| SM_Item_HerbPouch | P1 |
| SM_Item_Ration | P1 |
| SM_Chest_Common | P1 |
| SM_Chest_Boss | P1 |
| SM_Crate_Company | P1 |
| SM_Pickup_Health | P1 |
| SM_Pickup_AstraCharge | P1 |
| SM_Pickup_Might | P1 |
| SM_Pickup_Swiftness | P1 |
| SM_Pickup_Ward | P1 |
| SM_Pickup_GoldPile | P1 |
| SM_Pickup_GoldCoin | P1 |
| SM_Relic_SLOT3 | P2 (VERIFY) |
| SM_Relic_SLOT4 | P2 (VERIFY) |
| SM_Leg_ExecutionersOath | P2 |
| SM_Leg_BreakersWeight | P2 (decision 9.1) |
| SM_Leg_AstraWeave | P2 |
| SM_Set_LanternToken | P2 |
| SM_Set_PostRing | P2 |
| SM_Set_LampPendant | P2 |
| SM_Set_WickRing | P2 |
| SM_Amulet_RenewalToken | P2 |
| SM_Amulet_TallyChit | P2 |
| SM_Amulet_AshVial | P2 |
| SM_Amulet_SeedLocket | P2 |
| SM_Ring_RouteKnot | P2 |
| SM_Ring_SignetOfWeight | P2 |
| SM_Ring_CountRing | P2 |
| SM_Ring_RootRing | P2 |
| SM_Item_GheeLamp | P2 (VERIFY) |
| SM_Item_WeaponOil | P2 (VERIFY) |
| SM_StashChest | P2 |
| SM_Item_Medallion | P2 (VERIFY) |
| SM_Amulet_TollToken | P3 |
| SM_Ring_KinRing | P3 |

**Owner decisions:** I1, which 3 legendaries ship. I2, match relics R3 and R4 to the items doc §6 table. I3, what the ghee lamp, weapon oil and medallions are for. I4, is the Root-Hook the boss's relic reward (the Game Director's call)?
