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
- **Palette:** obsidian, royal gold, emerald, parchment for body text. Emerald is reserved for Astra.
- **Text is crisp at any resolution:** draw with Slate fonts through the HUD's `Label` helper, in 1080p units scaled by `S`. Do not scale bitmap fonts.
- **Check it by looking.** After any HUD change, capture it (`-NagaraShot`) and view the image; text that does not draw produces no error.
- **Both input devices.** Any prompt that names a key must be updated when gamepad glyphs are added; do not add new keyboard-only interactions.
- **Strings:** canvas HUD strings may be literals for now. When a screen moves to UMG, its text goes through `NSLOCTEXT`/`FText` so it can be localised.
- **Accessibility:** do not rely on colour alone (pickups also differ in shape; map rooms also differ in outline); keep body text at 11 units or larger.
