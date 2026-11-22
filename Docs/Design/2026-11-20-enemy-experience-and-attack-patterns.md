# Enemy experience, descriptions and attack patterns: PROPOSED

**Date:** 2026-11-20 · **Status:** PROPOSED. Extends `2026-11-13-enemy-roster-design.md` (direction approved, per-enemy details confirmed when built). Nothing here is lore: names are production placeholders and story origins stay OPEN (owner's call). Deities are never enemies.

Sources: `Docs/Characters/CharacterBlueprint.md` (looks, personality), `NagaraEnemy.h` (poise, guard, swing, charged swing, attack pressure), `.claude/rules/nagara-ai-code.md` (telegraph, must act, measured, tunable).

## 1. Shared language (so the player learns it once)

Every attack has four beats, all tunable per enemy: **Tell → Wind-up → Active → Recovery.**

| Tell colour / cue | Meaning | Right answer |
|---|---|---|
| Gold flash on weapon + short grunt | Normal swing | Block or dodge |
| Red glow + ground/body flare | Guard-breaking / charged | Dodge (or perfect block) |
| Ground ring (red) | Area attack | Leave the ring |
| Violet shimmer | Dash / teleport | Sidestep after the tell |
| Green thread (aim line) | Projectile | Block, perfect block or strafe |

- Wind-up is never shorter than the block and dodge windows allow (measure against `NagaraCombatComponent`; the check must prove a reaction is possible).
- Recovery is the player's reward: a dodged or blocked attack leaves a punish window, longer for heavier attacks.
- Perfect block always staggers (`PerfectBlockStaggerTime`), and gives Astra energy.
- Attack pressure stays: an awake enemy with the hero in reach attacks within `MaxAttackDelay`.

## 2. Enemies

### 1. Undead Archer, "The Forsaken" (ranged pressure)
**Looks:** 6'2" skeleton, torn hood, rusted straps, green spectral eyes, spectral bow, green energy arrows.
**Feel:** unnatural, patient, emotionless. It never taunts and never hurries. You hear the bowstring before you see the arrow.
**Experience:** forces the player to close distance under fire and use cover; makes open ground feel unsafe.

| Pattern | Tell | Wind-up | Notes |
|---|---|---|---|
| Single shot | Green aim line locks on, bow creaks | long | Block/perfect block/strafe. Perfect block reflects a stagger. |
| Volley (3 fan) | Aim line splits into three | longer | Dodge through the gap or block the middle. Cooldown. |
| Retreat-and-draw | Steps back when hero is inside ~5 m | n/a | Keeps 10-16 m; weak in melee (low poise, small swing). |

Cap: only 1 archer fires at a time per group (attack token).

### 2. Shadow Warrior, "The Silent Blade" (flanker)
**Looks:** lean, hood and mask, violet eyes, two curved daggers, cloak.
**Feel:** silent, tactical. Circles just outside the hero's view; the fight feels like being hunted.
**Experience:** punishes a player who fixates on one target; teaches camera awareness and dodge timing.

| Pattern | Tell | Notes |
|---|---|---|
| Flank dash + two-hit | Violet shimmer, cloak flutter | Dashes to side/back, slash-slash, dashes out. Dodge through the first hit. |
| Feint | Shimmer, then holds | Baits an early dodge, then strikes after the dodge ends. Only after the hero has dodged it successfully a few times. |
| Smoke escape | Smoke puff | Used once when badly hurt; repositions, does not heal. |

Low health, low poise: one perfect block or Astra hit ends the flurry. Must stay visible (no full invisibility, per blueprint).

### 3. Demon Knight, "The Fallen" (heavy elite)
**Looks:** 7', black infernal metal, crimson trim, spiked shoulders, horned helmet, red eyes, oversized greatsword.
**Feel:** brutal, relentless, slow and heavy. The ground shakes; the player feels small until they learn the rhythm.
**Experience:** a duel. Rewards patience, perfect blocks and Astra bursts to break poise.

| Pattern | Tell | Notes |
|---|---|---|
| Horizontal slash | Gold flash, sword drawn back | Block (takes big guard drain) or dodge back. |
| Overhead strike (guard break) | Red glow, sword raised overhead | Dodge sideways. Blocking is punished. |
| Ground slam | Red ring grows under him | Leave the ring or dodge on the slam. Leaves him open. |
| Combo chain (hurt below ~50%) | Roar | Slash → slash → overhead; speeds up slightly. |
| Guard stance | Raises sword | High poise; needs guard break (heavy/Astra) or flank. |

High health and poise; replaces the oversized raider "warden".

### 4. Sorcerer, "The Arcane Master" (caster / area control)
**Looks:** 6', slim, purple robes with gold, hooded, violet eyes, staff with gem, floating spell fragments.
**Feel:** intelligent, calculating. The arena becomes a puzzle; he keeps the hero moving.
**Experience:** area denial that makes the player choose between chasing and dodging; best used alongside melee enemies.

| Pattern | Tell | Notes |
|---|---|---|
| Ground mark | Violet circle on ground, ~1.5 s fuse | Erupts after delay; step out. |
| Seeker orb | Fragment floats off the staff | Slow; can be blocked or outrun. |
| Teleport (once when cornered) | Violet shimmer | Reappears far away; short cast pause is the punish window. |

Needs ground-indicator and simple spell effects (do not exist yet).

### 5. Forest Beast, "The Wild Guardian" (quadruped)
**Looks:** 4' at the shoulder, bark plates, moss fur, emerald eyes, heavy claws.
**Feel:** territorial, animal, fast. Circles, growls, then explodes forward.
**Experience:** the fastest threat; teaches the player to dodge forward and out of the pounce line.

| Pattern | Tell | Notes |
|---|---|---|
| Pounce | Crouch + growl, emerald glow | Leaps from range in a line; dodge sideways. Lands in recovery. |
| Bite | Head draws back | Short, blockable. |
| Circle | n/a | Paces around the hero between attacks. |

Waits for its four-legged model and rig.

## 3. Encounter mixes (what makes it a game, not five fights)

- **Pack:** 2 Shadow Warriors + 1 Archer: movement vs. pressure.
- **Elite room:** Demon Knight alone, or with an Archer in the back.
- **Caster room:** Sorcerer behind 2 melee raiders (the existing raider is the filler).
- Difficulty comes from combinations and fewer safe windows, not raw HP (placement by difficulty goes in the map generator).

## 4. How to build it (smallest change)

1. **Data first.** Add an attack-pattern struct (Tell, Wind-up, Active, Recovery, Damage, GuardBreak, Range, Cooldown, Tell cue) as `UPROPERTY` data on `ANagaraEnemy` subclasses, so patterns are tunable per instance. Pure rule functions in a `NagaraEnemyRules` namespace (pattern choice, token grant, retreat decision), unit tested.
2. **One enemy at a time**, new subclass of `ANagaraEnemy`; leave `Variant_*` untouched.
3. **Attack tokens** so at most N enemies attack at once.
4. **Check stage** per enemy in `-NagaraCombatCheck`: proves it attacks, the hit lands when undefended, and block / dodge / perfect block each counter it. Run several times.
5. Screenshot the tell, then CHANGELOG + `Docs/OpenChecks.md`.

## 5. Questions for the owner

1. Which enemy first? Recommendation: **Shadow Warrior** (reuses melee body, tests flank + tells, fastest to feel good), then Demon Knight, Archer, Sorcerer. Beast last (needs model).
2. Keep the colour-coded tell language above?
3. Are the Shadow Warrior feint and the Demon Knight 50% combo enrage OK, or too hard for a first pass?
