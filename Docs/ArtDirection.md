# NAGARA — Art Direction

**Status:** Proposed — accepted by the user on 2026-11-12 as the working direction. Not final; exact visual fidelity is settled after mobile profiling (brief §17, open decision 5).

**References:** [Character sheet](Concept/Nagara_Eternal_Warrior_Character_Sheet.png) · [Asset showcase](Concept/Nagara_Asset_Showcase.png) · Character roster sheets [1](Concept/Nagara_Character_Roster_1.png) · [2](Concept/Nagara_Character_Compendium_2.png) · [3](Concept/Nagara_Character_Compendium_3.png)

## Style in one line
Dark mythic fantasy: ornate, Indian-inspired armour and architecture in **black, gold and emerald**, lit by glowing Astra energy against moody, overgrown ruins.

## Palette
| Role | Colour | Use |
|---|---|---|
| Base | Black metal / deep charcoal | Armour plates, shadows, UI frames |
| Accent | Gold | Filigree, trims, UI borders, reward highlights |
| Signature | Emerald green (emissive) | Astra energy, gems, player identity, interactable cues |
| Support | Teal cloth, warm leather | Capes, wraps, straps |
| Enemy tint | Red / crimson | Hostile telegraphs and enemy accents; keeps friend vs foe readable |

Emerald is reserved for the player and Astra power, and red for danger. Attack telegraphs must stay readable on a small screen.

## Protagonist ("The Eternal Warrior", working name)
- Black armour with gold filigree, teal and emerald cape and loincloth, glowing emerald gems at chest, belt and shoulders, and a forehead mark.
- Weapon: an ornate greatsword with an emerald-veined blade. This fulfils the GDD's "first weapon: sword".
- Astra activation: emerald energy aura with a "divine transformation" look. Prototype scope is a VFX overlay on the same mesh, not a second character model.
- Required animation states (from the sheet): idle, run, attack, jump, dodge, block. Phase 3 adds hit react and death.

## First realm: The Forgotten Forest
Uses the sheet's **Ancient Temple** and **Mystic Forest** looks: overgrown stone temples, stepwells, shrines, ruined palace, misty canopy and waterfalls. Modular kit: arches, pillars, ruined walls, statues, trees and foliage.

## Production rules (PC first, mobile port later; see `Decisions.md`)
- PC uses Lumen and Nanite. Environment meshes may be Nanite, which auto-generates mobile fallbacks.
- Keep the silhouette and palette readable at a distance. Fine filigree can be geometry on PC heroes, but ornament detail also goes into normal and mask maps so lower LODs and the mobile port still read correctly.
- Hero budget (targets to validate by profiling): about 80–120k triangles at LOD0 on PC, with LOD1, LOD2 and a **mobile LOD of about 30–50k** kept from the start. Texture sets at 4K (PC) / 2K (mobile), packed with ORM (AO, Roughness, Metallic).
- Cape: Chaos Cloth allowed on PC high scalability. A bone or animation-driven fallback is required for low settings and mobile.
- Emissive glow: material emissive plus bloom. Niagara particle counts scale with the scalability tier.
- Enemies and props share material instances and trim sheets wherever possible.

## Character roster (confirmed by the user's production blueprint, 2026-11-13)
Full specification for each character (appearance, Blender hierarchy, rig, animation list, VFX, LOD and the production order): **[Characters/CharacterBlueprint.md](Characters/CharacterBlueprint.md)**. That document is authoritative. It overrides the earlier proposed mapping.

| # | Character | Role (blueprint) | Rig |
|---|---|---|---|
| - | Eternal Warrior | Protagonist (built first) | Humanoid (UE5 Manny skeleton) |
| 01 | Sage | Friendly NPC: guide, lore, story | Humanoid + facial, hair, robe bones |
| 02 | Priestess | Friendly NPC: healing, blessings | Humanoid + facial |
| 03 | Merchant | Friendly NPC: trading, upgrades (interaction component) | Humanoid + facial |
| 04 | Villager | Ambient NPCs, modular variants | Shared humanoid |
| 05 | Guardian | Friendly NPC / defensive combat ally | Humanoid + shield/spear sockets |
| 06 | Shadow Warrior | Stealth enemy (ambush, dual daggers) | Humanoid + limited cloak bones |
| 07 | Demon Knight | Elite enemy (heavy greatsword) | Humanoid |
| 08 | Forest Beast | Quadruped creature enemy | Dedicated quadruped |
| 09 | Undead Archer | Ranged enemy | Humanoid |
| 10 | Sorcerer | Magical caster enemy | Humanoid |
| 11 | Dragon Lord | Major/final boss (separate production project) | Dedicated dragon + wing rig |

**Open question:** the Guardian is now an ally, so it can no longer stand in for the brief's **Temple Guardian** enemy. Which roster characters map to the prototype enemies (Temple Guardian, Spirit Hunter, Ancient Guardian boss) is still to be confirmed. Current candidates are the Shadow Warrior for the Spirit Hunter and the Forest Beast for the Ancient Guardian.

The Phase 3 **Forest Raider** is a placeholder mannequin with a moss-green tint until its art exists. Any character shown with sacred ornaments stays original fiction and is never presented as a specific deity.

## Scope notes
Items in the showcase that are **parked for future realms or content**, not part of the prototype:
- Dragon Ruins, Floating Islands, Sacred Citadel, Underworld, Desert and Snow biomes.
- Dragon Lord, Demon Knight, Sorcerer and Undead Archer.
- Bow and spellbook weapons, mana potion.

Prototype enemies remain **Forest Raider, Temple Guardian, Spirit Hunter**, with the **Ancient Guardian** as boss. Their visual designs are still to be drawn, using the Shadow Warrior and Forest Beast showcase styles as candidate references.

## Creative respect
All characters and the "divine transformation" are original fiction inspired by Indian mythology. They don't depict a specific deity or sacred story (brief §2.1).

## Still open
- The actual 3D protagonist model: modelled in Blender, commissioned, or an AI base mesh with cleanup, rigged to the UE5 Mannequin skeleton.
- Enemy and boss concept art for the prototype roster.
- Final fidelity tiers after Android profiling.
