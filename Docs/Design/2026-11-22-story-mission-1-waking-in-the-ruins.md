# Story mission 1: Waking in the ruins

**Date:** 2026-11-22 · **Status:** working placeholder, approved as part of chapter 1 (see `Docs/Decisions.md`). Names are PLACEHOLDER. Story canon in the Story Bible stays as it is; nothing here settles an OPEN question.
**Map:** `Lvl_ForgottenForest` (handcrafted route, owner's choice 2026-11-22).
**Goal:** the hero wakes with no memories, learns the basic moves, and follows the first light to the camp.

## Canon this mission respects
- The hero has no memories (APPROVED).
- The motivation is to restore the destroyed kingdom (APPROVED). Do not name the kingdom or explain the fall here (OPEN).
- The time loop is the death explanation (APPROVED). Do not show or explain the loop in this mission. The first hint comes in mission 5.
- The identity is unexpected and revealed gradually (APPROVED). The hero asks questions but gets no answers here.

## Player goal and feeling
- **Feel:** disorientation, then curiosity. Quiet first, then a first fight.
- **Player question:** where am I, and what am I?
- **Human problem:** the hero is alone in a place that was someone's home. Nothing here is a lore dump.

## Beats (in order)

1. **Wake (no combat).** The hero is lying in ash and wet moss at the foot of a broken gate. Camera low, fade up. One line of inner thought at most, with no name yet. Pull the first light (a lantern-like glow through the trees, placeholder VFX) as the only clear direction.
2. **Walk and look (movement).** Teach walking, the camera and jumping over a fallen log (the Fallen Log asset is a candidate). A broken cart, a child's toy and a cold hearth show that people lived here. Environmental storytelling only, no text boxes longer than one line.
3. **First contact (combat tutorial).** Two lesser enemies (placeholder, one raider and one beast) at a bridge. Teach light attack, heavy attack, block and dodge. Each lesson is one short enemy action, not a tutorial box. Death here sends the hero back to the wake point, with no loop explanation.
4. **The gate and the lantern (environmental puzzle).** A pressure plate opens a gate that holds the path to the camp. It's a gentle version of the brief's trap-and-gate puzzle, and it teaches that the world reacts to the hero.
5. **Arrival at the camp.** Fires, a tent, the healer Maren (placeholder) tending a wound. She asks the hero's name, and the hero doesn't know it. She names the hero "stranger" for now. This is the first survivor reunion and the rule that reunited survivors stay reunited. Do not show it as a reunion, because the hero has no earlier cycle to reunite with (OPEN).

## Rewards
- The first specialist relic is **not** in this mission. It comes in mission 3 (The sunken shrine).
- A small run-only currency drop from the first enemies. Checkpoint banking is OPEN, so no permanent reward here.
- A starter sword and cloth, with no choice.

## Map and encounter notes (for the level designer)
- Start at the broken gate in the ruins, at the edge of the handcrafted route. Put the first light visible from the start.
- Keep the tutorial area small: one clearing, one bridge, one gate.
- The route to camp must be walkable with no physics puzzle outside the gate. Keep it simple.
- Placeholder NPC models for Maren and the enemies until better models are available.

## Acceptance (test in the running game, not only in code)
- The hero can walk, jump, attack light and heavy, block and dodge in the tutorial clearing.
- The gate opens from the pressure plate and stays open afterwards.
- Dying in the tutorial returns the hero to the wake point, with the loop not explained.
- The route from the wake point to the camp can be walked start to finish with no softlock.
- Screenshots of the wake, the bridge and the camp are checked against this brief.

## Open for the owner
1. Is the first light a lantern, a fire or something else?
2. Do the two first enemies stay as one raider and one beast, or should they be different?
3. Should Maren name the hero "stranger", or leave the name blank?
