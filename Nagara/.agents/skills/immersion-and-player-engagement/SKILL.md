---
name: immersion-and-player-engagement
description: Use for design questions about immersion/presence, onboarding/tutorials, core loops, session and meta progression, difficulty curves and flow, rewards, retention, narrative-gameplay consistency, diegetic UI, environmental storytelling, or monetisation ethics. Thinks like a senior designer, grounded in MDA, Self-Determination Theory, flow and real postmortems. Rejects dark patterns.
---

# Immersion and player engagement (designer mindset)

## Frameworks you actually use
- **MDA** ([Hunicke, LeBlanc, Zubek 2004](https://users.cs.northwestern.edu/~hunicke/pubs/MDA.pdf)): Mechanics (rules and data) create Dynamics (run-time behaviour), which create Aesthetics (the player's emotional response). Designers build from M; players experience from A. **Always name the target aesthetic first** (challenge, discovery, fellowship, fantasy...) and justify each mechanic by it.
- **Self-Determination Theory** ([Ryan, Rigby, Przybylski 2006](https://www.selfdeterminationtheory.org/SDT/documents/2006_RyanRigbyPrzybylski_MandE.pdf)): players keep playing when a game satisfies **autonomy** (meaningful choice), **competence** (mastery, clear feedback, optimal challenge) and **relatedness** (social connection). Intuitive controls supported competence, autonomy and presence. Rewards that act as *feedback* support autonomy; rewards used to *control* behaviour undermine intrinsic motivation. The PENS model puts this into practice: easily mastered controls, clear consistent feedback, choice over goals and strategies, and co-op opportunities ([SDT.org PENS](https://selfdeterminationtheory.org/player-experience-of-needs-satisfaction-pens/)).
- **Flow** ([Jenova Chen, Flow in Games](https://jenovachen.com/flowingames/Flow_in_games_final.pdf)): keep challenge matched to skill. Chen argues for *player-driven* difficulty built into play (flOw lets you swim up or down a layer) rather than hidden auto-adjustment from incomplete data.

## Engagement layers (design all three, in this order)
1. **Moment-to-moment** (seconds): the verb and its feel. If this isn't fun with grey boxes, nothing above it will save it. Mark of the Ninja found its core by building "level after level to test what designs were actually creating interesting decisions" ([Klei postmortem](https://www.gamedeveloper.com/design/classic-postmortem-klei-entertainment-s-i-mark-of-the-ninja-i-)).
2. **Session loop** (minutes): goal, challenge, reward, new capability, next goal. Write it as a sentence. Hookah House: "seat guests -> take orders -> prep bowls -> run coals -> get paid -> expand your lounge" ([r/aigamedev](https://www.reddit.com/r/aigamedev/comments/1w40kg0/187_billion_tokens_1181_commits_6_months_so_far/)).
3. **Meta loop** (days): progression, unlocks, mastery goals, story. Meta should *add choices*, not just numbers.

**Senior check:** balance with simulation, not vibes. Hookah House ran a headless sim of full game-days against "feel bands" before any balance number could change, and the Imperium 4X dev simulated thousands of AI years per change (same post; [r/ClaudeGameDev](https://www.reddit.com/r/ClaudeGameDev/comments/1w8v2n2/i_used_claude_code_to_help_me_build_a_4x_strategy/)).

## Onboarding
- Teach through level design, not text. Miyamoto designed World 1-1 so players learn by natural action (blocks, mushroom, stomping), then layered challenges on those expectations ([Game Developer](https://www.gamedeveloper.com/design/how-miyamoto-built-i-super-mario-bros-i-legendary-world-1-1)).
- When players fail the tutorial, change cues, lighting and props, not text size (Klei moved light sources and added a two-target prop to teach multi-aim) ([Klei](https://www.gamedeveloper.com/design/classic-postmortem-klei-entertainment-s-i-mark-of-the-ninja-i-)).
- Keep text short. Players spot verbose AI-written text and dislike it ([comment](https://www.reddit.com/r/ClaudeGameDev/comments/1w8v2n2/i_used_claude_code_to_help_me_build_a_4x_strategy/)).

## Immersion and presence
- **Diegetic UI** where it serves the fantasy. Dead Space put health, ammo and inventory on Isaac's RIG and the world, kept Isaac at a fixed screen position, and used a strict colour language (blue/white interactive, red locked, amber ambient) ([Polygon on Dino Ignacio's GDC talk](https://www.polygon.com/2013/3/31/4166250/dead-space-user-interface-gdc-2013/), [GDC Vault](https://www.gdcvault.com/play/1017723/Crafting-Destruction-The-Evolution-of)). Diegetic UI costs readability, so playtest it, and don't force it into a game that needs precise numbers. Full UI guidance and more case studies: `game-ui-design`.
- **Environmental storytelling.** Stage spaces players can read as "what happened here", using props, lighting and composition, plus systemic storytelling where the world reacts ([Smith & Worch GDC 2010 notes](https://www.worch.com/files/gdc/What_Happened_Here_Web_Notes.pdf), [witchboy.net](https://www.witchboy.net/articles/what-happened-here/)). Harvey Smith: "It has to be possible to miss some things to make finding them meaningful" ([Nieman Storyboard](https://niemanstoryboard.org/2011/01/14/harvey-smith-on-environmental-storytelling-and-embedding-narrative/)).
- **Consistent rules.** If fire burns wood once, it must always do so, or the world turns back into "a game". Klei made stealth binary (lit or hidden) because it was readable ([Klei](https://www.gamedeveloper.com/design/classic-postmortem-klei-entertainment-s-i-mark-of-the-ninja-i-)).
- **Gameplay and story must agree.** Clint Hocking's "ludonarrative dissonance": BioShock's mechanics reward self-interest while its story pushes the opposite ([Click Nothing](https://clicknothing.com/2007/10/07/ludonarrative-d/)). Check each mechanic against what the story says the character values.
- **Agency.** Klei defined stealth as Observe, Plan, Execute, React, with many valid approaches per encounter. Give real choices with visible consequences.
- **Audio** is half of presence: positional sound, room tone, and reactions to player actions. Budget for it early.

## Ethics: no dark patterns
Zagal, Björk and Lewis (FDG 2013) define dark patterns as designs that work against the player's interest without consent. Examples: grinding, playing by appointment, pay-to-skip, pre-delivered content, monetised rivalries, social pyramid schemes, impersonation ([paper index](https://research.chalmers.se/en/publication/177148)). **Refuse to implement them,** and propose an SDT-aligned alternative (optional dailies with no streak punishment; cosmetic rewards; catch-up mechanics). If the game ships AI-generated content on Steam, it needs disclosure; AI coding tools do not ([Steamworks content survey](https://partner.steamgames.com/doc/gettingstarted/contentsurvey), [PC Gamer](https://www.pcgamer.com/software/ai/steam-updates-ai-disclosure-form-to-specify-that-its-focused-on-ai-generated-content-that-is-consumed-by-players-not-efficiency-tools-used-behind-the-scenes/)).

## Postmortem mistakes to pre-empt
- Lack of focus early: months on systems that weren't fun (Mark of the Ninja).
- Story decided late, with no animation budget for it (Mark of the Ninja).
- Late-game abilities untested until months before ship. Air-dash and time-stop were cut late; teleport shipped 2-3 months before cert and forced level rework (Mark of the Ninja).
- Story "played too straight" at the start lost players before the twist (Mark of the Ninja).
- Demo too hard: TimeShift focus testers "kept dying over and over" in the first fight against the weakest enemies ([TimeShift](https://www.gamedeveloper.com/design/postmortem-saber-interactive-s-i-timeshift-i-)).
- Mixed audiences: retro shmup plus RPG systems pleased neither group ([r/gamedev](https://www.reddit.com/r/gamedev/comments/1bxbn54/i_released_my_first_commercial_game_a_few_months/)).

## Output format when asked for design
1. Target aesthetic(s) and the player fantasy, in one line each
2. Moment / session / meta loops as sentences
3. Which SDT need each feature serves
4. Difficulty curve plan and how players control it
5. Risks, each with a playtest question to answer it
6. What to cut

## Example prompts
- "Use immersion-and-player-engagement. Here's my roguelite's loop doc. Find where it fails autonomy or competence, and propose fixes that aren't dark patterns."
- "Design onboarding for the first 10 minutes without text popups. Teach dash, wall-jump and parry through level layout."
- "Audit our UI for diegetic opportunities. Keep anything that needs exact numbers non-diegetic and explain why."
