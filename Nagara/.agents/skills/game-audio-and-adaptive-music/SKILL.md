---
name: game-audio-and-adaptive-music
description: Use when planning or implementing game audio for an indie or roguelike game - adaptive and interactive music (stems, horizontal sections, transitions on the beat), combat sound feedback, audio as a gameplay cue and telegraph, mixing priorities and ducking, voice line playback, and wiring FMOD or Wwise parameters from game state.
---

# Game audio and adaptive music

Audio is half of game feel and a gameplay channel in its own right: tells, off-screen threats, hit confirmation. Plan it from the prototype, not the last month.

## 1. Adaptive music: two techniques, usually combined

- **Vertical layering (stems):** the same piece split into instrument groups that fade in and out with game state.
- **Horizontal re-sequencing (sections):** the piece advances or jumps between sections at musical boundaries.

**Hades (Supergiant):** each biome piece has stems (drums, bass, guitar, the rest). Darren Korb: "when you're actually fighting, the drum stem kicks in, when you're not fighting, it turns off", and guitar and bass stems are semi-randomised so a quiet moment sometimes has just bass, sometimes nothing. Section markers sit at the start of every measure; when a "section dial" is set to the next number, the music advances there ([Gameplay.co: The Sound of Hades](https://gameplay.co/hades-game-music-sound-design-darren-korb-supergiant-games/)). Korb also voiced Zagreus from scratch VO; that voice workflow is in `humanized-npc-dialogue-and-story`.

**DOOM (2016):** Mick Gordon wrote music as small pieces the game assembles: "you'll get a different hacked-together song if you're exploring, or fighting a lot of demons, or fighting a few demons, or a boss, or low on health" ([Bethesda interview](https://bethesda.net/en-US/news/inside-the-doom-score-mick-gordon-interview); talk: [GDC Vault, DOOM: Behind the Music](https://www.gdcvault.com/play/1024068/DOOM-Behind-the)).

**Recipe for a roguelike room loop:**
1. Per biome: one piece with an explore section, a combat section, a boss variation, and a short "room cleared" tag.
2. Stems: drums and bass enter on combat start, leave on last enemy killed.
3. Transitions quantised to the next bar (or beat for fast stingers). In FMOD, put a tempo marker on the music and set the transition region's quantisation; game code sets a parameter (e.g. `Combat` 0/1, `Section`) ([FMOD forum: tempo-synced transitions](https://qa.fmod.com/t/best-practices-for-tempo-sync-beatmatched-timing-across-events/20836)). Wwise does the same with music switch containers and transition rules.
4. Some randomness (stem choice, which variation) so run 50 doesn't sound like run 1, as Hades does.
5. Silence is a tool: a room with no music after a boss makes the next piece land.

## 2. Combat audio

- Impact sounds carry more weight than visuals. Layer: transient (click/crack), body (thud), tail (debris/ring). Vary pitch ±5% and pick from 3-5 variants per hit so repeats don't machine-gun (our rule of thumb).
- Dead Cells pairs crits with "a specific impact sound feedback" alongside hitstop ([80.lv](https://80.lv/articles/interview-with-the-developers-of-dead-cells)); see `combat-feel-and-encounter-design`.
- **Audio telegraphs:** every dangerous enemy attack gets a wind-up sound, distinct per attack type, audible over music. This is also an accessibility win for players who lose visual track.
- Off-screen threats: positional cue plus a distinct sound per threat type.
- Low health: a filter or heartbeat, not an endless beeping alarm. Let players turn it off.

## 3. Mixing priorities

- Priority order for a roguelike: player damage taken > enemy tells > player hits > UI confirms > voice > music > ambience.
- Duck music under voice lines and big stingers (sidechain or snapshot).
- Voice limits: cap simultaneous instances per sound (e.g. 4 coin pickups), steal the oldest or quietest.
- Separate volume sliders: master, music, SFX, voice, UI. Subtitles on by default for voiced lines, sized and wrapped per the spec in `game-accessibility` (46 px at 1080p, 40 characters per line, 2 lines).
- Mix at a typical TV and headphone level; check on laptop speakers, where bass disappears and tells must still be heard.

## 4. Voice lines

- Barks and reactive lines: see `humanized-npc-dialogue-and-story` for writing, pooling and priority rules, the talent-script format, and booking efforts and screams as short separate sessions.
- Playback rules: one line per character at a time, priority interrupts lower priority, and a global gap between barks so characters don't talk over each other.

## 5. Tools

- **FMOD Studio** and **Audiokinetic Wwise** both have free tiers for small indie budgets (check current licence terms on their sites before committing; terms change).
- Unreal has MetaSounds and Quartz (sample-accurate scheduling) built in; Unity's built-in audio is basic, so most Unity indies add FMOD or Wwise.

## Checklist

- [ ] Music: explore / combat / boss / cleared per biome; stems for combat; bar-quantised transitions.
- [ ] Some randomisation so repeated runs don't sound identical.
- [ ] Every enemy attack has an audible tell distinct from others.
- [ ] Impact sounds layered, with pitch and sample variation.
- [ ] Mix priority list written down; music ducks under voice.
- [ ] Five volume sliders; subtitles; heartbeat/low-health sound optional.

## Prompt starters

- "Wire FMOD parameters from our game state: Combat (0/1) when enemies are alive in the room, BossPhase (0-3), and a RoomCleared trigger. Add a debug overlay showing current values."
- "Write an audio event list for these 8 enemies: wind-up, attack, hit, death, with priority and max instances for each."
