# 20. Review and combined owner decisions (design round 2026-12-08/09)

Reviewer: main session, after both agents finished. Everything here is PROPOSED until the owner answers.

## What was written
- Game Director:
  - 01: state and map review
  - 02: next plan
  - 03: gameplay systems
  - 04: side-quest mechanics
  - 05: boss fight
  - 06: 28 decisions
- Story Director:
  - 10: story
  - 11: 10 side-quest stories
  - 12: boss story
  - 13: lore and barks
  - 14: 20 decisions
- Both logs: 00-LOG-*.

## Human-voice check
- I scanned files 10-14 for AI tells (whispers, echoes, tapestry, ancient evil, shrouded, delve, testament to, "not just X but Y", and so on).
- The only hits were the game title ("The Forgotten Yuga") and the approved "gold echo" system. No AI clichés.
- Spot reads of files 11 and 12 found specific details (seven names scratched inside the mask, root-hooks grown into the skin, chalk tallies, a ten-year-old who steals from the hero's echoes), distinct voices and open mysteries. No rewrite needed.
- Still to check: file 10 was written before the voice rule. The scan found no clichés in it, but the owner should give it a read-through for tone.

## Where the two agree (no conflict)
- Boss origin A, "the Owing One", with the seat as the Owing Seat. This also fixes the clash with Phase A's "no throne room" rule.
- Death beat D1: the boss kneels and the hero finishes it, with no prompt. The mask falls, showing seven names.
- Rope tether in phase 1, the rope snaps at about half health, and the torch-stamping punish window. The Game Director rewrote file 05 to match file 12.
- Fungus colour: the owner's teal, pushed toward cyan, never the hero's emerald.
- The Scuttler is world 1's first boss; there are too many bosses on paper for one world.

## Conflicts to settle (owner)
1. **Front doors during the fight.**
   - Game Director: the doors seal, and reopen on a win or a death.
   - Story Director: no seal is needed, because the Scuttler keeps things *out*, so letting the player leave fits.
   - My pick: **seal the doors.** Fairness and camera framing beat story purity here, and the story still works: it barred the doors every night.
2. **Who the adds are.**
   - Game Director: 2 raiders at 55% HP, 1 elite at 30%.
   - Story Director: they should be Salt Company looters who followed the hero in, and the Scuttler attacks them too.
   - My pick: **use the story version.** Looters enter at 55% and 30%, and the boss's sweeps can hit them. It's cheap and it makes the boss feel like a character.
3. **Side-quest list and places.**
   - File 04 has 7 slots plus caches, and keeps the hill city free of side quests.
   - File 11 has 10 stories, 3 of them in the hill city (1 Twelve Kilos, 8 Quick, 10 Bread for the Toll), plus the river crossing and the start ruins.
   - The places that overlap match: Keep = 4, Stone Circle = 2, Watchtower = 3, Moss Cave = 6, Waterfall = 7.
   - My pick: **allow the 3 city quests,** but only as discoveries during the climb and after the boss, not as fights before it. Fill file 04's empty story-hook slots from file 11 in one merge pass after the owner answers.
4. **Release scope.**
   - The Game Director wants to cut worlds 3-5, the cave, the 9 new abilities, the crafting materials and most legendaries until after release.
   - The Story Director's 5-world story arc needs all five worlds.
   - These aren't contradictory: the story can ship one world at a time. The owner must still pick the release scope.

## The short list: answer these first (merged from 06 + 14)
1. **Build order:** slice-first (packaged build → shell gaps → world 1 slice with the boss → trimmed Phase 6 → story → release), or the agreed order? *Both lean: slice-first.*
2. **Boss origin:** A "the Owing One" (newcomer's child, A1), B "the Company's dog", or C "the one who stayed". *Both recommend A + A1.*
3. **Dying in the boss fight:** today's rule, respawn at the market gate, or **one "second wind" per visit** (recommended)?
4. **Release cut list** (file 06 #2): cut worlds 3-5, the cave, new abilities, extra legendaries, materials and statuses until after release?
5. **World order:** a fixed order unlocked by each boss (recommended; changes the approved 11-27 unordered rule), or keep it unordered?
6. **What the fall was:** A, B, or **C, both at once** (recommended since Dec 1).
7. **Doors and adds:** see conflicts 1-2 above.

Everything else (file 06 #8-28 and file 14 #5-20) can wait for its milestone. Until answered, the recommendation is the working assumption, marked PROPOSED.

## Next steps (only after the owner answers)
- Write the answers into Docs/Decisions.md.
- Merge files 04 and 11 into one side-quest list.
- Commit this folder.
- Start the first task from file 02: the packaged 5.9 build and the ue59 merge.

---

## 2026-12-09: owner answer
The owner said to pick the best option for all six questions and the three conflicts. The recommendations were taken and recorded in `Docs/Decisions.md` ("Owner delegation, 2026-12-09").

## Merged world 1 side-quest list (04 mechanics + 11 story)

| # | Place | Kind (file 04) | Story (file 11) |
|---|---|---|---|
| W1 | Raiders' Keep | Bounty | 4 The Man in the Cage (opens after the keep is cleared once) |
| W2 | Stone Circle | Shrine trial | 2 Dara's Sign |
| W3 | Watchtower | Viewpoint and nest | 3 The Collar |
| W4 | Moss Cave | Sealed place (Vajra Breaker) | 6 Ash on the Brow |
| W6 | Waterfall Cave mouth | Ambush at the falls | 7 Still Turning (survey rod points to the sunken courtyard) |
| W5 / W7 | Trail ends (per visit; W7 forced into the SE lobe) | Rescue / bounty-lite | 5 Turn at First Rain (river crossing and north lake) as the fixed W5 story; other visits use generic rescues |
| S1 | Start / wake ruins | Discovery (no fight) | 9 The Boy at the Gate (third return) |
| C1 | Hill city: broken market | Discovery on the climb | 1 Twelve Kilos |
| C2 | Hill city: summit shrines | Seen before the boss, plays after | 8 Quick |
| C3 | Back gate path to the east goal | After the boss opens the back door | 10 Bread for the Toll |
| Caches / medallions | Per visit | Cache hunt | Maker lines (items doc §1) |
