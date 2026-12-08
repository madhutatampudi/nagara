# 03. Boss: the Grave-Claw Scuttler (the Owing One)

**Canon used:**
- the boss's look is the owner's picture `Docs/Design/ref/boss_grave_claw_scuttler.jpeg` (2026-12-08). **Keep it exactly.**
- Origin **A, "the Owing One", sub-choice A1**, and death beat **D1** are APPROVED CANON for this boss (Decisions.md, 2026-12-09). Story text: `2026-12-08-design-round/12-boss-story-grave-claw.md`.
- "Grave-Claw Scuttler" is the raiders' nickname. The seat is the **Owing Seat**, not a throne.
- The seven names and all invented names are PLACEHOLDER.

**Status:** PROPOSED asset specs. Height and all measurements are PROPOSED.
**Not read:** boss file 05 §11 (assets needed). Reconcile this list with it before generating.

---

## 1. What the picture shows (the brief for every view)

Read from the owner's turnaround, not invented:
- **Body:** a gaunt, long-limbed blue-grey human figure with visible ribs and sinew, and a slight forward hunch. Arms hang to mid-shin. **Bare human feet.**
- **Mask:** a plain off-white oval mask with two almond eye holes and **no mouth**. A crack runs from the brow down the right side, with a second hairline crack on the left cheek.
- **Head:** **thin dark twigs** spread up from the head like a small broken crown.
- **Fungus:** pale teal fungus with round caps clusters on the shoulders and the back of the neck, and **covers the upper back in a dense mass**. The owner wants this pushed from teal to **cyan-teal**.
- **Claws:** long **rusted iron claws** on both hands, three or four curved blades each, like tools rather than bone.
- **Bindings:**
  - **rope and rusted chain** wrapped round the wrists, forearms, waist, thighs, knees and ankles;
  - a loose chain loop hangs between the legs to the ankles;
  - a dark rag wrap at the hips.
- **Weapon:** a **spiked iron ball** with short conical spikes, swung on a short chain or handle (3/4 view).
- The floor bones, fog and labels belong to the sheet, not to the model.

---

## 2. SK_Boss_GraveClawScuttler (body)

- **Role:** the world 1 boss in the hill-city temple hall. **Priority:** P1. **Faction:** none. It is a person the forest grew over (Rootborn-like growth, origin A).

### Visual description
- **Height (PROPOSED):** **225 cm standing upright** (shown in the A-pose model), about 160 cm at the shoulder when hunched in play, and about 110 cm on all fours.
- **Proportions:** head 1/8.5 of the height. The arms are 20% longer than a human's, with the fingertips at mid-shin. The torso is narrow, with a 38 cm waist width and the pelvis showing. The legs are long and thin, with knobbly knees.
- **Skin:**
  - blue-grey `#4A5868`, darker in the recesses `#2E3A48`, a cold paler `#6B7888` on the ridges (collarbones, shins, knuckles);
  - a matte, slightly dusty roughness (0.75);
  - ribs and the spine show clearly through it;
  - darker grime on the hands, the knees and the soles.
- **Feet:** human, bare and long-toed, with thick cracked soles and grey dust. **No claws on the feet.**
- **Hips:** a ragged dark cloth wrap (`#2A2622`), torn to mid-thigh and tied with rope.
- **Baked wraps (part of the body mesh and texture):**
  - **Rope** (raw hemp `#8A7A5A`, darkened with age `#5E523C`) wound in tight 8-12-turn coils at both wrists, forearms, thighs, below the knees and at the ankles.
  - **Rusted chain** (dark iron `#26262A`, rust `#6E3A22`, 3 cm links) wound over the rope in loose spirals at the forearms, thighs and ankles.
  - The two bindings sit side by side: **rope is the binding it chose; chain is the binding others put on it.**
- **Claw straps:** old leather straps from the wrists over the backs of the hands (`#3A2A1E`), **grown into the skin** at the edges (the skin bulges over them).
- **Back:** the base mass of fungus growth (the cap shapes in the normal map and colour; raised geometry about 3-4 cm) from the nape to the mid-back. The bigger 3D clusters are the separate pieces in section 3.4.
- **Head behind the mask:** a bald blue-grey skull; the mask's strap goes round it. The face is never seen.
- **Story details:** callused knuckles (decades of hand work); a lighter worn band at the waist where the vow-rope rubbed; moss in the toe creases.
- **Silhouette hook:** the blank white oval against blue-grey, the long arms ending in hooks, and the fungus hump on the back. It must read from the far end of the hall.

### Meshy text-to-3D prompt (fallback; use image-to-3D)
```
Gaunt long-limbed humanoid creature, 225 cm, A-pose arms 45 degrees out, hands open and empty, bare human feet. Blue-grey dusty skin with visible ribs and spine, slight hunch. Tight hemp rope coils and rusted iron chain wrapped at wrists, forearms, thighs, knees and ankles, torn dark rag at hips, dense pale teal mushroom growth on upper back and shoulders. Bald head, no face details. Dark mythic fantasy, weathered realistic PBR, game-ready, single object, no base, no background
```
**Negative:** shared negative + `boots, shoes, sandals, animal feet, hooves, claws on feet, mouth, teeth, face, eyes, horns, armor, muscular, fat, fur, tail, wings, mask, weapon`.
(The mask, claws and ball are separate models.)

### Concept image prompt
**Option A (recommended first try):** crop the owner's picture.
- Use the **front view** (the left figure), the **side view** (the second figure) and the **back view** (the right figure) as three images.
- Remove the background (bones, fog, floor) to plain grey.
- Erase the separate claws, mask and ball if the model is to be split. Otherwise generate it whole and split it in Blender.
- This keeps the owner's look exactly. The risk: the arms hang close to the legs, so if Meshy fuses the hands to the thighs, use option B.

**Option B: a clean A-pose sheet.** Use the owner's picture as the image reference in the generator, plus this subject and then the CHAR-SHEET block:
```
Original dark fantasy boss, the Grave-Claw Scuttler, exactly matching the reference picture: a gaunt, long-limbed human figure 225 cm tall standing upright in a neutral A-pose, arms 45 degrees out so the hands are well clear of the legs, arms 20 percent longer than human with fingertips at mid-shin. Dusty matte blue-grey skin (#4A5868, recesses #2E3A48, ridges #6B7888), ribs, spine and collarbones clearly visible, knobbly knees, long bare human feet with cracked dusty soles. A plain off-white oval mask (#D9D6CC) covers the whole face, with two almond eye holes, no mouth, a crack from brow to right jaw and a hairline crack on the left cheek, a dark strap round the bald skull. Thin dark twigs spread from the top of the head like a small broken crown. Pale cyan-teal mushroom clusters with round caps (caps #7FE6DA, stems #2BA89C) cover the upper back in a dense mass and spill over both shoulders and the back of the neck. Tight coils of raw hemp rope (#8A7A5A) and loose spirals of rusted iron chain (#26262A, rust #6E3A22) wrap the wrists, forearms, thighs, knees and ankles; a thicker rope is knotted round the waist; a torn dark rag (#2A2622) at the hips; a loose chain loop hangs between the legs. Old leather straps across the backs of the hands, grown into the skin. Long rusted iron claws (three curved hook blades per hand, 40 cm) strapped to the hands. Fungus unlit in the orthographic views, faintly glowing cyan-teal (#3FE0D0) only in the 3/4 hero view.
```
**Callouts:** the mask front and inside; one claw hand; a fungus cluster; the waist rope knot; a foot; the spiked ball.

**Important for the views fed to Meshy:**
- **The claws:** in the front, side and back views the hands are **bare**, long-fingered and open, with only the leather strap stubs on the backs of the hands. The claws appear **only** in the 3/4 hero view and the callout. Add to the subject for those views: `hands bare and open, no claws, no blades, only leather strap stubs on the backs of the hands`. Otherwise the claws fuse with the fingers and break the rig. The claws are SM_Boss_Claw_R/_L.
- **The mask:** the same applies if the mask is to be a separate piece. Generate the body with the mask on (it shapes the head), then cut the mask off in Blender and keep SM_Boss_Mask as the authoritative mesh.
**Extra image negative:** `boots, shoes, hooves, mouth on mask, smiling mask, expression, teeth, horns, armour, muscular bodybuilder, emerald green, held weapon, crouching pose, bones on floor`.

**Variant image prompt (phase 2):** the same subject, with the waist rope snapped and hanging in two frayed ends, the mask crack wider, and the fungus glowing brighter. This is a texture and material reference only.

### Meshy settings
- Image-to-3D, multi-view, art style **Realistic**, symmetry **off**: the cracks, wraps and fungus are asymmetric.
- Remesh to **quad, 45k tris**, PBR, **4K** (or the plan's maximum).
- Texture prompt: `flat albedo, no baked lighting, dusty blue-grey skin #4A5868, hemp rope #8A7A5A, rusted chain #26262A with rust #6E3A22, fungus caps #7FE6DA unlit`.

### UE notes
- **Rig:**
  - a **Manny-compatible biped** with the long limbs allowed; the IK retargeter handles the length;
  - extra bones `mask_attach` (head child), `chain_wrist_r`, `ropeend_l` and `ropeend_r` (waist, for the snap), and 2 bones per loose chain loop;
  - the scuttle on all fours needs custom animation; the rig only has to bend cleanly at the spine and shoulders.
  - Meshy auto-rig: try it; if the armpits or the long fingers break, rig in Blender with Rigify, then retarget.
- **Sockets:**
  - `hand_l_claw` and `hand_r_claw`;
  - `head_mask`, `head_twigs`;
  - `back_fungus_01-05`, `shoulder_l_fungus`, `shoulder_r_fungus`;
  - `waist_rope`;
  - `hand_r_chain` (the ball chain start).
- **Scale:** 225 cm upright, feet at Z=0. **LODs:** 45k / 22k / 11k / 5k.
- **Materials:** skin, wraps, cloth, and fungus (emissive mask).
- **Variants:**
  - `MI_Scuttler_Phase2`: brighter fungus emissive, more grime;
  - `MI_Scuttler_Dead`: fungus emissive fades over 3 s, a parameter.

---

## 3. Separate pieces (story-driven: each one moves, falls, snaps or must trace cleanly)

### 3.1 SM_Boss_Mask · P1
- **Why separate:** the mask falls off and cracks at death (D1).
- **Look:**
  - an off-white oval mask (`#D9D6CC`, aged ivory toward the edges `#BDB6A4`), 24 × 30 cm, a gentle face-curve, 1 cm thick;
  - two almond eye holes, no mouth, no nose detail beyond a soft ridge;
  - the crack from the brow to the right jaw, plus a hairline crack on the left cheek;
  - grime in the cracks;
  - a dark leather strap stub at each side;
  - fungus spores speckling the upper edge.
- **Inside:** smooth. The **seven names are a decal**, never Meshy text. They are scratched facing where the eyes were, the last name re-cut many times. The names themselves are PLACEHOLDER and wait for the Sanskrit-root pass.
- **3D prompt:**
  ```
  Plain off-white oval face mask, aged ivory, two almond eye holes, no mouth, soft nose ridge, a long crack from brow to right jaw and a hairline crack on left cheek, grime in the cracks, leather strap stubs at both sides, dark mythic fantasy, weathered realistic PBR, game prop, single object, front facing, no base, no background
  ```
- **Negative:** shared + `expression, smile, mouth, teeth, ornament, painted face, carnival, gold`.
- **Image subject:** the look above, then PROP-SHEET with callouts: the inside surface (shown blank) and the crack close-up.
- **Settings:** image-to-3D (a crop of the owner's inset); triangle remesh 3k; PBR 2K.
- **UE notes:** on `head_mask`; physics body at death (a simple convex hull). Pivot at the centre of the back face.

### 3.2 SM_Boss_Mask_Cracked · P1
- **Why:** the death beat: the mask falls and **cracks open**.
- **Look:** the same mask broken along the main crack into **two pieces** (60/40), the inside face showing; small chips missing along the break.
- **Approach:** do not regenerate. Cut SM_Boss_Mask in Blender (a boolean along the crack), so the two match exactly. Export as two meshes, `SM_Boss_Mask_Cracked_A` and `SM_Boss_Mask_Cracked_B`. The inside face carries the **seven-names decal** (`DM_Boss_SevenNames`, an image-editor texture).
- **UE:** swapped in on impact; it is the close-up object in the death camera.

### 3.3 SM_Boss_Claw_R (mirror for _L) · P1
- **Why separate:** clean hit traces on the claw tips; hand-socket attach; the length can be tuned.
- **Look:**
  - three long curved iron blades, 40 cm, set in a riveted iron hand-plate;
  - they are **tools**: one is a hooked root-hook with a notch on the inner curve, one a curved pruning blade, one a narrow hooked pick;
  - heavy orange-brown rust (`#6E3A22`, flaking `#8C4A26`) with darker pitting, and bright scratches only at the very tips;
  - an old leather strap (`#3A2A1E`) through the hand-plate, cut short (the rest is baked on the body).
- **Silhouette hook:** three hooks of different shapes, not three identical talons.
- **3D prompt:**
  ```
  Clawed iron hand-plate weapon, three long curved rusted iron blades 40 cm, one hooked root-hook with a notch, one curved pruning blade, one narrow hooked pick, riveted iron plate base with a cut leather strap, heavy flaking rust and pitting, dark mythic fantasy, weathered realistic PBR, game prop, single object, no hand, no base, no background
  ```
- **Negative:** shared + `bone claws, animal claws, glowing, hand, fingers, clean steel`.
- **Image subject:** the look, then PROP-SHEET with callouts: each blade tip and the strap slot.
- **Settings:** image-to-3D from the owner's claw inset; triangle remesh 4k each; PBR 2K. Generate at 3× scale so the thin tips survive, then scale down.
- **UE:** sockets `tip_1`, `tip_2`, `tip_3` for the traces; attach to `hand_*_claw`.

### 3.4 SM_Boss_FungusCluster_A / _B / _C · P1
- **Why separate:** emissive control, phase glow and placement variety; reused on the body and in the hall.
- **Look:**
  - clusters of pale cyan-teal mushrooms with round domed caps (`#7FE6DA`, rim `#B5F2EA`) on slender stems (`#2BA89C`), with a damp dark-teal base mat (`#1E4D4A`);
  - A: a tall bunch of 9 stems, 20 cm;
  - B: a spreading flat cluster, 30 cm wide;
  - C: a small 5-cap tuft, 8 cm;
  - tiny glowing spore dots on the caps (emissive mask).
- **3D prompt (A):**
  ```
  Cluster of nine slender pale cyan-teal mushrooms with smooth round domed caps on thin stems, growing from a damp dark teal mossy base, small speckles on the caps, bioluminescent fungus, dark mythic fantasy, realistic PBR, game prop, single object, no base, no background
  ```
- **Negative:** shared + `emerald green, red caps, cartoon mushroom, toadstool spots, face`.
- **Image subject:** use the owner's fungus inset as the image reference, plus the look above, then PROP-SHEET.
- **Settings:** text-to-3D or image-to-3D; triangle remesh 1.5k / 2k / 0.6k; PBR 1K; emissive mask on the caps.
- **UE:**
  - `MI_Fungus_Boss`: emissive `#3FE0D0`, intensity driven by the boss phase;
  - `MI_Fungus_Hall`: steady low glow;
  - these **replace the kit meshes Fungus_A-C** in `Content/World/City/BossHall/`.

### 3.5 SK_Boss_VowRope (and SM_Boss_VowRope_SnapEnds) · P1
- **Why separate:** **the waist rope snaps at about half health** (beat 4.3).
- **Look:**
  - a thick hemp rope (3 cm, `#8A7A5A`, darkened by sweat and dirt `#5E523C`) wound three times round the waist;
  - a big square knot at the left hip;
  - a 35 cm tail hanging from the knot;
  - fraying fibres.
- **Approach:**
  - **Model it in Blender as a curve** (Meshy ropes come out as blobs) and skin it to the pelvis.
  - The snap version is two frayed ends (`SM_Boss_VowRope_SnapEnds`) hanging from the `ropeend_l` and `ropeend_r` bones.
  - Meshy is used only for the **frayed-end** texture reference, if at all.
- **UE:** hide the intact rope and show the ends on the phase event, with a small fibre-burst VFX.

### 3.6 SM_Boss_SpikedBall · P1
- **Why separate:** it is the weapon; it is lifted from the anchor in the intro and swung.
- **Look:**
  - a cast-iron ball, **36 cm across**, with ten short conical spikes (7 cm) and a forged eye-ring for the chain;
  - outsider black iron (`#26262A`), heavy rust in the pits (`#6E3A22`), the spike tips worn shiny;
  - a **stamped Salt Company mark** on one face, a decal (the same mark as the Factor's crates; chapter 2 link);
  - one spike bent; stone grit caked on the underside from being dragged.
- **3D prompt:**
  ```
  Cast iron spiked ball weapon 36 cm, ten short conical spikes, forged eye ring on top for a chain, black iron with heavy rust in the pits, spike tips worn shiny, one bent spike, stone grit on the underside, dark mythic fantasy, weathered realistic PBR, game prop, single object, no chain, no handle, no base, no background
  ```
- **Negative:** shared + `chain, handle, glow, gold, ornament`.
- **Image subject:** the look, then PROP-SHEET with a callout of the eye-ring and the stamp area (shown blank).
- **Settings:** text-to-3D; triangle remesh 4k; PBR 2K.
- **UE:** socket `chain_attach`; collision sphere 18 cm for the hit trace.

### 3.7 SM_Boss_ChainLink (modular) · P1
- **Why:** the ball's 1.6 m chain and the hall chains must move. Meshy chains fuse.
- **Look:** a single oval link, 5 × 3 cm, 9 mm bar, black outsider steel with rust. **Outsider steel, not kingdom bronze** (story: the chain is the Company's).
- **Approach:**
  - make one link in Blender (a torus) or with a Meshy text-to-3D single link;
  - in UE, use a **Cable component with a link mesh** or a spline mesh chain, from `hand_r_chain` to the ball's `chain_attach`;
  - 120 tris per link.

### 3.8 SM_Boss_Twigs · P1
- **Why separate:** thin parts vanish in Meshy (01 §6).
- **Look:** 7-9 thin dark twigs (`#2B2320`), 15-35 cm, forked and broken, rising from the crown in a loose fan; a little moss at the bases.
- **Approach:** Blender curves or alpha-card branches; attach to `head_twigs`. 1k tris.

### 3.9 Phase and death notes (for the main session)
- **Intro:** it lifts SM_Boss_SpikedBall from SM_Hall_ChainAnchor (section 4).
- **Phase 2:** swap in SK_Boss_VowRope's snapped ends; `MI_Scuttler_Phase2`.
- **Death (D1):** it kneels before the Owing Seat holding out its bound wrists. The finisher follows. SM_Boss_Mask falls, and SM_Boss_Mask_Cracked_A and _B swap in; the camera on the inside shows the seven-names decal. **The face is never shown:** the head turns into the fungus.

---

## 4. Hall props (the boss hall in the hill-city temple)

The **owner's kit already exists** (Blender stand-ins in `Content/World/City/BossHall/`). New meshes keep the kit's names in their notes so they **swap in place**. Rules:
- The hall is **cared for badly but constantly**: swept floor beyond the bone line, rubble pushed neatly to the walls, rope repairs everywhere.
- The kingdom's metal here is **bronze and gold**; the Company's is **black steel**.
- **No ruler iconography anywhere.**

For each prop below: the image prompt is the subject (the look) plus the PROP-SHEET block, and the negative is the shared negative plus `throne crown, royal crest, idol, deity, text`.

### 4.1 SM_Hall_OwingSeat (replaces kit SM_Boss_Throne) · P1
- **Story:** the one who owed sat here **facing the community**. It reads as a throne from the doorway; it is the opposite of one.
- **Look:**
  - a heavy, plain seat carved from one block of dark stone (`#2A2C2E`), with a high straight back (190 cm overall, seat at 48 cm, 90 cm wide), set on a three-step dais;
  - **no carving of a ruler, no crown, no crest**;
  - the only ornament is a band of **knotted-rope relief** round the base: a debt worked;
  - the armrests are **worn smooth and pale** where hands gripped them for decades;
  - a rope loop tied to each armrest;
  - fungus thickest on the seat and its foot (use the Fungus clusters);
  - a basket of fallen-wood sticks beside it (a separate prop, 4.9).
- **3D prompt:**
  ```
  Large plain stone seat carved from one dark block, high straight back, wide armrests worn smooth and pale, a band of knotted rope relief carved around the base, no crown, no carvings of people, old moss in the joints, set on a short three-step stone dais, dark mythic fantasy, weathered realistic PBR, game prop, single object, no background
  ```
- **Image subject:** the look and the measurements above. Callouts: the worn armrest, the rope relief band.
- **Settings:** image-to-3D; triangle remesh 8k; PBR 2K.
- **UE:** Nanite allowed (static); collision by simple boxes; a `kneel_mark` socket in front of it for the death beat.

### 4.2 SM_Hall_HearingTable (replaces kit Dais_Altar) · P1
- **Story:** where the council and the harmed sat facing the Seat. **Not an altar.**
- **Look:** a long, low table of dark teak (`#4A3220`), 240 × 70 × 45 cm, for sitting on the floor; four plain thick legs; a cracked top; candle-wax rings and soot; a rope repair round one split leg; low stone benches on the far side.
- **3D prompt:**
  ```
  Long low wooden council table for floor sitting, dark oiled teak, four thick plain legs, cracked top with old candle wax rings and soot, one split leg bound with rope, dark mythic fantasy, weathered realistic PBR, game prop, single object, no base, no background
  ```
- **Settings:** 5k tris, 2K. **Negative extras:** `altar, idol, offerings, flowers`.

### 4.3 SM_Hall_HearingRecord · P1
- **Story:** the bound hearing record with the struck entry and the margin note (the lore drop).
- **Look:** a bound book of **copper-leaf pages** (`#8C5A3A`, green verdigris at the edges `#4E7F6E`), 30 × 22 × 8 cm, between two wooden boards tied with cord; lying open. The text is a **decal** (`DM_Hall_RecordEntry`, with the margin note in a second hand).
- **3D prompt:**
  ```
  Old bound book of thin copper leaf pages between two wooden boards tied with cord, lying open, verdigris on page edges, no writing, dark mythic fantasy, realistic PBR, game prop, single object, no base, no background
  ```
- **Settings:** 2k tris, 2K (it is read in close-up). **Negative extras:** `text, letters, glowing book`.

### 4.4 SM_Hall_MaskRelief and SM_Hall_MaskRelief_Empty (replace kit MaskRelief) · P1
- **Story:** everyone who ever sat in the Seat, carved as a **blank mask** when the debt was paid. Each has a **carved knot** below it (paid). One niche is **empty**, with an **uncut knot**: the Owing One's place.
- **Look:**
  - a wall panel 80 × 120 cm of lime-plastered stone (`#B9B2A0`, stained `#8E8676`) with an arched niche;
  - in the niche, a carved blank oval mask (the same shape as the boss's, uncracked, in stone);
  - below it, a carved square knot;
  - moss scraped off in claw marks (the boss cleans them).
  - The `_Empty` version has an empty niche and an **uncarved** stone block where the knot would be.
- **3D prompt:**
  ```
  Wall relief panel of lime plaster stone with an arched niche holding a carved blank oval stone mask with almond eye holes and no mouth, a carved square rope knot below it, claw scrape marks through old moss, dark mythic fantasy, weathered realistic PBR, game prop, single object, flat back, no background
  ```
- **Settings:** 4k tris, 2K. Make `_Empty` from the same mesh in Blender.

### 4.5 SM_Hall_ChainAnchor (replaces kit Chain_Anchor) · P1
- **Story:** the Company's floor anchor, **torn up** with stone still on its bolts, near the entrance.
- **Look:** a black iron anchor weight (`#26262A`), 50 × 50 × 30 cm; a forged ring on top; four thick bolts with **broken chunks of floor stone** still on them; the Company stamp (a decal); a broken chain stub. It lies on its side in a cracked crater in the floor.
- **3D prompt:**
  ```
  Heavy black iron anchor block with a forged ring on top, four thick bolts underneath still holding broken chunks of stone floor, rusted, a snapped chain stub hanging from the ring, lying on its side, dark mythic fantasy, weathered realistic PBR, game prop, single object, no base, no background
  ```
- **Settings:** 5k tris, 2K.

### 4.6 SM_Hall_ChainHang (replaces kit Chain_Hang) · P2
- Black outsider-steel chains hanging from wall rings. **Build with SM_Boss_ChainLink** in spline meshes, not Meshy. One wall ring (Meshy text-to-3D, 800 tris).

### 4.7 SM_Hall_Bones_A / _B / _C (replace kit Bones_A-C) · P1
- **Story:** **looters' remains**, not a monster's lair. They lie only between the doors and the line the Scuttler guards, and each pile has **looter kit** in it.
- **Look:**
  - human bones (aged ivory `#C9BFA6`, dirt in the joints);
  - A: a ribcage and skull with a **Company tally token**;
  - B: scattered long bones with a **pry bar**;
  - C: a heap with a **torn loot sack**;
  - outsider leather scraps (`#3A2A1E`), no flesh.
- **3D prompt (A):**
  ```
  Pile of old human bones, ribcage and skull lying on their side, aged ivory with dirt in the joints, a small stamped tin token among them, scraps of dark leather, no flesh, dark mythic fantasy, realistic PBR, game prop, single object, no base, no background
  ```
- **Settings:** 4k each, 2K. **Negative extras:** `blood, gore, flesh, animal bones`.
- The pry bar and sack are separate (07: SM_Prop_PryBar, SM_Prop_LootSack).

### 4.8 SM_Hall_BannerTorn (replaces kit Banner_Torn) · P2
- **Look:**
  - a hearing hanging of faded indigo cloth (`#2E3F6E` faded to `#4F5A72`), 90 × 300 cm, with a border band of woven knot pattern in old ochre (`#A07A3A`);
  - torn across, then **re-tied with crude rope knots**, many repairs;
  - no figures, no crest.
- **Approach:** a cloth card mesh with a texture made from the image prompt (Meshy is weak at thin cloth). Static, or a cloth sim with 2 anchor points. 1.5k tris.

### 4.9 SM_Hall_StickBasket · P2
- A woven basket of fallen-wood sticks for the torches, beside the Seat. 60 cm, dark cane. 2k tris.

### 4.10 SM_Hall_BackDoorBar (adds to kit Grate_BackDoor) · P1
- **Story:** the back door was **barred from inside** every night.
- **Look:**
  - a heavy squared wooden bar (`#4A3220`), 220 × 18 × 14 cm, resting in two iron brackets;
  - **claw scratches** along the top where it was lifted every morning;
  - worn smooth at two hand-places.
- 2k tris, 2K. **UE:** an animated lift on the boss's death; sockets `grip_l` and `grip_r`.

### 4.11 Torches and braziers (kit Torch_Wall, Brazier_Tall) · P2
- **SM_Hall_TorchWall:**
  - a bronze wall bracket (`#7A5A32`) holding a wooden torch wrapped in cloth;
  - **wax and soot runs** down the wall plate, showing decades of tending;
  - 1.5k tris.
- **SM_Hall_BrazierTall:**
  - a 140 cm bronze brazier on three legs with a shallow bowl;
  - a soot-blackened rim;
  - a rope-mended leg;
  - 3k tris.
- The flames are Niagara.

### 4.12 SM_Sanctum_ToolRoll · P2
- **Story:** the Owing One's tool roll in the sanctum. Most of the outlines are empty; the one tool left is the boss relic (the root-hook, 06).
- **Look:** an unrolled canvas roll (`#8E8676`), 110 × 40 cm, with stitched pockets; the faded **outlines of tools** printed by years of use; one pocket holding a root-hook (or empty if the relic is taken).
- 2k tris, 2K.

### 4.13 Decals (image-editor textures, never Meshy) · P1
- `DM_Hall_ChalkTally`: Company chalk on the stair, "SCUTTLER HALL — 4 LOST — DON'T TAKE THE BRONZE" (PROPOSED text), a crude crouched clawed figure and tally strokes, in chalk white `#E6E1D3`.
- `DM_Hall_ThroneGraffiti`: "the scuttler's throne" scrawled near the seat (the fair red herring).
- `DM_Hall_RecordEntry`: the record text and the margin note (file 12 §7).
- `DM_Boss_SevenNames`: the seven names inside the mask (PLACEHOLDER).
- `DM_Company_Stamp`: the Salt Company mark, used on the ball, the anchor and the crates. The mark's design is **owner decision B1** (PROPOSED: a balance scale over a single tally stroke).

---

## ID | priority (this file)

| ID | Pri |
|---|---|
| SK_Boss_GraveClawScuttler | P1 |
| SM_Boss_Mask | P1 |
| SM_Boss_Mask_Cracked (A+B, Blender cut) | P1 |
| SM_Boss_Claw_R / _L | P1 |
| SM_Boss_FungusCluster_A / _B / _C | P1 |
| SK_Boss_VowRope + SnapEnds (Blender) | P1 |
| SM_Boss_SpikedBall | P1 |
| SM_Boss_ChainLink (Blender or Meshy) | P1 |
| SM_Boss_Twigs (Blender) | P1 |
| SM_Hall_OwingSeat | P1 |
| SM_Hall_HearingTable | P1 |
| SM_Hall_HearingRecord | P1 |
| SM_Hall_MaskRelief (+ _Empty) | P1 |
| SM_Hall_ChainAnchor | P1 |
| SM_Hall_Bones_A / _B / _C | P1 |
| SM_Hall_BackDoorBar | P1 |
| Decals ×5 (image editor) | P1 |
| SM_Hall_ChainHang | P2 |
| SM_Hall_BannerTorn | P2 |
| SM_Hall_StickBasket | P2 |
| SM_Hall_TorchWall | P2 |
| SM_Hall_BrazierTall | P2 |
| SM_Sanctum_ToolRoll | P2 |

**Owner decisions:** B1, the Salt Company stamp design. B2, the boss height (225 cm upright is PROPOSED). B3, try the crop of the owner's picture first (option A, recommended) or a new clean sheet (option B).
