---
paths:
  - "Nagara/Source/Nagara/Tests/**/*.{h,cpp}"
  - "Nagara/Source/Nagara/**/*Check.{h,cpp}"
---

# NAGARA test rules

Adapted from Claude Code Game Studios `test-standards.md` (MIT) for this project.

- **Names:** one `IMPLEMENT_SIMPLE_AUTOMATION_TEST` per scenario, class `FNagara<System><Scenario>Test`, test name `Nagara.<Area>.<System>.<Scenario>`. The suite runs with `Automation RunTests Nagara`.
- **Arrange, act, assert**, with a message on every assertion that says what was expected.
- **Unit tests cover pure rules** and must not need a world, the filesystem or the network.
- **Scripted checks cover behaviour in the running game** (`ANagaraCombatCheck`, `ANagaraRouteCheck`, the run check in `ANagaraRunGenerator`). They write `NAGARA_CHECK` lines and a CSV under `Saved/Profiling/`.
- **Check the effect, not the request.** A check that only reads a flag can pass while the game is broken (the gates that were "open" but never rose). Assert on positions, health lost, actors spawned or destroyed.
- **Watch a new check fail first.** A regression test that has only ever passed is not known to test anything.
- **Randomness:** anything driven by template AI or random timing is run several times before it is called passing, and the spread is reported.
- **Performance checks state their threshold** (60 FPS average on High at 1080p; since 2026-11-16 the game is capped at 30 FPS by the owner, so checks need the cap less 2, through `NagaraWorld::PerfGoalFps`) and fail below it.
- **Never weaken a check to make it pass.** If a check is wrong, say why and fix the check in the open.
- **Report honestly:** pass counts with the failures listed, what was not run, and anything that passed only intermittently.
