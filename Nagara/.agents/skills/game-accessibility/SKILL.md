---
name: game-accessibility
description: Use when adding or auditing accessibility options in a game - text size, subtitles and captions, colour-blind safe signalling, reduced motion (screen shake, flashes, parallax), and difficulty assist modes - or when a screen, setting or combat effect needs an accessibility check before shipping.
---

# Game accessibility

Split out of `game-ui-design` on 17 Nov 2026 so these rules live in one place. Every line here was already sourced in the pack. Related: screen shake and flashes in `combat-feel-and-encounter-design`; subtitle playback and volume sliders in `game-audio-and-adaptive-music`; Celeste's Assist Mode case study in `game-ui-design/UI_POSTMORTEMS.md`.

## Text and subtitles
- Offer a text-size option from the start; retrofitting it into fixed layouts is the expensive path. Slay the Spire added one late (+20% text) and accepted the cost: "While the larger text won't always fit in the UI, we think the trade-off for legibility will more than make up for it" ([Steam news, Oct 2019](https://store.steampowered.com/news/app/646570/view/2504491307408586149); shipped as "Bigger Text mode" in [Patch V2.0](https://store.steampowered.com/news/app/646570/view/2600199781659096382)).
- **Subtitles:** no smaller than 46 px at 1080p, on a solid or semi-opaque background, "no more than 40 characters per line, and two lines per subtitle", mixed case ([Game Accessibility Guidelines](https://gameaccessibilityguidelines.com/if-any-subtitles-captions-are-used-present-them-in-a-clear-easy-to-read-way/)). Show the speaker's name.

## Colour
- Never encode meaning by colour alone; pair colour with shape or icon.

## Motion and flashing
- Xbox Accessibility Guideline 117: let players pause, stop or hide moving, blinking, scrolling or auto-updating content, and turn off camera shake and head bob ([XAG 117](https://learn.microsoft.com/en-us/gaming/accessibility/xbox-accessibility-guidelines/117)).
- One "Reduce motion" setting that kills parallax, screen shake, UI bounce and flashes; keep the information (swap motion for a colour or static change).

## Difficulty and assists
- Celeste's Assist Mode is the model for letting players change the rules without being judged: game speed, stamina, air dashes, invincibility ([VICE](https://www.vice.com/en/article/celeste-difficulty-assist-mode/); [Game Accessibility Guidelines](https://gameaccessibilityguidelines.com/celeste-assist-mode/)).

## Checklist
- [ ] Reduce-motion setting removes shake, parallax, bounce and flashes but keeps the information.
- [ ] Text-size option and subtitle spec (46 px, 40 characters, 2 lines, background) in from the first UI pass.
- [ ] Colour-coded information also has a shape, icon or label.
- [ ] Assist or difficulty options are worded without judgement (see the Celeste line above).

## Prompt starters
- "Add a Reduce Motion setting that disables screen shake, UI bounce and parallax, and replaces each with a non-motion cue."
- "Audit these screens for colour-only signals and list a shape or icon fallback for each."
