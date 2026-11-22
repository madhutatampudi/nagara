# Meshy prompts: enemy characters and weapons

**Date:** 2026-11-20 · **Status:** PROPOSED (owner uses these in Meshy). Looks come from `CharacterBlueprint.md`; behaviour from `Docs/Design/2026-11-20-enemy-experience-and-attack-patterns.md`. Names are production placeholders, not lore.

## Decisions I made (change any of them)

1. **Body and weapon are generated separately.** Same method as the hero. Meshy bodies hold empty open hands; weapons are separate props attached to a hand socket in Unreal. This lets each attack animation, and the enemy's swing trace, use a clean weapon mesh.
2. **Glow colours moved off emerald.** `ArtDirection.md` reserves emerald for the player and Astra, and red for danger. The blueprint gives the Archer green eyes and the Beast emerald eyes, which would read as friendly. So: Archer = cold pale-blue ghost light with a faint red ember; Beast = amber eyes. Moss-green fur is fine (not emissive). Shadow Warrior and Sorcerer stay violet; Demon Knight stays red.
3. **No floating pieces in Meshy.** Floating spell fragments, smoke, energy arrows and glows are Niagara VFX, not mesh.
4. **A-pose for humanoids** (not T-pose): retargets cleanly to the UE5 Manny skeleton, and shoulders deform better. The beast is a neutral standing pose, legs slightly apart, mouth closed.
5. **Triangle targets (PROPOSED, validate by profiling):** about 40-60k at LOD0 for regular enemies, 60-80k for the Demon Knight, about 20k mobile LOD. Texture sets 4K PC / 2K mobile, ORM packed.

## Real-world sizes (set in Blender/Unreal, cm)

| Enemy | Height | Notes |
|---|---|---|
| Undead Archer | 188 | thin |
| Shadow Warrior | 175 | lean |
| Demon Knight | 213 | massive |
| Sorcerer | 183 | slim |
| Forest Beast | 122 at shoulder | about 190 nose to tail |

Meshy output arrives at arbitrary scale: resize to these, feet at Z=0, facing +X, apply scale before export (see `blender-to-ue5-pipeline`).

## Meshy settings (all characters)

- **Text to 3D**, art style **Realistic** (dark mythic fantasy; pick the PBR option), **Symmetry: on**, topology **triangle**, target polycount per above.
- Pose: **A-pose** (humanoids). Generate 4 previews, pick the best, then refine/texture.
- Texture prompt for every character: *"dark mythic fantasy, hand-painted-looking PBR, worn metal and cloth, subtle scratches, black and charcoal base, no baked-in glow, no emerald green"*.
- Humanoids: use Meshy's auto-rig only if it keeps the hands and cloak clean; otherwise retarget to the Manny skeleton in Unreal (IK Retargeter). **The Forest Beast is a quadruped: it needs a custom quadruped rig** (Meshy's humanoid auto-rig will not fit it, so check before relying on it).
- Hard limit: Meshy text prompts are short (about 600 characters). Each prompt below fits.

### Shared negative prompt (paste for every character)

```
cartoon, chibi, anime, modern clothing, text, watermark, logo, base platform, ground, extra limbs, extra fingers, fused fingers, asymmetrical face, weapon in hand, floating objects, smoke, bright cheerful colors, emerald green glow, low detail
```

---

## 1. Undead Archer: "The Forsaken"

**Text-to-3D prompt**
```
Full-body undead skeletal archer, tall thin 6ft2 humanoid, A-pose, hands empty and open. Exposed yellowed bones at ribs, forearms and shins, patches of dried decayed skin, skull face under a torn dark hood, hollow eye sockets with a small pale cold-blue ghost glow. Damaged ancient dark-iron armor: broken shoulder plate, rusted buckles, leather straps, torn charcoal cloth, bone ornaments, tattered cloak. Dark mythic fantasy, Indian-inspired ancient armor, game-ready PBR, symmetrical, no weapon, no base.
```
**Extra negative:** quiver floating, bow, arrows, flesh-colored healthy skin.
**Texture colours:** bone ivory, dark aged iron, rust brown, charcoal cloth, faint pale-blue eye glow only.
**Attach:** bow in left hand socket; arrow is a projectile (VFX + simple mesh).

**Weapon: spectral bow**
```
Ancient spectral longbow, dark aged wood and bone, curved limbs carved with Indian-inspired patterns, bone ornaments at the grip, frayed bowstring, faint pale-blue glow in the carved grooves, single game prop object, held upright, PBR, no hand.
```
**Weapon: arrow (projectile)**
```
Single ancient arrow, dark wood shaft, sharp bone arrowhead, tattered feather fletching, thin pale-blue glow lines, single game prop, horizontal, PBR.
```

---

## 2. Shadow Warrior: "The Silent Blade"

**Text-to-3D prompt**
```
Full-body lean athletic stealth assassin, 5ft9, A-pose, hands empty with fingers slightly spread. Dark hood and black face mask hiding the whole face, only narrow glowing violet eyes. Black leather armor with dark purple cloth layers, light shoulder guards, reinforced forearm bracers, flexible leg armor, dark boots, short tattered concealing cloak, utility belt with small pouches and round smoke-bomb orbs, muted silver buckles. Dark mythic fantasy, Indian-inspired, game-ready PBR, symmetrical, no weapons, no base.
```
**Extra negative:** daggers in hands, long flowing cape, bulky armor.
**Texture colours:** black leather, dark violet cloth, muted silver, small controlled violet eye emissive. Must stay readable on a small screen (no full invisibility, per blueprint).
**Cloak:** keep it short so a few secondary-motion bones are enough.

**Weapon: curved daggers (make one, mirror for the other hand)**
```
Single curved dagger, short sickle-like blade, dark steel with muted silver edge, black leather-wrapped grip, small violet gem in the pommel, Indian-inspired engraving, game prop, point up, PBR, no hand.
```

---

## 3. Demon Knight: "The Fallen"

**Text-to-3D prompt**
```
Full-body towering demon knight, 7ft, A-pose, massive muscular build, broad chest, thick arms, heavy legs, hands open and empty. Horned helmet with demonic face, glowing red eyes. Blackened infernal metal armor with dark crimson details, large spiked shoulder plates, heavy chest plate, armored gauntlets, reinforced greaves, chains and small trophy skulls on the belt, torn crimson waist cloth. Brutal, intimidating. Dark mythic fantasy, Indian-inspired ornate heavy armor, game-ready PBR, symmetrical, no sword, no base.
```
**Extra negative:** sword in hand, shield, wings, tail, small slim body.
**Texture colours:** blackened metal, dark crimson trim, red eye glow, faint ember-red cracks (low intensity so telegraph glows stay readable).
**Silhouette check:** spiked shoulders + horns must read as a unique shape from far away.

**Weapon: demonic greatsword**
```
Oversized demonic greatsword, 5ft long, wide blackened infernal iron blade with jagged edge, dark crimson veins in the fuller, horned crossguard, long grip wrapped in chain, heavy pommel with a small skull, game prop, held point up, PBR, no hand.
```
**Optional variant (heavy shield):**
```
Large heavy tower shield, blackened infernal iron, spiked border, dark crimson cracks, a horned demon face embossed in the center, game prop, front facing, PBR, no arm.
```

---

## 4. Sorcerer: "The Arcane Master"

**Text-to-3D prompt**
```
Full-body arcane sorcerer, 6ft slim adult, A-pose, hands open and empty with rings on the fingers. Pale weathered skin, long dark hair under a hood, glowing violet eyes, ancient gold markings on the forehead. Layered deep violet robes over midnight-blue inner clothes, antique gold embroidered symbols, armored forearms, long trailing cloak, small scroll cases on the belt. Calm, intelligent, dangerous. Dark mythic fantasy, Indian-inspired, game-ready PBR, symmetrical, no staff, no base.
```
**Extra negative:** staff, floating crystals, floating orbs, bright glowing aura, beard.
**Texture colours:** deep violet, midnight blue, black, antique gold, small violet eye emissive.
**Note:** floating spell fragments and cast circles are Niagara VFX.

**Weapon: arcane staff**
```
Ancient magical staff, 6ft, dark twisted wood with antique gold engraved symbols, the top holding a violet arcane gemstone in gold claws, small hanging charms and a wrapped leather grip, game prop, held upright, PBR, no hand.
```

---

## 5. Forest Beast: "The Wild Guardian"

**Text-to-3D prompt**
```
Full-body large four-legged forest beast, 4ft at the shoulder, powerful shoulders, muscular hind legs, large paws with heavy claws, long tail, predatory head with sharp teeth, scarred muzzle, glowing amber eyes. Dense dark-brown and moss-green fur with bark-like armor plates on back and shoulders, thorn-like protrusions, ancient overgrown growths, muted gold ring on the tail. Neutral standing pose on all four legs, legs slightly apart, mouth closed. Dark mythic fantasy, game-ready PBR, no base.
```
**Extra negative:** wolf cub, cute, glowing green eyes, rider, saddle, wings, mouth wide open.
**Texture colours:** forest green, dark brown, moss, muted gold, amber eyes.
**Rig:** custom quadruped skeleton (spine, neck, head, jaw, tail chain, four legs). Does not use the Manny skeleton. Behaviour waits for this model.

---

## After Meshy (per character)

1. Download GLB/FBX into `D:\AI\Blender\Meshy\<EnemyName>\` (zips already live there).
2. Blender: scale to the heights above, feet at Z=0, apply scale, fix material names (`M_<Enemy>_Body`), export FBX.
3. Unreal: import to `Content/Characters/<EnemyName>/`; retarget to Manny (humanoids); add hand sockets for weapons.
4. Tell me when a model is ready and I'll wire it into the matching `ANagaraEnemy` subclass and screenshot-check it (`game-visual-qa`).

## Suggested order to generate

Shadow Warrior and Demon Knight first (they match the build order), then Undead Archer, Sorcerer, Forest Beast.
