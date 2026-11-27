# Playthrough map: title screen to the end of Story Mode chapter 1

**Date:** 2026-11-25 · **Status:** PROPOSED design, nothing here is approved. Design only: no code, map or asset was touched.
All names (Maren, Torvan, Ysa, Old Haddu, the hooded stranger, the camp, the shrine, the guardian) are PLACEHOLDER. Story wording needs owner approval. Canon used: hero has no memories, restoring the kingdom is the motivation, the time loop is the death explanation (first hint in mission 5), relics plus survivors loot structure (unchanged).

Sources: `Docs/Decisions.md` (2026-11-16 loot, 2026-11-22 Story Mode), `Docs/Design/2026-11-17-game-shell-ux-design.md`, `Docs/Design/2026-11-22-story-mission-1-waking-in-the-ruins.md`, `Docs/Design/2026-11-23-mission1-continuous-map.md`, plus quick greps of `Nagara/Source/Nagara`.

## 0. What the game is, in player terms

Three ways to play, one hero, one set of moves:

| Mode | Map | Purpose | State today |
|---|---|---|---|
| Story Mode | `Lvl_ForgottenForest` now; `Lvl_Mission1` PROPOSED (2026-11-23, not built) | Authored chapters, teaches the game, unlocks the camp and survivors | Greyed "COMING SOON" on the mode screen |
| Open World | `Lvl_ForestWorldV2` (procedural, closed valleys) | The roguelite runs: relics, run currency, death resets the run | Playable from the mode screen |
| Run (inside Open World) | same | One attempt: die, time turns back, new seed | Exists (auto-reload after death) |

Relationship (PROPOSED): Story Mode is the campaign and the on-ramp. Open World is the roguelite proper. Finishing chapter 1 unlocks Open World's story-aware elements (camp as the starting point, survivor services), and Open World stays available from the start for players who want it.

## 1. First-launch flow

```
Launch -> splash -> (first launch only) safety notice -> brightness + quick setup -> TITLE
TITLE: Start Game / Settings / Credits / Quit  (Continue appears once a save exists)
Start Game -> MODE SELECT: Story Mode / Open World / Back
  Story Mode  -> (first time) difficulty preset -> loading -> chapter 1 mission 1
  Open World  -> loading -> Lvl_ForestWorldV2 run
```

| Step | Exists in code? | Notes |
|---|---|---|
| Title screen (Start, Settings, Credits, Quit) | EXISTS | `NagaraTitleScreen`, Continue is hidden until saves exist |
| Mode select (Story / Open World / Back) with loading bar | EXISTS | `NagaraModeScreen`; Story is disabled placeholder |
| Settings (tabs, user settings, difficulty field) | EXISTS (screen and `NagaraGameUserSettings`); difficulty preset values PROPOSED | Remapping postponed by owner |
| Credits, confirm dialog | EXISTS | |
| Splash, safety notice, first-launch setup | MISSING | Not found in `UI/` |
| Story Mode entry wired up | MISSING | Needs the mission map to be a real playable chapter |
| Difficulty choice at first Story start | NEW (small) | Reuses the owner-approved Story/Normal/Hard presets (shell Q3-b) |

## 2. Chapter 1 flow, mission by mission

Chapter 1 = the five approved placeholder missions. The 2026-11-23 plan folds missions 1 to 3 into one continuous map; the camp is the hub.

| # | Mission | What the player does | Fail / retry | Exists? |
|---|---|---|---|---|
| 1 | Waking in the ruins | Wake at the broken gate, follow the first light, learn move/jump, learn attack/block/dodge from Torvan at the forge (dummy), fight two raiders at the bridge, push the stone onto the plate to open the gate, arrive at the camp and meet Maren | Death returns to the last checkpoint (see below); loop is NOT explained | Prompts, combat, gate and push-stone: EXISTS. Wake scene, Torvan, Maren, route map `Lvl_Mission1`: MISSING |
| 2 | The camp | Hub: talk to NPCs, receive the quest to the shrine, buy/learn nothing permanent yet | No failure state | MISSING (no NPCs, dialogue, hub) |
| 3 | The sunken shrine | Travel to the shrine, beat the elite, take the first specialist relic (relic = a specialist's tool) | Death: retry from the shrine entrance checkpoint | Elite/encounter code EXISTS; relic pickup and shrine MISSING |
| 4 | The Forest Guardian (placeholder boss) | Boss fight with the relic | Death: retry the boss from the arena door | Boss MISSING; enemy framework EXISTS |
| 5 | Back at camp | Report back, first survivor stays reunited, first loop hint (hooded stranger), chapter-end card | None | MISSING |

### Failure and retry loop (PROPOSED)
- Story deaths do NOT use the roguelite run reset. Story shows a death screen that waits for a button (shell Q2-b): Retry (from checkpoint) and Return to Title. Today death shows a "YOU FELL / Time turns back..." banner and auto-reloads the level; nothing waits for input.
- Inside the tutorial (mission 1 before the bridge) the death message stays quiet and respawns at the wake point or nearest checkpoint, with no loop language (brief of mission 1).
- Open World keeps the roguelite loss: run currency and run relics are lost, permanent things persist.

### Checkpoints
- Placeholder checkpoints, one per beat: wake point, forge, bridge, gate, shrine entrance, boss door, camp. A volume actor exists in the combat template (`CombatCheckpointVolume`) but it is template code that must not be edited; a `Nagara*` class would extend it. Story-mission checkpointing: MISSING.
- Checkpoint banking (does run currency survive a checkpoint?) is OPEN in canon. Recommended: in Story Mode nothing is lost at all; revisit for Open World.

### Quit and resume
- Pause menu must offer Save and Quit to Title. There is no SaveGame anywhere in the source (grep for SaveGame returned no files). Phase 6 (save) is not approved.
- Save data needed for chapter 1 (small): current mission and last checkpoint id, flags (tutorial done, gate open, relic taken), difficulty, settings pointer. Save automatically at each checkpoint and on quit. Resume puts the player at the last checkpoint, never mid-fight.

## 3. End of chapter 1 and what carries forward

At the end of mission 5 (PROPOSED):
- Carried permanently: story record (chapter 1 done), the first survivor reunited at the camp (stays reunited, per canon), the first relic is recorded as found, Astra upgrade level reached, difficulty preset, chosen settings.
- Not carried: run-only currency, run-only relic effects the player did not bank. (Banking rule is OPEN; see decision 4.)
- Unlocked: Open World runs start from the camp with the survivor's service available; chapter 2 greyed until built.
- Ending presentation: a chapter-complete card, then a choice: Continue to the camp / Start an Open World run / Return to title. This is a stopping point, not the end of the game.
- Do not explain the time loop, the kingdom's fall or the hero's identity; canon says gradual and OPEN.

## 4. "Is this a real game" checklist (a stranger finishes chapter 1 unaided)

Status from quick Grep reads of `Nagara/Source/Nagara`. EXISTS = code present (not necessarily play-verified for this purpose), PARTIAL = something usable but not enough, MISSING = nothing found.

| # | Item | Status | Evidence / gap |
|---|---|---|---|
| 1 | Title screen | EXISTS | `NagaraTitleScreen` |
| 2 | Mode select | EXISTS | `NagaraModeScreen`, Story disabled |
| 3 | Settings (graphics, audio, controls, gameplay, access.) | EXISTS | `NagaraSettingsScreen`, user settings |
| 4 | Credits | EXISTS | `NagaraCreditsScreen` |
| 5 | Quit confirmation | EXISTS | `NagaraConfirmDialog` |
| 6 | First-launch safety/setup screens | MISSING | no splash/setup widget |
| 7 | Pause menu in play | MISSING | no pause screen or `SetGamePaused` found in character/controller/HUD/game mode |
| 8 | Controls/moves reference in play | PARTIAL | HUD move list held with hard-coded Tab, no gamepad button |
| 9 | Tutorial prompts (move, jump, attack, block, dodge) | EXISTS | `ANagaraTutorial` with five prompts and a done prompt |
| 10 | Combat core (light/heavy/block/dodge, enemies, combat check) | EXISTS | Combat folder |
| 11 | Objective text on screen | PARTIAL | HUD `DrawObjective` and `SetObjective` on route subsystem; no markers, no mission tracker |
| 12 | World objective marker / compass / guide light | MISSING | no waypoint code found; the mission relies on a "first light" VFX not yet built |
| 13 | Checkpoints in Story | PARTIAL | only the template `CombatCheckpointVolume` and route/room logic; no Story checkpoint system |
| 14 | Death screen that waits for input | PARTIAL | banner only, auto-reload after delay (Run subsystem `EndRun`) |
| 15 | Retry from checkpoint (not whole level) | MISSING | Death reloads the level |
| 16 | Save and resume | MISSING | no SaveGame anywhere; Continue hidden |
| 17 | Mission/step progression state | PARTIAL | `NagaraRouteSubsystem` handles route goals and objective text for the old route; no mission/chapter state |
| 18 | Dialogue and NPC interaction | MISSING | no Maren/Torvan/NPC code |
| 19 | Camp hub | MISSING | no hub map or services |
| 20 | Relic pickup and effect | MISSING (design approved) | loot structure approved, not implemented |
| 21 | Boss encounter | MISSING | no boss actor beyond generic enemy |
| 22 | Puzzle (plate, gate, push stone) | EXISTS | Physics folder, route check passes per 2026-11-23 notes |
| 23 | Chapter-end screen and a clear ending | MISSING | only credits and level-complete concept in design |
| 24 | Story-mode map (continuous route) | MISSING | `Lvl_Mission1` is PROPOSED, not built; no waterfalls or caves exist |
| 25 | Loading screen between title and level | EXISTS | bar in mode screen; not between levels |
| 26 | Gamepad navigation in menus | EXISTS (CommonUI-based) | not play-verified by this review |
| 27 | Difficulty / assist options | PARTIAL | `Difficulty` setting exists; values PROPOSED and not tuned |
| 28 | Audio feedback and music | NOT CHECKED | out of this review |
| 29 | Performance at target | NOT CHECKED | see `Docs/` performance results |

Counts (29 items): EXISTS 10 (1-5, 9, 10, 22, 25, 26), PARTIAL 6 (8, 11, 13, 14, 17, 27), MISSING 11 (6, 7, 12, 15, 16, 18, 19, 20, 21, 23, 24), NOT CHECKED 2 (28, 29).

### The shortest path to "a stranger can finish chapter 1"
1. Pause menu and a death screen with Retry (reuses existing shell screens; small).
2. Story checkpoints plus save and resume (Phase 6 minimal slice; needs owner approval to enter that phase).
3. Mission state and objective markers (guide light, objective text per step).
4. Build `Lvl_Mission1` and wire Story Mode on the mode screen.
5. NPC interaction and minimal dialogue (Torvan, Maren), then shrine, relic and the guardian.
6. Chapter-end card.

## 5. Owner decisions (options and recommendation)

1. **Death in Story Mode.**
   - A. Retry from the last checkpoint with nothing lost (Recommended). Fits the "learn the game" role; the loop stays a story reveal for mission 5.
   - B. Same reset as Open World runs. Brutal for a tutorial and contradicts the loop reveal timing.
   - C. Retry with a small run-currency loss.
2. **Save scope for chapter 1 (needs the Phase 6 go-ahead).**
   - A. Autosave at checkpoints and on quit, one slot (Recommended).
   - B. Manual save only at the camp.
   - C. No save for chapter 1 (not recommended: a stranger cannot quit and resume).
3. **Order of build to make chapter 1 finishable.**
   - A. Shell gaps first (pause, death screen, checkpoints, save), then the map, then NPCs, relic, boss (Recommended: each step is testable alone).
   - B. Map and content first, systems after.
   - C. Cut chapter 1 to missions 1 to 3 plus a chapter-end card for the first release.
4. **Checkpoint banking (OPEN in canon).** A. Story keeps everything, Open World loses run-only items (Recommended). B. Bank at camp only. C. Bank at every checkpoint.
5. **Mode relationship.** A. Open World available at the start, Story recommended first (Recommended). B. Open World locked until chapter 1 is finished. C. Story only.
6. **Guide to the next objective.** A. A guide light plus a one-line objective (Recommended; matches the "first light" brief). B. Compass marker. C. Text only.
7. **Mission 1 placeholders from the 2026-11-22 and 11-23 notes (still open):** what the first light is; whether Torvan or someone else trains the hero; whether Maren calls the hero "stranger".
