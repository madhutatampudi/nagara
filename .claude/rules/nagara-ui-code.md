---
paths:
  - "Nagara/Source/Nagara/Combat/NagaraHUD*.{h,cpp}"
  - "Nagara/Source/Nagara/**/UI/**/*.{h,cpp}"
---

# NAGARA UI rules

Adapted from Claude Code Game Studios `ui-code.md` (MIT) for this project.

- **UI displays; it never owns or changes game state.** The HUD reads the combat component, route subsystem, run subsystem and generator through getters.
- **Glanceable.** Vitals stay in one bottom-left cluster, run information top-right, objective top-left. Anything situational (move list, controls, banners, warnings) appears only when relevant.
- **The health bar is the warning.** Low health and damage taken must be readable from the bar and screen edges without reading a number.
- **Palette:** obsidian, royal gold, emerald, parchment for body text. Emerald is reserved for Astra in the HUD. **Owner override 2026-11-17/18:** the menus (title, mode select, settings, dialogs) use emerald for focus, the active tab, the scrollbar and BACK, and a centred gilded frame, to match the owner's reference images in `Docs/Characters/Reference/` (`start menu.jpg`, `setteing.jpg`). The menu art is cut from those images by `Nagara/Tools/UIArt/src/*.py` into `Content/UI/Textures`.
- **HUD art (owner, 2026-11-28):** the in-game HUD draws frames and icons cut from the owner's component sheet (`Docs/Concept/UI/04_Owner_HUD_Component_Sheet_2026-11-28.jpg`, cutter `Nagara/Tools/UIArt/src/hud_art.py`, textures `/Game/UI/Textures/HUD`, code `Combat/NagaraHUDArt.cpp`). Owner override: the **health bar is emerald** as in that art (low health still pulses red). Keys: **Tab** opens the full map, **H** (held) shows the move list, **Q / G** pick and use an item (gamepad **LB / RT**; the D-pad is the four Astras). **I** opens the gear screen (gamepad: pause > GEAR, 2026-11-30); the stash chest uses the interact key.
- **Text is crisp at any resolution:** draw with Slate fonts through the HUD's `Label` helper, in 1080p units scaled by `S`. Do not scale bitmap fonts.
- **Check it by looking.** After any HUD change, capture it (`-NagaraShot`) and view the image; text that does not draw produces no error.
- **Both input devices.** Any prompt that names a key must be updated when gamepad glyphs are added; do not add new keyboard-only interactions.
- **Strings:** canvas HUD strings may be literals for now. When a screen moves to UMG, its text goes through `NSLOCTEXT`/`FText` so it can be localised.
- **Accessibility:** do not rely on colour alone (pickups also differ in shape; map rooms also differ in outline); keep body text at 11 units or larger.
