# NAGARA — Art Direction

**Status:** Proposed — accepted by the user on 2026-11-12 as the working direction. Not final; exact visual fidelity is settled after mobile profiling (brief §17, open decision 5).

**References:** [Character sheet](Concept/Nagara_Eternal_Warrior_Character_Sheet.png) · [Asset showcase](Concept/Nagara_Asset_Showcase.png)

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

## Mobile production rules (performance comes first)
- Keep the silhouette and palette, and bake the fine detail: filigree and engraving go into normal and mask maps, not geometry.
- Hero budget (targets to validate by profiling): about 30–50k triangles at LOD0, LOD1 and LOD2 as shown on the sheet, 2K texture sets packed with ORM (AO, Roughness, Metallic).
- Cape: bone or animation-driven, or a very light cloth setup. No full cloth simulation on mobile.
- Emissive glow: material emissive plus limited bloom on high tier only. Niagara particle counts are capped per the scalability tiers.
- Enemies and props share material instances and trim sheets wherever possible.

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
