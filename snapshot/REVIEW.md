# Nagara review snapshot for Claude Duet

Captured and tested on the UE 5.9 **World 1** development slice. The owner reviews and merges changes. Duet reviews the snapshot and can propose GitHub issues once it has access to the private repository.

## Start here

- [Game, controls, and core loop](OVERVIEW.md)
- [Project structure and verification commands](STRUCTURE.md)
- [Performance budget and measured results](PERFORMANCE.md)
- [Human playtest summary](PLAYTEST.md)
- [Design pillars awaiting owner approval](PILLARS.md)
- [Change digest](CHANGELOG.md)

## Screenshots

These are from the December 13 scripted UI, HUD and MapCheck runs in Unreal 5.9. The three menu shots show title, mode selection and settings. Mode selection offers Story Mode and Open World. World selection itself is outside these screenshots.

| Capture | What to inspect |
| --- | --- |
| [Title](screenshots/title.png) · [Mode selection](screenshots/mode-selection.png) · [Settings](screenshots/settings.png) | Menu hierarchy, keyboard and gamepad navigation, and settings readability. The screenshot evidence covers menu appearance. |
| [World 1 start and HUD](screenshots/world-start.png) · [Highland Valley full map](screenshots/full-map.png) | Legibility of objectives, trail and place markers, and the distinction between playable camp content and placeholder markers. |
| [City hall](screenshots/city-hall.png) · [Boss seal check](screenshots/boss-seal.png) | The boss screenshot shows the bar but the player model fills most of the frame. Verify normal camera distance after walking into the hall before treating that angle as a gameplay bug. |
| [Gear screen](screenshots/gear.png) · [Keep one item on death](screenshots/death-pick.png) | Equipment readability and the keep-one flow. |

## Gameplay recording

[World 1 gameplay clip](world1-gameplay.mp4), a scripted traversal and movement capture from the current UE 5.9 editor-development build. This is a separate capture from the December 13 screen tour.

For a hands-on recording, launch `Nagara/Nagara.uproject` with the installed UE 5.9 editor in `-game` mode or use a newly cooked package. Record 45–60 seconds with Windows Game Bar (`Win+Alt+R`) or OBS. Show title → Start Game → Open World → World 1, then movement, the full map, and one combat or gear interaction. Include the engine/build version in the caption. The December 9 package predates the playtest logger.

## Current evidence and review priorities

- The saved `Nagara.Playtest` automation run passed all 3 stuck-rule tests. The diagnostic summary included two automated sessions with one death, two quits and zero stuck reports. The death was attributed to world 2, level 2 before the loop reset. The human summary has zero logged sessions.
- The latest World 1 MapCheck passed **28/29**. Sightlines failed at **27.5%** of 592 rays extending past 100 m, against a **20%** limit, with a **600 m** maximum against **400 m**. The adjacent run also failed Layout at **5,462 ms**, while the latest passed at **4,829 ms**. Both followed a rebuild, so the recorded evidence supports a near-budget intermittent failure.
- The latest check held the 30 FPS cap, reached 10/10 nav sites, stayed within its VRAM budget, and passed all three boss stages. The manual route from the street into the boss hall and the current packaged playthrough remain open. The scripted boss check starts inside the hall.
- Check the input labels against actual bindings. The early in-game overlay shows Ctrl for dodge and Space for jump, while the Moves-screen controls transcribed in the overview list Space for dodge. Q is also listed for both block and quick items in different references. Test keyboard and gamepad before filing an input bug.
- The first review should focus on a title-to-World-1 playthrough, map and control clarity, and the temple entrance and camera. File reproducible issues with the build, input, map location and screenshot. Label decisions for the owner `needs-decision`.
