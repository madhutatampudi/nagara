# Abilities, VFX and animation: the A-to-Z reference (PROPOSED)

**Date:** 2026-12-01 · **Status:** PROPOSED. Nothing is built from this document. Names are PLACEHOLDER.

**Owner's ask (2026-12-01):** ideas for abilities: how they look and animate, their VFX, buffs and debuffs and when to use them, how they help the player, and more new abilities. Everything should be unique, and detailed from A to Z, so that building later needs no rediscovery.

**Companion documents:**
- items and loot: `2026-12-01-items-and-loot-PROPOSED.md`;
- enemies (their abilities, tells and counters): `2026-12-01-enemy-factions-and-roster-PROPOSED.md`;
- people: `Nagara/Narrative/2026-12-01-characters-and-story-PROPOSED.md`.

---

## 0. Ground rules (what every ability obeys)

**What exists today, so nothing here contradicts the built game:**
- four Astras in code (`NagaraAstraTypes.h`): Vajra Breaker, Serpent's Reach, Divine Bastion, Vajra Storm;
- energy cost (default 25) and cooldown (default 6 s) per Astra;
- hit-stop, camera, light, rumble and sound per Astra moment;
- casts drawn with the owner's Fab effects (commit 1cdc8be);
- blade trails: steel, warm steel, gold for finishers, emerald while empowered (00f167c);
- the tell language for enemies; posture (poise), perfect block, executions and finishers;
- the hero on the Eternal Warrior skeleton, with foot lock.

There is **no stamina and no ailment system** yet (`NagaraItems.h` says so). The status effects in section 4 are a new system.

**Colour language.** The roles are fixed by `Docs/ArtDirection.md`: emerald is the player and Astra, red is danger and enemy telegraphs. The violet and foxfire roles and **every hex value are PROPOSED** and should be matched to the built HUD and loot colours when building.

| Colour | Means | Never used for |
|---|---|---|
| Emerald `#1FD67A`, white-green core | The hero, Astra | Enemies, loot tiers |
| Gold `#C89B3C` | Kingdom craft; finishers; Rare loot | Danger |
| Red `#E0352B` | Danger: an enemy attack that must be avoided (tells, slam rings) | The hero's power |
| Violet `#8A4FD8` | The Ash Vow's lamp-moss (spores, smoke, eyes) | Astra |
| Foxfire blue-white `#BFE6FF` (pending enemy-doc decision 6.1) | The Rootborn | The hero |
| Teal-white / pale gold, white core | Set / Legendary loot (approved 2026-11-30) | Abilities |

**Readability rules:**
1. An enemy's tell is always readable through the hero's effects. Hero VFX draw under enemy tells (sort priority) and fade to 30% opacity inside a red tell.
2. Every buff and debuff has a shape as well as a colour (colour-blind safe; `game-accessibility`).
3. Screen shake and flashes scale with the Reduced Motion setting.

**Performance budget (4 GB GPU, 30 fps target in the dark forest):**
- an Astra: at most 2,000 live GPU particles, 3 lights, 1 decal, 1 post effect, all gone in 4 s;
- a buff on the hero: at most 150 particles, 0 lights (an emissive material instead).

**Animation rules:**
- 30 fps authoring.
- Each clip has four phases: anticipation, action, impact, recovery.
- Montage notifies mark the windows: `HitWindow` (existing), `TrailWindow` (existing), `CancelWindow` (new: the frames where a dodge or block may cut the clip), `VfxCue` (new: named spawn points), `IFrames` (new: invulnerability frames).
- Root motion is on for lunges, off for in-place casts.
- Clips are hand-keyed in Blender on `EW_Rig`, then retargeted to the second hero body by the existing translation retargeting. The foot lock stays on through every stance phase.

**Shared VFX library (build once, reuse everywhere).** Every ability below is built from these pieces, which keeps them consistent and cheap.

| Asset | What | Size / budget |
|---|---|---|
| `M_VFX_Master_Additive` | Emissive additive master: colour, core colour, erosion by noise, depth fade, camera fade | 1 material |
| `M_VFX_Master_Translucent` | Lit translucent for smoke, dust, spores | 1 material |
| `M_VFX_Master_Distort` | Heat or shockwave refraction (scene colour offset) | 1 material |
| `T_VFX_Noise_Perlin_Tile` | Tiling noise for erosion | 512² |
| `T_VFX_Noise_Voronoi_Tile` | Cracks, cells, scales | 512² |
| `T_VFX_Crackle_8x8` | Emerald energy crackle flipbook | 1024², 64 frames |
| `T_VFX_Smoke_8x8` | Soft smoke puff flipbook | 1024² |
| `T_VFX_Debris_Atlas` | Rock, soil, leaf and ash chips (4×4) | 1024² |
| `T_VFX_Glyph_Atlas` | The hero's emerald line-glyphs (original shapes, not sacred symbols; 4×4) | 1024² |
| `SM_VFX_Crescent` | Curved blade arc ribbon mesh, UV along the length | ~300 tris |
| `SM_VFX_Ring` | Flat ring for shockwaves and indicators | ~200 tris |
| `SM_VFX_Shard` | Faceted crystal shard (Bastion fragments) | ~60 tris |
| `SM_VFX_Coil` | Serpent coil ribbon, a helix | ~600 tris |
| `D_VFX_GroundCrack` | Ground-crack decal: emerald emissive rim, 6 s fade | 1024² BC + N |
| `NS_Lib_Impact_Spark`, `NS_Lib_Dust_Burst`, `NS_Lib_Emerald_Embers`, `NS_Lib_Shockwave`, `NS_Lib_Ground_Debris` | Reusable Niagara emitters | under 300 particles each |

---

## 1. Card format (every ability uses it)

> **Name** · family · slot/input · cost · cooldown
> **Story:** why the hero can do this, without settling the OPEN Astra source.
> **What it does / when to use it:** the player's use case.
> **Numbers:** damage, range, buffs/debuffs, with units.
> **Animation:** frame by frame at 30 fps; root motion; cancel windows; i-frames.
> **VFX:** layer by layer, with the library assets, colours, timings, particle counts.
> **Audio · camera · rumble.**
> **Upgrades:** three ranks, each changing *how* the ability works, not only numbers.
> **Assets to make:** the new ones only.

---

## 2. The four built Astras (full A-to-Z)

### 2.1 Vajra Breaker · Astra 1 · ground strike, cone · 25 energy · 6 s

- **Story:** the first Astra the hero finds he can do. His body knows it before he does (fits the identity mystery without settling it).
- **What it does / when:** a crowd breaker. It staggers everything in a 6 m, 60° cone and knocks shields up. Use it on a pack that has surrounded you, or to open a Salt Breaker's guard stance.
- **Numbers:** 45 damage, 35 posture damage, **Shaken** for 3 s (section 4) on every enemy hit; cone 6 m, 60°.
- **Animation (1.1 s, root motion off):**
  - frames 0-9, anticipation: two-handed overhead raise with the left foot stepping forward and the spine coiled back; emerald gathers along the blade;
  - frames 10-13, action: sword driven point-first into the ground ahead, with the whole body dropping into the stroke;
  - frame 14, impact: **hit-stop 0.08 s**;
  - frames 15-33, recovery: the hero pulls the sword out with a twist.
  - `CancelWindow` 24-33 (dodge only). `IFrames` none (it is a commitment).
- **VFX:**
  1. Gather (frames 0-9): `NS_Lib_Emerald_Embers` drawn up the blade from hilt to tip, 120 particles; blade emissive rises 0 → 6.
  2. Strike (14): `D_VFX_GroundCrack` stamped in a cone ahead; crack rims glow emerald, fading over 6 s.
  3. Shock (14-20): `SM_VFX_Ring` stretched into a cone wedge, `M_VFX_Master_Distort` for refraction plus an emerald edge; travels 6 m in 0.2 s.
  4. Debris (14-30): `NS_Lib_Ground_Debris` uses the soil and rock chips; 80 chips thrown up along the crack lines, lit by the crack glow.
  5. Light: one point light, emerald, 3,000 lm, 0.4 s fade.
- **Audio · camera · rumble:** a deep thud plus a stone crack, with a rising hiss on the gather; camera shake 0.35 s, mostly vertical; rumble strong, 0.25 s.
- **Upgrades:**
  - R1 the cone widens to 90°;
  - R2 cracks stay as **hazard lines** for 4 s, and enemies crossing them take posture damage;
  - R3 a second, smaller strike if the button is held (a two-stage commitment).
- **Assets to make:** none beyond the library (cone wedge via mesh scaling).

### 2.2 Serpent's Reach · Astra 2 · travelling crescent · 25 energy · 6 s

- **Story:** a cut that keeps going after the sword stops. Ysa calls it "the long arm".
- **What it does / when:** a ranged answer. It hits Husk Archers and Moss Reciters from 18 m, pierces a line, and knocks enemies aside. Use it to reach a caster behind a melee wall.
- **Numbers:** 35 damage per enemy, pierces up to 5; 18 m range at 30 m/s; knockback 3 m sideways.
- **Animation (0.9 s, root motion: a 1 m forward step):**
  - frames 0-7: low guard, sword dragged back along the ground (anticipation);
  - frames 8-11: rising diagonal sweep released at frame 10;
  - frames 12-27: follow-through to a high guard.
  - `CancelWindow` 18-27.
- **VFX:**
  1. Drag (0-7): ground sparks from the blade tip, `NS_Lib_Impact_Spark` in emerald, 40 particles.
  2. The crescent (10 onward): `SM_VFX_Crescent` with the additive master, emerald with a white core, scrolling `T_VFX_Crackle` along it. **The serpent detail:** a second, thinner `SM_VFX_Coil` ribbon winds around the crescent's path, making it read as a snake, not a generic slash.
  3. Trail: `NS_Lib_Emerald_Embers` shed along the path; 200 particles over its 0.6 s flight.
  4. Hits: a small emerald ring on each enemy pierced, plus `NS_Lib_Impact_Spark`.
- **Audio · camera · rumble:** a whip-crack hiss; camera push-in 0.1 s; light rumble.
- **Upgrades:**
  - R1 the crescent **curves** toward the nearest enemy off-line (a seeking arc);
  - R2 it returns to the hero (two hits per enemy);
  - R3 enemies pierced are **Marked** (section 4) for 5 s.
- **Assets to make:** none beyond the library.

### 2.3 Divine Bastion · Astra 3 · barrier dome · 25 energy · 6 s

- **Story:** the defensive instinct of someone who has protected others before (OPEN whom).
- **What it does / when:** a 4 m dome for 3 s:
  - absorbs 60 damage;
  - reflects arrows and thrown knives;
  - pushes enemies out;
  - shatters at the end and staggers whoever is near.

  Use it against a Pot Thrower's fire-pots, an archer volley, or to rescue a near-death moment.
- **Numbers:** dome 4 m radius, 3 s or 60 absorbed; shatter 20 damage plus 25 posture damage within 5 m; grants **Guarded** (section 4) while active.
- **Animation (0.7 s cast, then free movement inside the dome):**
  - frames 0-8: the sword planted point-down in front, both hands on the pommel;
  - frames 9-12: the head lifts, and the dome forms;
  - frames 13-21: the hero pulls the sword up, already in guard.
  - `IFrames` 9-12.
- **VFX** (already drawn on the barrier shader, 1cdc8be; this records it):
  1. Dome: a hex-cell sphere (`T_VFX_Noise_Voronoi_Tile`), fresnel emerald, with cells that brighten where hit.
  2. Forming: rings rise from the ground up the dome in 0.2 s.
  3. Hit: the cell flashes white; a ripple radiates from the impact point.
  4. Shatter: 40 `SM_VFX_Shard` pieces flung outward, fading in 0.6 s, plus `NS_Lib_Shockwave`.
- **Audio · camera · rumble:** a glassy hum while up, a crystal chime on hits, a shattering bell at the end.
- **Upgrades:**
  - R1 perfect-blocking inside the dome refunds 10 energy;
  - R2 the dome **travels** with the hero at half size;
  - R3 the shatter pulls enemies *in*, not out (a setup for Vajra Breaker).
- **Assets to make:** none (built).

### 2.4 Vajra Storm · ultimate · shockwave, strikes and empowered state · full gauge · 60 s

- **Story:** the "divine-warrior transformation" of the existing decisions (2A.1). How and why is OPEN; the visual must not claim a deity.
- **What it does / when:**
  - a 10 m shockwave (60 damage, knockdown);
  - then 8 s of **Empowered** (section 4), during which emerald strikes fall on enemies near the hero every 0.8 s (25 each).

  Use it on an elite fight that has gone wrong, or a boss's last phase.
- **Animation (1.8 s, root motion off):**
  - frames 0-20: the hero kneels, sword across his knees, head down;
  - frames 21-30: he rises, and the sword lifts overhead;
  - frame 31: the shockwave;
  - frames 32-53: he settles into a new **empowered stance**: lower and wider, with the sword held one-handed.

  Locomotion and attacks during Empowered use a 1.15× play rate with emerald trails. `IFrames` 0-31.
- **VFX:**
  1. Kneel: the world desaturates to 60% (post effect, 0.6 s ramp); emerald glyphs from `T_VFX_Glyph_Atlas` circle the hero on the ground.
  2. Rise: a column of light from the sword upward, `SM_VFX_Crescent` ribbons spiralling up it.
  3. Shockwave: `NS_Lib_Shockwave` with distortion to 10 m; `NS_Lib_Ground_Debris` in a full ring; the column bursts.
  4. Empowered: the hero's eyes and the forehead mark glow (the forehead symbol is APPROVED canon; its meaning is OPEN); emerald embers fall from the shoulders, 100 particles; blade trails turn emerald (built).
  5. Strikes: a thin vertical emerald bolt from 15 m up, a small `D_VFX_GroundCrack`, and a spark burst; at most 2 bolts at once.
- **Audio · camera · rumble:** silence during the kneel (all sound ducked 70%), a rising choir-free drone (original, not chant), then a boom; camera pulls out 1.5 m and returns; rumble builds.
- **Upgrades:**
  - R1 kills during Empowered extend it by 1 s (max +4);
  - R2 strikes prefer Marked enemies;
  - R3 the end of Empowered releases a smaller second shockwave.
- **Assets to make:** the glyph atlas (shared), the post-process desaturate material.

**Naming flag (for the owner, not urgent):** "Vajra" is a real sacred object in living religions. The Story Bible asks for no sacred symbols as decoration and for names checked against sacred figures and objects. The names were approved earlier (2A.1), so they stay. If the owner wants, the Sanskrit-root naming pass could offer replacements.

---

## 3. New abilities (proposed)

Nine new abilities in three families. Each is meant to feel unlike the others and unlike the built four.

### Family A: new Astras (emerald, energy)

#### 3.1 Echo Edge · Astra · 30 energy · 10 s

- **Story:** the hero's last three sword strokes **repeat** 0.6 s later as an emerald afterimage. It is the one ability that openly plays with time. It must stay a hint: the loop's mechanism is OPEN, and Haddu can have a wrong theory about it.
- **What it does / when:** doubles a combo's damage and posture damage if the player keeps the enemy in place. Rewards learning combos. Use it on a staggered elite.
- **Numbers:** the echo deals 60% of the original hits; it lasts until three strokes have repeated or 4 s pass.
- **Animation:** no clip of its own (0.3 s activation: the hero touches the forehead mark with two fingers, an upper-body layered montage that can be used while moving). The echo is a **ghost copy of the hero's skeletal mesh** replaying the last 1.5 s of animation from a pose buffer, offset 0.6 s.
- **VFX:**
  1. Ghost body: the hero's mesh with an additive emerald fresnel material, 40% opacity, dithered edges, and scanline erosion from `T_VFX_Noise_Perlin_Tile`.
  2. Echo trails: the built blade-trail system on the ghost's sword, emerald, at 50% width.
  3. A faint clock-like ring of glyphs at the ghost's feet, 0.3 s on each repeated hit.
- **Audio:** each echo hit replays the original hit sound pitched down 3 semitones with reverb.
- **Upgrades:**
  - R1 four strokes;
  - R2 the echo copies dodges too (it can draw attacks);
  - R3 a perfect block during Echo Edge also echoes as a parry.
- **Assets to make:** `M_Hero_Echo` (ghost material); a pose-history component (code).

#### 3.2 Coil Step · Astra · 15 energy · 4 s

- **Story:** the serpent motif of Serpent's Reach, in the body.
- **What it does / when:** a 7 m dash *through* enemies with i-frames the whole way. It leaves an emerald coil on the ground for 3 s that **Slows** enemies inside it. Use it to escape a surround, or to cross a Thornback's pounce line.
- **Numbers:** 7 m in 0.25 s; 10 damage to each enemy passed through; coil 6 m long, enemies inside are Slowed 40%.
- **Animation (0.45 s, root motion on):**
  - frames 0-2: the hero drops low, sword trailing behind;
  - frames 3-9: a body-low glide, the cloth and hair streaming;
  - frames 10-13: a skid stop, turning to face where he came from.
  - `IFrames` 2-10. `CancelWindow` 10-13 into any attack (a "Coil Strike": the next attack gains +30% posture damage).
- **VFX:**
  1. Body: a motion-blur smear (the hero's mesh stretched along velocity by world position offset, 0.1 s);
  2. Path: `SM_VFX_Coil` laid flat along the dash path, emerald, scrolling, eroding over 3 s;
  3. `NS_Lib_Emerald_Embers` kicked up at start and stop, 60 each.
- **Audio:** a hiss-rush and a skid; no shake (movement abilities never shake).
- **Upgrades:**
  - R1 two charges;
  - R2 the coil also **Roots** the first enemy that enters it (1 s);
  - R3 passing through a Marked enemy refunds the cost.

#### 3.3 Lantern Seam · Astra · 20 energy · 12 s

- **Story:** the specialists worked underground (root-halls, flooded stores). This cut leaves light behind, a practical power, and it ties into the caves.
- **What it does / when:** a vertical cleave that leaves a standing seam of emerald light in the ground for 20 s. It **lights dark caves**, reveals hidden caches and Hush Knife smoke within 8 m, and **Burns** Rootborn that cross it. It is utility first, damage second: the first ability that answers exploration, not only fighting.
- **Numbers:** cleave 30 damage; seam 3 m tall; light radius 8 m; Rootborn crossing take Burn.
- **Animation (0.8 s):**
  - frames 0-8: a high two-handed raise, sword vertical behind the head;
  - frames 9-12: a straight down cut, the blade stopping just in the ground;
  - frames 13-23: the hero steps back from the seam, which stays standing.
- **VFX:**
  1. Seam: a thin vertical plane (two crossed quads), additive emerald with a white core, flickering with `T_VFX_Crackle`.
  2. One point light, emerald-white, 1,500 lm, 8 m radius, flicker 3%, for 20 s. **The light is the point**, so it counts against the budget (one seam at a time).
  3. Embers drift up, 30 particles a second.
- **Upgrades:**
  - R1 two seams at once;
  - R2 the seam heals the hero 1% per second while he stands within 2 m;
  - R3 enemies are **Exposed** while lit by it.

### Family B: sword techniques (no energy; new **Focus** resource)

**PROPOSED new resource: Focus.** Three pips, filled by perfect blocks, executions and perfect dodges. It is spent on techniques. Unlike a stamina bar, it rewards skill rather than limiting basic actions.

#### 3.4 Pommel Breaker · technique · 1 Focus

- **What it does / when:** a short, fast pommel strike to the face or helm. It **breaks guard stance instantly** (a Salt Breaker's or Toll Guard's raised guard) and leaves the target Exposed for 2 s. Use it against shields and guards.
- **Animation (0.5 s):**
  - frames 0-4: the sword is reversed in the hands, pommel forward;
  - frames 5-7: a straight thrust of the pommel;
  - frames 8-14: re-grip.
  - Root motion: a 0.5 m step.
- **VFX:** a gold spark ring (kingdom craft = gold) at the point of impact, plus a small dust puff and a short hit-stop flash; a cracked-metal decal on armour (enemy material parameter).
- **Audio:** a dull metal clang plus a crack.

#### 3.5 Riposte Turn · technique · 1 Focus

- **What it does / when:** after a perfect block, a press within 0.4 s spins the hero around the attacker to its back and cuts. The next hit is a guaranteed crit. Use it as the reward for parrying a Hush Knife's flurry.
- **Animation (0.6 s, root motion: an arc 180° around the target, warped to the target):**
  - frames 0-6: deflect and pivot;
  - frames 7-12: the slash across the back.
  - `IFrames` 0-8.
- **VFX:** a gold arc trail (the special trail tier, built); a half-ring of gold sparks on the ground along the turn path.

#### 3.6 Rooted Stance · technique · 2 Focus

- **What it does / when:** for 4 s the hero cannot be staggered or knocked back, and blocks cost no guard. He moves at 50% speed. Use it to hold a gate or bridge, or to survive a Weir Warden's flood push.
- **Animation:** an entry stomp (0.4 s: the hero widens his stance and plants the sword in front briefly); then a stance locomotion set (wider, lower walk); the exit is a shrug.
- **VFX:** gold dust rings at the feet each step; a faint gold outline (fresnel) on the hero, 4 s; on each blocked hit, gold sparks plus a ground scuff decal.

### Family C: relic actives (from items; full list in the items document)

Relic actives use the relics' own charges, not energy or Focus. Three samples are here for the animation and VFX style, because the items document points to these cards.

#### 3.7 Surveyor's Line (relic: the forest worker's survey cord)

- **What it does / when:** throws a marked cord between two points up to 10 m apart for 15 s. Enemies crossing it are **Tripped** (knocked down; posture break on elites). It is a trap tool for chokepoints.
- **Animation (0.7 s):** a one-handed underarm throw from the hip (the sword in the other hand).
- **VFX:** the cord (a cable component, gold-ochre), small brass weights at each end, and faint gold measuring ticks pulsing along it. No emerald: whether relics carry Astra is OPEN, so relic effects use **gold** (kingdom craft) by default (decision in the items document).

#### 3.8 Scout's Call-Reed (relic: the scout's reed whistle)

- **What it does / when:** a blown note that **draws** enemies within 20 m to the point the hero is looking at, for 3 s. It splits packs, pulls a Lantern Husk away, or pulls one faction into another.
- **Animation (0.6 s):** an upper-body layer; the reed is lifted to the lips, two short breaths.
- **VFX:** soft gold sound-ripples at the target point (three rings expanding), and a small leaf flurry.

#### 3.9 Healer's Smoke Bowl (relic: Maren's order's censer bowl)

- **What it does / when:** a set-down bowl that smokes for 8 s. Allies inside (survivors on escort missions, the hero) **Regenerate**. Enemies inside are **Blinded** (their range drops to 4 m). Use it to defend an escort, or to blind archers.
- **Animation (0.8 s):** a crouch, the bowl set down, a hand wafting over it.
- **VFX:** `M_VFX_Master_Translucent` smoke, warm grey with gold-lit edges (the bowl's ember is the light source, a small orange-gold point light), and drifting herb flecks.

---

## 4. Buffs and debuffs (the shared status catalogue, new system)

One list, used by abilities, items, enemies and consumables.
- **Shape:** each status has an icon shape (colour-blind safe) and a body effect.
- **Stacking:** statuses do not stack unless noted; a stronger one replaces a weaker one.
- **Durations** are given in seconds.

### 4.1 On the hero (buffs)

| Status | Effect | From | Icon shape | Body effect |
|---|---|---|---|---|
| **Empowered** | +25% damage, emerald trails, attack speed ×1.15 | Vajra Storm | upward triangle | emerald eyes, mark and embers (2.4) |
| **Guarded** | absorbs damage up to a value | Divine Bastion, gear | hexagon | hex fresnel flicker on hits |
| **Steadfast** | cannot be staggered | Rooted Stance, Guardian gear | square | gold outline |
| **Fleet** | +15% move speed, dodge recovery −20% | Swiftness pickup, herb pouch | chevron | light dust kicks |
| **Regeneration** | +2% health per second | Smoke Bowl, Lantern Seam R2 | plus sign | soft green-gold motes rising |
| **Keen** | next hit is a guaranteed crit | Riposte Turn, Duelist gear | diamond | a glint travels along the blade |

### 4.2 On enemies (debuffs the hero applies)

| Status | Effect | From | Icon shape | Body effect |
|---|---|---|---|---|
| **Shaken** | 30% slower attacks, cannot start a combo | Vajra Breaker | jagged line | the enemy's head and shoulders tremble (additive anim layer) |
| **Marked** | takes +15% damage; executions on it refund 10 energy | Serpent's Reach R3, relics | ringed dot | a small emerald glyph floating above |
| **Exposed** | posture damage taken ×1.5 | Pommel Breaker, Lantern Seam R3 | broken square | a cracked-armour decal and a flash on hits |
| **Slowed** | −40% move speed | Coil Step | spiral | coil wisps at the feet |
| **Rooted** | cannot move, can still attack | Coil Step R2 | down arrow | emerald coil loops on the legs |
| **Tripped** | knocked down 1.2 s | Surveyor's Line | horizontal bar | (knockdown animation) |
| **Burning** | 4 damage per second for 4 s, stops posture regeneration | Lantern Seam vs Rootborn, oil | flame | the fire VFX library |
| **Blinded** | sight range 4 m, archers cannot fire | Smoke Bowl | closed eye | a smoke wisp around the head |

### 4.3 On the hero (debuffs enemies apply)

| Status | Effect | From (enemy doc) | Icon shape | Body effect and cure |
|---|---|---|---|---|
| **Burning** | 4/s for 4 s | Pot Thrower, Ash Sworn torch | flame | fire on the hero; a dodge-roll halves it, water clears it |
| **Spore-sick** | healing received −50% for 8 s | Moss Warden, Reciter bursts | violet dots | violet flecks on the skin; Maren's herb pouch cures it |
| **Hooked** | pulled 4 m, can't dodge for 0.5 s | Hook Hauler | hook | the chain; a block snaps it |
| **Slowed** | −40% speed | Moss Warden spores, World 5 cold | spiral | breath fog (cold) or violet haze (spores) |
| **Exposed** | the hero's posture takes ×1.5 | Salt Breaker guard break | broken square | a gold-black crack flash |
| **Grabbed** | held; mash to escape | Reed Lurker | hand | the grab animation |

**Use cases, so the system helps the player rather than cluttering:**
1. **Read and answer.** Every enemy debuff has a counter the player already owns: dodge, block, water, a consumable. Debuffs teach the counters.
2. **Set up and cash in.** Hero debuffs pair up (Mark then execute; Expose then heavy; Root then Vajra Breaker). Combining them is the skill ceiling.
3. **Build identity.** Each loot path leans on two statuses: Guardian on Steadfast and Guarded; Astra-weaver on Marked and Empowered; Duelist on Keen and Exposed.

---

## 5. Animation production list (when building starts)

| Clip | Length | Source | Notes |
|---|---|---|---|
| `AM_Astra_Breaker` | 1.1 s | hand-keyed | exists as a cast (Fab VFX); re-key to the frames in 2.1 |
| `AM_Astra_Reach` | 0.9 s | hand-keyed | 1 m root motion |
| `AM_Astra_Bastion` | 0.7 s | hand-keyed | i-frames 9-12 |
| `AM_Astra_Storm` | 1.8 s | hand-keyed | + empowered locomotion set (idle, walk, jog: 3 clips) |
| `AM_Astra_EchoActivate` | 0.3 s | hand-keyed | upper-body layer |
| `AM_Astra_CoilStep` | 0.45 s | hand-keyed | root motion, i-frames 2-10 |
| `AM_Astra_LanternSeam` | 0.8 s | hand-keyed | — |
| `AM_Tech_Pommel` | 0.5 s | hand-keyed | — |
| `AM_Tech_Riposte` | 0.6 s | hand-keyed | warped root motion (motion warping, or code) |
| `AM_Tech_RootedStance` | 0.4 s + stance set | hand-keyed | wide-stance locomotion: 3 clips |
| `AM_Relic_Throw`, `_Blow`, `_SetDown` | 0.6-0.8 s | hand-keyed | upper-body layers usable while moving |
| Enemy reactions: Shaken loop, Rooted struggle, Tripped knockdown and get-up, Blinded stagger | 0.6-1.5 s | retargeted from the Kingboars GASP pack (owner downloading) where possible | additive layers where noted |

---

## 6. For the owner

1. **Focus** as a new resource for techniques (3.4-3.6)? **Recommended: yes.** It rewards skill and fits the souls-like work. The alternative is a cooldown per technique.
2. **Echo Edge** is the one ability that plays with time. Allowed as a hint, with no mechanism shown? **Recommended: yes.**
3. **Relic effects in gold, not emerald,** until the owner decides whether relics carry Astra? **Recommended: yes** (it keeps that question open).
4. **The "Vajra" names:** keep them, or include them in the naming pass? Recommended: include them in the pass, and keep them until then.
