# Game shell: menus, settings and the screens around play (design, AWAITING OWNER APPROVAL)

Date: 2026-11-17. Author: UX designer (Claude). Nothing here is built. Names, titles, tips and on-screen story wording are **PLACEHOLDER**; no story canon is invented here.

## Why
The owner wants the game publish-ready as soon as possible: "a fully designed UI, start menu, all the settings menus and all the basic things for the game", and asked that it look like an AAA game, using references from the internet.

## What exists today (inspected 2026-11-17)
- **No menus at all.** The game boots straight into a map. There is no SaveGame and no custom GameInstance. The loop state lives in `UNagaraRunSubsystem`, a game-instance subsystem.
- **The HUD is drawn on the canvas** (`ANagaraHUD`): vitals at bottom left, run information at top right, the objective at top left, banners, and a move list held open with **Tab**. The Tab key is hard-coded (`IsInputKeyDown(EKeys::Tab)`), so it cannot be remapped and has no gamepad button.
- **Death:** a "YOU FELL / Time turns back..." banner (PLACEHOLDER wording), then `EndRun` reloads into the next loop after 4 s. There is no player input.
- **Goal reached:** `AdvanceLevel` loads the next, harder level after 6–7 s. There is no player input.
- **Frame cap:** `ANagaraGameMode::StartPlay` sets 30 FPS on every map load (`FrameRateCap = 30`). The check goals (`NagaraPerfGoal`) read `t.MaxFPS`.
- **Input:** Enhanced Input, with `IMC_Default` plus Move, Look, MouseLook, Jump, Sprint, Zoom, LightAttack, HeavyAttack, Block, Dodge and Astra actions. Touch widgets from the template are kept for the mobile port.
- **The scripted checks** (`-NagaraMapCheck`, `-NagaraRunCheck` and the others) open their map by name and rely on the automatic reloads after death and after the goal.

---

## 0. The AAA look: what we borrow, and from whom

The references were looked up online on 2026-11-17 (sources at the end). Visual details such as exact colours, ornament art and fonts belong to the art director; this section sets the **layout and behaviour** that make menus feel AAA.

| Trait | Reference | What NAGARA does |
|---|---|---|
| **A living title screen**, not a flat picture | Common AAA convention (not taken from the cited sources) | The title sits over a slow camera drift through a misty, generated forest pocket: teal fog, light shafts, an obsidian-and-gold arch and the hero standing still. The menu is a short column at the left. The world is the art. |
| **Restraint.** Few words, lots of space, one accent colour | Ghost of Tsushima, Elden Ring | Obsidian panels at 70–85% opacity. Gold is used only for borders, the focused item and headings; body text is parchment. Emerald appears only on Astra items, never on menu chrome. At most 6 items per menu column. |
| **A description pane in settings** | Common AAA PC convention (not taken from the cited sources) | The right third of the settings screen explains the focused option in plain words, says what it costs ("Large effect on frame rate"), and says whether it needs a restart. Where it helps (fog, shadows, colour filter), it shows a small preview image. |
| **Changed options are marked** | God of War Ragnarök marks preset-changed options in blue | A small gold diamond beside any option that differs from its default. "Reset tab" puts them back. |
| **Accessibility presets and a large accessibility tab** | God of War Ragnarök (60–70+ options, with Vision, Hearing, Motion and Motor presets) | First release ships a solid core tab (§2.5). Presets come in a later pass. |
| **Settings reachable before play** | Xbox Accessibility Guideline 112 | First launch shows the safety notice, then brightness and a short "quick setup", before the title menu. Settings are on the title menu and in pause. |
| **A real pause** | Sekiro: single-player games pause, unlike Elden Ring | Pause stops the world. Nothing can hit you while a menu is open. |
| **A run summary that tells you at a glance why the run ended** | Risk of Rain 2, Hades, Rogue Legacy (roguelite end-of-run screens) | The death screen leads with the cause ("Felled by Forest Raider", PLACEHOLDER), then shows how far you got and what you gathered. |
| **An in-menu "how to play"** | Black Myth: Wukong's "Know-How" | Pause has a "Moves and Controls" page. It reuses today's Tab move list. |
| **Fast in, fast out** | One Wukong review: "over 17 seconds to load in from the main menu" | One button from the title into play. The loading screen shows real progress and a tip, and never sits on a frozen frame. |
| **Menu sound** | Ghost of Tsushima: menu audio matches the world | Soft focus ticks, a deeper confirm, a muffled "back". Gameplay audio is low-passed while paused. The sounds themselves are PLACEHOLDER until audio direction exists. |
| **A button-prompt bar** | Universal in AAA | Bottom right on every menu screen. It shows the current device's glyphs: "(A) Select  (B) Back  (Y) Reset". |

Readability rule from the dark-forest design: the darker grading is a known risk. Menus never sit directly on bright fog. Every panel has its obsidian backing, and the title backdrop is vignetted behind the menu column.

---

## 1. Screens and flow

### 1.1 Screen list
| # | Screen | Purpose | Needs Phase 6 (save)? |
|---|---|---|---|
| S0 | Boot splash | Engine and studio logos, skippable after first view | No |
| S1 | Safety notice | Photosensitivity warning. First launch only, then once per version | No |
| S2 | First-launch setup | Brightness calibration, then quick setup (subtitles, text size, camera invert) | No |
| S3 | Title / main menu | Continue, New Run, Settings, Credits, Quit | Continue only |
| S4 | Settings | Tabs: Graphics, Audio, Controls, Gameplay, Accessibility | No. Stored in `GameUserSettings.ini` |
| S5 | Loading | Shown between title and level, and between levels | No |
| S6 | Pause | In-run menu | No |
| S7 | Moves and Controls | The move list, using the live bindings and glyphs | No |
| S8 | Run over (death) | Run summary, then next loop or title | No (a "best run" record would need Phase 6) |
| S9 | Level complete | Short summary card that leads into S5 | No |
| S10 | Credits | Scrolling credits and asset licences | No |
| S11 | Confirm dialog | Shared yes/no box: quit, abandon run, reset settings, keep display mode | No |
| S12 | Controller disconnected | Pauses play and asks to reconnect | No |

### 1.2 Flow (text diagram)
```
[Launch]
   |
   v
 S0 Splash ──(any key skips, after first view)──┐
   |                                            |
   v                                            |
 first launch? ──yes──> S1 Safety ─> S2 Brightness ─> S2 Quick setup ─┐
   | no                                                                |
   v                                                                   v
 S3 TITLE  <───────────────────────────────────────────────────────────┘
   ├─ Continue ......... (hidden until Phase 6 saves exist) ─> S5 ─> play
   ├─ New Run .......... S5 Loading ─> PLAY (Lvl_ForestWorld, new seed)
   ├─ Settings ......... S4 ─(Back)─> S3
   ├─ Credits .......... S10 ─(Back / end)─> S3
   └─ Quit ............. S11 "Leave the forest?" ─yes─> exit   (PC only)

 PLAY
   ├─ Esc / Start ─────> S6 PAUSE (world stopped)
   │                       ├─ Resume ─────────────> PLAY
   │                       ├─ Moves and Controls ─> S7 ─(Back)─> S6
   │                       ├─ Settings ───────────> S4 ─(Back)─> S6
   │                       ├─ Abandon Run ────────> S11 ─yes─> S8 (counts as a death, PROPOSED)
   │                       ├─ Return to Title ────> S11 ─yes─> S5 ─> S3
   │                       └─ Quit to Desktop ────> S11 ─yes─> exit (PC only)
   ├─ hero dies ───────> death moment (about 2 s) ─> S8 RUN OVER
   │                       ├─ Next Loop (default) ─> S5 ─> PLAY (new seed)
   │                       └─ Return to Title ─────> S5 ─> S3
   ├─ goal reached ────> S9 LEVEL COMPLETE card (auto, skippable) ─> S5 ─> PLAY (next level)
   ├─ window loses focus ──> S6 PAUSE
   └─ gamepad disconnects ─> S12 ─(reconnect / Continue with keyboard)─> S6
```

### 1.3 Behaviour of each screen

**S0 Boot splash.** Shows the Unreal Engine logo and the studio name. The studio name is not known yet; it is a detail to ask the owner, and the logo is PLACEHOLDER. Each card lasts about 2 s. The first time the game runs the splash cannot be skipped; after that any key skips it. The title map loads behind it.

**S1 Safety notice.** Standard photosensitive seizure wording (not story text). Continue becomes active after 3 s. It is shown on first launch and again whenever the notice text changes.

**S2 First-launch setup.** It has two pages and the player can skip either.
1. **Brightness:** the classic three-symbol test. One mark should be barely visible, one clearly visible and one invisible, set against the dark-forest grading. The slider here is the same Brightness setting as in Graphics.
2. **Quick setup:** subtitles on or off, text size, invert camera Y, and "Controller detected: Xbox / PlayStation / Generic" (shown only if a pad is connected). A line at the bottom reads "All of this can be changed later in Settings."

A flag `bFirstLaunchDone` is saved in the settings file, so this flow does not depend on Phase 6.

**S3 Title / main menu.**
- The game title is **PLACEHOLDER**, because the final title is still open (brief §17 #1). The working name is shown in gold above the column.
- **Continue:** hidden until Phase 6 adds saves. Once saves exist, it appears above New Run and takes the starting focus. Hiding is better than greying it out: AAA titles only show Continue when there is something to continue, and gamepad focus always lands on a button that works.
- **New Run:** before Phase 6, this loads `Lvl_ForestWorld` with a new seed, the same as launching the game today. After Phase 7 it will lead to the refuge or Sanctuary instead (PLACEHOLDER).
- **Settings, Credits:** open S4 and S10.
- **Quit:** opens the confirm dialog. It is hidden on mobile.
- Small text in the bottom-left corner shows the version (for example "0.3.0 (build 1234)"). In development builds it also shows the seed of the last run, to help with bug reports.
- **Needs approval:** the title needs a new front-end map, `Lvl_Title`, with a generated pocket for the backdrop. Making it the game's default map is a project-wide settings change (open question 4). The scripted checks name their maps on the command line, so they are not affected.

**S5 Loading.**
- Full screen. It shows the level's biome name (these are design names, PLACEHOLDER), "Loop N · Level N", a rotating gameplay tip, and a slowly turning gold diamond that keeps moving while the level loads. It runs as a Slate loading screen through the engine's MoviePlayer module, which is not a plugin.
- Because the open level **builds itself in C++ after the map opens**, the loading screen stays up until the map generator reports it is ready (terrain, camps, streaming and navmesh), and only then fades into play. **Dependency:** the generator must expose a "ready" getter or event that the UI can watch. The UI reads that state; it does not control generation.
- Tips are PLACEHOLDER gameplay hints only, never lore.

**S6 Pause.**
- Pauses the game (`SetGamePaused`). The world is dimmed and blurred behind the menu, gameplay sound is low-passed and music keeps playing quietly.
- The run panel at the right shows Loop, Level, seed and the power-ups gathered so far, all read through `UNagaraRunSubsystem` getters.
- Pause is **blocked while a run is ending** (`IsEnding()`), so the reload timer can never strand the player in a paused world.
- If the window loses focus during play, the game pauses itself.

**S7 Moves and Controls.**
- The move list from today's Tab panel, moved into a menu page. It shows the **current bindings and glyphs**, read from the input settings rather than a fixed list.
- In play, the quick move list becomes a mappable input action, "Show Moves" (Tab on keyboard, View/Select/Touchpad on gamepad), replacing the hard-coded Tab key.

**S8 Run over (death).** This replaces today's banner-then-reload.
1. **Death moment (about 2 s):** time slows, the colour drains, and the placeholder line "YOU FELL" appears.
2. **Summary panel:**
   - the cause of death;
   - Loop N, and the furthest level reached;
   - the time spent in the run;
   - the power-ups gathered (`GetBuffs`);
   - total deaths;
   - the seed, in small text, with "Copy seed" on PC.
   - Empty, labelled slots are reserved for **relics** and the run's shrine currency, shown when Phase 6 exists. Until then they are not shown.
   - **Dependency:** the cause of death needs a getter that records the last source of damage. Time and kills need new counters. Ship without them if they are not ready: the summary shows only what exists.
3. **Buttons:** Next Loop (starting focus) and Return to Title.

Whether it moves on automatically or waits for a button is open question 2.

**Hard rule:** when any `-Nagara*Check` flag is present, S8 and S9 **move on automatically** after the delay already used today (`EndRun` 4 s, `AdvanceLevel` 2 s in checks), so the map and run checks never stall waiting for a button.

**Victory variant:** `Lvl_ForestRun` also ends a run in victory (`EndRun` with victory, 8 s). It uses the same panel with a different header (PLACEHOLDER wording).

**Slow motion and checks:** `EndRun` waits on a world timer, and slowed world time stretches that wait. In check mode, skip the slow-motion, or run the reload timer in real time.

**S9 Level complete.** A short card: "Goal reached" (PLACEHOLDER), the level number, and what you carry on (health and power-ups). It moves on automatically as it does today (6–7 s), and the player can press Confirm to skip ahead. It then leads into S5.

**S10 Credits.**
- Scrolls on its own. Up and Down on a stick or the keyboard scroll it, and Back leaves.
- Sections:
  1. The game's maker. The studio name is still to be asked.
  2. **Made with Unreal Engine.** Before release, check the wording the Epic EULA requires and the logo rules.
  3. **Third-party assets,** generated from `Docs/Assets/*.md` so nothing is missed:
     - Poly Haven textures and models, **CC0** (credit is not required; we give it as a courtesy and list each set);
     - Quaternius Ultimate Animated Animals, **CC0** (only if they ship);
     - Fab/Quixel Megascans under the **Fab Standard License**, listed only for items that actually ship (none are downloaded yet).
  4. **Fonts:** check the licence of the HUD font, and of any new menu font, before release.
  5. Tools and engine-template credits if required.
- **Rule:** an asset must be in the credits file before it can ship.

**S11 Confirm dialog.**
- Centred obsidian box. The focus starts on the **safe** choice (No or Cancel).
- Wording is plain and says what is lost. "Return to title? This run will end." (Until Phase 6 nothing is kept, so say so.)

**S12 Controller disconnected.** Pauses the game and says "Controller disconnected. Reconnect it, or press any key to continue with keyboard."

---

## 2. Settings, tab by tab

### Rules for every tab
- **Where it's stored:** everything is saved in a `UGameUserSettings` subclass (proposed name `UNagaraGameUserSettings`). The engine's own fields are used where they exist, and Nagara fields are added as config properties. That subclass works **before Phase 6**, but using it means changing `GameUserSettingsClassName` in `DefaultEngine.ini`, which is a project setting (open question 4).
- **Two ways to apply:**
  - **Live:** sliders and toggles in Audio, Controls, Gameplay and Accessibility take effect as you move them. They are saved when you leave the tab or the settings screen.
  - **Staged:** Graphics changes wait for **Apply** (gamepad X / Square, keyboard F). Leaving with unapplied changes asks "Apply changes?" with the choices Apply, Discard and Cancel.
  - **Display-mode safety:** after resolution or window-mode changes, a 15 s "Keep these settings?" countdown reverts them if there is no answer.
- **Reset tab:** hold Y / Triangle or press R, then confirm.
- **Gold diamond:** marks any option that differs from its default.
- **Description pane:** says what the option does, what it costs, and whether it needs a restart.
- **Ranges are design proposals.** The UI builder checks each one against the engine before wiring it.
- **Mobile:** "PC only" means the row is hidden on Android and iOS. Mobile quality later comes from device profiles plus a short preset list.

### 2.1 Graphics
| Option | Default | Range / choices | Apply | Platform | Notes |
|---|---|---|---|---|---|
| Quality preset | Detected at first launch (engine benchmark), else High | Low, Medium, High, Epic, Custom | Staged | All | Sets every group below. Changing any group shows "Custom". |
| Display mode | Fullscreen | Fullscreen, Windowed fullscreen, Windowed | Staged + 15 s revert | PC | |
| Resolution | Desktop resolution | Monitor's supported list | Staged + 15 s revert | PC | Greyed out in windowed fullscreen |
| Frame rate limit | **30** (owner decision 2026-11-16) | **Owner decision:** 30 only, or 30 / 60 / 120 / Uncapped | Staged | PC | See the note below |
| VSync | Off | On, Off | Staged | PC | |
| Upscaling | TSR | TSR, Off (native) | Staged | All | DLSS and FSR are plugins that must be downloaded, so they are later polish and need owner approval |
| Render resolution | 100% (Low preset 67%, Medium 77%) | 50–100% in steps of 1 | Staged | All | Applies when Upscaling is on |
| Global illumination | Matches preset | Low, Medium, High, Epic | Staged | All | Lumen quality through the engine's GI group. "Low" uses the non-Lumen fallback. The description warns: "The forest's light shafts and darkness depend on this." |
| Shadows | Matches preset | Low–Epic | Staged | All | |
| Fog and light shafts | Matches preset | Low, Medium, High | Staged | All | **Its own row:** volumetric fog is the most expensive part of the dark-forest look. Low = height fog only. |
| View distance | Matches preset | Low–Epic | Staged | All | |
| Foliage | Matches preset | Low–Epic | Staged | All | Dense pocket bands; large effect on frame rate |
| Textures | Matches preset | Low–Epic | Staged | All | The description shows the video memory estimate. The dev laptop's card has 4 GB. |
| Effects | Matches preset | Low–Epic | Staged | All | Niagara counts scale with this |
| Post-processing | Matches preset | Low–Epic | Staged | All | |
| Anti-aliasing quality | Matches preset | Low–Epic | Staged | All | |
| Field of view | 90° (current camera to be measured; keep today's look) | 70–110° | Live | PC (mobile fixed) | Third-person camera field of view |
| Motion blur | Off | Off, Low, High | Live | All | Off by default: it smears at 30 FPS |
| Brightness | 50 (neutral) | 0–100 | Live | All | Display gamma. The same control as first-launch calibration. |
| HDR | Off | Later | | PC | Not in the first release |

**Frame-cap note (owner decision needed, open question 1):**
- Today the GameMode sets 30 FPS on every map load, so it would override any player setting. If the player is given a choice, the **settings class becomes the owner of the cap**, the GameMode stops setting it, and the default stays 30.
- `NagaraPerfGoal` lowers check goals to `t.MaxFPS`. Scripted checks should therefore force the 30 cap themselves (for example with a `-NagaraFPS=30` style switch), so a player's saved 60 does not change check results.
- `Decisions.md` (line 8) still says "presets must reach 60 FPS on a mid-range PC". The newer 2026-11-16 decision (30 stays) replaces it, so that line needs updating; this is housekeeping, not an open question.

### 2.2 Audio
**Dependency:** the project needs a sound-class tree (Master, then Music, Effects, Ambience, Voice and Interface) and one sound mix. Every sound asset must be assigned a class. This is part of the audio work, not the UI.

| Option | Default | Range | Apply | Platform |
|---|---|---|---|---|
| Master volume | 80 | 0–100 | Live | All |
| Music | 70 | 0–100 | Live | All |
| Sound effects | 80 | 0–100 | Live | All |
| Ambience (forest, water, wind) | 80 | 0–100 | Live | All |
| Voice | 90 | 0–100 | Live | All (shown when voiced lines exist) |
| Interface sounds | 70 | 0–100 | Live | All |
| Mute when the game is in the background | On | On, Off | Live | PC (mobile always mutes) |
| Dynamic range (later polish) | Wide | Wide (home speakers), Narrow (headphones or quiet room) | Live | All |

### 2.3 Controls
Remapping uses **Enhanced Input user settings**, the engine's per-player key profiles. The project's engine reference only covers the older `FPlayerMappableKeySlot` call (`Docs/EngineReference/unreal/modules/input.md`, line 260). The builder must confirm the 5.8 API before planning it. It needs:
1. the Enhanced Input "user settings" project option turned on (a project setting, open question 4);
2. each input action marked player-mappable, with a display name and category;
3. a check for conflicting keys.

| Option | Default | Range | Apply | Platform |
|---|---|---|---|---|
| Mouse sensitivity | 1.00 | 0.10–3.00 | Live | PC |
| Invert mouse Y | Off | On, Off | Live | PC |
| Gamepad look speed (horizontal) | 1.00 | 0.10–3.00 | Live | All pads |
| Gamepad look speed (vertical) | 1.00 | 0.10–3.00 | Live | All pads |
| Invert gamepad Y | Off | On, Off | Live | All pads |
| Stick dead zone | 15% | 5–40% | Live | All pads |
| Vibration | On, 100% | Off, or 0–100% | Live | Pads (mobile later) |
| Camera distance | Current spring-arm length | 75–125% | Live | All |
| Camera re-centre behind hero when moving | On | On, Off | Live | All |
| Lock-on camera | Later (no lock-on exists yet) | | | |
| **Keyboard and mouse bindings** | Current `IMC_Default` | Rebind any action. Two slots per action. | Live, saved on exit | PC |
| **Gamepad bindings** | Current `IMC_Default` | Rebind any action | Live, saved on exit | All pads |
| Button prompts | Automatic | Automatic, Xbox, PlayStation, Keyboard | Live | PC |

**Rebinding rules:**
- Press Confirm on a row, then "Press a key (Esc cancels)". The prompt times out after 5 s.
- If the key is taken: "Already used by Dodge. Swap? Yes/No".
- **Reserved, cannot be rebound:** Esc and gamepad Start/Menu (pause and back). The left stick and mouse move are also not rebindable in the first release.
- "Reset bindings" sits per device column.
- Prompts in the HUD and the move list must read the live binding (UI rule: no keyboard-only prompts).

### 2.4 Gameplay
| Option | Default | Range | Apply | Platform |
|---|---|---|---|---|
| Difficulty | **Owner decision (open question 3)** | | | |
| Camera shake | 100% | 0–100% | Live | All |
| HUD opacity | 100% | 25–100% | Live | All |
| HUD scale | 100% | 75–125% | Live | All |
| Show minimap and world map panel | On | On, Off | Live | All |
| Show objective | On | On, Off | Live | All |
| Combat feedback text ("PERFECT BLOCK!") | On | On, Off | Live | All |
| Damage numbers | On | On, Off | Live | All |
| Move name under the hero | On | On, Off | Live | All |
| Control hints | Automatic (first loop only) | Always, Automatic, Never | Live | All |
| Language | English | English only in the first release; the row exists so localisation slots in later | Restart | All |

The HUD toggles hide panels. They never change game state (UI rule).

### 2.5 Accessibility
| Option | Default | Range | Apply | Platform |
|---|---|---|---|---|
| Subtitles | On | On, Off | Live | All. Takes effect when dialogue exists; banners and tips are already text |
| Subtitle size | Medium | Small, Medium, Large, Extra large | Live | All |
| Subtitle background | 60% | 0–100% | Live | All |
| Speaker names | On | On, Off | Live | All |
| Menu and HUD text size | 100% | 100%, 125%, 150% | Live | All. The minimum body text is still 11 units at 100% |
| Colour-blind filter | Off | Off, Protanopia, Deuteranopia, Tritanopia, plus strength 0–100% | Live | All. Uses the engine's colour vision deficiency filter. **The pair to protect is emerald (player/Astra) against red (enemy telegraphs)**, so the preview image shows exactly that pair. |
| Reduce flashing | Off | On, Off | Live | All. Softens hurt flashes, Astra bursts and bloom spikes |
| Reduce motion | Off | On, Off | Live | All. A shortcut: camera shake 0, motion blur off, gentler camera |
| Damage edge glow strength | 100% | 0–150% | Live | All. The screen-edge warning that goes with the health bar |
| Sprint | Hold | Hold, Toggle | Live | All |
| Block | Hold | Hold, Toggle | Live | All |
| Menu hold-to-confirm time | Normal | Short, Normal, Off | Live | All |
| High-contrast enemy outline | Later | | | |
| Assists (slower enemies, less damage taken) | Depends on open question 3 | | | |

---

## 3. Text wireframes

Each wireframe is 1920×1080 in 1080p units, scaled by `S` like the HUD.

### 3.1 Title / main menu
```
+--------------------------------------------------------------------------------------+
|                                                                                      |
|   N A G A R A                (PLACEHOLDER title, gold, letter-spaced)                |
|   THE FORGOTTEN YUGA         (parchment, small)                                      |
|   ────◆────                                                                          |
|                                         live backdrop: misty pocket, light shafts,   |
|  ▌◆ NEW RUN            <- focused:      obsidian-and-gold arch, hero standing        |
|     SETTINGS              gold bar at left, still; vignette behind the column       |
|     CREDITS               gold text,                                                 |
|     QUIT                  soft glow                                                  |
|                                                                                      |
|  (CONTINUE appears above NEW RUN once saves exist)                                   |
|                                                                                      |
|  v0.3.0 build 1234                               (A) Select    (B) Quit             |
+--------------------------------------------------------------------------------------+
```

### 3.2 Settings (Graphics tab)
```
+--------------------------------------------------------------------------------------+
| SETTINGS                                                                             |
|  (LB)  GRAPHICS | Audio | Controls | Gameplay | Accessibility  (RB)                  |
|  ═══════════                                                                         |
| +-----------------------------------------------+  +-------------------------------+ |
| | Quality preset          <   High   >          |  | FOG AND LIGHT SHAFTS          | |
| | Display mode            <  Fullscreen  >      |  | [ preview image: low / high ] | |
| | Resolution              <  1920 x 1080  >     |  |                               | |
| | Frame rate limit        <   30   >            |  | The misty light that falls    | |
| | VSync                   [ Off ]               |  | through the trees. Low keeps  | |
| | Upscaling               <  TSR  >             |  | plain fog only.               | |
| | Render resolution       ======|---- 77%       |  |                               | |
| |▌Fog and light shafts  ◆ <   Medium   >        |  | Effect on frame rate: LARGE   | |
| | Shadows                 <   High   >          |  | Restart needed: No            | |
| | Foliage                 <   High   >          |  |                               | |
| |                         (scrolls) v           |  | ◆ = changed from default      | |
| +-----------------------------------------------+  +-------------------------------+ |
|                     (X) Apply   (Y hold) Reset tab   (A) Change   (B) Back          |
+--------------------------------------------------------------------------------------+
```
Rows are 56 units tall with the label on the left and the value on the right. Each row is one focus stop. Left and Right change the value, and Confirm opens a list for long choices such as Resolution.

### 3.3 Pause
```
+--------------------------------------------------------------------------------------+
|  (game frozen behind, dimmed and blurred)                                            |
|                                                                                      |
|   PAUSED                                          +----------------------------+     |
|   ────◆────                                       | THIS RUN                   |     |
|  ▌◆ RESUME                                        | Loop 3 · Level 2           |     |
|     MOVES AND CONTROLS                            | Deepwood (PLACEHOLDER)     |     |
|     SETTINGS                                      | Might x2   Ward             |     |
|     ABANDON RUN                                   | Seed 48213                 |     |
|     RETURN TO TITLE                               +----------------------------+     |
|     QUIT TO DESKTOP                                                                  |
|                                                                                      |
|                                                  (A) Select    (B) Resume           |
+--------------------------------------------------------------------------------------+
```

### 3.4 Run over (death)
```
+--------------------------------------------------------------------------------------+
|                                                                                      |
|                         Y O U   F E L L          (PLACEHOLDER, gold)                 |
|                        Felled by Forest Raider   (PLACEHOLDER; needs cause getter)   |
|                               ────◆────                                              |
|          +--------------------------------------------------------------+            |
|          |  LOOP 3            FURTHEST LEVEL 2          TIME 14:32       |            |
|          |                                                              |            |
|          |  GATHERED THIS RUN                                           |            |
|          |   ◆ Might x2     ◆ Ward     ◆ Swift                          |            |
|          |  [ relics: shown from Phase 6 ]                              |            |
|          |                                                              |            |
|          |  Total deaths 7                         Seed 48213 [Copy]    |            |
|          +--------------------------------------------------------------+            |
|                                                                                      |
|                  ▌◆ NEXT LOOP            RETURN TO TITLE                             |
|                                                  (A) Select                          |
+--------------------------------------------------------------------------------------+
```

---

## 4. Input and navigation rules

1. **One focus at a time.** Every screen names its starting focus. When you come back to a screen, the focus returns to the item you left from. The mouse hovering over an item moves the focus to it, so there is never a gold highlight in one place and a hover in another. Clicking empty space does not lose the focus; the next key or stick press restores it.
2. **Device switching.** The last device used decides the prompt glyphs and whether the cursor shows. Touching the gamepad hides the cursor; moving the mouse shows it. This changes the same frame, with no flicker.
3. **Keys and buttons:**

| Action | Keyboard | Mouse | Gamepad |
|---|---|---|---|
| Move focus | Arrows / WASD | Hover | D-pad / left stick |
| Confirm | Enter / Space | Left click | A / Cross |
| Back / cancel | Esc / Backspace | Right click / Back button in the corner | B / Circle |
| Previous / next tab | Q / E | Click a tab | LB / RB |
| Change value | Left / Right (hold to speed up) | Click arrows, drag slider | D-pad Left/Right |
| Apply (Graphics) | F | Apply button | X / Square |
| Reset tab (hold 1 s) | R | Reset button | Y / Triangle |
| Pause in play | Esc | | Start / Menu |
| Show moves in play | Tab (mappable) | | View / Select (mappable) |

4. **Esc and Back, one level at a time:**
   - In play, Esc opens Pause; in Pause it resumes.
   - In a submenu it goes back one level.
   - In a dialog it chooses Cancel.
   - On the title root it opens the Quit confirm (PC). On mobile, the Android back button does the same.
   - While a key is being rebound, Esc cancels the rebind and is never bound.
5. **Sliders** step by 5 (by 1 with Shift or a light stick press). Holding a direction speeds up after 0.4 s.
6. **Lists wrap** top to bottom within a column, but never jump between columns unexpectedly. Tabs wrap at the ends.
7. **Input mode:** menus use UI-only input with the game paused. Pause and the title switch the player controller's input mode and cursor. Closing the last menu returns to game-only input. The game's mapping context is removed while a menu is open, so a menu press never swings the sword.
8. **Touch, for the later mobile port.** Rows are at least 56 units tall (88 on mobile), buttons at least 88×88 on mobile, and nothing needs hover. Tabs become a scrollable strip. Settings rows marked "PC only" are hidden.
9. **Text:** all UMG text goes through `NSLOCTEXT`/`FText` (UI rule). Body text is at least 11 units, menu items 18–22 and headings 28–40.

---

## 5. Minimum viable shell, and the build order

### For the first release
- The title with a live backdrop, and a static fallback image if the backdrop costs too much.
- Splash, safety notice, first-launch brightness and quick setup.
- Settings: all five tabs as specified, with remapping.
- Pause, with Moves and Controls.
- Run-over and level-complete screens, with the check auto-advance.
- Loading screen tied to the generator's "ready" state.
- Credits generated from `Docs/Assets`.
- Confirm dialogs, controller-disconnect handling, and auto-pause on lost focus.
- Gamepad glyphs for Xbox and PlayStation. Show Moves becomes a mappable action.
- Menu sounds (PLACEHOLDER sounds are fine).

### Later polish
- Continue and save slots (Phase 6).
- Relic and currency rows on the death screen (Phase 6).
- Refuge or Sanctuary entry after New Run (Phase 7).
- DLSS and FSR (plugins and downloads; owner approval).
- HDR.
- Accessibility presets in the God of War style.
- High-contrast outlines.
- Dynamic range.
- Run statistics and a history page.
- Photo mode.
- Localisation.
- Animated menu transitions beyond simple fades.
- Mobile layouts and touch settings (port phase).

### Suggested build order
Each step is built, unit tested, checked with screenshots, and the existing checks are re-run so they still pass. Every skipped item goes into `Docs/OpenChecks.md`.

1. **Foundations.**
   - `UNagaraGameUserSettings`, with pure, unit-tested functions for defaults and ranges.
   - The settings-class switch in `DefaultEngine.ini` (approval).
   - A UI manager, for example a local-player subsystem that keeps a screen stack and handles focus and input mode.
   - A widget kit: button, selector, slider, toggle, tab bar, prompt bar, dialog, description pane.
   - Styling from the art director.
   - If the owner picks CommonUI (question 5a), the widget kit and the screen stack are built on CommonUI's activatable widgets and stack instead of a hand-made stack.
2. **Pause and Moves and Controls.** These work on today's maps. The world must really stop, and pause is blocked while a run is ending.
3. **Settings: Graphics** (including the frame-cap ownership change), **Gameplay, Accessibility, then Controls** (sensitivity and invert first, then remapping once the Enhanced Input setting is approved).
4. **Audio tab**, after the sound-class tree exists.
5. **Run-over and level-complete screens**, with the check auto-advance. Re-run `-NagaraMapCheck` and `-NagaraRunCheck` several times.
6. **Loading screen** and the generator's "ready" signal.
7. **Front-end map, title, credits, splash, safety notice and first-launch flow** (default-map approval).
8. **Glyphs, controller disconnect, menu sounds, then a polish pass** with screenshots of every screen at 1080p and 1440p and with 150% text.

**Screenshots:** the existing `-NagaraShot` should gain a mode that opens each menu screen in turn and captures it, so every screen can be checked by looking (UI rule).

---

## 6. Owner's answers (2026-11-17)

- **Q1 → (b):** default 30 FPS; players may choose 30, 60, 120 or Uncapped. Checks keep forcing 30.
- **Q2 → (b):** the death screen waits for a button (Next Loop / Return to Title). Checks still auto-advance.
- **Q3 → (b):** difficulty presets (Story / Normal / Hard). This replaces the "Owner decision" row in 2.4; the preset values are PROPOSED and tuned in playtest.
- **Q4 → (b):** approved: the title map as the game's default map, and the custom settings class in `DefaultEngine.ini`. **Remapping is postponed:** the Controls tab ships with sensitivity, invert and camera options only, and the move-list key becomes a fixed Enhanced Input action with a gamepad button.
- **Q5 → (a):** approved: enable the built-in CommonUI plugin before any screen is built.

The original questions are kept below for the record.

## 6a. Open questions as asked

1. **Frame rate: you set 30 FPS on 2026-11-16. May players raise it themselves?**
   - (a) No: fixed at 30, with no option.
   - (b) **Yes: default 30, and players may choose 30, 60, 120 or Uncapped (recommended).** PC players expect a frame-rate option, and players with stronger machines lose nothing. Checks keep forcing 30.
   - (c) Default 60.
2. **Death screen.**
   - (a) Automatic, as today.
   - (b) **Summary that waits for a button, with Next Loop and Return to Title (recommended).** Players need a moment to read why they died, and they get a way out to the title. Checks still auto-advance.
   - (c) Automatic with a skip.
3. **Difficulty.**
   - (a) None; one tuned difficulty.
   - (b) Presets such as Story, Normal and Hard.
   - (c) **One difficulty, plus assist sliders in Accessibility (less damage taken, slower enemies) (recommended).** This keeps one balance target while still letting more players finish.
4. **Approve three project-setting changes the shell needs.** These are: a new title map set as the game's default map, the custom settings class in `DefaultEngine.ini`, and the Enhanced Input user-settings switch for remapping.
   - (a) **Approve all three (recommended).**
   - (b) All except remapping, which is postponed.
   - (c) None for now; build only pause and settings inside today's maps.
5. **CommonUI now, or plain UMG?**
   - (a) **Enable the built-in CommonUI plugin before any screen is built (recommended).** Gamepad focus, Back handling, prompt glyphs and input-mode switching come built in. The engine reference flags a 5.8 change linking CommonUI and Enhanced Input but does not detail it; the builder verifies it. The cost: it is a plugin change, there is a learning curve, and widgets must use its base classes. Adding it later would mean rebuilding every screen.
   - (b) Plain UMG, as Claude had chosen. There is no new plugin, but every screen needs hand-written focus, Back and glyph handling, which is the most common source of gamepad bugs.

**Details to ask during the build** (not decisions): the studio or maker name for the splash and credits, and whether the working title "NAGARA: The Forgotten Yuga" may appear on the title screen until the final title is chosen.

---

## Sources (looked up 2026-11-17)
- [God of War Ragnarök accessibility options (PlayStation)](https://www.playstation.com/en-us/games/god-of-war-ragnarok/accessibility/) · [PlayStation Blog: accessibility features revealed](https://blog.playstation.com/2022/05/19/god-of-war-ragnarok-accessibility-features-revealed/) · [Game Informer: 70+ features](https://www.gameinformer.com/2022/11/04/santa-monica-studio-reveals-more-than-70-accessibility-features-in-god-of-war-ragnarok) · [Gamepressure: accessibility settings](https://www.gamepressure.com/god-of-war-ragnarok/accessibility-settings/ze100d9)
- [Game Developer: Ghost of Tsushima design analysis](https://gamedeveloper.com/blogs/ghost-of-tsushima-design-analysis) · [KitGuru: Ghost of Tsushima sounds and sensations](https://www.kitguru.net/desktop-pc/mustafa-mahmoud/kitguru-games-why-got-hits-different-sounds-sensations-and-subtleties/)
- [GamingTrend: Black Myth: Wukong review (Know-How menu, load time)](https://gamingtrend.com/feature/reviews/black-myth-wukong-review-monkeys-eating-good) · [GameStar/GamePro settings guide](https://www.gamepro.de/artikel/black-myth-wukong-einstellungs-guide,3418236.html)
- [UX Collective: The UX and UI of Elden Ring](https://uxdesign.cc/the-ux-and-ui-of-elden-ring-42036ad0e24c) · [Can I Play That: Elden Ring accessibility menu](https://caniplaythat.com/2022/02/28/elden-ring-accessibility-menu-deep-dive/)
- [Critical Video Game Studies: Hades, death and the player's experience](https://criticalvideogamestudies.com/hades-death-and-the-players-experience/) · [r/roguelites: best end-of-run screen](https://www.reddit.com/r/roguelites/comments/1ephz8t/what_game_has_the_best_end_of_run_screen)
- [Xbox Accessibility Guideline 112](https://devdocs.xbox.com/gaming/accessibility/xbox-accessibility-guidelines/112) · [Bugnet: settings menu players can navigate](https://bugnet.io/blog/how-to-design-a-settings-menu-players-can-navigate) · [GamesRadar: the hidden value of main menus](https://www.gamesradar.com/au/the-hidden-value-of-video-game-main-menus-and-the-design-secrets-that-compel-you-to-hit-play)
