# NAGARA  /  WORLD 01
# Leave room for one more

**Playable story proposal · 15 December 2026**  |  [Recording script](Lines.csv)  ·  [Asset register](Assets.csv)  ·  [Verification log](Review.md)

**The question for the player**  If the people who kept a city standing had no voice in it, who would want that city back?

A man without his memory knows exactly where to put his foot on a wet bridge. A stranger knows the same trick. By the time he reaches the hall, the most important thing he knows about his old home came from someone the city never counted.

The forest kingdom, excluded newcomer families, generational covenant, local repair hearings and the hero’s wish to bring people back together come from [the approved decisions](../PHASE_A_KINGDOM_DECISIONS.md). The bridge family, words, title and interpretation of the hall are proposals. The Great Tree remains a landmark. Nothing here explains the loop or assigns a cause to the fall. The numbered missions and their existing dialogue remain separate.

## 01   A light somebody tends
![Current starting clearing, forest and path](References/Loop1_start.png)

**Read the frame.** The warm point of light is already more legible than the small objects at the tree. The objective names a destination a kilometre away. Give the player a reason to care about the person at the other end.

**First minute.** Give control immediately. Keep the existing opening boon beside the stash optional. Let the level banner clear before the hero wonders who still tends the flame. Keep the flame as the final compass target, even if the player ignores every encounter. The next art pass replaces the temporary marker with a soot-dark lamp, wick pick and two oil stains at hand height. Resist a wide particle halo. Test whether players notice the shrine without being marched to it.

## 02   The bridge tells you first
![Existing wooden river crossing in the World 1 game](References/Bridge.png)

**On the deck.** The hero mutters a carpenter’s instruction to himself. He knows to step over the beams. On a later art pass, contrast old grey planks with one honey-coloured repair. Show a double notch where a worker would check the fit, at the post facing the approach. Keep it readable in the screenshot’s mist. No new collision, stop prompt or compulsory crossing.

**An optional detour.** At the falls, develop the existing *Still Turning* pitch. A brass pointer ticks once as the player rounds the pool. Leave it mounted and a surveyor can sketch a route to the sunken courtyard. Remove it and the ticking stops, with a portable relic instead. A dry rubbed arc on the stand makes the cost legible before taking it. This fork needs a persistent choice and both outcomes tested before it ships.

## 03   The people who built it
![Current camp environment, reference for staging only](References/Loop1_Camp.png)

**Rescue.** Put a person at the centre, guards out at the perimeter. A quiet approach earns a whispered warning about a squeaky board. A loud one gets a blunt request for room. In either case, once free the worker reveals that their family built the crossing and still had no vote. They speak as a craftsperson, with an opinion about the work. No camera cut. The extra rare reward remains tied to the quiet approach. If the player found them first, change the later bridge line.

**Three other ways to understand the place.** A bounty reveals who was collecting tolls. A cache contains evidence of repairs, with metal and nails more valuable here than coins. The shrinking trial asks the player to hold a small piece of shared ground through three waves. Each gets one short aftermath line. Never speak over the trial countdown. The ring, map marks and rewards must work with subtitles off.

**Future consequence.** After a permanent rescue, let the worker repair the broken edge of the camp table. On a subsequent return there is room for another bowl. This needs a stable household ID and a migrated save flag. The current repeatable mission is a prototype and must never count as a second permanent rescue. Keep the earlier *Man in the Cage* character separate.

## 04   A hall built for listening
![Hill city approach in the existing build](References/City_TargetTemple.png)

**Staging.** As the steps climb, repeat the double notch on the lowest public bench. Let the player notice who built the hall before anyone speaks. Keep the route through the doorway clear and the outer stairs quiet. A low, narrow strip of warm light should pick out the work marks. Keep distant fungus cyan and reserve emerald for the hero.

![The existing raised seat seen from the entrance](References/City_Hall.png)

**Reveal.** The seat looks regal from outside. A reverse angle would show a semicircle of worn benches, all facing the person who owes repairs. This adapts the proposed Owing Seat. There was no monarch. Leave the creature's identity and guilt unresolved. An alternative with less lore commitment leaves the benches as a public meeting place without assigning the seat a function.

## 05   An opening in the wall
![The current encounter inside the sealed hall](References/BossFight_Sealed.png)

**Play the silence.** Preserve guard and dodge timing, phase change, adds and the charge that can hit a pillar. Duck the score for the kneel in a future mix. The last hit or the existing timeout ends the fight. No moral choice prompt. Show the same two doors open either way. After a rescue the hero makes room for the worker in the next gathering. Without it he asks who used to sit here. The difference rewards attention without locking a player out of the ending.

**Exit.** Keep the current travel behaviour while the owner decides between return to camp and continuing onward. My recommendation for the slice is a return to camp with the repaired table in view. It answers the opening question with a person, and avoids promising an unfinished second world.

## Build order and release gates

| Order | Deliverable | How we know it works |
|---|---|---|
| 1 | Preserve the previous World 1 visuals. Build Claude’s fixed baseline, then combine Breath, boon, side missions, boss, sound and polish locally. | Record separate test counts. Check boon offer once, carry, death reset, second wind and both arena doors. |
| 2 | Stage owned Fab assets. Keep combat tells distinct from hits and exploration music. | Check imported paths, actual runtime load, changing music states and gaps. Listen on speakers and headphones before approval. |
| 3 | Add optional World 1 subtitle preview with stable line IDs, rescue order, completion reactions and hall callback. | Verify bridge, mission outcomes, no repeated lines, subtitles off, reset on travel, no change to other worlds. No recorded dialogue yet. |
| 4 | Test performance and continuity with one UE process at a time. | At 1080p log internal scale, memory, frame drops and loading time. Aim for 60 FPS and less than 3.8 GB. Separate loading from gameplay. Flag stalls even if average FPS passes. |
| 5 | After story approval, build the repair marks and permanent rescue first, then the survey fork, bespoke animation and VO. | In a blind playtest ask what the worker wanted, what changed when they were helped and where the player chose to go next. Record skipped lines and wrong turns. Revise if the relationship only makes sense after explanation. |

The six images are original local game captures from before this integration. They show camera, materials and staging. The new props in the descriptions are art briefs. See the [prior quest pitches](../../../Docs/Design/2026-12-08-design-round/11-side-quests-story.md) and [boss options](../../../Docs/Design/2026-12-08-design-round/12-boss-story-grave-claw.md).
