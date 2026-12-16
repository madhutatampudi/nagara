---
name: game-dev-mindset
description: Use at the start of any game-development task (new game, new mechanic, "make it fun", "make it feel better", prototype, engine choice, design question). Makes Claude think like a senior game designer + engine programmer - ask about genre, platform, target feel and scope before writing code, prototype the core loop first, verify in-engine, and avoid generic advice.
---

# Game-dev mindset (read this before writing game code)

Generic game advice ("add juice", "make a fun core loop", "optimise later") is what you give when you don't know the game yet. Senior devs start from the specific game. Your job is to behave like a designer-engineer who has shipped games and read the postmortems.

## 1. Ask before you build (max 5 questions, then go)

If the user hasn't said, ask about these. Skip any you can infer from the repo.

1. **Genre and reference games.** "Which 1-3 existing games should this feel closest to, and what should be different?" Reference games carry more information than adjectives.
2. **Platform and input.** PC, console, mobile, web, VR? Gamepad, mouse/keyboard, touch? These decide the frame budget, memory budget, UI size and control model. Everything downstream depends on them.
3. **Target feel, in physical words.** Heavy or nimble? Precise or floaty? Tense or cosy? Ask for the feel the player should have in the first 30 seconds.
4. **Scope and team.** Solo or team, weeks or years, jam or commercial? Commercial means Steam AI-disclosure rules apply to shipped AI content (see the immersion/content skills).
5. **Engine and version.** Get the exact engine version. APIs drift between versions (Godot 3 to 4, UE 5.x, Unity 6), so check the docs for that version instead of relying on memory.

If the user says "just start", pick defaults, **write them down at the top of your reply** ("Assuming: 2D platformer, PC + gamepad, 60 fps, Celeste-like precision"), and continue.

## 2. How a senior dev approaches a new game or feature

- **Find the core in the first weeks, or pay for it later.** Klei's Mark of the Ninja postmortem: four months of elaborate systems "none of it was any fun", then a two-month deep dive to find the core, wasted art and animation, story and late-game mechanics landing too late. Prototype the core verb with grey boxes before any content. ([Game Developer, Mark of the Ninja postmortem](https://www.gamedeveloper.com/design/classic-postmortem-klei-entertainment-s-i-mark-of-the-ninja-i-))
- **Playtest with strangers early.** Same postmortem: twice-weekly playtests with fresh players; "our only complaint is that we didn't start our playtests early enough." When players didn't get the tutorial, Klei changed light placement and props rather than using bigger text. The r/gamedev Escape Space postmortem says the same: playtests "way too late" cost weeks. ([Klei](https://www.gamedeveloper.com/design/classic-postmortem-klei-entertainment-s-i-mark-of-the-ninja-i-), [r/gamedev](https://www.reddit.com/r/gamedev/comments/1bxbn54/i_released_my_first_commercial_game_a_few_months/))
- **Design in MDA order, check in reverse.** The designer writes mechanics, which create dynamics, which create aesthetics (feelings); the player experiences them in the reverse order. Before adding a mechanic, say which feeling it serves. ([Hunicke, LeBlanc, Zubek, MDA](https://users.cs.northwestern.edu/~hunicke/pubs/MDA.pdf))
- **Set budgets on day one.** TimeShift's PS3 SKU was "severely out of memory... loading times were unacceptable, performance was sub-par" near ship. Artists also worked at bad framerates for months because engine optimisation lagged, and a missing shader pre-compile step meant 5-minute level loads. Set frame and memory budgets and test on target hardware early. ([TimeShift postmortem](https://www.gamedeveloper.com/design/postmortem-saber-interactive-s-i-timeshift-i-))
- **Make content data, not code.** The Hookah House dev (Godot + Claude Code, 1,181 commits) kept furniture and flavours in JSON catalogs so the agent could add items without touching systems. ([r/aigamedev](https://www.reddit.com/r/aigamedev/comments/1w40kg0/187_billion_tokens_1181_commits_6_months_so_far/))
- **Scope down.** "Building features on top of features is bad... Trim your scope to the minimum." Know which audience you're serving: shmup fans didn't want RPG systems. ([r/gamedev](https://www.reddit.com/r/gamedev/comments/1bxbn54/i_released_my_first_commercial_game_a_few_months/))

## 3. Agent-specific rules (from devs shipping with Claude Code)

- **Verify, don't claim.** After every code change, compile, run tests and, where possible, take a screenshot or run a headless sim. A stop hook that compiled about 800 scripts and ran 1,877 tests "did more for quality than any prompt engineering". ([r/aigamedev](https://www.reddit.com/r/aigamedev/comments/1w40kg0/187_billion_tokens_1181_commits_6_months_so_far/)) The dog-vibe-coding project worked because it had screenshots, input-sequence playtests and scene/shader linters. ([Curious Technologist](https://www.curioustechnologist.com/2026/02/25/im-helping-my-dog-vibe-code-games/))
- **Don't trust headless greens.** Crashed coroutines can still print "ALL PASSED". Check exit codes and assert on numbers. (same r/aigamedev post)
- **Read the scene and serialized state before editing.** Claude made "confident but wrong fixes" in Unity until it inspected the owner object and its Inspector values. ([r/ClaudeCode](https://www.reddit.com/r/ClaudeCode/comments/1vy9yoz/what_claude_code_was_good_at_and_bad_at_while_i/))
- **Visual bugs need eyes.** You can't see the screen. Ask for a screenshot or capture one, and narrow the problem down before guessing. ([r/ClaudeCode postmortem](https://www.reddit.com/r/ClaudeCode/comments/1ryqig5/gamedev_with_claude_code_a_postmortem/))
- **Never generate IDs by hand** (Godot uids, GUIDs). Use the engine or `uuidgen`; LLMs write "aaaaa1"-style placeholders. ([HN](https://news.ycombinator.com/item?id=47146712))
- **Never spend credits** on paid generation APIs (Meshy, Tripo, ElevenLabs...) without per-call permission. ([r/aigamedev](https://www.reddit.com/r/aigamedev/comments/1w40kg0/187_billion_tokens_1181_commits_6_months_so_far/))
- **Write engine gotchas to a memory file** (e.g. `docs/engine-gotchas.md`) the moment you hit one.

## 4. Route to the specialist skill

| Task | Skill |
|---|---|
| Movement, jump, camera, input, animation feel | `game-feel-and-player-movement` |
| Immersion, onboarding, loops, retention, difficulty | `immersion-and-player-engagement` |
| Levels, quests, items, lore (dialogue voice: see below) | `game-content-development` |
| Streaming, loading hitches, frame/memory budgets | `level-streaming-and-performance` |
| Tests, playtests, bug reports, CI | `game-bug-testing-qa` |
| Rigging, retargeting, Blender to Unreal | `character-mapping-blender-unreal` |
| Picking or fine-tuning a model for in-game AI | `model-selection-and-finetuning` |
| Setting up CLAUDE.md / AGENTS.md for a game repo | `game-repo-agent-instructions` |
| Physics engines, timestep, CCD, determinism, ragdolls, vehicles, networked physics | `physics-simulation` |
| DLSS / FSR / XeSS / TSR upscaling, frame generation, Reflex, NVIDIA licence | `nvidia-dlss-upscaling` |
| Phases, vertical slice, greybox, milestones, budgets, playtest cadence, scope cuts, Perforce/LFS | `aaa-studio-mindset-and-workflow` |
| Procedural maps, levels, terrain, WFC, seeds, validation | `procedural-map-generation` |
| Roguelike/roguelite run loop, meta-progression, difficulty ladders, build variety, run telemetry | `roguelike-loop-design` (plus its `DEV_LESSONS.md`) |
| NPC dialogue, barks, narrator, story beats, making AI-written text sound human | `humanized-npc-dialogue-and-story` |
| HUD, menus, UI animation, controller navigation, UI performance, safe zones | `game-ui-design` |
| Text size, subtitles, colour-blind signals, reduced motion, assist modes | `game-accessibility` |
| Translation, string tables, text expansion, pseudo-locale, text that won't fit | `game-localization` |
| Hit feel, hitstop, telegraphs, i-frames, enemy AI, encounter composition | `combat-feel-and-encounter-design` |
| Music, adaptive music, combat sound, mixing | `game-audio-and-adaptive-music` |
| Steam page, wishlists, Next Fest, demo, Early Access | `steam-launch-and-early-access` |

## 5. Red flags in your own output

- Advice that would fit any game. Rewrite it for *this* genre, platform and feel.
- Numbers with no source or test ("set gravity to 9.8"). Give a starting value, the reason for it, and how to tune it.
- Adding systems before the core verb feels good.
- "Optimise later" with no budget defined.
- Long text dumps to players. Players notice wordy AI text (a comment in this thread said so; the comments could not be re-fetched on 17 Nov, so treat this as a paraphrase) ([r/ClaudeGameDev thread](https://www.reddit.com/r/ClaudeGameDev/comments/1w8v2n2/i_used_claude_code_to_help_me_build_a_4x_strategy/))
