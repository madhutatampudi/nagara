---
name: steam-launch-and-early-access
description: Use when planning an indie game's Steam release - store page timing, wishlists, demos, Steam Next Fest eligibility and timing, Early Access rules and whether to use it, launch benchmarks, and running an early-access roguelike with a community. Not for game design itself.
---

# Steam launch and Early Access

This is planning guidance, not legal or financial advice. Rules come from Steamworks docs (public pages); check them again before acting, because Valve updates them.

## 1. Store page and wishlists

- Put the store page up early. Wishlists let Steam email players when the game releases or goes on discount ([Steamworks: Wishlists](https://partner.steamgames.com/doc/marketing/wishlist)).
- Chris Zukowski's free benchmark data (How To Market A Game) gives typical wishlist numbers when a Coming Soon page goes live, by eventual earnings tier, e.g. 23-68 wishlists for the lowest tier and 426-4,275 for the top tier ([benchmarks](https://howtomarketagame.com/benchmarks/)). Use them to sanity-check, not as targets.

## 2. Steam Next Fest

Eligibility (from [Steamworks: Steam Next Fest](https://partner.steamgames.com/doc/marketing/upcoming_events/nextfest)):
- Upcoming, unreleased game; "titles may only participate in ONE Next Fest".
- Public base-game store page and a publicly playable demo by the time the fest begins.
- Must not release before that edition ends; prologues have restrictions (read the page).

What the data says ([How To Market A Game: Next Fest benchmarks](https://howtomarketagame.com/2025/03/26/benchmarks-how-many-wishlists-can-i-get-from-steam-next-fest/), February 2026 data):
- Wishlists earned during the fest track wishlists going in. Median gains: 322 for games with 0-999 beforehand, 1,006 for 1,000-9,999, 5,215 for 10,000-99,999.
- So: Next Fest amplifies existing interest; it rarely creates it. Since you only get one, enter when the demo is polished and the page already has momentum.

## 3. Demo

- Show the core loop in the first minutes. Dead Cells' team says the first "five or 10 seconds" with the controller matter and "It should not feel wrong right away" ([Ars Technica transcript](https://cdn.arstechnica.net/wp-content/uploads/2019/07/dead_cells_tscript.txt)).
- For a roguelike: one biome plus the first boss, a few unlocks, and a clear "wishlist" call at the end.
- Instrument the demo (anonymous): where players quit, which build choices they make, deaths by enemy. Feed into `roguelike-loop-design` metrics.

## 4. Early Access: should you?

From [Steamworks: Early Access](https://partner.steamgames.com/doc/store/earlyaccess):
- "Early Access is not a way to crowdfund development of your product. You should not use Early Access solely to fund development."
- "If you have a tech demo, but not much gameplay yet, then it's probably too early to launch in Early Access."
- Don't charge more on Steam than elsewhere; set expectations everywhere (e.g. warn if updates will break saves).

Roguelikes suit Early Access because content (items, enemies, biomes) can grow while the loop stays stable. Precedents in this pack:
- **Hades:** "We designed it for early access from the ground up." Kasavin treated the EA launch "like a pilot episode", adding story and characters "with each major update that we roll out every month or two", and held the endings back for 1.0 ([GeekDad](https://geekdad.com/2019/10/narrative-and-early-access-supergiants-greg-kasavin-discusses-hades-development/)).
- **Darkest Dungeon:** entered EA "lacking more in content than usability", so feedback focused on balance and quality-of-life (roster and trinket sorting came from players) rather than crashes ([Evade Gismo interview](http://evadegismo.com/a-whole-new-blog/2015/8/17/the-definition-of-insanity-an-interview-with-the-creators-of-darkest-dungeon)). Bourassa also notes community management is "extremely taxing" for a small team.

**Rule of thumb from those two:** launch EA with a polished, stable core loop and missing content, never missing fun.

## 5. Running Early Access

- Public roadmap with themes, not dates you can't keep.
- Regular update cadence; each update has a headline feature plus fixes.
- Balance swings: Darkest Dungeon deliberately overshot ("the pendulum may have swung too far") because "Incremental changes don't provide the same bookending" (Evade Gismo interview). Announce big swings as experiments.
- Keep save compatibility or warn loudly.
- One feedback channel that you actually read (Steam forum or Discord), with a tagging system for bugs vs suggestions.

## Checklist

- [ ] Store page live; capsule art and trailer show the core loop in seconds.
- [ ] Wishlist count tracked weekly against benchmarks.
- [ ] Demo: polished first 10 minutes, telemetry, wishlist call to action.
- [ ] Next Fest edition picked when the demo and wishlist momentum are ready (one shot).
- [ ] Early Access only with a fun, stable loop; roadmap; save policy stated.

## Prompt starters

- "Draft a Steam Early Access FAQ for our roguelike answering the questions on Valve's Early Access page (why Early Access, approximately how long, how the full version will differ, and the rest listed there)."
- "Add anonymous demo telemetry events: run start, run end (cause, depth, time), item picked, quit point. Output CSV for analysis."
