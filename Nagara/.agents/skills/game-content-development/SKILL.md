---
name: game-content-development
description: Use when creating or editing game content - levels, quests, dialogue, barks, items, lore, NPC personas, item/loot tables - or when content "sounds AI-generated / generic". Covers data-driven content pipelines, writing that doesn't read as machine-made (humanization), NPC prompt design, and validation.
---

# Game content development

## Principles
1. **Content is data.** Put items, quests, dialogue and levels in JSON/CSV/`.tres`/DataTables/ScriptableObjects with a schema, not in code. The agent then adds content without touching systems, and a validator can check it. This is the Hookah House pattern ([r/aigamedev](https://www.reddit.com/r/aigamedev/comments/1w40kg0/187_billion_tokens_1181_commits_6_months_so_far/)).
2. **The design vision is the user's job.** "If you don't have a clear vision you'll get generic output" ([r/ClaudeCode postmortem](https://www.reddit.com/r/ClaudeCode/comments/1ryqig5/gamedev_with_claude_code_a_postmortem/)). Ask for the tone bible, the reference works and the core loop before generating volume.
3. **Less text.** Players notice padded AI text ([r/ClaudeGameDev](https://www.reddit.com/r/ClaudeGameDev/comments/1w8v2n2/i_used_claude_code_to_help_me_build_a_4x_strategy/)). Default to the shortest line that works.

## Before generating: ask or find
- Tone bible (3 adjectives plus 3 "never" rules), and the setting's tech level and vocabulary
- Reading level and maximum line length (UI constraint), plus localisation needs (avoid puns that can't translate, or flag them)
- Which content schema to write into (read the existing files and match them exactly)

## Levels and quests
- Each quest needs a verb the player does (not "talk to X, then talk to Y"), a reason the character cares, and a consequence in the world.
- Show it in the environment before explaining it (see the `immersion-and-player-engagement` skill on environmental storytelling).
- For level layouts: teach a mechanic, test it, then twist it, in that order (Miyamoto's 1-1 approach, [Game Developer](https://www.gamedeveloper.com/design/how-miyamoto-built-i-super-mario-bros-i-legendary-world-1-1)).
- Generate scenes with engine scripts, not hand-written serialized files. Godogen builds `.tscn` via headless scripts because hand-editing the format is fragile ([HN Show HN](https://news.ycombinator.com/item?id=47400868)).

## Humanization: making content not read as machine-made
For hand-written or AI-drafted dialogue, barks, narration and story beats (voice sheets, the banned-pattern list from Wikipedia's [Signs of AI writing](https://en.wikipedia.org/wiki/Wikipedia:Signs_of_AI_writing), before/after rewrites, writing for actors, reactive bark systems), use `humanized-npc-dialogue-and-story`. This section keeps what is specific to **runtime LLM NPCs**.

Runtime LLM NPC techniques:
- **Voice from behaviour, not adjectives.** Describe behaviour (e.g. a blacksmith who answers questions with a story from her forge) rather than an adjective like "wise"; abratabia's example identity prompt is a specific blacksmith, Maren, with a situation and a worry. Define vocabulary, sentence length, verbal habits, a metaphor domain from their job, and emotional range ([abratabia: Prompting NPCs](https://www.abratabia.com/llm-npcs/prompting-npcs.php)).
- **Knowledge tiers:** what they know well, what they've heard of, and what they're unaware of. At the edge of their knowledge they deflect *in character* (same source).
- **2-4 few-shot lines** at the target length; the model copies length and style (same source).
- **Cap repetition.** An LLM NPC used "takes a long swig" in 59% of turns. Per-phrase limits, a per-mood action vocabulary, and variety rules at the *end* of the prompt brought signature phrases to 8-15% in that test ([Phase Space](https://phasespace.co/blog/why-your-llm-npcs-sound-the-same/)). Don't remove catchphrases entirely; a 0% rate reads as robotic.
- **Specific over generic:** use a named past event, a self-interruption, a physical action. "(gripping the armrest) The '98 fundraiser... You wouldn't know about that" beats "everyone has secrets" (Phase Space).
- **Human pass:** treat generated text as a first draft. Ubisoft's Ghostwriter works this way for barks: the writer picks between two generated variations and edits ([Ubisoft News](https://news.ubisoft.com/en-us/article/7Cm07zbBGy4Xml6WgYi25d/the-convergence-of-ai-and-creativity-introducing-ghostwriter)). A writer edits for voice, and the shipped AI content gets disclosed on Steam ([Steamworks](https://partner.steamgames.com/doc/gettingstarted/contentsurvey)).

## Validation (automate it)
- Schema validation of all content files in CI
- Reference checks: every item, NPC and quest ID that is referenced exists; no orphaned content
- Text lint: banned phrases list (above), maximum length per UI slot, repeated openings across lines
- Balance: run the economy or loot sim and diff against target bands before merging number changes

## Checklist
- [ ] Matched the existing schema exactly; validator passes
- [ ] Each quest has a verb, a motive and a consequence
- [ ] Banned-phrase lint clean; lines within the length limit
- [ ] Each NPC has a voice sheet (behaviour, vocabulary, knowledge tiers, 2-4 examples)
- [ ] Marked which content is AI-generated for disclosure

## Example prompts
- "Use game-content-development. Add 12 alchemy ingredients to data/items.json following the schema; give each a one-line description under 90 characters in our dry, folk-horror tone. Run the validator."
- "Write a voice sheet and 6 barks for a paranoid dock-master. Apply the humanization rules and show the banned-phrase lint result."
- "Draft a 3-step side quest that teaches the grapple through the level layout, with no tutorial text."
