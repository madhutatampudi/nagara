---
name: game-feel-and-player-movement
description: Use when building or tuning player movement, jumping, dashing, character controllers, camera follow, input handling, hit feedback, or animation blending/root motion - or when a game "feels floaty / sluggish / stiff / unresponsive". Gives concrete starting values, the reasoning behind them, and the mistakes real devs report.
---

# Game feel and player movement

## Mental model (Swink)
Steve Swink's *Game Feel* defines it as "real-time control of virtual objects in a simulated space, with interactions emphasised by polish" ([Liz England's review](https://lizengland.com/blog/review-game-feel-by-steve-swink/), [EoLT](https://eolt.org/articles/game-feel/)). Use the three parts to diagnose:
- **Real-time control:** the game must answer within the player's correction cycle, under about 100 ms (Swink, via [Liz England](https://lizengland.com/blog/review-game-feel-by-steve-swink/)). Input latency is a feel bug.
- **Simulated space:** motion only reads against things: walls, gaps, enemies, scale references. A perfect controller in an empty room feels like nothing.
- **Polish:** animation, sound, particles, shake and hit-stop sell the physics without changing it. Remove animations from Street Fighter II and "you have weird fighting boxes" ([gdad.wiki summary](https://gdad.wiki/wiki/game-design/systems-design/game-feel)).
Swink's target properties: predictable results, instant response, easy but deep, appealing response, organic motion, and **harmony**, meaning every element supports one consistent physical reality ([EoLT](https://eolt.org/articles/game-feel/)).

## Before writing code: ask
1. Which reference game should it feel like? (Celeste, Hollow Knight, Mario 64, Doom, Souls?)
2. Heavy or nimble? Precise or forgiving? Who is the audience?
3. Physics tick rate and target framerate?
4. Root motion or code-driven movement? Networked?

## Movement recipe (platformer or action character)

1. **Separate the parameters.** Use different acceleration, deceleration, turn-around acceleration and air control values. One `speed` variable is the commonest cause of a "stiff" or "ice-skating" feel. Turn-around (input opposite to velocity) usually needs its own, higher acceleration so reversing feels snappy.
2. **Jump from designer terms.** Set jump height and time-to-apex, then derive gravity and initial velocity. Add a higher fall gravity and a "release gravity" for variable jump height.
3. **Forgiveness windows.** These are Celeste's list, all of which widen timing or position windows "so that everything is fudged a tiny bit in the player's favor" ([Maddy Thorson, Celeste & Forgiveness](https://www.maddymakesgames.com/articles/celeste_and_forgiveness/); press write-up: [GameSpot](https://www.gamespot.com/articles/celeste-dev-explains-how-they-made-their-game-feel/1100-6474775/)):
   - Coyote time: jump allowed briefly after leaving a ledge.
   - Jump buffering: a press shortly before landing fires on the landing frame.
   - Half gravity at the jump peak while the button is held.
   - Corner correction: nudge the player around a head-bonk, and pop them onto a ledge on a clipped dash.
   - Momentum storage off moving platforms, for a few frames.
   - Wall-jump grace that converts one jump type into another after the fact.
4. **Starting values** ([MEKAI Games](https://mekaigames.com/devlog/platformer-controls-coyote-time-jump-buffer), [Game Design Jar](https://gamedesignjar.com/articles/coyote-time-jump-buffering-godot-4/)):
   - Coyote time 0.1 s and jump buffer 0.1 s, about 6 frames at 60 Hz. MEKAI says Celeste's public player code uses 0.1 s too.
   - Precision games: 0.06-0.08 s. Casual or young audiences: 0.12-0.15 s. Above about 0.2 s the character visibly hangs in the air.
   - Keep `run_speed * coyote_time` shorter than the character's width, or they visibly run on air.
5. **Common bugs:**
   - Not consuming the timers on jump, so one press gives a double jump.
   - Reading input in `_process`/`Update` while moving in the physics step, which drops presses.
   - Testing only at 60 fps. Test at 30 and 144.
   - Buffers too long (0.3 s), so the player jumps after deciding not to.

## Camera (2D: Itay Keren, "Scroll Back")
Camera design rests on attention, interaction and comfort. Use camera windows, forward focus, platform snapping (vertical follow only on landing), position averaging for multiple targets, and lerp or velocity smoothing ([Game Developer](https://www.gamedeveloper.com/design/scroll-back-the-theory-and-practice-of-cameras-in-side-scrollers)).
- Most "jittery" cameras come from following the raw player position every frame on both axes. Add a dead-zone window, follow on X, and snap Y to the platform.
- Lead in the direction of travel. The player needs to see what's coming more than what's behind.
- Smooth in the same update loop as movement, or interpolate the render. A camera on a different tick from the target causes judder.

## Juice (Vlambeer)
Jan Willem Nijman's "The Art of Screenshake" upgrades a dull shooter one small layer at a time: animation, sound, bigger and faster bullets, muzzle flash, impacts, hit feedback, knockback, persistent corpses, camera, shake, micro-pauses (hit-stop), recoil ([talk](https://www.youtube.com/watch?v=AJdEqssNZ-U), [summary](https://gamedesign.gg/watch/art-of-screenshake/)).
- Hitstop, hit reactions, telegraphs and enemy AI are in `combat-feel-and-encounter-design`.
- Add one layer at a time and A/B each one. Too much shake hurts readability and accessibility, so give players an option to reduce it. For a shake model that scales cleanly (trauma that decays, shake = trauma squared, noise-driven, render-only), see `combat-feel-and-encounter-design`.
- Polish can't rescue a wrong simulation. Tune the numbers first, then add juice.

## Animation: root motion, in-place, blending
- **In-place plus code-driven movement:** responsive and network-friendly, but risks foot sliding. Fix it with stride warping, matched playback rates or IK.
- **Root motion:** the animation drives displacement, which gives weighty, grounded attacks and climbs. In Unreal, root motion moves the capsule through CharacterMovementComponent. For networked games the usual setting is *Root Motion from Montages Only* ([Epic: Root Motion](https://dev.epicgames.com/documentation/en-us/unreal-engine/root-motion-in-unreal-engine)). Expect less responsiveness, because the player commits to the animation.
- **Senior heuristic:** locomotion in place for control, root motion for committed actions (attacks, vaults, climbs, cinematic moves). Decide this per action, not per project.
- **Motion matching** (Ubisoft, For Honor): each frame, search the mocap database for the pose and future trajectory that best match gameplay's desired path, then blend briefly. It looks natural while staying responsive, at the cost of a big mocap set ([Simon Clavet GDC 2016](https://www.gameanim.com/2016/05/03/motion-matching-ubisofts-honor/)).
- Blend times that are too long feel mushy, and too short look poppy. Cancel windows in attack animations decide how responsive combat feels more than the animation length does.

## Checklist before saying "done"
- [ ] Input read on the physics tick; timers consumed; tested at 30/60/144 fps
- [ ] Separate accel / decel / turn / air values exposed as tunables (data, not constants)
- [ ] Coyote time and jump buffer in, with numbers justified for the audience
- [ ] Camera has a dead zone and look-ahead, with no jitter at max speed
- [ ] Each feedback layer can be toggled for A/B; screen shake has an accessibility slider
- [ ] Recorded a short capture, or asked the user to playtest, and noted what felt wrong in physical words

## Example prompts
- "Use game-feel-and-player-movement. Our Godot 4 CharacterBody2D feels floaty. Reference: Celeste. Audit the controller and propose numbered changes with starting values."
- "Add coyote time, jump buffer and apex half-gravity to this Unity controller. Expose all values in a ScriptableObject."
- "Design a 2D camera for a fast metroidvania, following Itay Keren's techniques. Explain each choice."
