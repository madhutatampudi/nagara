# NAGARA: The Forgotten Yuga — Character Modelling & UE5 Production Blueprint

Source: provided by the user on 2026-11-13. This is the authoritative character specification.
Engine: Unreal Engine 5 · Modelling: Blender · Art direction: stylized realistic, Indian-mythology-inspired dark fantasy.
Priority: visual quality, consistent character identity, mobile performance.

---

## PART 1 — Common character production standards

### 1.1 Visual standards
All characters follow the same overall art direction:
- Realistic anatomy with stylized fantasy details.
- Carefully designed silhouettes that stay recognisable from a distance.
- High-detail close-up models.
- Separate materials for skin, cloth, leather, metal, gemstones and organic surfaces.
- Hand-designed textures and surface details.
- Consistent lighting and colour grading across the game.

### 1.2 Standard character views
Every humanoid character must have:
1. Front orthographic view.
2. Rear orthographic view.
3. Left-side orthographic view.
4. Right-side orthographic view.
5. Three-quarter view.
6. Face close-up.
7. Equipment close-ups.
8. Material and texture reference.
9. Neutral T-pose or A-pose.
10. Animation reference poses.

Creatures also need top, underside and movement references.

### 1.3 Blender modelling structure
```
CHR_CharacterName
├── Body
├── Head
├── Eyes
├── Hair
├── Facial_Hair
├── Clothing
├── Armour
├── Accessories
├── Equipment
├── Materials
├── Skeleton
├── Collision
└── LOD
```
Not every character needs every component.

### 1.4 Common material standards
| Material | Required properties |
|---|---|
| Skin | Base colour, roughness, normal |
| Cloth | Fabric weave, folds, roughness |
| Leather | Grain, seams, worn edges |
| Metal | Metallic, roughness, scratches |
| Gold | Reflective metallic finish |
| Gemstone | Translucency-style appearance and emissive effect |
| Bone | Aged surface, cracks |
| Wood | Grain, knots, weathering |
| Organic creature skin | Scales, pores, roughness |

Create separate texture maps where appropriate:
- Base Color / Albedo
- Normal
- Roughness
- Metallic
- Ambient Occlusion
- Emissive
- Opacity, where needed

---

## PART 2 — Individual character blueprints

### 01. Sage — The Wise Guide
**Type:** friendly NPC.
**Role:** ancient knowledge, guidance, story progression.
**Personality:** patient, intelligent, mysterious, peaceful.

**Appearance**
- Elderly male, 6 ft 1 in, slim but healthy, with a slightly curved posture.
- Long white beard; long silver-white hair in a high bun.
- Deep-set eyes and prominent eyebrows.
- An ancient spiritual symbol on the forehead.

**Clothing**
- Long, layered ivory-white ascetic robes with saffron and royal-gold borders and ancient patterns.
- Gold and emerald amulets.
- Prayer beads at the neck and wrists.
- Leather sandals.

**Equipment**
- Ancient wooden staff with an emerald at the top and small hanging relics.
- Prayer beads.
- Scroll container.

**Blender structure:**
```
CHR_Sage
├── Body
├── Head
├── Eyes
├── White_Hair
├── Long_Beard
├── Inner_Robe
├── Outer_Robe
├── Waist_Sash
├── Prayer_Beads
├── Amulets
└── Mystic_Staff
```

**Animation**
- Idle: gentle breathing and slight body movement.
- Walk: slow and slightly curved.
- Talk: detailed facial animation and hand gestures.
- Staff interaction: raises the staff while explaining ancient knowledge.
- Ability: a controlled spiritual energy effect.

**Rig**
- Humanoid skeleton with facial rig and finger controls.
- Hair bones and robe secondary-motion bones.
- Staff attachment socket.

### 02. Priestess — The Divine Blessing
**Type:** friendly NPC.
**Role:** healing, blessings, spiritual guidance.
**Personality:** compassionate, calm, confident, graceful.

**Appearance**
- Adult female, 5 ft 6 in, elegant athletic build with natural facial proportions.
- Long dark hair, partly braided and decorated.
- Dark expressive eyes.
- A sacred symbol on the forehead.

**Clothing**
- White and ivory ceremonial attire with royal-gold embroidery and emerald ornaments.
- Layered shoulder and waist decorations.
- Traditional jewellery, armlets and bracelets.
- Detailed sandals.
- The clothing must look ceremonial *and* practical, with proper coverage and believable movement.

**Equipment**
- Sacred healing relic.
- Small ritual vessel.
- Emerald pendant.
- Ceremonial staff or hand-held blessing ornament.

**Blender structure:**
```
CHR_Priestess
├── Body
├── Head
├── Facial_Rig
├── Hair
├── Braids
├── Inner_Garment
├── Outer_Garment
├── Waist_Ornaments
├── Necklace
├── Earrings
├── Armlets
└── Healing_Relic
```

**Animation**
- Idle: gentle breathing and subtle hand movement.
- Walk: graceful and controlled.
- Healing: both hands extend toward the target.
- Blessing: raises hands and activates sacred energy.
- Dialogue: full facial animation.

**VFX**
- Soft emerald and gold energy.
- Small floating sacred symbols.
- Controlled healing particles.
- No permanently active large aura.

### 03. Merchant — The Trade Master
**Type:** friendly NPC.
**Role:** item trading, equipment, upgrades.
**Personality:** clever, talkative, humorous, business-minded.

**Appearance**
- Adult male, 5 ft 8 in, slightly heavy build with a rounded face.
- Thick black moustache and short black beard.
- Expressive eyes.
- Colourful turban.

**Clothing**
- Deep red merchant jacket with gold embroidery.
- Cream inner garments and layered cloth.
- Decorative waist belt.
- Leather footwear.
- Gold rings and bracelets.

**Equipment**
- Large merchant bag and coin pouch.
- Trade ledger and small weighing scale.
- Collectible relics and decorative keys.

**Blender structure:**
```
CHR_Merchant
├── Body
├── Head
├── Facial_Hair
├── Turban
├── Inner_Clothing
├── Merchant_Jacket
├── Waist_Belt
├── Jewellery
├── Merchant_Bag
├── Coin_Pouch
└── Trade_Props
```

**Animation**
- Idle: adjusts clothing and examines merchandise.
- Talk: animated hand gestures.
- Trade: opens the bag and presents objects.
- Buy/sell: points toward the inventory.
- Reactions: happy, surprised, disappointed.

**Interaction:** connects to the inventory and trading interface through a separate UE interaction component.

### 04. Villager — The Common People
**Type:** ambient NPC.
**Role:** populate towns, villages and settlements.

Villagers must not all look identical. Build a reusable villager system with different appearances.

**Variations**
- Male adult, female adult.
- Elderly male, elderly female.
- Young adult.
- Varied body proportions and facial structures.

**Clothing**
- Traditional-inspired everyday clothing: cotton tunics.
- Dhoti-style lower garments for suitable male variations; saree-inspired garments for female variations.
- Simple waist belts, scarves and head coverings.
- Sandals or bare feet.

**Palette:** earth brown, muted orange, dark green, cream, faded red, natural fabric colours.

**Props:** farming tools, water pots, baskets, wooden containers, food supplies, small household objects.

**Blender structure:**
```
CHR_Villager_Base
├── Body_Male
├── Body_Female
├── Head_Variants
├── Hair_Variants
├── Beard_Variants
├── Clothing_Variants
├── Accessories
└── Prop_Attachments
```

**Animation:** walking, standing, talking, carrying baskets, farming, sitting, working, running away from danger.

**System:** use a shared humanoid skeleton wherever possible. Villagers share animations while keeping different meshes, faces and clothing.

### 05. Guardian — The Royal Protector
**Type:** friendly NPC / defensive combat ally.
**Role:** protect sacred places and important characters.
**Personality:** disciplined, honourable, serious.

**Appearance**
- Adult male, 6 ft 3 in.
- Muscular warrior body: broad shoulders, strong arms and legs.
- Partly concealed face, dark hair.
- Battle-ready posture.

**Armour**
- Royal blue and gold.
- Heavy chest protection and layered shoulder plates.
- Armoured forearms and reinforced leg armour.
- Gold royal emblem.
- Decorative helmet.

**Equipment**
- Large defensive shield.
- Long spear.
- Secondary sword.
- Royal insignia.

**Blender structure:**
```
CHR_Guardian
├── Body
├── Head
├── Hair
├── Helmet
├── Chest_Armour
├── Shoulder_Armour
├── Forearm_Armour
├── Gauntlets
├── Leg_Armour
├── Boots
├── Shield
├── Spear
└── Emblem
```

**Animation:** guard idle, shield block, spear thrust, shield bash, patrol walk, alert stance, defensive combat.

**Rig**
- Humanoid skeleton.
- Shield and spear sockets.
- Helmet attachment.
- Armour secondary-motion bones.

### 06. Shadow Warrior — The Silent Blade
**Type:** stealth enemy.
**Role:** ambushes and fast melee attacks.
**Personality:** silent, tactical, aggressive.

**Appearance**
- Lean athletic body, male or female variants, 5 ft 9 in.
- Concealed face: dark hood and face mask.
- Glowing violet eyes.
- Layered dark clothing.

**Armour and clothing**
- Black leather armour with dark purple cloth.
- Light shoulder protection and reinforced forearms.
- Flexible leg armour and dark boots.
- Concealing cloak.

**Equipment**
- Two curved daggers.
- Hidden throwing knives.
- Utility belt.
- Smoke bombs.

**Palette:** black, dark violet, muted silver, controlled purple emissive.

**Blender structure:**
```
CHR_ShadowWarrior
├── Body
├── Head
├── Hood
├── Face_Mask
├── Eyes
├── Leather_Armour
├── Cloak
├── Gloves
├── Boots
├── Utility_Belt
├── Left_Dagger
└── Right_Dagger
```

**Animation:** silent idle, crouch, sneak walk, fast sprint, side dodge, backstab, dual-dagger combo, smoke escape, death.

**Special requirements**
- The cloak uses a limited set of secondary-motion bones.
- Stealth VFX must not hide the enemy from the player on mobile screens.

### 07. Demon Knight — The Fallen
**Type:** elite enemy.
**Role:** heavy melee.
**Personality:** brutal, intimidating, relentless.

**Appearance**
- Large humanoid demon warrior, 7 ft.
- Massive muscular build: broad chest, thick arms, heavy legs.
- Horned helmet, glowing red eyes, demonic facial features.

**Armour**
- Blackened infernal metal with dark crimson details.
- Large spiked shoulder plates.
- Heavy chest armour.
- Armoured gauntlets and reinforced greaves.
- Horned helmet.

**Equipment**
- Oversized demonic greatsword.
- Optional heavy-shield variant.
- Chains and trophies.

**Blender structure:**
```
CHR_DemonKnight
├── Body
├── Head
├── Horns
├── Eyes
├── Helmet
├── Chest_Armour
├── Shoulder_Spikes
├── Arm_Armour
├── Gauntlets
├── Leg_Armour
├── Boots
└── Demon_Greatsword
```

**Animation:** heavy idle, slow intimidating walk, heavy sprint, overhead greatsword strike, horizontal slash, ground slam, defensive block, stagger, death.

**Physics:** attacks are animation-driven with controlled physical reactions. The sword must not rely on full rigid-body simulation for every attack.

### 08. Forest Beast — The Wild Guardian
**Type:** quadruped creature enemy.
**Role:** fast and powerful forest creature.
**Personality:** territorial, aggressive, animalistic.

**Appearance**
- Large four-legged beast, 4 ft at the shoulder.
- Powerful shoulders and muscular hind legs.
- Large paws and a long tail.
- Predatory head with sharp teeth.
- Glowing emerald eyes.

**Body details**
- Dense dark-brown and moss-green fur.
- Bark-like armour plates and thorn-like protrusions.
- Ancient emerald growths.
- Heavy claws and a scarred muzzle.

**Palette:** forest green, dark brown, moss, muted gold, emerald emissive.

**Blender structure:**
```
CHR_ForestBeast
├── Main_Body
├── Chest
├── Abdomen
├── Neck
├── Head
├── Jaw
├── Eyes
├── Ears
├── Fur
├── Bark_Armour
├── Front_Left_Leg
├── Front_Right_Leg
├── Rear_Left_Leg
├── Rear_Right_Leg
├── Tail
└── Claws
```

**Reference views:** front, back, left, right, top, underside, three-quarter, head close-up, paw close-up, mouth and teeth close-up.

**Animation:** quadruped idle, walk, run, sprint, leap, pounce, bite, claw attack, roar, stagger, death.

**Rig:** dedicated quadruped skeleton with spine, neck, head, jaw, a tail chain, four leg chains and paw controls.

### 09. Undead Archer — The Forsaken
**Type:** ranged enemy.
**Role:** long-distance attacks.
**Personality:** unnatural, relentless, emotionless.

**Appearance**
- Skeletal humanoid, 6 ft 2 in.
- Thin decayed body with bones exposed in damaged areas.
- Green spectral eyes.
- Damaged ancient armour, torn hood and ragged clothing.

**Armour**
- Dark aged metal and broken shoulder protection.
- Leather straps and rusted buckles.
- Torn cloth.
- Bone ornaments.

**Equipment**
- Ancient spectral bow.
- Green energy arrows.
- Quiver.
- Optional dagger.

**Palette:** dark grey, aged bronze, bone ivory, spectral emerald, muted green cloth.

**Blender structure:**
```
CHR_UndeadArcher
├── Skeleton_Body
├── Skull
├── Jaw
├── Eyes
├── Spine
├── Ribcage
├── Arm_Bones
├── Leg_Bones
├── Torn_Clothing
├── Armour
├── Quiver
├── Bow
└── Spectral_Arrows
```

**Reference views:** front, back, left, right, bow close-up, skull close-up, arrow close-up, aiming pose, shooting pose, death pose.

**Animation:** idle, slow undead walk, run, bow draw, aim, release arrow, reload, melee reaction, stagger, death.

**Technical:** the bowstring and arrow position must stay consistent through the aiming and release animations.

### 10. Sorcerer — The Arcane Master
**Type:** magical enemy.
**Role:** ranged spellcasting and area attacks.
**Personality:** intelligent, dangerous, calculating.

**Appearance**
- Adult humanoid, 6 ft, slim build.
- Pale or weathered skin.
- Long dark hair under a hood.
- Glowing violet eyes.
- Ancient forehead markings.

**Clothing**
- Layered purple robes over dark blue inner clothing.
- Gold embroidered patterns and magical symbols.
- Armoured forearms.
- Long trailing cloak.

**Equipment**
- Ancient magical staff with an arcane gemstone.
- Spell scrolls and magical rings.
- Floating spell fragments.

**Palette:** deep violet, midnight blue, black, antique gold, purple emissive.

**Blender structure:**
```
CHR_Sorcerer
├── Body
├── Head
├── Hair
├── Hood
├── Inner_Robe
├── Outer_Robe
├── Cloak
├── Forearm_Armour
├── Jewellery
├── Arcane_Staff
└── Spell_Ornaments
```

**Animation:** floating or grounded idle, walking, staff casting, projectile casting, area spell, teleport, defensive barrier, stagger, death.

**VFX**
- Purple magic circles.
- Controlled particles.
- Energy projectiles.
- Ground spell indicators.
- Teleport effects.
- All spell VFX must scale down for mobile.

### 11. Dragon Lord — The Ancient One
**Type:** major boss.
**Role:** final or major story boss.
**Personality:** ancient, intelligent, territorial, overwhelmingly powerful.

**Overall**
- Enormous ancient dragon, 50 ft long.
- Four powerful legs and two enormous wings.
- Long muscular tail.
- Large head with multiple horns.
- Thick scales and glowing red-orange eyes.

**Body**
- Dark crimson and black scales with ancient golden markings.
- Heavy, armour-like chest scales.
- Spiked back and large claws.
- Massive wings.
- Long tail with sharp protrusions.

**Head**
- Wide skull and large jaw with multiple rows of teeth.
- Large horns and facial scales.
- Glowing eyes.
- Detailed nostrils and jaw articulation.

**Palette:** dark crimson, obsidian black, burnished gold, orange-red emissive.

**Blender structure:**
```
CHR_DragonLord
├── Main_Body
├── Chest
├── Abdomen
├── Neck
├── Head
├── Upper_Jaw
├── Lower_Jaw
├── Teeth
├── Tongue
├── Horns
├── Eyes
├── Left_Wing
├── Right_Wing
├── Wing_Membranes
├── Front_Legs
├── Rear_Legs
├── Claws
├── Tail
└── Scale_Details
```

**Reference views:** front, back, left, right, top, underside, head close-up, wing close-up, claw close-up, tail close-up, flying pose, ground combat pose, fire-breath pose.

**Animation:**
- Ground: idle, walk, run.
- Flight: wing unfold, wing flap, takeoff, flight, landing.
- Combat: bite, claw attack, tail sweep, fire breath, roar.
- Other: stagger, boss death.

**Boss technical requirements**
- Dedicated dragon skeleton with a separate wing rig, jaw controls and a tail chain.
- Ground attacks that work with root motion.
- Flight movement controller.
- Boss attack collision volumes and animation-driven hit detection.

The Dragon Lord is a separate creature production project. It does not reuse the humanoid skeleton.

---

## PART 3 — Unreal Engine 5 character architecture

### 3.1 Base character classes
```
BP_CharacterBase
├── BP_PlayerCharacter
├── BP_FriendlyNPCBase
│   ├── BP_Sage
│   ├── BP_Priestess
│   ├── BP_Merchant
│   └── BP_Villager
├── BP_Guardian
├── BP_EnemyBase
│   ├── BP_ShadowWarrior
│   ├── BP_DemonKnight
│   ├── BP_UndeadArcher
│   └── BP_Sorcerer
├── BP_ForestBeast
└── BP_DragonLord
```

### 3.2 Shared components
Where applicable, the base character includes:
- Skeletal Mesh, Capsule Collision, Character Movement.
- Health Component and Damage Component.
- Interaction, Animation, Audio and VFX components.
- AI Controller.
- Targeting Interface.

Avoid putting every feature into one giant Blueprint.

### 3.3 Animation Blueprints
| Character group | Animation system |
|---|---|
| Protagonist | ABP_Player |
| Sage, Priestess, Merchant | ABP_NPC |
| Villagers | ABP_Villager |
| Guardian | ABP_Guardian |
| Humanoid enemies | ABP_EnemyHumanoid |
| Forest Beast | ABP_Quadruped |
| Dragon Lord | ABP_Dragon |

### 3.4 AI behaviour
Use behaviour trees or an appropriate state-based AI architecture. Example enemy states, in order:

Idle → Patrol → Detect Player → Chase → Attack → Recover → Return to Patrol

Special enemies have their own attack-selection and phase logic.

---

## PART 4 — Mobile performance and LOD

### 4.1 LOD standards
| Level | Use |
|---|---|
| LOD0 | Close-ups and cinematics |
| LOD1 | Normal gameplay distance |
| LOD2 | Medium distance |
| LOD3 | Far distance, where justified |

The Dragon Lord may need its own LOD and animation budget.

### 4.2 Physics rules
- Ordinary characters use animation-driven movement.
- Limited hair and cloth simulation.
- Controlled ragdoll or physical reactions.
- No continuous full-body physics on every NPC.
- Simplified collision meshes.
- Distance-based VFX quality.
- Reduced animation updates for distant characters.

### 4.3 Character testing checklist
- [ ] Correct proportions.
- [ ] Front, side and rear silhouettes match.
- [ ] Materials render correctly in UE.
- [ ] No visible mesh intersections.
- [ ] Clothing deforms correctly.
- [ ] Armour does not clip during animations.
- [ ] Skeleton works correctly.
- [ ] Facial rig works where required.
- [ ] Weapon attachment works.
- [ ] Collision is correct.
- [ ] LOD transitions are acceptable.
- [ ] Mobile performance is tested.

---

## PART 5 — Production order
1. Protagonist.
2. Sage.
3. Priestess.
4. Merchant.
5. Guardian.
6. Villager modular system.
7. Shadow Warrior.
8. Demon Knight.
9. Undead Archer.
10. Sorcerer.
11. Forest Beast.
12. Dragon Lord.

The friendly humanoids establish the shared rig and material workflow before the more complex enemies and creatures.

---

## PART 6 — Strict modelling and implementation rules
1. Do not change an approved character's visual identity without approval.
2. Every character has its own detailed reference sheet.
3. Every major character has independent material definitions.
4. Do not combine all characters into a single mesh.
5. Reuse skeletons and animations only when technically appropriate.
6. Keep the Dragon Lord and Forest Beast on creature-specific rigs.
7. Keep character assets modular wherever practical.
8. Test each model in Blender before UE integration.
9. Test each character in the actual mobile game environment.
10. Do not begin implementing the entire roster before reviewing the individual models.

**Final objective:** every character has enough modelling, texturing, rigging, animation and technical documentation that a 3D artist can build it independently without guessing its appearance or structure.
