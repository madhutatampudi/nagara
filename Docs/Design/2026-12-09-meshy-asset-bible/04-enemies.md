# 04. Enemies: worlds 1-2

**Status:** PROPOSED asset specs. Factions, enemy names and "why it looks like that" come from `2026-12-01-enemy-factions-and-roster-PROPOSED.md`. Enemy origin option C is APPROVED: human factions plus forest-grown guardians. **All names are PLACEHOLDER.** Release scope is worlds 1-2 only (Decisions.md, 2026-12-09).

**This file replaces the prompts in `Docs/Characters/MeshyPrompts_Enemies.md`.** Those prompts were written before option C, so they are rewritten here, not reused.

| Old prompt name (2026-11-20) | New roster enemy | What changed in the prompt |
|---|---|---|
| Undead Archer "The Forsaken" | **Husk Archer** (Rootborn) | not undead: **roots grown through** a dead levy archer's armour; no ghost glow, no "spectral" |
| Shadow Warrior "The Silent Blade" | **Hush Knife** (Ash Vow) | the violet "eyes" are lamp-moss paste on the mask edge; the knives are forest-workers' hook blades |
| Demon Knight "The Fallen" | **Salt Breaker** (Salt Company) | not demonic: a **beast-skull helm-mask** with **red trade-glass eye slits**; oil-blacked outsider steel; welded salvage greatsword |
| Sorcerer "The Arcane Master" | **Moss Reciter** (Ash Vow) | no magic: a **spore censer** instead of a gemstone; the gold forehead markings are dropped for **one grey moss-ash line** |
| Forest Beast "The Wild Guardian" | **Thornback** (Rootborn) | a big forest cat the forest is growing over; amber eyes kept |

**Polycount change:** the old document asked for 40-60k at LOD0. This bible uses the owner's 2026-12-09 targets of **15-25k** for enemies (30 FPS).

## Mapping: the task's terms → roster

| Brief term | Roster enemy | Faction | World | Source |
|---|---|---|---|---|
| raiders | Raider (built in code) | Salt Company | 1 | roster §4 |
| shield raider | **Shield Raider: NEW** (owner OK needed, decision E1) | Salt Company | 1 | this file |
| archer | Husk Archer | Rootborn | 1 | roster §2.1 |
| flanker | Hush Knife | Ash Vow | 2 (roster put it in world 4; moved for release scope, decision E2) | roster §2.2 |
| elites | Raider Elite (variant); Salt Breaker; the Factor (named) | Salt Company | 1 | roster §2.3, §3.1 |
| Salt Company looters | **Looter** (the boss adds, Decisions.md 2026-12-09) | Salt Company | 1 (hill city) | Decisions.md |
| Rootborn guardians | Husk Archer, Thornback, Old Thornback, Reed Lurker | Rootborn | 1, 2 | roster §2, §3.3, §4 |
| (world 1 extras) | Hook Hauler, Pot Thrower | Salt Company | 1 | roster §4 |
| (world 2) | Ash Sworn, Moss Warden, Moss Reciter | Ash Vow | 2 | roster §2.4, §4 |

**The world 2 boss is not named in any file read.** It is **owner decision E3**, so no model is written here.

---

## Default settings for every enemy (state only the differences below)

- **Meshy:**
  - image-to-3D, multi-view (crops of the concept sheet, 01 §5.5), art style **Realistic**, symmetry **on** for the base;
  - remesh **quad, 20k tris** (range 15-25k), PBR **2K**;
  - texture prompt: `flat albedo, no baked lighting`, plus the hex values.
- **UE:**
  - humanoids retarget to the **UE5 Mannequin** (the current enemy anims run on it);
  - sockets `hand_r_weapon`, `hand_l_weapon`, `head`, `back_carry`;
  - LODs 20k / 10k / 5k / 2k;
  - feet at Z=0; height as listed.
- **Weapons:** **always separate** static meshes, 2-6k tris, 1-2K textures; pivot at the grip; sockets `trace_start` and `trace_end`.
- **Elite rule:** an elite is the same mesh +8% scale, a `_Elite` retexture (cleaner, richer metal, one gold or red-glass accent), and **one added silhouette piece** listed per enemy. It costs one Meshy retexture, plus one small prop generation.
- **Faces:** Meshy faces are weak at range. Most enemies cover the lower face (a dust scarf, a mask, a hood), which also sells the faction.
- **Negative for every enemy:** the shared negative (01 §5.4) + `emerald green, undead, zombie, demon, horns on human, glowing aura, magic runes`, plus the extras listed.
- **Image prompt:** the subject below, then the **CHAR-SHEET** block (01 §5.5) with the callouts listed, then IMAGE-NEGATIVE.

---

## 1. Salt Company (outsider salvagers) · world 1

Look language: oil-blacked riveted steel `#1C1C1F`, rust `#7A3E1E`, raw hemp `#9C8A66`, leather `#3A2A1E`, chalk `#E6E1D3`, red trade glass `#9E1B14`. **Salvaged kingdom pieces are worn wrong**: gold where it doesn't belong, and upside down.

### 1.1 SK_Enemy_Raider · P1
- **Role:** the basic melee enemy, already built in code. This replaces its model.
- **Height:** 180 cm, wiry.
- **Look:**
  - a mismatched oil-black leather jerkin with a riveted steel collar;
  - raw hemp trousers wrapped at the calves;
  - a dusty grey-brown **scarf over the nose and mouth**, and a short leather cap;
  - **a kingdom gold bracer strapped on as a shin guard** (worn wrong, `#A9803A`, dented);
  - a rope-bound salvage bundle on the back (a bronze lamp, a door hinge, a chair leg);
  - a tally chit on a cord at the neck.
- **Hook:** the bundle on the back and one bright gold shin.
- **3D prompt:**
  ```
  Wiry male scavenger warrior, 180 cm, A-pose, hands open and empty. Oil-black leather jerkin with riveted steel collar, hemp trousers wrapped at calves, dusty scarf over nose and mouth, short leather cap, one dented ornate gold bracer strapped on as a shin guard, rope-bound bundle of salvage on his back, tin token on a neck cord. Dark mythic fantasy, weathered realistic PBR, game-ready, symmetrical, single object, no base, no background
  ```
- **Image subject:**
  ```
  A Salt Company raider: a wiry outsider scavenger, 180 cm, lean and sun-darkened, eyes narrowed over a dusty grey-brown scarf (#6E6656) covering nose and mouth, a short black leather cap. Oil-blacked leather jerkin (#1C1C1F) with a riveted steel collar and crude stitching, raw hemp trousers (#9C8A66) wrapped with cord at the calves, soft leather boots caked with mud. Strapped to his right shin, upside down, a dented ornate kingdom gold bracer (#A9803A) worn as a shin guard. On his back a rope-bound bundle of salvage: a bronze lamp, an iron door hinge, a carved chair leg. A stamped tin tally chit on a cord at the neck. Scratches, mud to the knee, a torn sleeve.
  ```
  Callouts: the scarf and cap; the gold shin bracer; the salvage bundle; the tally chit.
- **Weapon: SM_Wpn_Raider_Cleaver (P1).**
  - A broad, single-edged chopping cleaver, 70 cm, in oil-black steel with a bright ground edge, a riveted wooden grip and a leather wrist loop; a notch filed in the spine (a tally).
  - 3D prompt:
    ```
    Broad single-edged chopping cleaver 70 cm, oil-black forged steel with a bright ground edge, riveted wooden grip, leather wrist loop, small tally notches filed on the spine, dark mythic fantasy, weathered realistic PBR, game prop, single object, no hand, no base, no background
    ```
- **Elite: SK_Enemy_Raider_Elite (P1).** Retexture with a steel breastplate wash and red trade-glass studs. Added piece: **SM_Raider_Elite_Pauldron**, a single big salvaged kingdom pauldron with gold lames, worn on the right shoulder (2k tris).
- **Variants:** `_ColA` (grey scarf, brown jerkin) and `_ColB` (rust scarf) for crowd variety.

### 1.2 SK_Enemy_ShieldRaider · P1 (**NEW**, decision E1)
- **Role:** a front-line blocker that teaches the guard break and flanking.
- **Height:** 185 cm, heavy.
- **Look:**
  - a padded quilted jack (`#5A4A38`) under a riveted steel plackart;
  - an iron skull cap with a nose bar, and a scarf below it;
  - thick leather vambraces;
  - a hemp sash;
  - salvaged kingdom gold buttons sewn on as trophies.
- **Hook:** the shield (a separate model) and a heavy stance.
- **3D prompt:**
  ```
  Heavy male scavenger soldier, 185 cm, A-pose, hands open and empty. Padded quilted jack under a riveted oil-black steel chest plate, iron skull cap with nose bar, dusty scarf over mouth, thick leather vambraces, hemp sash, salvaged gold buttons sewn on as trophies, muddy boots. Dark mythic fantasy, weathered realistic PBR, game-ready, symmetrical, single object, no base, no background
  ```
- **Image subject:** as the 3D prompt, with hex jack `#5A4A38`, plate `#1C1C1F`, scarf `#6E6656`, gold `#A9803A`, sash `#9C8A66`, a broken nose visible above the scarf. Callouts: the helmet, the vambrace, the button trophies.
- **Weapons:**
  - **SM_Wpn_CartDoorShield (P1):** a **plank door from a Company cart** turned into a shield, 110 × 60 cm; iron bands and hinges still on; chalked tally strokes (a decal); a hemp arm strap; a scorched corner.
    ```
    Rectangular shield made from a wooden cart door 110 by 60 cm, weathered planks, iron bands and old hinges still attached, rope arm strap on the back, scorched corner, dark mythic fantasy, weathered realistic PBR, game prop, single object, front facing, no arm, no base, no background
    ```
  - **SM_Wpn_ShortAxe (P1):** a 55 cm short axe, oil-black head, ash haft.
- **Elite:** an iron-banded shield with a **Rootborn bark plate nailed on** (the Company hunts guardians); a red glass boss.

### 1.3 SK_Enemy_Looter · P1 (the boss adds)
- **Role:** looters who followed the hero into the temple. They enter at 55% and 30%, and **the boss's sweeps hit them too**.
- **Height:** 172 cm, thin and ragged.
- **Look:**
  - no armour; a patched shirt and a quilted vest;
  - a cloth hood and **a scarf tied over the face**;
  - an empty **loot sack** over the shoulder (a separate prop);
  - a small clay lamp hanging at the belt;
  - a **Company tally token** on a string;
  - bare forearms with rope burns.
- **Hook:** the sack over the shoulder and the hunched, scared posture (animation).
- **3D prompt:**
  ```
  Thin ragged male looter, 172 cm, A-pose, hands open and empty. Patched linen shirt and quilted vest, cloth hood and scarf tied over the face, small clay lamp hanging at the belt, stamped tin token on a string, rope burns on bare forearms, worn sandals. Dark mythic fantasy, weathered realistic PBR, game-ready, symmetrical, single object, no base, no background
  ```
- **Image subject:** as the prompt, hex shirt `#B8AD92`, vest `#5E523C`, hood `#4A4238`. Callouts: the lamp, the token, the forearm.
- **Weapon:** **SM_Wpn_PryBar (P1)**, a 75 cm iron pry bar with a flattened, hooked end and rust; it doubles as a prop in 03's bones (07).
- **Elite:** none. **Variant:** `_ColA` and `_ColB`.

### 1.4 SK_Enemy_HookHauler · P2
- **Height:** 188 cm, thick-armed.
- **Look:** a heavy leather work apron to the shins; bare scarred arms with **crane-worker's leather palm guards**; a rope harness across the chest; an iron cap.
- **Hook:** the apron and the chain coil on the shoulder.
- **3D prompt:**
  ```
  Big thick-armed male dock worker, 188 cm, A-pose, hands open and empty, heavy leather work apron to the shins, bare scarred arms, leather palm guards, rope harness across the chest, iron cap, scarf over the mouth, coil of chain on the left shoulder, dark mythic fantasy, weathered realistic PBR, game-ready, symmetrical, single object, no base, no background
  ```
- **Weapon:** **SM_Wpn_CargoHook (P2)**, a 45 cm forged cargo hook. The chain uses SM_Boss_ChainLink as a cable.
- **Elite:** a double hook and a beast-plate apron front.

### 1.5 SK_Enemy_PotThrower · P2
- **Height:** 170 cm, slight.
- **Look:** a satchel of clay fire-pots across the body; **scorched sleeves** and burnt fingertip wraps; a leather apron; goggle-like eye cloths pushed up.
- **3D prompt:**
  ```
  Slight nervous male scavenger, 170 cm, A-pose, hands open and empty, leather satchel full of small clay pots across the body, scorched sleeves, burnt cloth wraps on the fingers, short leather apron, cloth eye shades pushed up on the forehead, scarf over the mouth, dark mythic fantasy, weathered realistic PBR, game-ready, symmetrical, single object, no base, no background
  ```
- **Weapon:** **SM_Wpn_FirePot (P2)**, a 15 cm round clay pot with a rag fuse and a wax seal; a projectile.
- **Elite:** a bandolier of pots and an oil-blackened coat.

### 1.6 SK_Enemy_SaltBreaker · P2 (heavy elite)
- **Height:** 213 cm, massive.
- **Look:**
  - oil-blacked outsider steel plate (`#1C1C1F`) with crude rivet lines;
  - a **helm-mask hammered from a Thornback's skull plate**: bark-textured bone, two curved horn-thorns, **two slits of red trade glass** for eyes (`#9E1B14`, glossy, not emissive);
  - chains across the chest carrying **salvage: tool heads, a bell clapper, a door ring**;
  - a hemp kilt over mail;
  - huge gauntlets.
- **Hook:** the horned skull-mask and the salvage chains.
- **3D prompt:**
  ```
  Towering heavy male enforcer, 213 cm, A-pose, hands open and empty, oil-blacked riveted steel plate armour, helm-mask made from a big beast skull plate with two curved horn-thorns and two red glass eye slits, chains across the chest hung with salvaged tool heads, a bell clapper and an iron door ring, hemp kilt over mail, huge gauntlets, dark mythic fantasy, weathered realistic PBR, game-ready, symmetrical, single object, no base, no background
  ```
- **Negative extras:** `demon face, crimson glow, wings, infernal`.
- **Image subject:** as the prompt with hex values; red glass unlit. Callouts: the skull helm (front and side), the salvage chain, a gauntlet.
- **Weapon: SM_Wpn_BreakerGreatsword (P2).** **Two salvaged blades forge-welded** side by side: 160 cm, a visible weld seam and rivets; one blade is kingdom work with a gold fuller line, one is outsider steel; a grip wrapped in chain.
  ```
  Oversized crude greatsword 160 cm made from two different blades forge-welded together, visible weld seam and rivets, one half dark outsider steel, one half older blade with a worn gold line, grip wrapped in chain, heavy iron pommel, dark mythic fantasy, weathered realistic PBR, game prop, single object, point up, no hand, no base, no background
  ```
- **Elite:** this *is* the elite class.

### 1.7 SK_Enemy_Factor · P2 (world 1 named boss: a Salt Breaker)
- **Base:** SK_Enemy_SaltBreaker, retextured and with extras.
- **Extras:**
  - quarry stone dust in every seam;
  - **family tokens on a cord** at the belt (three carved wooden tokens);
  - a stamped tin tally board on a chain at the hip;
  - the mask scratched with three tally marks (three crates short).
- **New pieces:** SM_Factor_FamilyTokens (P2) and SM_Factor_TallyBoard (P2). The keep's tally-board wall prop is in 07.

---

## 2. Rootborn (forest-grown guardians) · worlds 1-2

**Glow colour: owner decision 6.1, still open.** PROPOSED: cyan-teal `#3FE0D0`, matching the boss fungus. All Rootborn glow is an emissive mask, so it can be changed later.
- Bark `#3B2E22`, heartwood `#6B4A2B`, moss `#4E5B32`.

### 2.1 SK_Enemy_HuskArcher · P1
- **Role:** a ranged sentry at the old watch posts.
- **Height:** 188 cm, thin.
- **Look:**
  - a fallen **levy archer's kit**, the archer's own: a rotted quilted coat (`#4A4A3A`), cracked obsidian scale plates at the chest, a gold-trimmed shoulder strap, a **torn hood**;
  - **roots run inside the armour and through the bones like a frame inside a kite**: root cords wrap the forearms and shins and come out at the collar and the knees;
  - bark grows over the joints;
  - the face under the hood is root and bark with two small glow points (the emissive mask);
  - no rotting flesh: bone and root only.
- **Hook:** the hood and the root strands trailing from the elbows.
- **3D prompt:**
  ```
  Tall thin humanoid guardian grown from tree roots inside an old archer's armour, 188 cm, A-pose, hands open and empty, rotted quilted coat, cracked black scale plates on chest, gold-trimmed shoulder strap, torn hood, roots wrapping forearms and shins and growing out at collar and knees, bark over joints, face of roots and bark in the hood, dark mythic fantasy, weathered realistic PBR, game-ready, symmetrical, single object, no base, no background
  ```
- **Negative extras:** `skeleton warrior, rotting flesh, spectral, ghost, blue glow, skull face`.
- **Image subject:** as the prompt with hex values; the glow points shown only in the hero view. Callouts: the face in the hood, a root-wrapped forearm, the strap.
- **Weapon: SM_Wpn_RootBow (P1).** A 160 cm longbow, **half carved wood and half living root grown along the stave**; the old grip wrap rotted; small leaves at one tip. The **bowstring is a UE cable**, not mesh.
  ```
  Longbow 160 cm, half old carved dark wood and half living tree root grown along the stave, rotted leather grip wrap, a few small leaves at one tip, no string, dark mythic fantasy, weathered realistic PBR, game prop, single object, upright, no hand, no base, no background
  ```
  - **SM_Wpn_RootArrow (P1):** a thorn-tipped root arrow (500 tris).
- **Elite:** more bark and a **fallen signal horn** grown into the chest (an added piece).

### 2.2 SK_Enemy_Thornback · P1 (if world 1's first Rootborn includes it; else P2; decision E4)
- **Height:** 122 cm at the shoulder, 190 cm nose to tail. A quadruped.
- **Look:**
  - a large forest cat, its build broad-shouldered and long-tailed, with no real-species pattern copied;
  - dark brown fur (`#3A2C22`) with moss-green tinges;
  - **bark plates grown over the back and shoulders like shingles**, thorn spurs along the spine;
  - glowing growths where the bark is thickest (mask);
  - **amber eyes** (`#D08A2A`);
  - a **scarred muzzle** from Company hunters, and one ear notched.
- **Hook:** the bark-shingled back and the thorn spine.
- **3D prompt:**
  ```
  Large four-legged forest cat creature, 122 cm at the shoulder, powerful shoulders, long tail, heavy paws, dark brown fur with moss tinges, bark plates grown over back and shoulders like shingles, thorn spurs along the spine, scarred muzzle, notched ear, amber eyes, neutral standing pose on four legs, mouth closed, dark mythic fantasy, weathered realistic PBR, game-ready, single object, no base, no background
  ```
- **Negative extras:** `wolf, cute, cub, rider, saddle, wings, open mouth, tiger stripes`.
- **Image subject:** see section 5, then the **QUAD-SHEET** block (01 §5.5), **not** CHAR-SHEET. Callouts: the head and the muzzle scar, a paw, the back plates.
- **Settings:** symmetry on; 22k tris. **Custom quadruped rig in Blender** (spine, neck, head, jaw, a 6-bone tail chain, four legs); Meshy's auto-rig is humanoid-only.
- **Elite:** "old" Thornback, more wood than cat (a retexture plus extra bark pieces).

### 2.3 SK_Enemy_OldThornback · P2 (chapter 1 guardian boss, mission 5)
- **Look:** the oldest Thornback, **almost all wood**: a walking thicket of root and branch about 200 cm at the shoulder, with **a cat's skull visible inside** the woven wood; moss, ferns, a heavy glow at the core.
- Uses the Thornback skeleton, scaled. 35k tris (it is a boss).
- **Death variant:** it flowers (`MI_OldThornback_Flower`, a vertex-colour bloom).
- **3D prompt:**
  ```
  Huge four-legged creature made of woven roots and branches shaped like a giant cat, 200 cm at the shoulder, an old cat skull visible inside the woven wood of the head, moss and ferns growing on its back, thorny tail of twisted roots, neutral standing pose, dark mythic fantasy, weathered realistic PBR, game-ready, single object, no base, no background
  ```

### 2.4 SK_Enemy_ReedLurker · P2 (world 2)
- **Look:**
  - a guardian **grown through a drowned boat**: a hunched biped about 210 cm;
  - a **hull plank for a back** with rivets and old paint (`#2E3F6E` faded);
  - broken oars forming the forearms;
  - **reeds for hair**; dripping weed; a grey-green waterlogged colour.
- **Rig:** a custom rig (long arms, a hunched spine).
- **3D prompt:**
  ```
  Hunched humanoid water guardian 210 cm grown from a drowned wooden boat, curved hull planks with old faded blue paint forming its back, broken oars forming long forearms, bundles of reeds for hair, dripping waterweed, waterlogged grey-green wood, A-pose arms out, dark mythic fantasy, weathered realistic PBR, game-ready, single object, no base, no background
  ```

---

## 3. Ash Vow (hard-line remnant) · world 2

Look language: ash grey `#7D7A76`, soot `#3A3835`, lamp-moss violet `#6E4A96` (glow mask `#A070E0`, low). **The count-mark is one horizontal grey ash line on the brow.**

### 3.1 SK_Enemy_AshSworn · P2 (rank and file)
- **Height:** 175 cm, young.
- **Look:**
  - kingdom clothes (an indigo wrap, faded) **smeared with grey ash** over the skin and the cloth;
  - **one ash line across the brow**;
  - a cloth sash;
  - bare forearms;
  - a woodcutter's leather hand guards.
- **3D prompt:**
  ```
  Young lean male zealot, 175 cm, A-pose, hands open and empty, faded indigo wrapped tunic and trousers smeared with grey ash, grey ash on the skin of arms and face, one horizontal ash line across the forehead, cloth sash, leather hand guards, bare feet in wrapped sandals, dark mythic fantasy, weathered realistic PBR, game-ready, symmetrical, single object, no base, no background
  ```
- **Negative extras:** `three lines on forehead, tilak, religious mark, priest`.
- **Weapons:** **SM_Wpn_WoodAxe (P2)**, a 75 cm woodcutter's axe; **SM_Wpn_Torch (P2)**, a 60 cm pitch torch (shared with 07).
- **Elite:** a squad leader with a grey half-cloak and a violet moss band on the arm.

### 3.2 SK_Enemy_HushKnife · P2 (flanker)
- **Height:** 175 cm, lean.
- **Look:**
  - a hood and a wrapped face cloth hiding the whole face;
  - **lamp-moss paste along the mask's eye edge** (two violet glow arcs: an emissive mask, not eyes);
  - layered ash-grey leather and wrap (`#7D7A76`) stained violet at the edges;
  - light shoulder guards and forearm bracers;
  - a short tattered cloak to the hip;
  - a belt of **round spore-bombs** (clay balls).
- **3D prompt:**
  ```
  Lean stealth scout, 175 cm, A-pose, hands open and empty, hood and wrapped cloth mask hiding the whole face, a thin paste line around the eye slit, layered ash-grey leather and cloth wraps stained violet at the edges, light shoulder guards, forearm bracers, short tattered hip cloak, belt with small round clay balls, soft boots, dark mythic fantasy, weathered realistic PBR, game-ready, symmetrical, single object, no base, no background
  ```
- **Weapons:** **SM_Wpn_HookBlade (P2)**, a curved forest-worker's hook blade, 40 cm, double-edged, ash-grey cord grip (make one; mirror it for the second hand). **SM_Wpn_ThrowKnife (P2)**, 300 tris.
- **Elite:** a squad leader with a longer cloak and a scout's knotted cord on the wrist (the Tav thread, story P3).

### 3.3 SK_Enemy_MossReciter · P2 (caster)
- **Height:** 183 cm, slim.
- **Look:**
  - a **knowledge keeper's robe**, taken or kept: deep indigo (`#2E3F6E`) with worn gold embroidered borders of leaves and roots, under an ash-grey overwrap;
  - the hood down;
  - **one grey ash line on the brow**;
  - rings on the fingers;
  - scroll cases and seed pouches at the belt.
- **3D prompt:**
  ```
  Slim calm male scholar, 183 cm, A-pose, hands open and empty with rings, deep indigo robe with worn gold embroidered leaf borders under an ash-grey overwrap, hood down, one horizontal grey ash line across the forehead, belt with scroll cases and seed pouches, dark mythic fantasy, weathered realistic PBR, game-ready, symmetrical, single object, no base, no background
  ```
- **Negative extras:** `staff, gemstone, wizard hat, floating crystals, beard, religious mark`.
- **Weapon: SM_Wpn_CenserStaff (P2).** A 190 cm dark wood staff topped by a **pierced bronze spore censer** on a short chain, with drifting husks as Niagara.
  ```
  Tall dark wooden staff 190 cm topped with a pierced bronze incense censer hanging on a short chain, wrapped leather grip, small hanging seed charms, dark mythic fantasy, weathered realistic PBR, game prop, single object, upright, no hand, no base, no background
  ```
- **Elite:** a second censer on the belt and a violet-stained hem.

### 3.4 SK_Enemy_MossWarden · P2
- **Height:** 180 cm, bulky.
- **Look:**
  - **waxed cloth** coveralls (`#5E5A4E`, glossy);
  - a **sealed leather mask with round glass eye-ports**;
  - wading boots to the thigh;
  - moss caked to the knees.
- **3D prompt:**
  ```
  Bulky spore gardener, 180 cm, A-pose, hands open and empty, waxed cloth coveralls, sealed leather mask with two round glass eye ports and a filter snout, thigh-high wading boots caked with moss, leather gloves, dark mythic fantasy, weathered realistic PBR, game-ready, symmetrical, single object, no base, no background
  ```
- **Weapon:** **SM_Wpn_CenserFlail (P2)**, a bronze censer on a 1 m chain (chain as a cable, link mesh reused).
- **Elite:** a brass-banded mask.

---

## 4. Tollkeepers (P3: their worlds are cut for release)
- SK_Enemy_TollGuard · P3: patched two-culture cloth, a wide painted hat, a ledger on a cord, a toll pike. A one-line placeholder only; write it in full after release.

---

## 5. Full image subjects (these replace the shorter "as the prompt" notes above)

How to use them:
- Paste the subject, then the **CHAR-SHEET** block (**QUAD-SHEET** for the Thornback and the Old Thornback), then IMAGE-NEGATIVE with the enemy's extras.
- The callouts are the ones listed in each enemy's section, or the ones given here.
- Glow (moss paste, Rootborn points) is unlit in the orthographic views and shown only in the 3/4 hero view.

**SK_Enemy_ShieldRaider:**
```
A Salt Company shield raider: a heavy outsider soldier, 185 cm, thick-necked and broad, a flattened broken nose visible above a dusty grey-brown scarf (#6E6656) over the mouth, small hard eyes under an iron skull cap (#26262A) with a riveted nose bar. A padded quilted jack (#5A4A38) with sweat-dark armpits under a riveted oil-blacked steel chest plate (#1C1C1F) with crude rivet lines and a dent over the heart; thick laced leather vambraces (#3A2A1E); a wide raw hemp sash (#9C8A66) knotted at the left hip; five salvaged ornate kingdom gold buttons (#A9803A) sewn in a crooked row on the jack as trophies; hemp trousers bound at the calves; mud-caked boots. Hands bare and open, no shield, no axe.
```
Callouts: the helmet with its nose bar; the button trophies; a vambrace.

**SK_Enemy_Looter:**
```
A Salt Company looter: a thin, ragged, frightened outsider man, 172 cm, narrow shoulders, hunched. A sun-faded cloth hood (#4A4238) and a stained scarf tied over nose and mouth; tired eyes. A patched linen shirt (#B8AD92) with mismatched sleeve patches under a quilted vest (#5E523C) torn at one seam; patched trousers; worn rope sandals. A small unlit clay lamp hanging from the rope belt; a stamped tin tally token on a string at the neck; rope burns and scratches on the bare forearms; dirt under the fingernails. No armour. Hands bare and open, no sack, no pry bar.
```
Callouts: the clay lamp; the tin token; a rope-burned forearm.

**SK_Enemy_HuskArcher:**
```
A Rootborn guardian grown inside a fallen levy archer, 188 cm, very thin and tall. The archer's own kit, rotted: a long quilted forest-weave coat (#4A4A3A) split and hanging in strips, cracked black obsidian scale plates (#15171A) on the chest with two missing, a leather shoulder strap with a worn gold trim (#A9803A), a torn hood pulled forward. Tree roots (#3B2E22) run inside the armour like a frame inside a kite: they wrap the forearms and shins in tight spirals, push out at the collar, elbows and knees, and trail in short strands. Bark (#6B4A2B) grows over the joints; moss (#4E5B32) in the folds. Under the hood the face is a knot of root and bark, with two small cold cyan-teal points (#3FE0D0) where eyes would be. No flesh, no skull face, no ghost light. Hands of root, open and empty.
```
Callouts: the face in the hood; a root-wrapped forearm; the gold-trimmed strap.

**SK_Enemy_Thornback:**
```
A Rootborn forest cat, 122 cm at the shoulder and 190 cm from nose to tail tip: a large, heavy-shouldered big cat with thick forelegs, broad heavy paws with dark claws and a long, thick tail. Short dense dark-brown fur (#3A2C22) with moss-green tinges (#4E5B32) along the flanks; no spots or stripes. Bark plates (#3B2E22, edges #6B4A2B) grown over the shoulders and down the spine like overlapping roof shingles, with a ridge of thorn spurs along the spine to the base of the tail; small glowing growths in the gaps between the thickest plates. Amber eyes (#D08A2A). An old scar across the muzzle from a hunter's hook, a notch in the left ear, a healed spear scar on the right flank. Mouth closed.
```
Callouts: the head and the muzzle scar; a forepaw; the shingled back plates.

**SK_Enemy_OldThornback:**
```
The oldest Rootborn forest cat, almost all wood: a walking thicket shaped like a giant cat, 200 cm at the shoulder and 320 cm from nose to tail. Its body is woven roots and branches (#3B2E22, heartwood #6B4A2B) with gaps you can see through. Inside the woven head, an old pale cat skull (#C9BFA6) is held by roots like a lantern frame. Ferns and moss (#4E5B32) grow along its back; a few remaining patches of dark fur at the shoulders; a long tail of twisted roots ending in thorns. The core in its chest glows softly through the gaps (cyan-teal #3FE0D0, shown in the hero view only). Neutral standing pose, mouth closed.
```
Use QUAD-SHEET. Callouts: the skull inside the head; the chest core through the gaps; a root foot.

**SK_Enemy_HookHauler:**
```
A Salt Company hook hauler: a big crane worker, 188 cm, barrel-chested, thick scarred forearms. Iron cap (#26262A), a scarf (#6E6656) over the mouth, a heavy brow. A heavy waxed-leather work apron (#3A2A1E) from chest to shins, scuffed white at the knees; a rope harness (#9C8A66) crossed over the chest with an iron ring at the back; bare arms with rope scars and a burn; thick leather palm guards strapped across the palms; a coil of black chain hung over the left shoulder; heavy boots. A pay tally chalked on the apron (no letters, just strokes). Hands bare and open, no hook.
```
Callouts: the palm guards; the harness ring; the chain coil.

**SK_Enemy_PotThrower:**
```
A Salt Company pot thrower: a slight, nervous young outsider, 170 cm, thin neck, darting eyes. Cloth eye shades pushed up on the forehead; a scarf (#6E6656) over the mouth, singed at the edge. Scorched sleeves of a hemp shirt (#9C8A66), burned black at the cuffs; cloth wraps on the fingertips, blackened; a short leather apron; a leather satchel (#3A2A1E) across the body holding six round clay pots with rag fuses; a small flint pouch; patched trousers; rope sandals. Soot smudges on the face and the forearms. Hands bare and open, nothing held.
```
Callouts: the satchel of pots; a burned sleeve; the eye shades.

**SK_Enemy_SaltBreaker:**
```
A Salt Breaker: a huge outsider enforcer, 213 cm, massive shoulders, thick neck, heavy legs. On his head a helm-mask hammered from a Rootborn beast's skull plate: bark-textured bone (#8A7A62) with two curved horn-like thorns sweeping back and two narrow slits of glossy red trade glass (#9E1B14, not glowing) for eyes; leather straps and rivets hold it on. Oil-blacked outsider steel plate (#1C1C1F) with crude rivet lines and hammer marks: a heavy breastplate, thick pauldrons, huge gauntlets. Two chains (#26262A) cross the chest, hung with salvage trophies: a bronze tool head, a bell clapper, an iron door ring. A raw hemp kilt (#9C8A66) over mail, greaves, mud to the knee. Hands bare and open inside the gauntlets, no sword.
```
Callouts: the skull helm-mask, front and side; the salvage chain; a gauntlet.

**SK_Enemy_ReedLurker:**
```
A Rootborn water guardian grown through a drowned wooden boat: a hunched humanoid, 210 cm, long arms. Its back and shoulders are curved hull planks (#5E5446, waterlogged) with copper rivets gone green (#4E7F6E) and patches of old faded blue paint (#4F5A72); its forearms are two broken oars bound by roots; its legs are root and rib-timbers. Bundles of grey-green reeds (#7A8060) hang from its head like wet hair over a face of dark wood with two small cyan-teal points (#3FE0D0). Waterweed drips from the joints; barnacle-like crust on the lower planks. A-pose, arms out, root-fingers open.
```
Callouts: the face under the reeds; an oar forearm; the hull planks on the back.

**SK_Enemy_AshSworn:**
```
An Ash Vow sworn: a young, lean, frightened zealot, 175 cm. Grey ash (#7D7A76) smeared over the skin of the face, neck and arms, cracked where it has dried, and over the clothes; a single straight horizontal line of darker ash (#3A3835) across the forehead. Kingdom clothes: a faded indigo wrapped tunic (#2E3F6E faded toward #4F5A72) and trousers, ash-greyed at every fold; a cloth sash; leather woodcutter's hand guards; wrapped sandals. Young face, wide anxious eyes, a shaved head growing back. Hands bare and open, no axe, no torch.
```
Callouts: the forehead ash line; the hand guards; the cracked ash on the skin.

**SK_Enemy_HushKnife:**
```
An Ash Vow hush knife: a lean, disciplined scout, 175 cm. A close hood and a wrapped cloth mask hiding the whole face except a narrow eye slit; a thin line of lamp-moss paste (#6E4A96, glowing #A070E0 only in the hero view) traced around the eye slit like two arcs. Layered ash-grey leather (#7D7A76) and cloth wraps stained violet at the edges; light leather shoulder guards; laced forearm bracers; a short tattered cloak to the hip; a belt with six small round clay spore-bombs and two empty knife loops; soft wrapped boots. Hands bare and open, no knives.
```
Callouts: the eye slit with its moss-paste arcs; the spore-bomb belt; a bracer.

**SK_Enemy_MossReciter:**
```
An Ash Vow moss reciter: a slim, calm, articulate scholar, 183 cm, a long face with a measuring look, short grey-flecked hair, clean-shaven. A knowledge keeper's long robe of deep indigo (#2E3F6E) with worn gold-thread borders of leaves and roots (#A9803A, rubbed dull), under an ash-grey overwrap (#7D7A76) tied at one shoulder; the hood down on the back. One straight horizontal grey ash line across the forehead. Plain bronze rings on four fingers; a belt with three leather scroll cases and small seed pouches; cloth shoes. Violet spore stains on the cuffs. Hands bare and open, no staff.
```
Callouts: the forehead line; the embroidered border; the belt of cases.

**SK_Enemy_MossWarden:**
```
An Ash Vow moss warden: a bulky spore gardener, 180 cm. A sealed leather mask (#3A2A1E) with two round glass eye ports and a short cloth-filter snout, strapped tight to a waxed hood. Glossy waxed cloth coveralls (#5E5A4E) from neck to ankles, cracked at the elbows; thick leather gloves; thigh-high wading boots caked with green-grey moss and spore mud to the knee (#4E5B32); a coil of rope at the hip and a pouch of spore sacks. Violet spore dust (#6E4A96) in the creases. Hands open and empty, no flail.
```
Callouts: the mask with its eye ports; the moss-caked boots; a glove.

## ID | priority (this file)

| ID | Pri |
|---|---|
| SK_Enemy_Raider | P1 |
| SM_Wpn_Raider_Cleaver | P1 |
| SK_Enemy_Raider_Elite (retexture) | P1 |
| SM_Raider_Elite_Pauldron | P1 |
| SK_Enemy_ShieldRaider | P1 (decision E1) |
| SM_Wpn_CartDoorShield | P1 |
| SM_Wpn_ShortAxe | P1 |
| SK_Enemy_Looter | P1 |
| SM_Wpn_PryBar | P1 |
| SK_Enemy_HuskArcher | P1 |
| SM_Wpn_RootBow | P1 |
| SM_Wpn_RootArrow | P1 |
| SK_Enemy_Thornback | P1 (decision E4, else P2) |
| SK_Enemy_HookHauler | P2 |
| SM_Wpn_CargoHook | P2 |
| SK_Enemy_PotThrower | P2 |
| SM_Wpn_FirePot | P2 |
| SK_Enemy_SaltBreaker | P2 |
| SM_Wpn_BreakerGreatsword | P2 |
| SK_Enemy_Factor (retexture) | P2 |
| SM_Factor_FamilyTokens | P2 |
| SM_Factor_TallyBoard | P2 |
| SK_Enemy_OldThornback | P2 |
| SK_Enemy_ReedLurker | P2 |
| SK_Enemy_AshSworn | P2 |
| SM_Wpn_WoodAxe | P2 |
| SM_Wpn_Torch | P2 |
| SK_Enemy_HushKnife | P2 |
| SM_Wpn_HookBlade | P2 |
| SM_Wpn_ThrowKnife | P2 |
| SK_Enemy_MossReciter | P2 |
| SM_Wpn_CenserStaff | P2 |
| SK_Enemy_MossWarden | P2 |
| SM_Wpn_CenserFlail | P2 |
| SK_Enemy_TollGuard | P3 |

**Owner decisions:** E1, the Shield Raider (NEW) in or out. E2, the Hush Knife moved to world 2. E3, the world 2 boss (none named; no model written). E4, the Thornback in the world 1 slice or not. 6.1 (existing), the Rootborn glow colour.
