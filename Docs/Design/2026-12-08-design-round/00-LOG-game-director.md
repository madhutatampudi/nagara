# Game Director log: design round 2026-12-08 (PROPOSED, design only)

Role: Game Director / lead game designer agent. Owner rule for this round: "don't build anything, get everything on paper, log everything".
Scope: next plan, gameplay systems, map review, side-quest mechanics and placement, first boss fight (Grave-Claw Scuttler, hill-city temple).
Writes only to `Docs/Design/2026-12-08-design-round/`. No code, content, config, map or existing doc edits. No build, editor, commit or download.

Tooling note: this agent has no shell, so `graphify query` could not be run. Used `graphify-out/GRAPH_REPORT.md` plus narrow Read/Grep instead.

## Steps

- 2026-12-08 step 01: Created this log and the round folder before reading anything else.
- step 02: Read `GAME_NOTES.md` in full. Facts I will lean on: 30 FPS cap; 4 GB laptop GPU, world 1 VRAM peak about 2.35-2.45 GB after round 9b with the City stage as the peak; loot core built (5 slots, 5 tiers, 13 affixes, 3 legendaries, 2 sets, stash, death keep-one); `NagaraTempleDoor` with `nagara.OpenBackDoor` (placeholder); `CityFight` check stage; UE 5.9 port verified 2026-12-08. No packaged build since 28 Nov (deleted 2026-12-07).
- step 03: Read `CHANGELOG.md` top 180 lines. Conclusion: the last ~10 days of work were almost all look/VRAM rounds on world 1 and the hill city (texture rounds 1-10b, temple materials, port). Gameplay has not moved since 2026-12-01 (worn gear reaching the fight). This is my first critical finding: the project is polishing the set while the play has no end point (no boss exists anywhere in the game).
- step 04: Read hill-city temple design (APPROVED). Boss hall: ~25 x 25 m clear floor, pillars at the edge, 8 m+ headroom, sanctum behind, back door closed until the boss falls, 4 `boss_add` markers (task 4 check says 4 adds in the hall). Front-door sealing and leaving mid-fight are explicitly left to the boss design: I own them.
- step 05: Read five-worlds design (APPROVED), world 1 places design (APPROVED), branching trails (APPROVED, reshuffled per visit), highland missions/loot/cave design (APPROVED). Noted a conflict: the 11-28 design planned a "cave warden" boss in a separate cave level; the 12-01 hill-city design made the temple hall host "the big boss fight". The owner has now named the first boss (Grave-Claw Scuttler) for the temple. So the cave boss is a second, later boss. Flag in decisions.
- step 06: Read items/loot PROPOSED and abilities PROPOSED (first 200 lines). The PROPOSED docs are large (8 legendaries, 10 relics, 9 consumables, 4 materials, 9 new abilities, a status system). Critical view: this is content breadth far beyond what a solo dev with Claude can finish before release; Phase 6 must cut it hard.
- step 07: Read enemy attack-pattern doc and the `NagaraEnemy.h` / `NagaraCombatComponent.h` tunables. Real numbers today: enemy NormalTell 0.36 s, ChargedTell 0.56 s, MaxPosture 100, PostureBreakTime 2.5 s, attack tokens (normal 1, charged 2), Min/MaxAttackDelay 1.6/3.2 s; hero MaxHP 100, dodge 0.45 s (drive 0.28 s, cooldown 0.3 s), PerfectBlockStaggerTime 1.5 s, finisher range 280 cm, Astra energy 100 max / 50 start / +5 hit / +15 perfect block. Boss numbers will be built on these, not invented from nothing.
- step 09 (2026-12-09, resumed after usage reset): Read the boss reference image, the hill-city plan (boss sockets: `SOCKET_HallCentre`, `SOCKET_BackDoor`, `SOCKET_BossAdd_1..4`), `Docs/Decisions.md` (Breath stamina, echo of the fallen, temple lamps, Keep = first bounty arena, all decided under delegation), Story Bible canon §2-2A.6. Code facts: perfect block window 0.22 s, dodge i-frames 0.02-0.35 s, post-hit i-frames 0.35 s, `FinisherHealthShare` 1.0 = a finisher kills; no hard lock-on found. Story Director log: Phase A says "no palace, throne room or royal bloodline", which clashes with the owner's throne.
- step 10: Advisor consulted. Key points adopted: fail/retry under the five-worlds death rule is the central boss problem; the teal fungus must never be the only cue; hard lock is a prerequisite; finisher share must drop below 1; use only the 4 add sockets and existing enemies; reuse the approved boss loot table.
- step 11: WROTE `05-boss-temple-grave-claw-scuttler.md`. Core idea "chained then free": phase 1 tethered to the throne (10 m), chain break at 55%, phase 2 the scuttle charge that a pillar stuns, desperation below 25% with no new moves. 6 attacks, about 14 clips. Rejected: the wall/ceiling hide-and-seek boss (too big, camera), 3 phases with new moves each (double the clip cost), a puzzle boss. Fail/retry: recommend a once-per-visit "second wind" lamp at the forecourt. Story: 3 options, recommend B (Salt Company chained a guardian to a mock throne), because only it squares the throne with Phase A canon.
- step 12: WROTE `02-next-plan.md`. Milestones M0 packaged build, M1 shell gaps, M2 world 1 vertical slice (boss pulled ahead of Phase 6 polish: the proposed exception, owner decides), M3 trimmed Phase 6, M4 story + world 2, M5 release prep. Stop list: look rounds, new kits, PROPOSED breadth. Cut list: worlds 3-5 at release, the cave level, 9 new abilities, crafting materials, general statuses. Reason: 10 days of look rounds left the game with no end; progression cannot be tuned without a boss.
- step 13: WROTE `03-gameplay-systems.md`. Found: gold has no sink (the echo guards a currency that buys nothing), so it becomes the approved run-only shrine currency with sinks. Lamps and Astra ranks by milestone, not currency (keeps the 11-16 rejection of a meta-currency). Breath numbers proposed. Finisher share per class. Relics before more affixes (affixes are mostly stat bumps). Roster order: shield → archer → boss → flanker. Death rule challenged again.
- step 14: Found the Story Director's `12-boss-story-grave-claw.md` (origin A "the Owing One", recommended: the Owing Seat, rope = chosen binding, chain = the Company's; mid-fight the rope snaps; death D1 the kneel and a final blow; a torch-stamp beat offered as a mechanic). Its A explains the throne better than my B, so I changed my recommendation to A and aligned 05:
  - the tether is the rope, and the transition is the rope snapping (no longer chain anchors);
  - a phase 1 "tidy" idle as a learnable punish window;
  - the pillar stun becomes a torch stamp (one clip, story = mechanic);
  - the final kill is a kneel plus an untimed finisher prompt;
  - the back door is barred from inside (door animation change).
  The torch hazard I had cut stays cut; only its stamp-out beat survives. No file 11 (side-quest story) yet.
- step 15: WROTE `04-side-quests-mechanics.md`. One twist per kind (shrinking shrine ring, quiet rescue bonus, sight-line cache clues). The cave dungeon is replaced by a "Sealed place" kind (Astra as key) and an ambush at the falls. Placed list W1-W7 plus caches at the approved coordinates. Bounty at the Keep (11-30 delegation), not the Watchtower (11-28 amendment): a conflict for the owner. Likely dead zone at X 0.49-0.68 from my reading of the spots. File 11 (side-quest story) still absent; story hook slots left empty.
- step 16: Looked at `2026-11-29-world1-places-map.png` (hourglass map, two lobes and a waist; trail seed 3333; predates the city). It corrected my 04 dead-zone call: the waist already has a side-quest end; the real empty areas are the SE lobe and the NW interior (04 edited). WROTE `01-current-state-and-map-review.md`. Problem codes:
  - CLUSTER: Keep and Circle 140 m apart in the SW;
  - DEAD-SE, DEAD-NW;
  - WAIST: the most-walked stretch;
  - REPEAT: evenly spaced hills, a guess at one cause of the "copy-pasted" read;
  - SIGHT: plan the temple reveal at the ford;
  - PACE: move the goal to the city back gate;
  - LINEAR: the trail tree forces backtracking, so add cross-links;
  - SCALE: re-render the trail image with the city.
- step 17: WROTE `06-owner-decisions.md`: 28 numbered decisions, each with options and a recommendation; top 5 to answer first are 1, 6, 5, 2, 21. Story items (21, 22, 20) are cross-referenced to the Story Director's file 12; both directors recommend origin A and death beat D1.
- step 18: All six deliverables written (01-06). Open questions left for the coordinator's cross-check:
  - side-quest story (file 11) did not exist, so the 04 hook slots are empty;
  - the combined owner list (06 + 14) is still to be merged.
- Note on log order: step 08 below was written before steps 09-18; it records the coordinator's critical-thinking instruction.
- step 08 (coordinator, mid-run owner instruction): every deliverable gets a "Critical review" section: challenge assumptions incl. past decisions, 2+ real alternatives with trade-offs, a pre-mortem, grounding in real games, guesses marked as guesses. Boss: walk it attack by attack from the player's side, cut filler. Accepted; this shapes all six files.
