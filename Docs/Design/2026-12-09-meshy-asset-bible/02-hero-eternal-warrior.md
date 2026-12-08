# 02. Hero: the Eternal Warrior

**Status:** PROPOSED asset specs. The hero's look is **APPROVED** (the Meshy "Emerald Thorn Sovereign" model on the Eternal Warrior's skeleton, the character sheet `Docs/Characters/Reference/Eternal_Warrior_Character_Sheet.png`, and `ArtistBrief_EternalWarrior.md`). Nothing here changes the look. Set and item names come from `2026-12-01-items-and-loot-PROPOSED.md` (PLACEHOLDER).

**VERIFY before generating:** the existing model and the sheet PNG were **not viewed** for this file (turn budget). The base description below comes from the artist brief. Compare it with the in-game model and the sheet, and correct it, especially:
- the thorn motifs implied by "Emerald Thorn Sovereign";
- the exact forehead symbol;
- the engraving style.

**Budget change:** the artist brief asked for 60-80k triangles. This bible uses the owner's 2026-12-09 targets of **30-40k for the hero**, with 8-12k becoming 6-8k for the sword. 30 FPS on PC first, and mobile later, favours the lower number.

---

## 1. SK_Hero_EternalWarrior: base model (regeneration)

- **Role:** the player character. **Priority:** P1, but only if the owner wants the Pro-quality regeneration in the slice. The existing model already works in game, so this is **owner decision H1**. **Faction:** hero.
- **Approach:** *regenerate to match*, not redesign.
  - **Input:** take clean A-pose screenshots of the existing in-game model (front, side and back, unlit material preview on grey) plus the sheet PNG.
  - **Mode:** Meshy image-to-3D, multi-view.
  - **Keep the skeleton:** the new mesh must retarget to the same skeleton (EW's skeleton, Manny-compatible).

### Visual description
- **Build:** male, about 20-25, **178 cm**, athletic, broad shoulders, narrow waist. Head about 1/7.5 of the height; heroic but human, not a bodybuilder.
- **Face:** sharp jaw, straight nose, calm, formal expression.
  - Short trimmed black beard.
  - Long black hair worn **half up**: a top knot or tie at the crown, the rest falling to the shoulder blades.
  - His **approved forehead symbol** (copy it from the sheet; small, centred).
- **Armour:**
  - Black metal plates (`#15171A`, satin, sheen `#2A2F35`) with **royal-gold engraving** (`#A9803A`, rubbed to `#D2A957` on raised edges) in the approved dragon-scale and vine borders.
  - Layered pauldrons (three overlapping lames).
  - Forearm bracers, thigh tassets, shin greaves.
  - **Emerald gems** (`#1FAF63`; emissive mask `#3CFF8F`) on the chest centre, both shoulders and the belt buckle.
- **Cloth:**
  - Emerald tabard (`#145C3A`) front and back, to mid-shin, with a gold-thread trim band 4 cm wide.
  - Two rear cloak panels from the shoulder blades to the calves, **torn at the hem** in 3-4 ragged notches.
  - Mud darkening on the bottom 15 cm.
- **Underlayer:** dark charcoal quilted gambeson (`#26282B`) at the elbows and knees; brown leather straps and buckles (`#3E2A1C`).
- **Wear:** fine scratches on the plate faces, dents on the left pauldron (the shield side), gold rubbed bright at the edges, frayed cord.
- **Silhouette hook:** broad layered shoulders and the two long rear cloak panels, plus the long sword over the back.

### Meshy text-to-3D prompt (fallback only; use image-to-3D)
```
Young male warrior, 178 cm, athletic broad shoulders, A-pose arms 45 degrees out, hands open and empty. Sharp face, short trimmed black beard, long black hair half tied up. Black metal plate armour with worn royal-gold engraved vine and scale borders, layered shoulder, forearm, thigh and shin plates, small emerald gems on chest, shoulders and belt. Emerald tabard and two rear cloak panels, gold trim, torn hems. Dark mythic fantasy, weathered realistic PBR, game-ready, symmetrical, single object, no base, no background
```
**Negative:** shared negative (01 §5.4) + `helmet, face mask, covered forehead, sword, scabbard, cape wrapped around legs, bodybuilder, beard longer than 3 cm, short hair`.

### Concept image prompt (subject; then the CHAR-SHEET block with the callouts)
```
Original fantasy hero, the Eternal Warrior: a man of about 22, 178 cm, athletic with broad shoulders and a narrow waist, calm formal face, sharp jaw, short trimmed black beard, long black hair worn half up with a tie at the crown and the rest falling to the shoulder blades, a small approved emblem centred on the forehead (exactly as on the reference sheet). He wears black satin metal plate armour (#15171A) engraved with worn royal-gold (#A9803A) scale and vine borders that are rubbed bright (#D2A957) on the raised edges: three-lame layered pauldrons, a chest plate with an emerald gem (#1FAF63) at the centre, emerald gems on both shoulders and on the belt buckle, forearm bracers, thigh tassets and shin greaves over a charcoal quilted gambeson (#26282B) with brown leather straps (#3E2A1C). An emerald green tabard (#145C3A) hangs to mid-shin front and back with a 4 cm gold-thread trim; two long rear cloak panels hang straight from the shoulder blades to the calves, torn in ragged notches at the hem, mud-darkened in the bottom 15 cm. Fine scratches on the plates, dents on the left pauldron, frayed cords. Gems unlit in the orthographic views, glowing softly only in the hero view.
```
**Callouts:** the face and the forehead emblem; the chest gem and the engraving; the left gauntlet with an open hand; the belt buckle; the cloak hem.
**Extra image negative:** `helmet covering forehead, sword in hand, cape over arms`.

**Variant prompt (Astra-lit):** the same subject + `All emerald gems and the forehead emblem glow bright emerald (#3CFF8F), a faint emerald light on the nearby plates; for the in-game Astra state, reference only.` Use it as a lighting reference, not for Meshy.

### Meshy settings
- Image-to-3D, multi-view, art style **Realistic**, symmetry **on**.
- Remesh to **quad, 35k tris** (LOD0), PBR, **4K** (or the highest the plan offers).
- Texture prompt: `flat albedo, no baked lighting, black satin metal #15171A, worn gold #A9803A, emerald cloth #145C3A, gems #1FAF63 unlit`.

### UE notes
- **Rig:** retarget to EW's skeleton (Manny-compatible); cloak panels get 3-4 child bones each for physics. Hair: cards or a sculpted mesh with a 2-bone tie.
- **Materials:** separate slots for skin, hair, cloth, leather, black metal, gold, and emerald (emissive). Split them in Blender, because Meshy gives one texture set.
- **Emissive masks:** gems, the forehead emblem, eyes (see the artist brief). The game drives them during Astra.
- **Sockets:**
  - `hand_r_weapon` (the sword grip);
  - `back_sword` (diagonal across the back);
  - `head_helm` (rigid helms);
  - `chest_amulet` (amulet close-ups);
  - `hand_l_ring`.
- **Scale:** 178 cm, feet at Z=0. **LODs:** 35k / 17k / 9k / 4k.
- **Rule:** no helm, hood or mask may cover the forehead emblem (items doc §3.3).

**Variants:** `MI_Hero_Dmg` (mud, scratches and torn cloth grow over a run; a material parameter). Ultimate form (extra gold plates and a forming helm) is P3, a separate asset `SK_Hero_EternalWarrior_Ultimate`, which needs the owner's OK because it adds a helm. **Owner decision H2.**

---

## 2. Armour and costume sets

**How gear fits the body (important):** Meshy cannot make armour that is already skinned to an existing body. Two methods:
- **Chest armour = a skinned layer.**
  - Generate the armour **on a copy of the hero in A-pose**: image-to-3D of the hero wearing it.
  - In Blender, delete the body and keep the armour shell.
  - Transfer the skin weights from the base hero (Data Transfer, nearest face).
  - Hide the base tabard and chest where the new piece covers them (material slot masks).
  - Use the per-body clearance work (commit 05a93db) so it fits both bodies.
  - Budget: 8-15k tris, 2K textures.
- **Helms = rigid pieces** on `head_helm`, 2-5k tris, 1-2K textures. Every helm leaves the forehead emblem **visible**.
- **Rarity tiers Common to Rare** are material instances on the same mesh (`M_Gear_Master`: `Wear`, `InlayMask`, `DetailMask`). Only Legendary and Set pieces get their own meshes.

### 2.1 Set A: The Gatekeeper's Watch (built "guard set") · Guardian · Kingdom · **P2**
- **SK_Armour_WatchCoat:**
  - a quilted forest-weave long coat (`#4A4A3A`, olive-grey);
  - an obsidian scale panel over the chest and stomach (`#15171A`, 3 cm scales);
  - gold cord lacing down the front (`#A9803A`);
  - a high padded collar;
  - **set motif:** a gate-and-lantern mark (a square arch with a small lamp inside) inlaid in teal-white (`#BFEDE6`) on the left breast and on both shoulder caps.
  - Wear: a faded sun line across the shoulders, as if worn at a post for years.
- **SM_Helm_WatchBand:** a gold-banded leather circlet (2.5 cm band) sitting **above** the forehead emblem, a small lantern-shaped boss at each temple, and the motif at the back.
- **Silhouette hook:** the high collar and the long coat skirt.
- **3D prompt (coat):**
  ```
  Long quilted forest-weave coat with obsidian scale panel on chest, gold cord lacing down the front, high padded collar, small gate-and-lantern emblem inlay on left breast and shoulder caps, worn on a 178 cm athletic man in A-pose, hands open. Olive-grey cloth, black scales, worn gold. Dark mythic fantasy, weathered realistic PBR, game-ready, symmetrical, single object, no base, no background
  ```
- **Image subject:** the hero subject (section 1) with the tabard replaced by the coat above. Hex: `#4A4A3A`, `#15171A`, `#A9803A`, motif `#BFEDE6`. Callouts: the motif, the collar, the circlet on the head with the emblem showing.
- **Negative extras:** `hood, helmet over forehead`.

### 2.2 Set B: The Keeper's Lamp (built "Astra set") · Astra-weaver · maker unknown · **P2**
- **SK_Armour_LampCoat:**
  - a layered, wrapped scholar's coat in deep slate (`#2F3540`), with long narrow sleeves under short shoulder capes;
  - soot-darkened cuffs;
  - a broad sash with **set motif: a small flame inside a ring**, in teal-white inlay (`#BFEDE6`) at the sash knot and on each shoulder cape.
  - It is cloth-heavy and plate-light: the one costume that reads "reader", not "soldier".
  - Story detail: wax drips on the left sleeve.
- **SM_Helm_ReadingCirclet:** a thin dark-bronze wire circlet (`#5A4630`) with a small lens-ring hanging at one temple, above the emblem.
- **Silhouette hook:** the narrow long sleeves and the shoulder capes.
- **3D prompt (coat):**
  ```
  Layered wrapped scholar coat, deep slate cloth, long narrow sleeves under short shoulder capes, broad sash with a small flame-in-ring emblem, soot on cuffs, wax drips on left sleeve, worn on a 178 cm athletic man in A-pose, hands open. Dark mythic fantasy, weathered realistic PBR, game-ready, symmetrical, single object, no base, no background
  ```
- **Image subject:** the hero subject with the plate replaced by the coat. Hex: `#2F3540`, `#5A4630`, motif `#BFEDE6`. Callouts: the sash motif, the circlet, the wax-dripped sleeve.

### 2.3 Maker armours (one mesh each; tiers are material instances)

| ID | Maker | Pri | Look (silhouette hook in bold) | Hex |
|---|---|---|---|---|
| SK_Armour_LevyCoat | Kingdom | P2 | quilted forest-weave coat, obsidian scale plates on the chest, gold cord lacing; **short skirt to mid-thigh** | `#4A4A3A`, `#15171A`, `#A9803A` |
| SK_Armour_HaulJack | Salt Company | P2 | oil-black leather jack, three riveted steel bands round the torso, **a cargo-hook ring at the right hip**, crude stitching | `#1C1C1F`, `#3A2A1E`, rust `#7A3E1E` |
| SK_Armour_HushWrap | Ash Vow | P2 | layered grey wrap crossed over the chest, violet-stained edges, **one horizontal ash line painted on the left breast** | `#7D7A76`, `#6E4A96` |
| SK_Armour_BarkMantle | Rootborn | P2 | **bark plates grown together like shingles** over the shoulders and chest, moss in the joints | `#3B2E22`, `#4E5B32` |
| SK_Armour_PatchCoat | Tollkeeper | P3 | coat in two cultures' cloth, eleven visible mends, **a household sign stitched on the back** | `#C08A2E`, `#2E3F6E`, `#8E3B2E` |

**Prompt pattern for each** (fill in the look):
```
[Look], worn on a 178 cm athletic man in A-pose, hands open, dark mythic fantasy, weathered realistic PBR, game-ready, symmetrical, single object, no base, no background
```
**Image subject:** the hero subject with the tabard and chest replaced by the look, using the hex values in the table. Callouts: the hook detail and the back.

**Variant:** each maker armour has a `_Rare` material instance (inlay on) and a worn `_Common` one.

### 2.4 Maker helms (rigid, on `head_helm`; forehead always visible)

| ID | Maker | Pri | Look |
|---|---|---|---|
| SM_Helm_WatchBand | Kingdom | P2 | see Set A |
| SM_Helm_BreakerMask | Salt Company | P2 | the Breaker's beast-skull helm-mask (04, SK_Enemy_SaltBreaker), **worn pushed up on top of the head** so the face and emblem show; red glass eye slits `#9E1B14` |
| SM_Helm_MossHood | Ash Vow | P2 | grey hood, the edge pasted with violet lamp-moss (emissive mask, low); a hood **folded back** off the forehead |
| SM_Helm_CrownOfTwigs | Rootborn | P2 | a woven ring of living twigs with tiny leaves; a vertex-colour bloom parameter |
| SM_Helm_FerrymanHat | Tollkeeper | P3 | a wide woven hat with a painted brim (ochre and indigo bands) |

The Moss Hood is a static hood shape that sits behind the head, not a skinned hood.

---

## 3. The hero's weapons

**Canon:** the black greatsword is the hero's sword (Story Bible §2A.1), and its blade never changes. The weapon loot slot is **fittings** on that sword (items doc §3.1), which awaits **owner decision 9.1**. No other weapon classes are invented for the hero.

### 3.1 SM_Wpn_Hero_Greatsword · P1 (regenerate to match the existing sword) · hero
- **Description:**
  - **Proportions:** total 150 cm; blade 112 × 7 cm, broad, straight, double-edged, two-handed; grip 30 cm; crossguard 28 cm.
  - **Blade:** black (`#111316`, polished satin, edge bevel lighter `#3A3F45`). **Emerald runes** run down the fuller in a single column (emissive mask; `#1FAF63` / glow `#3CFF8F`).
  - **Grip:** black leather wrap (`#1A1512`).
  - **Guard:** gold (`#A9803A`), dragon-inspired, the wings swept slightly toward the blade.
  - **Pommel:** gold, faceted.
  - **Wear:** nicks on both edges near the middle, gold worn bright on the guard's top.
  - **Silhouette hook:** the long broad black blade with a bright gold guard: the gold must read at 10 m.
- **3D prompt:**
  ```
  Two-handed greatsword, 150 cm, broad straight double-edged black blade with a single column of carved runes down the fuller, swept gold dragon-wing crossguard, black leather-wrapped long grip, faceted gold pommel, small nicks on the edges. Dark mythic fantasy, weathered realistic PBR, game prop, single object, point up, no hand, no base, no background
  ```
- **Negative:** shared negative + `hand, scabbard, curved blade, serrated edge, glowing aura, gems on blade`.
- **Image subject:**
  ```
  A single two-handed greatsword standing point up: 150 cm overall, a broad straight double-edged blade 112 cm long and 7 cm wide in black polished-satin steel (#111316) with a lighter bevelled edge (#3A3F45), a single column of carved runes down the fuller (unlit in the orthographic views, glowing emerald #3CFF8F only in the 3/4 view), a swept gold (#A9803A) dragon-inspired crossguard 28 cm wide with the wings angled toward the blade, a 30 cm grip wrapped in black leather (#1A1512), a faceted gold pommel; small nicks along both edges near the middle, the gold rubbed bright on top of the guard.
  ```
  Then paste PROP-SHEET with callouts: the guard, the pommel, a rune close-up.
- **Settings:** image-to-3D from a sheet crop or the existing sword; triangle remesh **6-8k**; PBR 2K. Emissive mask: the runes.
- **UE notes:**
  - pivot at the grip centre;
  - sockets `socket_guard`, `socket_grip`, `socket_pommel` (fittings), `trail_start` and `trail_end` (the blade trail, already built), `tip`;
  - LODs 7k / 3k / 1.2k.
- **Variants:** `MI_Greatsword_AstraLit` (runes at full emissive).

### 3.2 SM_Wpn_Hero_Scabbard · P2
- A black lacquered wooden scabbard (`#1A1A1C`) with gold chape and throat fittings and two leather straps.
- It mounts diagonally on `back_sword`, and is open on one side so the draw animation does not need to clear a full sheath (a back-carry harness).
- 2k tris, 1K textures.
- **3D prompt:**
  ```
  Back scabbard for a 150 cm greatsword, black lacquered wood, open-sided carry harness, gold throat and tip fittings, two leather shoulder straps with bronze buckles, dark mythic fantasy, weathered realistic PBR, game prop, single object, no base, no background
  ```

### 3.3 Sword fittings (weapon-slot loot) · P2 if 9.1 is approved, else cut

Each fitting is 1-3k tris with 1K textures (2K for Legendary). Each is a separate small static mesh snapped to the sword's sockets. Generate each as a single object; the image subject is the look plus PROP-SHEET.

| ID | Maker | Look and prompt core |
|---|---|---|
| SM_Fit_CourtyardHilt | Kingdom | a gold-wire wrapped grip, a carved wooden crossguard shaped as **two broad leaves**, oiled teak `#4A3220` and gold wire `#A9803A` |
| SM_Fit_TallyGuard | Salt Company | a riveted oil-black steel crossguard (`#1C1C1F`), a chain-wrapped grip, **a red trade-glass pommel** `#9E1B14` |
| SM_Fit_HookPommel | Ash Vow | an ash-grey cord wrap (`#7D7A76`), a **hook-blade spike pommel**, a violet moss stain `#6E4A96` |
| SM_Fit_ThornheartGrip | Rootborn | a heartwood grip (`#6B4A2B`), **a living thorn crossguard** grown round the blade base |
| SM_Fit_LedgerWrap | Tollkeeper | a cord wrap in four painted household colours, knotted many times (P3) |

Fitting 3D prompt pattern:
```
Sword [crossguard/grip/pommel] fitting only, [look], dark mythic fantasy, weathered realistic PBR, small game prop, single object, no blade, no hand, no base, no background
```

---

## 4. Astra VFX reference notes (no Meshy models unless listed)

- Astra casts and the blade trail are built (fab plan, 00f167c). Astra is **emerald** (`#3CFF8F` core, `#1FAF63` edge). It is the only emerald effect in the game besides the hero's gems and the Astra Weave ring.
- **Meshy is not used for VFX.** Flames, arcs, runes and glows are Niagara.
- **Two optional mesh helpers:**
  - **SM_FX_AstraBlade:** a 2k-tri copy of the greatsword blade for a "projected blade" mesh particle. Make it in Blender from SM_Wpn_Hero_Greatsword's LOD2, not from Meshy. P2.
  - **SM_FX_RuneRing:** a flat ring with a cut-out rune band for a ground decal or mesh. Make it as a texture in an image editor, not in Meshy. P2.
- **Readability:** Astra's emerald must stay distinct from the boss fungus cyan-teal (`#3FE0D0`) and from Rare gold. Check both in the boss hall in one screenshot (08's checklist).

---

## ID | priority (this file)

| ID | Pri |
|---|---|
| SK_Hero_EternalWarrior | P1 (owner decision H1) |
| SM_Wpn_Hero_Greatsword | P1 |
| SK_Armour_WatchCoat | P2 |
| SM_Helm_WatchBand | P2 |
| SK_Armour_LampCoat | P2 |
| SM_Helm_ReadingCirclet | P2 |
| SK_Armour_LevyCoat | P2 |
| SK_Armour_HaulJack | P2 |
| SK_Armour_HushWrap | P2 |
| SK_Armour_BarkMantle | P2 |
| SM_Helm_BreakerMask | P2 |
| SM_Helm_MossHood | P2 |
| SM_Helm_CrownOfTwigs | P2 |
| SM_Wpn_Hero_Scabbard | P2 |
| SM_Fit_CourtyardHilt | P2 (decision 9.1) |
| SM_Fit_TallyGuard | P2 (decision 9.1) |
| SM_Fit_HookPommel | P2 (decision 9.1) |
| SM_Fit_ThornheartGrip | P2 (decision 9.1) |
| SM_FX_AstraBlade | P2 (Blender, not Meshy) |
| SM_FX_RuneRing | P2 (texture, not Meshy) |
| SK_Armour_PatchCoat | P3 |
| SM_Helm_FerrymanHat | P3 |
| SM_Fit_LedgerWrap | P3 |
| SK_Hero_EternalWarrior_Ultimate | P3 (decision H2) |
