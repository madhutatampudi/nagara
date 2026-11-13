# Enemy roster — design

**Date:** 2026-11-13 · **Status:** direction APPROVED by the owner ("go one by one, any order"); each enemy's details below are my proposals and are confirmed when that enemy is built and shown.

## What the owner decided

- All five enemy types from `Docs/Characters/CharacterBlueprint.md` are wanted.
- Build them one at a time, in whatever order works.

## Constraints

- Only concept pictures exist. Until models are made, each enemy is a new behaviour on a placeholder body, told apart by tint, size and silhouette props. The real model is swapped in later without changing behaviour code.
- Names and roles are production concepts from the character blueprint. Their story origins are OPEN (Story Bible section 8); nothing here is lore.
- Deities are never enemies.
- Every enemy must telegraph its attacks and must be beatable with the existing light, heavy, block, perfect block, dodge and Astra.

## Build order and proposed behaviour (my calls)

| # | Enemy | Role | Proposed behaviour | Needs |
|---|---|---|---|---|
| 1 | Undead Archer | Ranged | Keeps 10 to 16 m away, draws (visible wind-up), fires an arrow that can be blocked, perfect-blocked or dodged; backs off when the hero closes in; weak in melee. | Projectile, retreat logic |
| 2 | Shadow Warrior | Fast flanker | Circles to the hero's side or back, dashes in for a two-hit strike, dashes out. Low health, low poise. A short shimmer warns before each dash. | Dash movement, flank positioning |
| 3 | Demon Knight | Heavy elite | Slow; long wind-ups; an overhead strike that breaks guard and a ground slam that hits in a circle (dodge or back away). High health and poise. Replaces the oversized raider used as the placeholder "warden". | Area attack, slam warning ring |
| 4 | Sorcerer | Caster | Stays far back; marks the ground with a circle that erupts after a delay; teleports away once when cornered. | Ground indicator, simple spell effects (do not exist yet) |
| 5 | Forest Beast | Quadruped | Pounce from range, bite, circle. | A four-legged model and rig: not possible on a two-legged placeholder, so it waits for its model |

Each enemy gets: tunable properties, a stage in the combat check that proves it attacks and can be countered, placement rules in the map generator by difficulty, and a changelog entry.

## Not decided

- What each enemy is in the story, and why it is hostile.
- Which of these map onto the project brief's original prototype enemies (Temple Guardian, Spirit Hunter, Ancient Guardian boss).
