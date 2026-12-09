# 05. NPCs and survivors

**Status:** PROPOSED asset specs. **Every name is PLACEHOLDER.** Roles and story details come from the design round, files 10 and 11 (read by search only).
**VERIFY before generating:** appearances were **not** described in the files read. Everything visual here is PROPOSED. Check it against `Nagara/Narrative/2026-12-01-characters-and-story-PROPOSED.md` first: the character doc may already describe faces, ages and clothes, and that doc wins.

**Priority rule:**
- Pell is **P1**, because he is in the hill city discovery "Twelve Kilos" (Decisions.md, 2026-12-09).
- The camp cast is **P2**, unless the world 1 slice includes the camp. That is **owner decision S1**.
- Characters from cut worlds (3-5) are **P3**.

## Defaults for every NPC

- **Meshy:** image-to-3D multi-view, art style **Realistic**, symmetry **on**; quad remesh **18k** (named) or **12k** (generic survivors); PBR **2K**.
- **Faces matter for named NPCs** (they speak in close-up). Generate the **head separately** from a face-close-up image (front and side, neutral expression) at 8k tris, then merge it in Blender at the neck seam. Generic survivors use the body generation's face, or a cloth over the head.
- **UE:** retarget to the UE5 Mannequin (camp idles, talk gestures). Sockets `hand_r_prop`, `hand_l_prop`, `back_carry`. LODs 18k / 9k / 4k. Feet at Z=0.
- **Skin tones** (PROPOSED range for an original South Asian-inspired people; vary them across the cast): `#6B4430`, `#8D5A3B`, `#A8714A`, `#C08A62`.
  - **Kingdom survivors** wear forest-weave cotton (undyed `#CBB994`, indigo `#2E3F6E`, turmeric `#B88A2A`).
  - **Newcomers** ("uncounted", APPROVED) wear outsider cloth patched with forest cloth: wool greys `#6E6A62`, felted brown `#5A4632`.
- **Negative for every NPC:** the shared negative (01 §5.4) + `emerald green, armour, weapon, glamorous, model pose, fantasy royalty, crown, jewel-heavy, religious mark on forehead, saffron robes, holy man`.
- **Image prompt:** subject, then the **CHAR-SHEET** block (01 §5.5) with the callouts, then IMAGE-NEGATIVE. Add a **separate face sheet** for named NPCs:
  ```
  Head and shoulders reference, front and side profile, neutral expression, flat light, grey background
  ```
- **No text on any NPC** (Torvan cannot read; ledgers and notebooks are decals).

---

## 1. SK_NPC_Pell · P1 (hill city, "Twelve Kilos")
- **Who:** a Salt Company hauler who ran from the keep three nights ago. He owes for his **boots, his knife and his passage**. He took the bronze caps off the courtyard memorials, knows what they are, and says so.
- **Look:**
  - male, about 25, 175 cm, thin and hungry;
  - **good Company boots** (black, new-ish, oiled): the only good thing on him, and what he owes for;
  - a ragged hemp shirt, a Company scarf pulled down round the neck (showing his face: unlike the raiders, he has stopped hiding);
  - a rope belt with an empty knife sheath (the knife is owed too) and a Company tally stick tucked in;
  - rope-scarred hands; stubble; a sunburnt nose.
- **Hook:** the hunched sitting posture by the scales (animation), and the bright boots.
- **3D prompt:**
  ```
  Thin hungry young man, 175 cm, A-pose, hands open and empty, ragged hemp shirt, dusty scarf pulled down around the neck, rope belt with an empty knife sheath and a notched tally stick tucked in, patched trousers, new black oiled leather boots, rope scars on his hands, stubble, sunburnt nose, dark mythic fantasy, weathered realistic PBR, game-ready, symmetrical, single object, no base, no background
  ```
- **Image subject:** as the prompt, with hex shirt `#9C8A66`, scarf `#6E6656`, boots `#141416` (glossy), skin `#A8714A`. Callouts: the face; the boots; the tally stick (one notch crossed out).
- **Props (07):** SM_Prop_BalanceScale, SM_Prop_TallyStick, SM_Prop_BronzeCaps.
- **Variant:** `SK_NPC_Pell_Camp`, a retexture with a camp blanket over the shoulders, for the "make him put them back" branch.

## 2. SK_NPC_Haddu · P2 (camp; knowledge keeper)
- **Who:** an old knowledge keeper. He reads relics and records, notes the **weather every day** (the loop clue), worked beside the Assessor for twenty years, and is not listened to.
- **Look:**
  - male, about 70, 165 cm, thin, a slight stoop;
  - a bald crown with white hair at the sides, a short white beard;
  - a **faded indigo keeper's robe** (`#2E3F6E` faded to `#46506A`) with worn gold leaf-border embroidery (the same order's robe the Reciters wear, but his own, patched with plain cloth at the elbows);
  - **ink-stained fingers** (`#1E2430`);
  - a reading lens on a cord at the neck;
  - a leather satchel of bark and copper-leaf records;
  - **his weather notebook** tied to his belt;
  - cloth sandals.
- **Hook:** the stoop, the satchel and the dangling lens.
- **3D prompt:**
  ```
  Old thin scholar, 165 cm, slight stoop, A-pose, hands open and empty, bald crown with white side hair and short white beard, faded indigo robe with worn gold leaf border embroidery and plain cloth patches on the elbows, reading lens on a neck cord, ink-stained fingers, leather satchel of records, small notebook tied to his belt, cloth sandals, dark mythic fantasy, weathered realistic PBR, game-ready, symmetrical, single object, no base, no background
  ```
- **Callouts:** the face (tired, sharp eyes); the lens; the notebook; the ink-stained hand.
- **Prop:** SM_Prop_HadduNotebook (07).

## 3. SK_NPC_Nesh · P2 (camp; newcomer)
- **Who:** a newcomer survivor who refuses the word "survivor". She keeps the camp garden, notices the hero asks permission, and later stands up at the renewal.
- **Look:**
  - female, about 35, 165 cm, strong arms;
  - outsider grey wool skirt and wrap (`#6E6A62`) **patched with forest indigo**;
  - hair tied up in a cloth wrap;
  - **soil to the wrists and knees**;
  - a trowel and a seed pouch at the belt;
  - sleeves rolled;
  - one wooden bead bracelet;
  - a direct, unsmiling face.
- **3D prompt:**
  ```
  Strong woman gardener, 165 cm, A-pose, hands open and empty, grey wool skirt and wrap patched with indigo cloth, hair tied up in a cloth wrap, sleeves rolled, soil on hands to the wrists and on the knees, trowel and seed pouch on the belt, wooden bead bracelet, bare feet, direct serious face, dark mythic fantasy, weathered realistic PBR, game-ready, symmetrical, single object, no base, no background
  ```
- **Callouts:** the face; the patched wrap; the soil-covered hands.
- **Variant:** `_Renewal` (chapter 6, P3): a clean indigo wrap.

## 4. SK_NPC_OldTamo · P2 (camp; newcomer elder, trader)
- **Look:**
  - male, about 72, 168 cm, lean and wiry;
  - a **wooden trader's pack frame** on his back with small goods (pots, cord, cloth rolls);
  - **an old trade-road token** on a thong at the neck (the Toll Token base, items doc §3.4);
  - a felted brown coat (`#5A4632`) with outsider buttons;
  - a walking staff;
  - a lined, humorous face, white stubble, a wrapped head cloth.
- **3D prompt:**
  ```
  Wiry old travelling trader, 168 cm, A-pose, hands open and empty, felted brown coat with outsider buttons, wrapped head cloth, white stubble, an old round bronze token on a leather thong at the neck, wooden pack frame on his back loaded with small pots, cord and cloth rolls, worn sandals, dark mythic fantasy, weathered realistic PBR, game-ready, symmetrical, single object, no base, no background
  ```
- **Separate:** SM_NPC_TamoPack (the pack frame), so he can set it down. SM_NPC_TamoStaff.

## 5. SK_NPC_Torvan · P2 (camp; smith)
- **Who:** the smith. He **cannot read**, secretly **sold scrap to the Company**, and later confesses at the fire. He hums the work-song.
- **Look:**
  - male, about 45, 182 cm, heavy forearms and shoulders, burn scars on the forearms;
  - a **thick leather apron** (`#3A2A1E`) with burn holes;
  - a soot-dark shirt;
  - a cropped beard;
  - a cloth headband;
  - tongs hanging at the hip;
  - **a Company tally chit half-hidden in his apron pocket** (the secret, a story detail).
- **3D prompt:**
  ```
  Big middle-aged blacksmith, 182 cm, A-pose, hands open and empty, heavy forearms with burn scars, thick burnt leather apron, soot-dark shirt, cropped beard, cloth headband, tongs hanging at the hip, a small stamped tin token half hidden in the apron pocket, dark mythic fantasy, weathered realistic PBR, game-ready, symmetrical, single object, no base, no background
  ```
- **Separate:** SM_NPC_TorvanHammer (a forging hammer, held in idles).

## 6. SK_NPC_Maren · P2 (camp; cook and rations)
- **Who:** she runs the rationing (a running arc) and calls the hero "stranger".
- **Look:**
  - female, about 50, 160 cm, solid;
  - a **turmeric-stained** cotton apron (`#B88A2A` stains on `#CBB994`);
  - sleeves tied back;
  - **ration tally knots** on a cord at the waist (she counts by knots, not writing);
  - a ladle at the belt;
  - grey-streaked hair in a bun;
  - a stern face.
- **3D prompt:**
  ```
  Solid middle-aged camp cook woman, 160 cm, A-pose, hands open and empty, undyed cotton dress with a turmeric-stained apron, sleeves tied back, a cord of counting knots at the waist, wooden ladle on the belt, grey-streaked hair in a bun, stern face, dark mythic fantasy, weathered realistic PBR, game-ready, symmetrical, single object, no base, no background
  ```

## 7. SK_NPC_Ysa · P2 (camp; scout)
- **Look:**
  - female, about 30, 170 cm, lean;
  - light scout leathers in forest browns (`#4A3A2A`), a short hooded cloak;
  - **route knots**: a knotted cord wrapped round the left wrist (each knot a route; the Route Knot ring base);
  - a hatchet loop (empty);
  - wrapped shins;
  - a short braid;
  - a sharp, watchful face.
- **3D prompt:**
  ```
  Lean woman forest scout, 170 cm, A-pose, hands open and empty, light brown leather jerkin and trousers, short hooded cloak, a long knotted cord wrapped around the left wrist, empty hatchet loop at the belt, wrapped shins, short braid, sharp watchful face, dark mythic fantasy, weathered realistic PBR, game-ready, symmetrical, single object, no base, no background
  ```

## 8. SK_NPC_Teju · P2 (gatehouse boy, side quest 9)
- **Who:** about ten. He lives alone in the gatehouse, steals, bites and runs. He takes gold from the hero's echoes.
- **Look:**
  - 135 cm, skinny, a scraped-knee child (child proportions: the head about 1/6 of the height);
  - an **oversized Company scarf** worn as a cape;
  - a too-big tunic belted with rope;
  - a **bulging cloth pouch of coins**;
  - bare, dirty feet;
  - a mop of uncut hair;
  - a defiant face.
- **3D prompt:**
  ```
  Skinny ten year old boy, 135 cm, child proportions, A-pose, hands open and empty, oversized dusty scarf worn as a cape, too-big tunic belted with rope, bulging cloth coin pouch at the hip, scraped knees, bare dirty feet, messy uncut hair, defiant face, dark mythic fantasy, weathered realistic PBR, game-ready, symmetrical, single object, no base, no background
  ```
- **UE:** Manny retarget at child scale. Check the arm-length ratios: retargeting may need a custom child IK profile.

## 9. Generic survivors · P2 (camp population; rescued households)

One base per body type, with colour and prop variants. 12k tris each, symmetry on.

| ID | Look | Variants (retexture + props) |
|---|---|---|
| SK_NPC_Survivor_Man | 30-45, 175 cm, an undyed cotton wrap and shawl, a cloth head wrap, sandals | `_Fisher` (Moti's family: net over the shoulder, SM_Prop_FishBasket), `_Seed` (the Gharans: seed sack) |
| SK_NPC_Survivor_Woman | 30-45, 162 cm, an indigo or turmeric wrap, a shawl, bangles of wood | `_Fisher`, `_Seed`, `_Newcomer` (grey wool) |
| SK_NPC_Survivor_Elder | 65+, 160 cm, stooped, a walking stick, a blanket shawl | `_Newcomer` |
| SK_NPC_Survivor_Child | 8-12, 130 cm | `_ColA`, `_ColB` |

Prompt pattern:
```
[age/build/height] villager, A-pose, hands open and empty, [clothes and colours], [one carried detail], worn and muddy at the hem, dark mythic fantasy, weathered realistic PBR, game-ready, symmetrical, single object, no base, no background
```
The image subject is the same text with hex values (01 §3, camp survivors) and one personal story detail each (a mended shawl, a child's toy tied to a belt, a missing sandal).

## 10. SK_NPC_Bhim · P2 (world 2 side quest "The Sluice Inside")
- An old counted farmer, about 65, 165 cm. Mud-caked to the thighs; **a half-empty seed sack**; a wooden sluice key on a cord (the guilt prop); a farmer's head cloth; a hard, ashamed face.
- **3D prompt:**
  ```
  Old farmer, 165 cm, A-pose, hands open and empty, mud to the thighs, simple cotton wrap and head cloth, a half-empty seed sack tied at the hip, a wooden sluice key on a neck cord, weathered hard face, bare feet, dark mythic fantasy, weathered realistic PBR, game-ready, symmetrical, single object, no base, no background
  ```

## 11. P3 (cut worlds; outline only, write in full after release)
- **SK_NPC_GrandmotherOru** (the Toll Chief): many-times-mended layered cloth, a ledger in a waxed pouch, a wide painted hat.
- **SK_NPC_Tav** (Ash Vow scout, Ysa's route partner): Hush Knife gear with a scout's knotted cord ring with one strand cut.
- **SK_NPC_Assessor** (a former counting clerk): an ash-grey clerk's robe; **carries the last roll** (a bundle of copper leaves); one ash line on the brow.
- **Amra** (side quest 8): no description available. Check file 11 before writing.

---

## 12. Full image subjects (these replace the shorter notes above)

How to use them:
- Paste the subject, then the **CHAR-SHEET** block (01 §5.5) with the callouts listed in the NPC's section, then IMAGE-NEGATIVE with the NPC extras.
- For named NPCs, also make the face sheet (see "Defaults").
- All looks are PROPOSED until checked against the characters doc (S2).

**SK_NPC_Pell:**
```
Pell, a runaway Salt Company hauler: a thin, hungry outsider man of about 25, 175 cm, sunburnt nose, three-day stubble, an untidy fringe, quick guilty eyes and a stubborn mouth; skin #A8714A. A ragged raw hemp shirt (#9C8A66) with a torn shoulder; a dusty grey-brown Company scarf (#6E6656) pulled down round his neck so his face shows; patched brown trousers; a rope belt with an empty leather knife sheath and a notched pine tally stick tucked in, one notch crossed out. On his feet, conspicuously, a pair of good new black oiled leather Company boots (#141416, glossy), the only good thing he owns. Rope-scarred palms. Hands bare and open.
```

**SK_NPC_Haddu:**
```
Haddu, an old knowledge keeper: a thin man of about 70, 165 cm, a slight stoop, a bald brown crown with white hair at the sides, a short white beard, deep-set sharp tired eyes, a habitual frown of concentration; skin #8D5A3B. A faded indigo keeper's robe (#46506A) to the ankles with worn gold-thread leaf borders (#A9803A, rubbed dull), patched with plain undyed cloth (#CBB994) at both elbows; a cord belt. A round glass reading lens hangs on a cord at his chest. Ink stains (#1E2430) on the fingers of the right hand. A heavy leather satchel of bark and copper-leaf records on his left hip; a small bark-page weather notebook tied to the belt with cord. Cloth sandals. Hands bare and open.
```

**SK_NPC_Nesh:**
```
Nesh, a newcomer survivor and gardener: a strong woman of about 35, 165 cm, broad capable hands and forearms, a direct unsmiling face with a level gaze, a small old scar on the chin; skin #A8714A. Hair tied up in a faded cloth wrap. Outsider clothes: a grey wool skirt and wrap (#6E6A62) patched in three places with forest indigo cloth (#2E3F6E); sleeves rolled to the elbow. Dark garden soil on her hands to the wrists and on both knees. A trowel and a small seed pouch at the belt; a single bracelet of wooden beads. Bare feet. Hands bare and open.
```

**SK_NPC_OldTamo:**
```
Old Tamo, a newcomer elder and trader: a wiry old man of about 72, 168 cm, a lined humorous face with laugh creases, white stubble, a few missing teeth, a wrapped head cloth (#8E5A4E); skin #6B4430. A felted brown outsider coat (#5A4632) with mismatched horn buttons over a cotton shirt; a cloth sash. An old round bronze trade-road token on a leather thong at the neck, rubbed smooth. A wooden pack frame on his back loaded with small clay pots, coils of cord and cloth rolls. Worn sandals. Hands bare and open, no staff.
```

**SK_NPC_Torvan:**
```
Torvan, the camp smith: a big man of about 45, 182 cm, heavy forearms and shoulders, a cropped dark beard with one grey streak, a cloth headband soaked dark with sweat, a guarded face; skin #8D5A3B. Old burn scars on both forearms. A thick leather smith's apron (#3A2A1E) from chest to knee with burn holes; a soot-dark cotton shirt (#3A3835) with the sleeves cut off; hemp trousers; heavy sandals. Forge tongs hang at his hip. A small stamped tin Company tally chit is half visible in the apron's pocket. Hands bare and open, no hammer.
```

**SK_NPC_Maren:**
```
Maren, the camp cook: a solid woman of about 50, 160 cm, a stern face with a tight mouth and tired eyes, grey-streaked black hair in a firm bun; skin #A8714A. An undyed cotton dress (#CBB994) with sleeves tied back above the elbows; a long apron splashed with turmeric stains (#B88A2A) and soot; a cord of counting knots tied at the waist (her ration tally); a wooden ladle hanging at the belt; a burn mark on one wrist. Bare feet. Hands bare and open.
```

**SK_NPC_Ysa:**
```
Ysa, the camp scout: a lean woman of about 30, 170 cm, a sharp watchful face, a thin scar through one eyebrow, a short black braid; skin #8D5A3B. Light scout leathers in forest browns (#4A3A2A): a fitted jerkin and trousers; a short hooded cloak (#3E4A3A) to the hip; wrapped shins; soft boots. A long knotted cord wound many times round her left wrist and forearm, each knot a remembered route. An empty hatchet loop at the belt; a small water gourd. Hands bare and open.
```

**SK_NPC_Teju:**
```
Teju, a boy of about ten living alone: skinny, 135 cm, child proportions with the head about one sixth of the height, scraped knees and elbows, a mop of uncut black hair, a defiant scowl; skin #8D5A3B. An oversized dusty grey-brown Company scarf (#6E6656) knotted at the neck and worn as a cape; a too-big undyed tunic (#CBB994) belted with rope and hanging past his knees; a bulging cloth pouch of coins tied at the hip. Bare, dirty feet. Hands bare and open.
```

**SK_NPC_Bhim:**
```
Bhim, an old counted farmer: a man of about 65, 165 cm, weathered and hard-faced with an ashamed downward gaze, grey stubble, a farmer's head cloth (#CBB994); skin #6B4430. A simple cotton wrap and shirt, mud-caked from the feet to the thighs; a half-empty seed sack tied at the hip; a carved wooden sluice key on a cord round his neck; calloused hands. Bare feet. Hands bare and open.
```

## ID | priority (this file)

| ID | Pri |
|---|---|
| SK_NPC_Pell | P1 |
| SK_NPC_Pell_Camp (retexture) | P2 |
| SK_NPC_Haddu | P2 (decision S1) |
| SK_NPC_Nesh | P2 (decision S1) |
| SK_NPC_OldTamo | P2 (decision S1) |
| SM_NPC_TamoPack | P2 |
| SM_NPC_TamoStaff | P2 |
| SK_NPC_Torvan | P2 (decision S1) |
| SM_NPC_TorvanHammer | P2 |
| SK_NPC_Maren | P2 (decision S1) |
| SK_NPC_Ysa | P2 (decision S1) |
| SK_NPC_Teju | P2 |
| SK_NPC_Survivor_Man | P2 |
| SK_NPC_Survivor_Woman | P2 |
| SK_NPC_Survivor_Elder | P2 |
| SK_NPC_Survivor_Child | P2 |
| SK_NPC_Bhim | P2 |
| SK_NPC_GrandmotherOru | P3 |
| SK_NPC_Tav | P3 |
| SK_NPC_Assessor | P3 |

**Owner decisions:** S1, does the world 1 slice include the camp (it would move six camp NPCs to P1)? S2, approve the PROPOSED looks after checking the character doc.
