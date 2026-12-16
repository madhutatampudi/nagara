---
name: game-localization
description: Use when planning or fixing localisation (translation) in a game - externalising strings from day one, budgeting for text expansion, UI that survives longer translations (scale-to-fit, truncation, scrolling as a last resort), and pseudo-localisation - or when translated text overflows boxes or a solo dev is about to translate after the fact.
---

# Game localisation

Small, sourced rules. Layout bugs (safe zone, aspect ratio) stay in `game-ui-design`; readable text size and subtitles are in `game-accessibility`.

## 1. Externalise strings on day one
- Balatro's solo developer: "I didn't plan on having this game translated when it was a hobby so I had to do this all after the fact." Moving all text to an external English file was "just some rework that I could have saved if I knew I was doing this from the beginning" (LocalThunk, [The Balatro Timeline](https://localthunk.com/blog/balatro-timeline-3aarh), September 2023 entry).
- Keep every player-facing string in a string table keyed by ID from the first prototype, including tooltips, item names and barks. Never bake text into textures.

## 2. Budget for expansion
- Short strings grow the most. IBM figures quoted by W3C, English to European languages: up to 10 characters 200-300%, 11-20 characters 180-200%, over 70 characters about 130% ([W3C](https://www.w3.org/International/articles/article-text-size/)). Buttons and labels are the danger zone.
- Run a pseudo-locale that pads every string (and adds accented characters) before any real translation, and screenshot every screen with it.

## 3. Release valves when text still doesn't fit (Destiny)
David Candland, Bungie UI design lead, lists "localization valves in production" among the talk's topics ([cand.land](http://www.cand.land/presentations)). In the talk (YouTube English auto-generated captions, not an official transcript; [talk video](https://www.youtube.com/watch?v=zp4NZ8i80QI)), the valves come in order:
1. **Scale to fit:** "we set up a field and give it plenty of space for the text to go in however if more is required we allow it to scale up" (38:14-38:23). Shrinking at runtime has a floor: they don't want text to shrink "until it becomes illegible" (40:13-40:15).
2. **Truncation**, only where the full text is available elsewhere, for example a full name in a tooltip (40:25-40:39).
3. **Scrolling text** "when all else fails" (41:29). Candland: "it's not the most elegant thing that we've ever done but sometimes when all else fails you need a little large blunt object to make things fit" (42:12-42:16).

## Checklist
- [ ] All strings in tables from the first build; none in code or textures.
- [ ] Pseudo-locale run with padded strings; every screen screenshotted.
- [ ] Each text field has a valve: scale-to-fit with a minimum size, truncation only if the full text is elsewhere, scrolling as the last resort.
- [ ] Shortest strings (buttons, labels) checked at 200-300% length.

## Prompt starters
- "Move every hard-coded player-facing string in this project into a string table keyed by ID, and list what you couldn't move."
- "Add a pseudo-locale that pads strings by 40% (and 200% for strings under 10 characters) and adds accents, then list screens where text overflows."
