---
name: game-ui-design
description: Use when designing, building, animating or debugging game UI and HUDs - choosing diegetic vs spatial vs meta vs non-diegetic UI, controller vs mouse menus, readability, telegraphing enemy intent, UI animation timing and juice, UI performance in Unreal (UMG, Slate, CommonUI, invalidation, retainer boxes) or Unity (uGUI vs UI Toolkit, canvas splitting), and fixing focus/navigation, safe zone, aspect ratio, localisation overflow and controller glyph bugs. Accessibility settings live in game-accessibility; localisation in game-localization.
---

# Game UI design

UI is the game's voice to the player. In a roguelike it carries most of the decision-making: intents, rewards, builds, maps. Clarity beats spectacle. Case studies and sources: [UI_POSTMORTEMS.md](UI_POSTMORTEMS.md).

## 1. Pick the UI type per element, not per game

| Type | Exists in the fiction? | In 3D space? | Use for | Example |
|---|---|---|---|---|
| Diegetic | Yes | Yes | Immersion-critical state (health, ammo) in horror or sims | Dead Space suit spine, holographic inventory |
| Spatial | No | Yes | Labels and markers on world objects | Dead Space's floor "locator" line to the objective |
| Meta | Yes (as effect) | No | Damage, low health, status as screen effects | Blood or vignette at screen edge |
| Non-diegetic | No | No | Dense decisions: builds, cards, maps, menus | Slay the Spire's cards and intents |

Rules that hold across the cases:
- **Diegetic needs camera control.** Dead Space locked Isaac to a predictable screen position so UI on his suit was always readable ([Polygon, GDC 2013](https://www.polygon.com/2013/3/31/4166250/dead-space-user-interface-gdc-2013/)). Don't go diegetic if the camera is free and the info is critical.
- **Diegetic must still be real UI.** Dino Ignacio: text must be readable and fit "even when localized", colours must work for colour-blind players, "real UI needs to be real" ([Inventing Interactive interview](http://inventinginteractive.com/2013/07/10/interview-dino-ignacio-dead-space/), verified via WebFetch 17 Nov; curl got HTTP 500). Its inventory also doesn't pause the game, and Dead Space 3 had to re-tune the menu to stay readable over bright snow.
- **Hide, don't delete.** God of War (2018) ships a full HUD by default, an Immersive mode, per-element toggles, and touchpad "show briefly", modelled on Horizon Zero Dawn ([Polygon](https://www.polygon.com/2018/4/10/17219226/god-of-war-options-interface-hud/)). Without HUD it leans on audio and companion callouts (Atreus calls out enemies), so build those cues first.
- **Roguelikes and tactics games: show everything that matters for the decision.** Into the Breach's rule: "we would sacrifice cool ideas for the sake of clarity every time" ([Game Developer](https://www.gamedeveloper.com/design/-i-into-the-breach-i-dev-on-ui-design-sacrifice-cool-ideas-for-the-sake-of-clarity-every-time-)). Slay the Spire's enemy "intents" system was added because testers didn't know when to play cards, and it took heavy iteration ([Ars Technica War Stories](https://arstechnica.com/gaming/2019/05/video-slay-the-spire-is-a-friendly-game-of-death-but-it-was-hard-to-get-it-right/)).
- **Show, don't describe.** Into the Breach's animated weapon tooltips: "showing that little animation of them moving is a thousand times more effective" than text (same Game Developer article).
- **One strong colour language.** Dead Space: blue/white interactive, red locked, orange/amber ambient (Polygon, GDC 2013). Persona 5 kept to red, black and white with no sub-colours except HP/MP, and used lines, angle and contrast to steer the eye ([Siliconera, CEDEC+KYUSHU 2017](https://www.siliconera.com/atlus-reveals-design-secrets-behind-persona-5s-distinctive-ui/)).

## 2. Controller vs mouse

- Design for the controller first if you ship on console or Steam Deck, then add mouse hover and click. Retrofitting focus navigation is a common source of late bugs.
- **Grid/list focus (D-pad)** suits small menus. **Free cursor** suits dense inventories: Destiny's UI lead David Candland on D-pad travel through a big inventory: "left left left left left down down down down down"; the free cursor was about "saving you time and a lot of tedious effort" (YouTube English auto-generated captions 3:53-4:09, [talk video](https://www.youtube.com/watch?v=zp4NZ8i80QI); the second phrase is also quoted by [Polygon](https://www.polygon.com/2016/3/17/11253908/destiny-interface-bungie-jason-jones-gdc-2016/); [GDC Vault](https://www.gdcvault.com/play/1023460/Tenacious-Design-and-The-Interface)).
- A gamepad free cursor should be about "50-100% of the size of the average hit-testable object", screens need lower density, and counter-scrolling background layers make a constant-speed cursor feel snappier ([Madeleine Shopoff, ex-Bungie UI](https://www.madeleineshopoff.com/free-cursor)).
- Swap button glyphs on the last input device used, not on platform alone. In Unreal, CommonUI controller data assets map input to icons and widgets pick the right one ([CommonUI input guide](https://dev.epicgames.com/documentation/unreal-engine/commonui-input-technical-guide-for-unreal-engine?lang=en-US)).

## 3. Readability checklist

- Text readable at 1 m on a TV and on a Steam Deck screen. Text size, subtitles and colour-blind rules are in `game-accessibility`.
- Bigger isn't the only fix on small screens. Monster Train's mobile port found "'Larger' isn't always the solution" and moved card details into a tap-and-hold zoom view ([Secret 6](https://secret6.com/post/driving-monster-train-to-mobile)).
- Replace long rules text with symbols when players read from far away. Inscryption's first-person view made distant text hard to read, so long card text became sigils and enemies showed arrows instead of numbers (Daniel Mullins at GDC 2022, reported in Japanese by [4Gamer](https://www.4gamer.net/games/593/G059334/20220325056/); our translation).
- **Typography can be a character's voice** in unvoiced games: each of Pentiment's fonts tells you about a character's class and education, but "the fonts are only ever offering redundant information", with an easy-reading mode for anyone who needs it (Josh Sawyer via [PC Gamer](https://www.pcgamer.com/how-pentiments-hand-crafted-fonts-give-pen-and-ink-a-voice/)).
- Numbers players compare (damage, cost) in the same place on every card or tooltip.
- Telegraph enemy intent with icon + number + target, as Into the Breach and Slay the Spire do. Warn before anything destructive: a Balatro update made "Bosses that debuff your entire hand and throw it away warn you when they are about to do so" ([Steam news, Oct 2023](https://store.steampowered.com/news/app/2379780/view/6438516944136069908)). Combat telegraphs in real-time games: see `combat-feel-and-encounter-design`.

## 4. UI animation

Timing and easing:
- Most UI animations should be 100-500 ms; "look for the shortest time that an animation can take without being jarring. It is far more common for animations to be too long than too short" ([NN/g](https://www.nngroup.com/articles/animation-duration/)).
- Ease-out for things entering (fast start, soft landing), ease-in for leaving, ease-in-out for moving on screen. Linear only for spinners and progress.
- Anticipation (a small dip before a card flies) and follow-through (slight overshoot, settle) sell weight. Keep both under about 80 ms for menus you navigate often (our rule of thumb).
- Spec animations in milliseconds with named easing curves, not "make it snappy" (NN/g recommends timelines in ms, not frames).

Juice vs speed:
- Juice the rare moments (level up, rare drop, boss kill). Keep the frequent ones (menu moves, picking a reward for the 300th time) fast.
- In a card game the cards are the juice. When LocalThunk restarted Balatro, the first thing he built was "the rotational/scale jiggling juice effect when you mouse over playing cards or when they score" ([PC Gamer](https://www.pcgamer.com/games/localthunk-gave-up-making-balatro-for-3-months-but-resumed-because-i-was-bored-but-the-internet-was-out-so-i-couldnt-play-rocket-league/)). Hover and score feedback come before menu polish.
- No dead inputs. In Dicey Dungeons, leftover dice can be thrown at the enemy for one damage, so, in Game Developer's words, "Every action feels positive" ([Game Developer](https://www.gamedeveloper.com/design/witch-craft-how-i-dicey-dungeons-i-balances-chance-and-predictability)).
- Every animation must be **interruptible**: input during a transition should skip to the end state and act. Never lock input for a cosmetic animation.
- **Skippable** reward and shop sequences after the first viewing.
- Persona 5's menus are the reference for animated, stylish menus; Atlus built a dedicated tool and checked battle UI frame by frame with programmers (Siliconera). Budget for that if you want that style.

Accessibility (reduced motion, text size, subtitles, colour, assist modes): see `game-accessibility`. Every UI animation still needs a reduced-motion fallback.

Performance:
- **Unreal:** UMG wraps Slate; CommonUI adds input routing, activatable widget stacks and glyphs on top. Use **Invalidation Boxes** around UI that rarely changes; they cache child geometry so Slate skips repainting ([Epic: Invalidation in Slate and UMG](https://dev.epicgames.com/documentation/unreal-engine/invalidation-in-slate-and-umg-for-unreal-engine?lang=en-US)). Mark constantly animating children as volatile, or keep them outside. **Retainer Boxes** flatten children to one texture and can render on alternate frames; use them for draw-call-bound or low-end targets, after trying invalidation. Global Invalidation: `Slate.EnableGlobalInvalidation`.
- **Unity:** runtime recommendation is uGUI with UI Toolkit as the alternative ([Unity: comparison of UI systems](https://docs.unity.com/en-us/engine/6000.0/manual/uitoolkits/ui-system-compare)). In uGUI, one changed element rebuilds its whole Canvas: split static and dynamic Canvases, limit Graphic Raycasters, avoid Layout Groups where possible, pool UI objects, and don't animate UI with Animators on idle elements ([Unity UI optimization tips](https://unity.com/how-to/unity-ui-optimization-tips)).
- **Overdraw:** full-screen translucent panels stacked on each other cost fill rate on low-end GPUs and Switch-class hardware. When a full-screen menu is open, hide the HUD and game cameras behind it (Unity's tip page says the same).

## 5. Bugs that ship and how to fix them

| Bug | Fix |
|---|---|
| Focus lost (controller can't select anything after a popup closes) | Central UI stack: each screen restores the focus it had when re-activated. CommonUI's activatable widgets route input to the topmost active node (CommonUI guide). Test every screen with mouse unplugged. |
| Hover and focus disagree | One "selected" state driven by both; mouse hover moves focus. |
| Resolution / aspect ratio (UI off-screen at 21:9 or 16:10, stretched at 4:3) | Anchor to safe-zone corners, test 16:9, 16:10, 21:9, 32:9 and Steam Deck 1280x800. |
| TV safe zone / cert | Xbox title-safe is the inner 90% (1720x1000 at 1080p); avoid the outer 32 px left/right and 8 px top/bottom for persistent UI ([Xbox screen areas](https://docs.xbox.com/build/core-features/graphics/overviews/screen-areas)). Unreal: wrap UI in a Safe Zone widget ([UMG Safe Zones](https://dev.epicgames.com/documentation/en-us/unreal-engine/umg-safe-zones-in-unreal-engine)) and test with `r.DebugSafeZone.Mode 1` ([TV safe zone debugging](https://dev.epicgames.com/documentation/unreal-engine/setting-up-tv-safe-zone-debugging-in-unreal-engine?lang=en-US)). |
| Localisation overflow | See `game-localization`: plan for text expansion, auto-size and wrap, never bake text into textures, run a pseudo-locale. |
| Wrong glyphs (Xbox icons on a PlayStation pad, keyboard icons after picking up a pad) | Switch glyphs on last input event; data-driven icon tables per controller type (CommonUI controller data). |
| Input latency in menus | Act on button down for navigation, not after an animation finishes; poll input every frame even during transitions. |
| UI state spaghetti (pause menu opens over shop over dialogue) | Explicit UI state machine or stack with push/pop; gameplay input disabled while a modal is on top. |
| Debug text left in a shipping build | Lint for dev-only widgets in CI. |

## 6. "Make UI animations better" checklist

- [ ] Every animation has a purpose: feedback, orientation, or reward. Cut the rest.
- [ ] Durations in ms in a spec; most between 100 and 500 ms; frequent actions at the short end.
- [ ] Ease-out in, ease-in out; small anticipation and overshoot on big rewards only.
- [ ] Interruptible: input skips to end state. Skippable after first view.
- [ ] Tested at 30 fps: animations tied to frame count will run slow. Use time, not frames.
- [ ] Profiled: no animating widgets inside a cached Invalidation Box; no Animator ticking on idle uGUI elements.
- [ ] Controller-first pass with mouse unplugged; glyphs swap on device change.
- [ ] `game-accessibility` checklist run on every new screen.
- [ ] Pseudo-localised strings and 21:9 / Steam Deck screenshots checked before each milestone.

## Prompt starters for an AI coding agent

- "Build a UI screen stack for this Unreal project with CommonUI activatable widgets. Each screen restores focus on activation. Add a controller-only test checklist."
- "Audit our uGUI hierarchy: list Canvases that mix static and per-frame elements, Layout Groups on dynamic content, and Raycast Targets on non-interactive images."
