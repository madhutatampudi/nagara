---
name: roguelike-loop-design
description: Use for designing, tuning or debugging a roguelike or roguelite - run structure, permadeath vs meta-progression, narrative-on-death (Hades), reward pacing, build variety and synergies, difficulty curves and ascension/heat/stakes, risk-reward, telegraphing and fair deaths, post-death feedback and the "one more run" pull, failure modes (grind, RNG deaths, opaque systems, dominant builds, slow starts), and telemetry (run length, death causes, pick and win rates). Companion file DEV_LESSONS.md holds cited developer hardships from Dead Cells, Hades, Spelunky, Slay the Spire, Isaac, Risk of Rain, FTL, Balatro and Returnal.
---

# Roguelike loop design

Senior stance: **a roguelike is a machine for turning failure into motivation.** Every design decision is judged by one question: *when the player dies, do they immediately want to go again, and do they know what they'd do differently?* If the answer is "no, and no", no amount of content will save the game.

Companion: **[DEV_LESSONS.md](DEV_LESSONS.md)** holds what the developers of Dead Cells, Hades, Spelunky, Slay the Spire, Binding of Isaac, Risk of Rain, FTL, Balatro and Returnal actually shipped wrong, how they found out and how they fixed it, with sources. Related skills: `procedural-map-generation` (levels and validation), `immersion-and-player-engagement` (motivation, flow, ethics), `game-feel-and-player-movement` (moment-to-moment feel).

## Ask first (max 5)
1. What's the **loop** in one sentence (e.g. "descend 4 biomes, ~25 min, build a weapon+relic synergy, die, spend currency at hub")? Target run length?
2. Roguelike (pure permadeath, knowledge is the only progression) or roguelite (meta-progression)? What carries over between runs?
3. Where do builds come from: items, cards, boons, weapons, characters? How many choices per run, and how are they offered?
4. What kills players right now, and do they know why? (If there's no telemetry, that's task #1.)
5. Platform and session length: handheld or mobile short sessions vs PC long runs. Do you need suspend/resume?

## 1. Run structure
- **Define the run as acts**, each with a job:
  - Opening: teach, and give the first build-defining choice quickly.
  - Middle: build expression and risk choices.
  - Climax: tests of the build, then the boss.
  - Each act ends with a **checkpoint of meaning**: boss, shop or hub moment.
- **Target length by platform:** short runs (10-30 min) fit "one more run"; long runs (45+ min) need suspend. Returnal's runs could take "at least 45 minutes" with no saves until Housemarque added a single-use Suspend Cycle ([Game Developer](https://www.gamedeveloper.com/design/housemarque-adds-suspend-cycles-to-i-returnal-i-so-players-can-take-a-breather), [PlayStation Blog](https://blog.playstation.com/2021/10/26/returnal-2-0-update-brings-suspend-cycle-and-photo-mode/)). Design suspend in from day one if runs exceed about 30 minutes.
- **Keep the game-over to new-run gap tiny.** Dead Cells was "designed to have a very short game over to new game loop, partially to minimize disappointment" ([Game Developer: Dead Cells' smart constraints](https://www.gamedeveloper.com/design/the-secrets-of-dead-cells-smart-constraints-unlocking-the-vault-3)). Spelunky allows quick restarts and even a suicide hotkey, so aborted runs blend together ([Flow and Spelunky](https://www.gamedeveloper.com/design/flow-and-spelunky)). Count the seconds from death to control in a new run and keep it short (aim for 10 s or less, excluding an optional hub).
- **Map choice layer:** let players route by risk (elite vs normal, shop vs treasure), à la Slay the Spire's map or Isaac's rooms. Routing is the cheapest source of agency.
- Classic definitions, if you need vocabulary: the [Berlin Interpretation](https://www.roguebasin.com/index.php/Berlin_Interpretation). Don't treat it as a design constraint.

## 2. Permadeath vs meta-progression
| Model | Example | Upside | Risk |
|---|---|---|---|
| Knowledge only | Spelunky, Slay the Spire base | Every win is earned; pure mastery | Brutal onboarding; churn |
| **Unlocks / variety** (new items join the pool) | Isaac, Dead Cells, Balatro | Novelty without power creep | Pool dilution can make early runs worse |
| Power meta (permanent stats) | Rogue Legacy, Hades' Mirror | Lets everyone progress | Grind; wins feel bought |
| **Narrative meta** | Hades | Death becomes content | Expensive writing; needs a reactive event system |
- **Narrative-on-death (Hades):** "It was an explicit goal of our early development, to take the pain out of dying and having to restart... we had to make sure the moment of death isn't about rage-quitting." The game checks run state (e.g. meeting Zeus while low on health) against a large pool of written events and serves matching ones ([Game Developer: Hades narrative rewards](https://www.gamedeveloper.com/design/how-supergiant-weaves-narrative-rewards-into-i-hades-i-cycle-of-perpetual-death)). The premise itself was chosen to fit the loop: an immortal character who remembers each death ([Kasavin interview](https://www.gamedeveloper.com/design/roguelikes-and-narrative-design-with-i-hades-i-creative-director-greg-kasavin)).
- Implementation template: an event table with `conditions`, `priority/weight`, `once/repeatable` and `cooldown`, evaluated at hub return and at key mid-run moments. Log which events fired per run.
- **Opinion:** prefer *variety unlocks* plus *small, front-loaded power meta* that tops out early. Power meta that keeps scaling turns the game into a grind and hides balance problems.

## 3. Reward pacing and build variety
- **First meaningful build choice within the first 2-3 minutes.** Early-run boredom is a top churn cause (see failure modes).
- **Offer choice, not just drops:** "pick 1 of 3" (cards, boons) lets players steer; pure random drops (classic Isaac) maximise surprise but cause "my run was decided by items".
- **Build-around vs staples:** Slay the Spire aims for "every card should have its place", where some cards define archetypes and others are staples; they explicitly avoid content with a "warping effect" (Anthony Giovannetti, GDC 2019; YouTube English auto-generated captions 3:16-4:12, not an official transcript, where the archetype cards come out as "build around me cards": [talk video](https://www.youtube.com/watch?v=7rqfbvnO_H0); [GDC Vault](https://www.gdcvault.com/play/1025731/)).
- **Guarantee the arc, randomise the content.** Isaac guarantees at least one item per level and a stat-raising item from the boss, so growth is structured even though the items are random ([Isaac postmortem](https://www.gamedeveloper.com/business/postmortem-mcmillen-and-himsl-s-i-the-binding-of-isaac-i-)).
- **Nudge away from comfort picks.** Kasavin: "just when you find what feels like a perfect combination... maybe you get nudged into a new set of tools" ([Game Developer: Supergiant's Hades interview](https://www.gamedeveloper.com/design/supergiant-s-fourth-outing-i-hades-i-introduces-a-more-mature-organized-dev-process)). Hades' Weapon Aspects were added partly "to further incentivise players to try something new" ([PC Gamer](https://www.pcgamer.com/a-journey-through-early-access-helped-make-hades-a-masterpiece/)).
- Synergy design checklist:
  - [ ] Every item belongs to at least one archetype tag.
  - [ ] Each archetype has an enabler, payoffs and glue.
  - [ ] Each archetype can come online by mid-run in at least about 30% of runs that pursue it.
  - [ ] There's a "pity" or bias system so a committed archetype sees its pieces more often.
  - [ ] Infinite or degenerate combos are rare and deliberate.

## 4. Difficulty, ascension, heat
- **Base curve:** difficulty rises through *new threats and combinations*, not HP inflation.
  - Isaac made "the game adjust to players as they played, adding increasingly difficult content" instead of difficulty settings ([Isaac postmortem](https://www.gamedeveloper.com/business/postmortem-mcmillen-and-himsl-s-i-the-binding-of-isaac-i-)).
  - Spelunky combines simple monster behaviours from new directions so attacks "feel coordinated" ([Spelunky excerpt](https://www.gamedeveloper.com/design/how-i-spelunky-i-got-its-procedural-hook-actually-got-finished)).
- **Time as difficulty (Risk of Rain):** enemies scale with elapsed time, and stalling heals you but costs long-term difficulty. Hopoo: "The player never really feels safe, or like they can take a deep breath... There is always a balancing act" ([Game Developer: Risk of Rain 2](https://www.gamedeveloper.com/design/how-moving-from-2d-to-3d-shaped-the-design-of-i-risk-of-rain-2-i-)). Use it when you want urgency and anti-grind inside a run.
- **Post-win ladders:**
  - Slay the Spire: up to 20 cumulative **Ascension** levels ([Wikipedia](https://en.wikipedia.org/wiki/Slay_the_Spire));
  - Balatro: per-deck **stakes** ([Wikipedia](https://en.wikipedia.org/wiki/Balatro_%28video_game%29));
  - Hades: the **Pact of Punishment / Heat**, with Weapon Aspects as rewards for using it ([PC Gamer](https://www.pcgamer.com/a-journey-through-early-access-helped-make-hades-a-masterpiece/)).
  - Rules: stack small, *legible* modifiers; let players choose which ones (Heat) where possible; reward each rung with something visible.
- **Assist without breaking the loop:** Hades' **God Mode** starts at 20% damage resistance and adds 2% per death up to 80%. Kasavin: "If you could just blow through it, what's interesting about the game goes away... What if we just make you a little bit tougher?" He also warns it may not transfer to other games ([Inverse interview](https://www.inverse.com/gaming/hades-god-mode-interview); [Supergiant FAQ](https://www.supergiantgames.com/blog/hades-faq/)).

## 5. Risk/reward
- Every major choice should trade **safety now for power later**: elite fights, cursed items, HP-for-power deals, skipping shops for speed (Risk of Rain's clock), deeper optional areas.
- Make risks **legible before commitment**: show the elite's modifiers, the curse's downside and the time cost.
- Calibrate with telemetry: as a starting heuristic (ours, uncited), risky options should be taken roughly 30-60% of the time by experienced players. Near 0% means the reward is too low; near 100% means it isn't really a risk.

## 6. Telegraphing danger and fair deaths
- The player must be able to answer **what killed me, and what should I have done?** Game Developer's summary of Motion Twin's approach: "If a player is going to fail at something, even in a roguelike, they need to know why" ([Tuning Dead Cells](https://www.gamedeveloper.com/business/tuning-i-dead-cells-i-to-appeal-to-players-both-fast-and-slow)). Spelunky: "it is always clear why the player died", and "the player will never be killed by something they cannot see" ([Flow and Spelunky](https://www.gamedeveloper.com/design/flow-and-spelunky)).
- Checklist:
  - [ ] Enemy wind-ups are longer than the player's, and bigger hits wind up longer ([Game Anim](https://www.gameanim.com/2019/05/15/the-12-principles-of-animation-in-video-games/); details in `combat-feel-and-encounter-design`). Start around 300-500 ms for melee (our rule of thumb) and tune in playtests. Every enemy has a silhouette-plus-colour tell.
  - [ ] Off-screen damage is rare and arrowed; hazards are visible before they can kill.
  - [ ] Dead Cells' "two-second combat" rule: normal enemies resolve fast, so encounter density doesn't become attrition ([Tuning Dead Cells](https://www.gamedeveloper.com/business/tuning-i-dead-cells-i-to-appeal-to-players-both-fast-and-slow)).
  - [ ] Quiet player-favouring "cheats". Dead Cells used jump correction and player orientation, and credits them with letting the team make the core harder; Celeste's coyote time and jump buffering are the platformer equivalent ([smart constraints](https://www.gamedeveloper.com/design/the-secrets-of-dead-cells-smart-constraints-unlocking-the-vault-3)); see `game-feel-and-player-movement`.
  - [ ] No unavoidable damage on spawn or room entry (validate in the generator, see `procedural-map-generation`).
  - [ ] Damage spikes are capped: no one-shots from full HP except clearly telegraphed boss mechanics.

## 7. Post-death feedback and the "one more run" pull
- **Death screen = coaching screen:** killer and attack, a replay of the last ~5 s, run stats, progress toward unlocks, and *one* concrete suggestion or new unlock. Spelunky tracks collection goals at each level end and at death, so players set their own goals ([Flow and Spelunky](https://www.gamedeveloper.com/design/flow-and-spelunky)).
- Dead Cells: "Dying should be like 'woo yeah, I died, so I can do something new!'" ([smart constraints](https://www.gamedeveloper.com/design/the-secrets-of-dead-cells-smart-constraints-unlocking-the-vault-3)).
- Hades: the hub had to feel "less like losing and more like coming home" ([PC Gamer](https://www.pcgamer.com/a-journey-through-early-access-helped-make-hades-a-masterpiece/)).
- The pull comes from three things: (a) **visible near-miss progress**, (b) **a new thing to try next run**, and (c) **fast restart**. Not from dark patterns such as streak punishments or FOMO timers (see the ethics section in `immersion-and-player-engagement`).

## 8. Failure modes and how top games fixed them
| Failure mode | Symptom in data | Fix that shipped | Source |
|---|---|---|---|
| **Dominant build / comfort weapons** | Low variety in winning builds | Dead Cells reworked the Forge from boosting specific weapons to raising the chance of better weapons overall | [Game Developer: Dead Cells criticism](https://www.gamedeveloper.com/design/how-player-criticism-helped-make-i-dead-cells-i-the-game-it-is-today) |
| Degenerate strategy (safe ranged cheese) | One weapon type over-represented | Dead Cells added ammo that returns on kill, then re-tuned bows against bosses | [Game Developer: Dead Cells "incorrectly"](https://www.gamedeveloper.com/design/how-watching-people-play-i-dead-cells-i-incorrectly-influenced-its-designers) |
| Broken combo after a buff | Win-deck rate spikes | StS Dual Wield: buffed after a low pick rate, became "totally broken" (infinites), then nerfed to Skills only | [Game Developer: StS data](https://www.gamedeveloper.com/design/how-i-slay-the-spire-i-s-devs-use-data-to-balance-their-roguelike-deck-builder) |
| Boss hard-counters one archetype | Archetype dies at one boss | StS Awakened One: slower strength gain, offset by a damage increase | same |
| **RNG decides the run** | Win rate tracks item luck | RoR2 emphasises character skill so smart play can "bridge that gap" | [Game Developer: RoR2](https://www.gamedeveloper.com/design/how-moving-from-2d-to-3d-shaped-the-design-of-i-risk-of-rain-2-i-) |
| **Repetitive content** | Players report "seen it" | FTL: repetition of events was the top complaint even at about 20k words; better to make common events more compelling | [Mini-postmortems: FTL](https://www.gamedeveloper.com/business/a-mini-postmortem-roundup) |
| **Rage at death / grind** | Session ends right after death | Hades: narrative-on-death plus God Mode | [Hades narrative](https://www.gamedeveloper.com/design/how-supergiant-weaves-narrative-rewards-into-i-hades-i-cycle-of-perpetual-death), [Inverse](https://www.inverse.com/gaming/hades-god-mode-interview) |
| **Long runs with no exit** | Abandoned runs, complaints | Returnal Suspend Cycle (single-use, not during bosses or intense combat) | [PlayStation Blog](https://blog.playstation.com/2021/10/26/returnal-2-0-update-brings-suspend-cycle-and-photo-mode/) |
| **Opaque systems** | Players can't explain deaths or synergies | Dyad (not a roguelike, same lesson): it took "over a year of near-constant playtesting before anyone could play it without assistance" | [Mini-postmortems: Dyad](https://www.gamedeveloper.com/business/a-mini-postmortem-roundup) |
| **Combinatorial bugs at launch** | Crashes, broken unlocks | Isaac: day-one buyers became testers; 70% of 100 items stack | [Isaac postmortem](https://www.gamedeveloper.com/business/postmortem-mcmillen-and-himsl-s-i-the-binding-of-isaac-i-) |
| **Early-run boredom** | High quit rate in the first 3 minutes | Quick first build choice; short combat (Dead Cells' 2-second rule); demo limited by content, not round count (Balatro) | [Tuning Dead Cells](https://www.gamedeveloper.com/business/tuning-i-dead-cells-i-to-appeal-to-players-both-fast-and-slow), [Balatro timeline](https://localthunk.com/blog/balatro-timeline-3aarh) |

## 9. Playtesting and tuning metrics
Build a metrics pipeline from the first prototype. Mega Crit made a metrics server at prototype stage, and went from 3 graphs to "at least 90" ([Game Developer: StS data](https://www.gamedeveloper.com/design/how-i-slay-the-spire-i-s-devs-use-data-to-balance-their-roguelike-deck-builder)).
- **Per run:** seed, version, character, start/end time, floor or room reached, cause of death (enemy, attack, hazard), damage taken by source, HP over time, currency over time, every choice offered and taken (with the rejected options), items held at death, win/loss.
- **Core balance metrics (Slay the Spire's two most important):**
  - **pick rate** when offered: too low and it's "basically not a card in our game";
  - **presence in winning decks/builds:** too high means overpowered (same source).
- **Also track:**
  - run-length distribution;
  - death heatmap by floor/room and by enemy;
  - time-to-first-build-choice;
  - percentage of runs abandoned (quit before death);
  - restart latency;
  - session length;
  - runs per session (the "one more run" metric);
  - meta-currency earned vs spent.
- **Pair numbers with feel.** Giovannetti: "The numbers are really useful but they're not telling us how things feel", and "a single well-reasoned post is a lot more useful than lots of players saying 'nerf this'" ([Game Developer](https://www.gamedeveloper.com/design/how-i-slay-the-spire-i-s-devs-use-data-to-balance-their-roguelike-deck-builder)). Kasavin: "As soon as there's no more feedback on a thing, it's hands off" ([PC Gamer](https://www.pcgamer.com/a-journey-through-early-access-helped-make-hades-a-masterpiece/)).
- **Close the loop publicly:** Motion Twin flagged community-sourced changes in patch notes; Bénard estimated that "40-50 percent of all changes during Early Access" came from player feedback ([Game Developer: Dead Cells criticism](https://www.gamedeveloper.com/design/how-player-criticism-helped-make-i-dead-cells-i-the-game-it-is-today)).
- **Bots and sims:** run headless auto-play or random-policy sims over thousands of seeds to catch impossible or degenerate runs and crashes before humans do. That's Isaac's lesson.

## Hardest-won lessons checklist (from DEV_LESSONS.md)
- [ ] **Find the core before producing content.** Prototype the run loop with ugly art; kill whatever isn't fun early (Dead Cells began as a different game the team "found... wasn't fun"; Balatro's first card-upgrade-only design was replaced).
- [ ] **Death must feel like a beginning:** a short restart, something new to try, and story or unlock progress (Dead Cells, Hades).
- [ ] **Instrument everything from prototype day one;** balance by pick rate and win presence, not gut feel (Slay the Spire).
- [ ] **Watch how players actually play.** They'll find the safest, most boring dominant strategy (Dead Cells bows and Forge).
- [ ] **Test the combinatorics** with automated sims plus a long beta. Day-one buyers shouldn't be your QA (Isaac).
- [ ] **Repetition beats volume:** make common content compelling rather than writing more rare content (FTL).
- [ ] **Respect real-life sessions:** suspend or save for runs over about 30 minutes (Returnal).
- [ ] **Fairness is visible:** every death is explainable from what was on screen (Spelunky, Dead Cells).
- [ ] **Skill should bridge bad luck** (Risk of Rain 2).
- [ ] **Scope platforms and tech conservatively:** one platform for Early Access, a proven engine (Supergiant, Isaac's Flash regret, FTL's three-platform launch).
- [ ] **Protect the developer.** Pre-launch crunch damaged LocalThunk's health; plan for public-facing load (demo, streamers, ports) as real work.

## Agent rules
- Before proposing content, ask for (or build) telemetry and a death-cause breakdown.
- Propose changes as **hypotheses with a metric**, e.g. "raising elite reward from 1 to 2 relic choices should raise elite take-rate from 18% to 35%".
- Never fix difficulty by flat HP/damage multipliers alone. Change telegraphs, density, composition or player options.
- Keep a `tuning/` data folder (CSV/JSON) so balance changes don't need code changes. That's Supergiant's data-driven pattern ([Supergiant process](https://www.gamedeveloper.com/design/supergiant-s-fourth-outing-i-hades-i-introduces-a-more-mature-organized-dev-process)).

## Example prompts
- "Here's our roguelike loop doc and last week's run telemetry CSV. Find the top three causes of early quits and propose fixes, each with a target metric."
- "Design a Hades-style reactive event system for our hub: event schema, condition language, weighting and cooldowns, plus 10 sample events tied to run outcomes."
- "Audit our item pool for dominant builds: compute pick rate and win presence per item from this data and flag warping items like StS Dual Wield."
- "Add a Heat-style post-win ladder of 10 legible modifiers and a reward per rung; explain how it changes the loop for expert players."
- "Write a death-screen spec that coaches: killer, replay window, progress, one suggestion, and restart within 10 seconds."
