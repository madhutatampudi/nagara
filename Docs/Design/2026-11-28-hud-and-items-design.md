# HUD restyle, quick-slot items and the full map

**Date:** 2026-11-28 · **Status:** owner's choices made 2026-11-28 (below); **steps 1-4 BUILT 2026-11-28** and looked at in screenshots (worlds 1 and 3); the owner has not yet played it. Item names come from the owner's sheet; their effects and numbers are PROPOSED until the owner plays them.
**Owner's references:** `Docs/Concept/UI/03_Owner_HUD_InGame_2026-11-28.jpg` (in-game look) and `04_Owner_HUD_Component_Sheet_2026-11-28.jpg` (component sheet).

## Owner's choices (2026-11-28)
| Question | Answer |
|---|---|
| How items are got | **Drops only**: nothing at the start of a run; counts last for the run and reset on death |
| Item keys | **Q picks the slot, G uses it**; gamepad **LB picks, RT uses** (owner, after the D-pad turned out to be the Astras) |
| Minimap and map | **Tab opens the full map**; in it the mouse drags the map and the scroll wheel zooms |
| Art | **Cut from the owner's component sheet** into textures, as the menus were |

Consequence: Tab showed the move list while held. The move list moves to **H** (held), and the hint text changes with it.

## What the HUD has today and what changes
| Part | Today | After |
|---|---|---|
| Objective, top left | Dark box, gold strip, OBJECTIVE label | The sheet's banner frame; distance to the objective with animated chevrons beside it |
| Compass, top centre | Drawn line with letters | The sheet's ornate bar with N E S W and the objective marker and its distance above it |
| Vitals, bottom left | Astra diamond, gold health bar, Astra line, four diamonds | The sheet's medallion (E when the Astra is ready) and long bar frame. **Health turns emerald** to match the owner's art (owner override of the "emerald for Astra only" rule, as for the menus); low health still pulses red. The small bar under it is the Astra energy; the four Astra diamonds stay (the sheet shows three) |
| Quick slots, above vitals | none | Four framed slots with the sheet's icons and counts; the selected slot is gold-rimmed; an empty slot is dimmed with x0 |
| Minimap, bottom right | Square map panel top right | Round map in the sheet's ring, turning with the hero, with the trails, sites and goal |
| Full map | none | Tab: the whole world, trails, sites, hero and objective; drag to pan, wheel to zoom; Tab or Esc closes it; the game keeps running |

## The items (PROPOSED effects)
| Item | Effect | Numbers (tunable) |
|---|---|---|
| Health Potion | Restores health at once | 50% of max health |
| Astra Elixir | Restores Astra energy at once | to full |
| Herb Pouch | PLACEHOLDER effect: the game has no stamina or ailments yet. Faster movement for a while, and it will clear ailments once they exist | +20% speed for 20 s |
| Ration | Out of combat, health comes back slowly | 2% of max health a second for 60 s, paused while hit in the last 5 s |

- **Use rules:** not while dead, staggered or casting; 1 s between uses; a used item is shown on the slot; an empty slot cannot be used (a short "none left" line).
- **Drops:** each enemy has a chance to drop one item, a camp's cache gives two or three, and each side-quest PLACEHOLDER clearing holds a cache of two. Weights favour potions and rations.
- **Where it lives:** item counts and the rules (pure functions, `NagaraItems`) are run state in `UNagaraRunSubsystem`; the combat component applies the effect; the HUD only reads. Pickups get four item types that add to the count.

## Build order
1. Cut the art from the sheet (`Tools/UIArt/src/hud_art.py`), import to `Content/UI/Textures/HUD`.
2. Restyle objective, compass and vitals with the art; check in a `-NagaraShot` capture.
3. Items: rules and tests, run state, effects, Q/G and D-pad, quick slots, drops.
4. Round minimap and the Tab full map.
5. Checks: unit tests, `CombatCheck`, `MapCheck -NagaraWorld=1`, HUD shots looked at, `CHANGELOG.md`.

## As built (2026-11-28)
- **Art:** 9 textures cut by `Tools/UIArt/src/hud_art.py` (objective frame, chevrons, compass bar, vitals frame with emptied bars, four item icons, minimap ring with its map cut out), imported by `Tools/Python/ui_import_art.py` into `/Game/UI/Textures/HUD`. Known: a faint halo round the compass crest; the item art keeps its own "x5" badge, covered by the HUD's count; the ring's right edge is the sheet's edge.
- **Code:** `Combat/NagaraHUDArt.cpp` (objective with distance and chevrons, compass with sliding N/E/S/W and the objective marker, vitals, quick slots, round minimap turning with the camera, Tab map painted once per opening into a 720-pixel texture). Where no story guide target is set (the open worlds) the objective distance points at the world's goal.
- **Items:** rules in `Combat/NagaraItems.*` (tests `Nagara.Items.Rules.*`), counts in `UNagaraRunSubsystem`, effects in `UNagaraCombatComponent::UseItem` (tuning `ItemTuning`), keys in `ANagaraPlayerController`, pickups `ItemHealthPotion..ItemRation`, drops: 30% per enemy, 2-3 per cleared camp (own random stream, so older drops are unchanged). Side-quest clearing caches wait for trails step 2.
- **Small bar:** shows Astra energy (the sheet's heart icon stays beside it): the owner may want it for something else.
- **Mouse in the map:** the left button drags (no attack), the right button does not block, the wheel zooms the map (not the camera).