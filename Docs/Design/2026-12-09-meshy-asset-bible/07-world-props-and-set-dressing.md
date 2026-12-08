# 07. World props and set dressing: world 1 and the hill city

**Status:** PROPOSED asset specs. Names are PLACEHOLDER. The look comes from the dark forest direction: misty teal, obsidian and gold ruins, pockets of warm lamp light.

**What Meshy is for here:**
- **Use Meshy for** **unique, story-carrying props**: memorials, carts, scales, shrines, signs.
- **Not for modular architecture** (walls, floors, stairs, arches). The owner's Blender kits stay the layout source (Meshy final art comes later, memory "Meshy final art"). Meshy cannot hit exact module sizes.
- **Not for ground, rocks and plants:** CC0 ground and foliage stay (owner look rule).
- Hero ruin pieces (section 6) are the exception: one-off set pieces, not modules.

## Defaults for props
- **Meshy:** text-to-3D for generic props, image-to-3D for story props; triangle remesh to the target (1-8k); PBR 1-2K.
- **UE:**
  - pivot at the bottom centre;
  - simple collision (boxes or convex) made in UE;
  - **Nanite on** for static props over 2k tris on PC (check against the 30 FPS budget), and an LOD chain for mobile later.
- **Negative:** the shared negative (01 §5.4) + `emerald green, deity statue, idol, religious symbol, offerings, flowers garland, text, letters`.
- **Image prompt:** the subject (the Look), then the **PROP-SHEET** block, then IMAGE-NEGATIVE.
- **Text is always a decal.** Chalk, tallies, signs and stamps are image-editor textures (`DM_*`).

---

## 1. Hill city: the street, the sunken courtyard, the stair (P1 slice)

### SM_City_Memorial_Capped and SM_City_Memorial_Bare · P1
- **Story:**
  - Seven memorials of **fallen wood** (an APPROVED custom, "the Fallen Wood") stand on the lip of the sunken courtyard, for the seven who died.
  - **Something keeps them upright** (the Owing One).
  - In "Twelve Kilos", Pell took their **cast bronze caps**, leaving **bare dowels**.
- **Look:**
  - a post of weathered fallen wood (grey `#6E665A`, its bark long gone, natural branch shape kept), 90-120 cm tall and 10-14 cm thick;
  - set in a small cairn of stones;
  - a **cast bronze cap** (`#7A5A32`, verdigris `#4E7F6E`) shaped like a closed leaf bud, 9 cm, on a wooden dowel at the top;
  - a **knotted cord** tied below the cap (repaired many times);
  - moss at the base;
  - the wood worn smooth where hands straightened it.
- **_Bare:** the same post with the cap gone, the **dowel showing** and a pale ring where the cap sat.
- **Crooked variant:** set it in UE by rotating the mesh (the later-run state); no new mesh.
- **3D prompt:**
  ```
  Memorial post of weathered grey fallen wood 110 cm with natural branch shape and no bark, set in a small cairn of stones, a cast bronze cap shaped like a closed leaf bud on top with green verdigris, a knotted cord tied below the cap, moss at the base, wood worn smooth by hands, dark mythic fantasy, weathered realistic PBR, game prop, single object, no background
  ```
- **Settings:** 2.5k tris, 1K. Generate 3 shape variants (`_A`, `_B`, `_C`) with the same cap. Make `_Bare` in Blender by deleting the cap and exposing the dowel.

### SM_Prop_BronzeCaps · P1
- Pell's pile: **nine** bronze leaf-bud caps on a folded cloth (the cloth `#9C8A66`); grit on the cloth. 2k tris.

### SM_Prop_BalanceScale · P1
- **Look:**
  - a **merchant's beam balance** on a tripod stand, 90 cm tall;
  - an iron beam (`#26262A`) and two hanging bronze pans on chains;
  - **a cloth thrown over one pan** (it hides the caps);
  - a Company stamp on the beam (a decal);
  - a set of bell weights in a wooden box beside it (a separate prop, `SM_Prop_WeightBox`).
- **Chains:** the pan chains are a UE cable or a Blender rebuild if Meshy fuses them.
- **3D prompt:**
  ```
  Merchant beam balance scale on a wooden tripod stand 90 cm tall, black iron beam, two hanging bronze pans on short chains, a dusty cloth draped over one pan, dark mythic fantasy, weathered realistic PBR, game prop, single object, no base, no background
  ```
- **Settings:** 3k tris, 1K.

### SM_Prop_TallyStick · P1
- A **Company tally stick**: a 40 cm squared pine stick with **cut notches**, one notch **crossed out**, and a split end. 400 tris. It is also on Pell (05).

### SM_Prop_LootSack · P1 and SM_Prop_PryBar · P1
- **Loot sack:** a coarse hemp sack, half full, the neck tied with rope, a torn corner showing a bronze edge. 1.5k tris.
- **Pry bar:** reuses SM_Wpn_PryBar (04). It is dressing in 03's bone piles.

### SM_City_TempleStairChalk · P1 (decal set)
- `DM_Hall_ChalkTally` (03) and `DM_City_LooterMarks`: crude arrows and a "keep out" scrawl in outsider script, on the stair risers. Image-editor textures in chalk white `#E6E1D3`.

### SM_City_LatticeScreen · P2
- A carved stone **lattice window screen** (lime plaster stone `#B9B2A0`), 100 × 150 cm, with a pattern of interlocking leaves and knots; **one corner broken out**. 6k tris. **Negative extras:** `religious pattern, figures`.

### SM_City_WaterJar · P2 and SM_City_RopeRepair_Set · P2
- **Water jar:** a large clay jar (80 cm) with a cracked lip, beside courtyard doors.
- **Rope repairs:** 3 small meshes of knotted rope wraps to put on cracked pillars and hangings, the Owing One's crude repairs: the hall motif carried into the street, so the player feels the caretaker before the hall. 500 tris each.

---

## 2. Shrines, lamps and stands (P1 for the slice loop)

### SM_Shrine_ForecourtLamp · P1
- **Use:** the boss's "second wind" returns the hero to the **forecourt lamp** (Decisions.md, 2026-12-09); the shrines refill relic charges.
- **Look:**
  - a **tall stone lamp pillar**, 210 cm: a square obsidian-stone shaft (`#15171A`) with a worn gold-inlay band of leaves (`#A9803A`) two-thirds up;
  - a **shallow bronze lamp dish** on top with several wick spouts (`#7A5A32`, soot-black inside);
  - a stepped stone base with moss;
  - oil stains running down one side.
  - **No idol, niche figure or symbol.**
- **3D prompt:**
  ```
  Tall square black stone lamp pillar 210 cm, a worn gold inlay band of carved leaves two thirds up, a shallow bronze oil lamp dish with several wick spouts on top, soot inside the dish, oil stains running down one side, stepped stone base with moss, dark mythic fantasy, weathered realistic PBR, game prop, single object, no flame, no background
  ```
- **Settings:** 4k tris, 2K. The flames are Niagara. Socket `flame_01-05`.
- **Variant:** `MI_ForecourtLamp_Lit` (warm emissive in the dish).

### SM_Prop_RelicStand · P1
- **Look:**
  - a **work-stand**, not an altar: a waist-high (95 cm) teak stand with a slanted top and a bronze cradle, the kind a worker sets a tool on;
  - worn hand-marks;
  - a hanging cord hook;
  - the relic is shown on it.
- **3D prompt:**
  ```
  Waist-high wooden work stand 95 cm, dark teak, slanted top with a small bronze cradle for a tool, worn hand marks, a cord hook on the side, dark mythic fantasy, weathered realistic PBR, game prop, single object, no background
  ```
- **Settings:** 2k tris.
- **Variant:** `SM_Prop_SurveyStand` (P2), a tripod version for the side quest's turning instrument (06, R3).

### SM_Prop_StoneLamp_Small · P1
- A knee-high ruin lamp (60 cm), a stone post with a lamp dish, for path lighting toward side quests (the living-world rule: paths lead somewhere). 1.5k tris.

### SM_Prop_HangingLamp · P2
- A bronze lattice **hanging lamp** (30 cm) on a short chain, for the city and the camp. 1.5k tris.

---

## 3. Salt Company: carts, crates, camps (world 1)

### SM_Company_Cart · P1
- **Look:**
  - a **two-wheeled haul cart**, 300 × 150 × 140 cm: rough pine (`#9A7A50`) with **oil-black iron** fittings and studs;
  - spoked wheels, one wheel with a split rim bound in rope;
  - **loaded with salvage**: a bronze bell, a carved door panel, roof tiles;
  - the **cart door is missing** (it became the Shield Raider's shield: a story link);
  - chalk tallies on the side (a decal);
  - shafts down.
- **3D prompt:**
  ```
  Two-wheeled wooden haul cart 300 cm, rough pine planks with black iron fittings and studs, spoked wheels, one wheel rim split and bound with rope, missing rear door, loaded with salvage: a bronze bell, a carved wooden door panel, stacked roof tiles, shafts resting on the ground, dark mythic fantasy, weathered realistic PBR, game prop, single object, no animal, no background
  ```
- **Settings:** 8k tris, 2K. **Separate:** the salvage load (`SM_Company_CartLoad`), so the cart can be empty.
- **Variant:** `_Burnt` (the Ash Vow attacked it; P2).

### SM_Company_Barrel · P1
- An oil-black iron-hooped barrel (90 cm), a tar drip, the Company stamp. 1.5k tris.

### SM_Company_SalvagePile_A / _B · P1
- Heaps of **kingdom metal stripped for weight**: bronze lamp parts, door rings, broken gold-leafed panels, bent hinges, sorted into hemp sacks. 6k tris each.
- **Story:** the Company buys **weight, not meaning**.
- **3D prompt:**
  ```
  Heap of salvaged old metal, bronze lamp parts, iron door rings, broken gold-leafed wood panels, bent hinges, partly in open hemp sacks, dark mythic fantasy, weathered realistic PBR, game prop, single object, no background
  ```

### SM_Company_Tent · P1
- An A-frame **oiled-canvas tent** (`#5E5A4E`) on rough poles, guy ropes, patched with a stolen kingdom cloth (an indigo square). 4k tris.

### SM_Company_Banner · P1
- A **hemp banner** (`#9C8A66`) on a pole, with the Company stamp painted in rust red (`#7A3E1E`, a decal), frayed. A cloth card mesh. 1k tris.

### SM_Company_TallyBoard · P2 (the Factor's keep)
- **Story:** the Factor's **tally board**: every crate pays down his family's debt; **family tokens are nailed above it**.
- **Look:** a 200 × 120 cm plank board on two posts, covered in chalked tally columns (a decal), nails with three wooden family tokens hanging, a chalk lump on a string. 3k tris.

### SM_Company_PlateRack · P2
- A drying rack of poles with **Thornback bark plates** hung to dry (a set-up for the Old Thornback), and a **broken Breaker helm** at its foot. 4k tris.

### SM_Sign_CompanyBoard · P1
- A crude plank sign nailed to a post: outsider-script chalk (a decal), a painted arrow. 800 tris.

---

## 4. The kingdom's working world (survey, watch posts, waymarks)

### SM_Prop_SurveyRod · P1
- **Story:** forest workers' **survey rods** still stand where the work stopped mid-task (chapter 1: "the works stopped mid-task").
- **Look:** a 200 cm wooden rod (`#4A3220`) painted in **alternating ochre and indigo bands** every 20 cm (faded and flaked), a bronze ferrule tip driven into the ground, a knotted cord tied at the top running to the next rod.
- **3D prompt:**
  ```
  Wooden surveying rod 200 cm painted in alternating faded ochre and indigo bands every 20 cm, flaking paint, bronze ferrule tip, a knotted cord tied near the top, dark mythic fantasy, weathered realistic PBR, game prop, single object, upright, no background
  ```
- **Settings:** 600 tris, 512². The cord between rods is a UE cable.

### SM_Prop_WatchPost · P1
- **Story:** every Husk Archer stands at a **real old watch post** (roster §2.1).
- **Look:** a 250 cm squared teak post with **notches cut down one face** (the watches kept), a bronze bracket for a signal horn, and the **fallen horn** (a separate prop `SM_Prop_SignalHorn`: a curved bronze horn, 60 cm, dented) lying at its foot; a rotted rope; roots climbing the post.
- **Settings:** 2.5k + 1.5k tris.

### SM_Sign_KingdomWaymark · P2
- A knee-high stone waymark (`#2A2C2E`) with a carved **route-knot** pattern (not text) and a worn gold-leaf band. 1.5k tris.

---

## 5. Camp (P2 unless the camp is in the slice; decision S1)

| ID | Look | Tris |
|---|---|---|
| SM_Camp_Forge | Torvan's forge: a clay-and-stone hearth, a skin bellows, an anvil on a stump, quench trough; Company scrap hidden under sacking (his secret) | 8k |
| SM_Camp_CookPot | Maren's big blackened iron pot on a tripod; a ration basket and knotted tally cord beside it | 3k |
| SM_Camp_Tent | a lean-to of forest cloth over poles, patched with outsider wool | 3k |
| SM_Camp_GardenBed | Nesh's raised garden bed: a woven-stick edge, seedlings, a trowel stuck in the soil | 3k |
| SM_Camp_RollBoard | a board where Haddu will start the camp roll (side quest outcome); empty at first | 2k (P3) |
| SM_Prop_HadduNotebook | a small bark-page notebook bound with cord, a weather sketch on the open page (a decal) | 800 |
| SM_Prop_FishBasket | a woven fish basket with river fish (Moti's family) | 1.5k |

The prompt pattern for the camp rows is `[look], dark mythic fantasy, weathered realistic PBR, game prop, single object, no background`. Hex values come from 01 §3 (camp survivors).

---

## 6. Hero ruin pieces (one-offs; obsidian and gold)

### SM_Ruin_InlayStele · P2
- A standing slab of **black obsidian stone** (`#15171A`, sheen `#2A2F35`), 260 cm, cracked across; a **worn gold inlay band** of leaves and roots; **no figures, no text**; moss in the crack; a fallen chip at its foot. 5k tris.

### SM_Ruin_BrokenPillar · P2
- An obsidian pillar drum with a gold-leafed capital band, snapped at 180 cm, a root growing through the break. 5k tris.

### SM_Ruin_FallenCapital · P2
- The fallen top of that pillar lying on its side, half buried, with gold catching the light. 4k tris.

---

## ID | priority (this file)

| ID | Pri |
|---|---|
| SM_City_Memorial_Capped (A/B/C) | P1 |
| SM_City_Memorial_Bare (Blender) | P1 |
| SM_Prop_BronzeCaps | P1 |
| SM_Prop_BalanceScale | P1 |
| SM_Prop_WeightBox | P1 |
| SM_Prop_TallyStick | P1 |
| SM_Prop_LootSack | P1 |
| DM_City_LooterMarks (decal) | P1 |
| SM_Shrine_ForecourtLamp | P1 |
| SM_Prop_RelicStand | P1 |
| SM_Prop_StoneLamp_Small | P1 |
| SM_Company_Cart | P1 |
| SM_Company_CartLoad | P1 |
| SM_Company_Barrel | P1 |
| SM_Company_SalvagePile_A / _B | P1 |
| SM_Company_Tent | P1 |
| SM_Company_Banner | P1 |
| SM_Sign_CompanyBoard | P1 |
| SM_Prop_SurveyRod | P1 |
| SM_Prop_WatchPost | P1 |
| SM_Prop_SignalHorn | P1 |
| SM_City_LatticeScreen | P2 |
| SM_City_WaterJar | P2 |
| SM_City_RopeRepair_Set | P2 |
| SM_Prop_SurveyStand | P2 |
| SM_Prop_HangingLamp | P2 |
| SM_Company_TallyBoard | P2 |
| SM_Company_PlateRack | P2 |
| SM_Sign_KingdomWaymark | P2 |
| SM_Camp_Forge | P2 (S1) |
| SM_Camp_CookPot | P2 (S1) |
| SM_Camp_Tent | P2 (S1) |
| SM_Camp_GardenBed | P2 (S1) |
| SM_Prop_HadduNotebook | P2 |
| SM_Prop_FishBasket | P2 |
| SM_Ruin_InlayStele | P2 |
| SM_Ruin_BrokenPillar | P2 |
| SM_Ruin_FallenCapital | P2 |
| SM_Camp_RollBoard | P3 |
