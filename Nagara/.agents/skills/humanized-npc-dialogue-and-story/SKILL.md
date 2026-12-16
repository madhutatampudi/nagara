---
name: humanized-npc-dialogue-and-story
description: Use when writing or editing NPC dialogue, barks, companion lines, narrator text, item flavour text or story beats for a game, especially when an AI drafted it and it sounds generic. Covers character voice sheets, subtext, banned AI-prose patterns with before/after rewrites, writing and directing for voice actors (talent scripts, narrator direction, scratch VO, effort sessions), show-don't-tell, want vs need, environmental storytelling, and reactive roguelike dialogue (bark pools, priority and rarity rules keyed to run state, repetition-proofing as in Hades and Left 4 Dead).
---

# Humanized NPC dialogue and story

AI-drafted game text fails in predictable ways: every character sounds like the same polite narrator, people explain their feelings, and lines repeat. This skill is a workflow plus rules to fix that. Worked examples: [EXAMPLES.md](EXAMPLES.md).

## Workflow

1. **Voice sheet per character** (half a page, not a biography). Chris Avellone: "Anything more than a page or two I find is probably enough to get started"; characters "truly find their voice" once you write them in the game ([Obsidian forum blog](https://forums.obsidian.net/blogs/entry/126-how-much-character-backstory-is-enough/)). Fields:
   - Want (what they say they want) and need (what they actually lack).
   - What they will never say out loud.
   - Vocabulary: 5 words they use, 5 they'd never use. Job jargon, region, era.
   - Rhythm: short and blunt, rambling, formal, questions instead of statements.
   - One tic, used rarely (a pet name, a habit of answering questions with questions).
   - Relationship to the player, and how it changes.
2. **Draft** fast, in the character's voice, against the voice sheet.
3. **Humanization pass** with the banned-pattern list below.
4. **Read aloud.** If you run out of breath, the line is too long for an actor. If two characters' lines could be swapped without anyone noticing, rewrite one.
5. **Repetition check** for anything that can fire more than once (see roguelike section).

## Banned patterns (cut or rewrite on sight)

Based on Wikipedia's editor guide [Signs of AI writing](https://en.wikipedia.org/wiki/Wikipedia:Signs_of_AI_writing) (sections "Undue emphasis on significance", "AI vocabulary", "Negative parallelisms", "Rule of three") plus game-dialogue problems:

| Pattern | Why it reads as fake | Fix |
|---|---|---|
| "a testament to", "serves as", "pivotal", "plays a crucial role", "rich tapestry", "delve" | Brochure vocabulary; Wikipedia lists "is a testament/reminder" and "pivotal" as words to watch | Say the concrete thing |
| Tricolons: "brave, loyal, and true" | The rule of three is a flagged AI habit | Keep the one adjective that matters, or show it |
| "It's not X, it's Y" / "not just X but Y" | Negative parallelism, flagged by Wikipedia | State Y |
| Characters naming their emotions: "I feel betrayed" | Nobody talks like a therapy worksheet | Let it leak through action or a changed subject |
| Over-explaining: NPC recaps what the player just saw | Treats player as slow | Cut the recap; trust the scene |
| Symmetrical sentences, every line the same length | Robotic rhythm | Mix fragments and long lines |
| "Little did they know", "Unbeknownst to them" | Narrator cliché, breaks perspective | Delete; show the consequence later |
| Ending a line with a moral or summary | Wikipedia flags outline-like conclusions | End on the action or a question |
| Everyone polite, complete, grammatical | No voice | Contractions, interruptions, trailing off, wrong words |
| Em-dash overuse | Wikipedia notes LLMs use them more than people (now listed as a historical indicator, 2022 to Sept 2026) | Commas, full stops, or nothing |
| Exposition between two people who both know it ("As you know, brother...") | Classic info-dump | Have one person not know, or cut |

## Subtext and story craft

- **Subtext is the scene; text is the surface.** Jon Ingold (inkle): "We assign the subtext as a fixed structure that we are not going to give up, and in return we give the player varying text" ([Kotaku on his Blade Runner talk](https://kotaku.com/developer-shows-how-to-write-good-game-dialogue-using-b-1830797912)). Decide what each scene is really about before writing a line; player choices change wording and tone, not the subtext.
- **Show, don't tell:** a character who is grieving straightens the dead person's things. They don't say "I miss her."
- **Want vs need:** the blacksmith wants payment; she needs someone to finish her son's unfinished sword. Lines come from the want; the arc comes from the need.
- **Iceberg:** know ten times more than you write. Hollow Knight's setting is "quite vague at the start, and we don't give players heaps to go on" (William Pellen, [Power Up Gaming](https://powerupgaming.co.uk/2015/11/20/developer-interview-hollow-knight-promising-platformer-with-lots-to-hide/)). Darkest Dungeon calls itself "very lore-light" and walks "the line of explaining enough to ground the play experience, but not so much that we lose the 'twilight-zone' vagueries" (Chris Bourassa, [Evade Gismo interview](http://evadegismo.com/a-whole-new-blog/2015/8/17/the-definition-of-insanity-an-interview-with-the-creators-of-darkest-dungeon), verified via WebFetch).
- **Environmental storytelling:** stage spaces players can read ("What happened here?"). Harvey Smith's line, as headlined by Nieman Storyboard: "It has to be possible to miss some things to make finding them meaningful" ([Nieman Storyboard](https://niemanstoryboard.org/2011/01/14/harvey-smith-on-environmental-storytelling-and-embedding-narrative/); talk notes at [worch.com](http://www.worch.com/2010/03/11/gdc-2010/)).
- **Snappy beats long:** Disco Elysium's lead writer wanted "a dialogue engine that's as addictive and as snappy as Twitter" (Robert Kurvitz via [Kotaku](https://kotaku.com/disco-elysiums-dialogue-system-is-as-addictive-as-any-s-1841046831)). Night in the Woods took the same cue: Twitter "has the same kind of cadence and kind of vague feelings" as its cast (Scott Benson via [Engadget](https://www.engadget.com/2014-06-17-night-in-the-woods-snappy-dialogue-inspired-by-twitter.html)). Jon Ingold on players and text: "The presentation is hugely important. The editing is hugely important." ([Game Developer](https://www.gamedeveloper.com/design/how-to-remove-the-frustration-of-reading-in-games)).
- **Dialogue should respond like a jump button.** Sean Vanaman (Firewatch): when a character asks a question, "I want to be able to select that [response] and boom – I'm into the next moment" ([GamesRadar](https://www.gamesradar.com/sean-vanaman-walking-dead-firewatch-interview/)).

## Writing for the actor (voice craft that carries over)

- Write lines an actor can say in one breath. Split long speeches with an action or another speaker.
- Contractions by default. Formal speech is a character choice, not a default.
- Mark interruptions (`--`) and trailing off (`...`) in the script so the actor plays them.
- **Talent script format:** per line, the line that feeds it plus a short inflection note. Voice director Kwasneski: the script "only shows the feeding line-- if one exists--and a bit of inflection notes like 'shouting to be heard over a battle' or 'whispering to avoid discovery.'" Questions in the booth cost time and money ([Game Developer](https://www.gamedeveloper.com/audio/insights-into-audio-recording-from-two-voice-directors)).
- **Direct the narrator with one clear rule.** Disco Elysium's narrator Lenval Brown: "the guide was always to do it low and slow"; the voices in your head "have to be slow and meticulous and to the point" ([PC Gamer](https://www.pcgamer.com/we-talk-to-disco-elysiums-incredible-narrator-who-recorded-350000-words-of-dialogue-and-has-never-acted-before/)). Baldur's Gate 3's narrator Amelia Tyler: "you never wanna tell a player how to feel, but I can echo the emotion of a moment" ([PC Gamer](https://www.pcgamer.com/amelia-tyler-baldurs-gate-3s-narrator-talks-putting-a-voice-to-the-dark-urges-feral-visceral-animalistic-want-to-tear-the-world-apart-with-its-teeth/)).
- **Cast, then rewrite to the voice.** Darkest Dungeon's narration was written in-house and voiced by audiobook narrator Wayne June; contractor barks were edited "to make sure it fits with the tone of the game" (Evade Gismo interview).
- **Scratch VO can become the real thing.** Darren Korb: "we recorded some scratch VO for various characters that we intended to replace", but "we just didn't really feel like any of the auditions improved on those" ([Gameplay.co](https://gameplay.co/hades-game-music-sound-design-darren-korb-supergiant-games/)); "okay, guess I'm doing Zagreus." It "didn't actually add any extra work", because otherwise he would have been directing someone else; mostly it was "me directing myself" ([Nintendo Life](https://www.nintendolife.com/features/metal-comes-from-hell-everyone-knows-this-darren-korb-talks-loki-lavtas-and-led-zeppelin)). In TheGamer's wording (not a Korb quote), he could "go away for half an hour" to record new lines from Greg Kasavin ([TheGamer](https://www.thegamer.com/hades-interview-zagreus-darren-korb/)). Record your own scratch lines early to test timing.
- **Book screams and efforts separately.** Secondary source, not verified against the agreement itself: CultureSlate reports that under SAG-AFTRA's Tiered-Budget Independent Interactive Media Agreement "vocally stressful sessions are capped at two hours, rather than the usual four- or six-hour session length" ([CultureSlate](https://www.cultureslate.com/news/sag-aftra-releases-details-of-video-game-agreement-for-indie-developers)). The official SAG-AFTRA pages returned 403 to every fetch, so check the contract before relying on it. Either way, put combat efforts at the end of a session or in their own.
- Let actors improve lines. Neil Druckmann on actors' input: "At first I had a lot of resistance to that but once I opened up to it, I thought Joel became much more interesting" ([LAist](https://laist.com/shows/the-frame/a-peek-into-naughty-dog-game-creator-neil-druckmanns-creative-process)). Uncharted's "chasing the picture" sessions had actors improvise reactions while watching gameplay ([Telegraph, Nolan North](https://www.telegraph.co.uk/gaming/what-to-play/uncharted-4-nolan-north-interview/)).
- **Barks:** short (a few words), informative first, flavour second. Give each NPC type distinct personalities so a town doesn't "talk the same, think the same" ([Game Developer: dialogue barks](https://www.gamedeveloper.com/design/adding-life-to-worlds-with-dialogue-barks)).
- **Barks carry gameplay information.** Ellie in The Last of Us calls out threats the player hasn't seen, and the team kept her from "cheating or doing things that would seem inhuman" ([Game AI Pro 2 ch. 35](https://www.gameaipro.com/GameAIPro2/GameAIPro2_Chapter35_Ellie_Buddy_AI_in_The_Last_of_Us.pdf)). A bark should only reveal what that NPC could know.
- **Named enemies make deaths land, at a cost.** Every human enemy in The Last of Us Part II has a name; Neil Druckmann called it "a big effort that required not only new tech, but a lot of recording investment" (quoted by [PlayStation LifeStyle](https://www.playstationlifestyle.net/2019/10/13/the-last-of-us-2-enemies-believable)). For an indie, a few squadmates calling one name on a death goes a long way.

## Roguelike and reactive dialogue

Repetition kills charm in a game played 100 times. The standard term for this setup is "salience-based narrative": pick from a large pool whichever line is "judged to be most applicable at the moment" (Emily Short, [Beyond Branching](https://emshort.blog/2016/04/12/beyond-branching-quality-based-and-salience-based-narrative-structures/)).
- **Variation budget** ([Game Developer: ambient voice-overs](https://www.gamedeveloper.com/audio/voice-overs-for-ambient-game-character-events)): once-only events 1 version; occasional 2-3; often 5+; constant events "may even need 10+ variations".
- **Hades approach:** Greg Kasavin wrote lines for as many contexts as possible and let the game pick "the right one for the right situation"; before a small line repeats "you would have to have looped through the game like 20 or 30 times" ([GeekDad, 2019](https://geekdad.com/2019/10/narrative-and-early-access-supergiants-greg-kasavin-discusses-hades-development/)). He wanted to avoid "characters having repeating dialogue, as I find that moment disappointing in other games" ([Cultured Vultures](https://culturedvultures.com/supergiant-hades-word-count-dialogue/)). The GDC talk cites more than 22,000 voiced lines from a studio under 20 people ([GDC Vault](https://www.gdcvault.com/play/1027149/Breathing-Life-into-Greek-Myth)).
- **Valve's rule database (Left 4 Dead 2):** each line has criteria on world state and character memory; the query picks the rule with the most matching criteria, so specific lines beat generic ones, and ties are random ([Elan Ruskin GDC 2012 slides](https://www.valvearchive.com/Presentations/GDC%202012/GDC2012_Ruskin_Elan_DynamicDialog.pdf); [Emily Short's summary](https://emshort.blog/2012/03/16/gdc-2012-talk-on-dynamic-dialogue/)). Memory variables (like `seen_barrels`) give running gags.
- **Implementation recipe for a roguelike:**
  - Facts: run number, depth, biome, last death cause, boss killed, build tags, relationship level, lines already heard.
  - Each line: criteria + priority (story beat > reaction to last run > biome flavour > generic) + "once only" or cooldown.
  - Pick: highest priority with all criteria met, then most criteria, then least recently heard. Mark story beats so they always win once.
  - Log which lines fire in playtests; any line heard twice in the first ten runs needs siblings.
- Keep the system data-driven (CSV/JSON/ink) so writers add lines without code. Free options: inkle's [ink](https://github.com/inkle/ink), or Yarn, which Night in the Woods' team built and open-sourced ([Game Developer, Road to the IGF](https://www.gamedeveloper.com/business/road-to-the-igf-infinite-fall-s-i-night-in-the-woods-i-)).
- **AI drafts, writer picks.** Ubisoft's Ghostwriter generates first drafts of barks; the writer chooses between two variations and edits, and the tool learns from the choices, while writers keep the core story ([Ubisoft News](https://news.ubisoft.com/en-us/article/7Cm07zbBGy4Xml6WgYi25d/the-convergence-of-ai-and-creativity-introducing-ghostwriter)). Use the same loop with an LLM: generate pairs, pick, then run the humanization pass.

## Prompt starters

- "Write a voice sheet for [NPC] using the fields in this skill. Then write 8 barks for when the player returns after dying to [boss], each under 10 words, none naming an emotion."
- "Humanize this dialogue: apply the banned-pattern table, make the two speakers impossible to swap, and keep each line sayable in one breath. Show a diff."
- "Turn these 40 lines into a talent script: line ID, feeding line, one inflection note each, efforts grouped at the end."
- "Design a JSON schema for reactive lines with criteria, priority, cooldown and once-only flags, and a picker that prefers the most specific match."
