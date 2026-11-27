# Studio pass 1: merged proposal (6-mission chapter 1)

**Date:** 2026-11-25 · **Author:** producer · **Status:** PROPOSED. Design and planning only. No code, map, asset or existing file was changed. All story items are PROPOSED or PLACEHOLDER unless marked "APPROVED (owner 2026-11-25)". All names (Maren, Torvan, Ysa, Old Haddu, the hooded stranger, area names, landmarks) are PLACEHOLDER.

**Merges:** `2026-11-25-studio-round1-story.md` (story), `-levels.md` (levels), `-playthrough.md` (playthrough), `-look-gap.md` (look). **Binding input:** `Docs/Decisions.md`, section "Owner decisions, 2026-11-25". **Canon read:** `Docs/Design/2026-11-22-story-mission-1-waking-in-the-ruins.md`, `CLAUDE.md`.

Constants kept: 30 FPS cap (check floor 28 FPS), video memory under about 3.1 GB, emerald only for Astra and the player, gold the only bright accent, no real deities, nothing here settles an OPEN canon item.

---

## A. Owner decisions applied

All rows: APPROVED (owner 2026-11-25), source `Docs/Decisions.md` lines 32-41 ("Owner decisions, 2026-11-25").

| Decision | What it says | Where it lands in this proposal | Source line |
|---|---|---|---|
| Look | Cheap mood pass first (fog density and distance, teal/gold grading with vignette and bloom, sky haze, Astra and marker emissive fix, taller denser trees). No downloads. Pockets, trails, tree download list later; download needs owner approval first. | Section E | line 34 |
| Mission count | 6 missions: Waking in the ruins, The camp, The sunken shrine, The cold courtyard (optional, the angry newcomer survivor), The Forest Guardian, Back at camp. Replaces the approved 5. | Sections B, C, F | line 35 |
| First relic | Plain forest worker's survey tool, no Astra link. Astra/specialist link stays OPEN. | Mission 3 (B, C) | line 36 |
| Forest Guardian | Territorial beast guarding something. Kill or drive off is neither good nor evil. | Mission 5 (B, C) | line 37 |
| Story death | Retry from last checkpoint, nothing lost. Loop stays a mission 5 reveal. | D, F, G | line 38 |
| Return point | The camp (Story Mode). | D, F2, G2 | line 39 |
| Saving | Autosave at checkpoints and on quit, one slot. Needs its own phase approval after the shell work. | D step 1, F | line 40 |
| Build order | Shell gaps (pause, death screen with Retry, checkpoints, save), then `Lvl_Mission1`, then NPCs, relic, boss. | Section D | line 41 |
| Still OPEN (owner's own list) | Checkpoint banking, Story/Open World relationship, objective guidance, hooded stranger's purpose, first loop hint, who teaches the first fight. | Section G | line 43 |

---

## B. Chapter 1 at a glance (6 missions)

Hub = the camp at the forest's edge (Ember Camp, PLACEHOLDER). Rule for every mission: death gives no loop explanation (loop is first hinted in mission 5, see F1).

| # | Mission | Goal | Location | Enemies | Reward | End |
|---|---|---|---|---|---|---|
| 1 | Waking in the ruins (existing brief) | Wake with no memories, learn the moves, follow the first light to the camp | Broken Gate, Forge Yard, Bridge, Sealed Stone Gate | Tutorial dummy; 2 raiders at the bridge (raider + beast still open, G9) | Starter sword and cloth; small run-only currency drop; no relic | Arrive at camp, Maren calls him "stranger" |
| 2 | The camp (the overdue scout) | Find the missing scout Ysa and bring her back | Mossbank Trail: east watch post, trail, ford, Ysa's hollow, main pocket | First Shadow Warriors (raiders as filler until built), 1 smaller ambush on the way back | Ysa stays reunited; map table and watch fire at the camp | Haddu says the flooded store should not be left |
| 3 | The sunken shrine | Recover the specialists' store | Tarn bowl, waterfall ledge path, flooded root hall, shrine clearing | Archer or beast prelude; elite Demon Knight (warden placeholder until built) plus 2 fillers | First relic: forest worker's survey tool (APPROVED, no Astra link); Haddu's table opens | Haddu cannot finish the damaged record |
| 4 | The cold courtyard (OPTIONAL) | Persuade or help the newcomer survivor to come to camp | River gorge approach, ruined family compound | Archer on the roofline plus raiders; hold the gate | Second survivor stays; camp garden (food/healing supply) | Tension at camp; Torvan raises the east valley |
| 5 | The Forest Guardian (placeholder boss) | Open the east route past the territorial beast | Guardian valley: one cascade, two terraces, exit pocket | Small gauntlet (beasts or raiders), then boss (needs a four-legged model and rig, none exist) | Choice of three relics (approved boss rule); route to next region; Torvan offers repairs | Valley opens; first loop hint (F1, G1) |
| 6 | Back at camp | The camp holds its first small meeting | Camp only | Optional short night defence (3 fillers), no boss | Chapter 1 permanent unlock; lit hearth; chapter-end card | Fire talk, hook to chapter 2 |

Player-time estimate (from the levels report's per-area figures, re-summed, PROPOSED): about 60-80 min first play, mission 4 included, optional pockets excluded. The levels report's 90-110 min was for 7 missions.

---

## C. Level plan per mission

General rules kept from the levels report: hard corridors with saddles, pockets 40-70 m with 2-3 openings (6-10 m), one landmark per area visible from the previous area's last 60 m, a local light in every combat pocket, quiet-teach-test-reward-rest pacing, no two combat pockets back to back without 60 s of walking or a checkpoint. Budgets: at most 3-5 enemies alive per area, 2 attackers at once, one waterfall per view, one mist emitter, no volumetric fog inside interiors. A lantern-post checkpoint before each fight group and after each reward (soft), the camp fire is the hard one.

### Hub: Ember Camp (reused from the levels report, one change)
- One 45 m clearing, fire circle, tent row, work corner with smith bench (Torvan moves here after mission 1; see F7), overlook ledge S (optional, 20 s). Exits: W arrival arch, E departure trail.
- Landmark: the lantern tree. Checkpoint: the fire (hard).
- Growth per story table: after M2 map table and second watch fire; after M3 Haddu's table; after M4 garden; after M5 forge repairs; after M6 everyone at the fire.
- Change: the hub is no longer enemy-free; mission 6 adds an optional night defence (3 fillers, camp lights on, attack tokens 2). Outside that, no combat.

### Mission 1: Waking in the ruins (levels 1a-1d, unchanged)
| Area | Placeholders | Checkpoint | Landmark |
|---|---|---|---|
| 1a Broken Gate | arch, cold hearth, cart, child's toy, fallen log (jump), first light (lantern, fire or other: G9) | wake point | the first light, 80-100 m east |
| 1b Forge Yard | forge pocket, training dummy, Torvan at anvil, tutorial prompts (attack, block, dodge; existing `ANagaraTutorial`) | lantern post at forge | forge smoke column |
| 1c Bridge | plank bridge (new), 2 enemies, west bank clearing, east pocket | west bank post | camp lantern-tree glow ahead |
| 1d Sealed Stone Gate | ravine pocket, 300 kg stone, plate, gate (all exist), grove trail to hub arch | post before ravine; gate stays open | gold seam in the gate |
- Shrine is NOT in mission 1 (F5). Built on the existing route first; no carved valleys or pockets required.

### Mission 2: The camp (Mossbank Trail)
- Areas: hub east arch as the watch post, winding trail 15-20 m wide, ford, saddle, Ysa's hollow (a small cliff hollow, built from the levels report's optional pocket A, the hunter's camp, promoted onto the critical path), main pocket (Mossbank clearing 45 m, ruined waystone), ridge overlook with a tarn mist plume.
- Placeholders: scout markings (notched post, cairn, fence repair), waystone (obsidian placeholder), Ysa NPC, hooded stranger glimpse (PROPOSED, G2).
- Checkpoints: hub exit, ford, after the main fight. The escort back reuses the same trail with a short ambush at the ford.
- Landmark: the waystone, then the tarn mist plume (points to M3). Difficulty 2.

### Mission 3: The sunken shrine (Tarn Shrine, first waterfall, first interior)
- Areas: ridge descent, tarn bowl (30 m pool, wadeable rim), north-cliff waterfall (thin, 6-8 m) with a ledge path along and behind it, flooded root hall (the Hollow Cliff cave piece from the levels report, merged here: short interior 30-60 m, no outdoor foliage, fog off, 1-2 point lights), shrine clearing and workbench with half-written record.
- Placeholders: root-braced stonework, culvert, water channel, weight-gate or stone-push puzzle in a second form (reuses stone/plate/gate), elite arena, survey-tool pickup.
- Prelude: one Archer on a ledge (from the dropped gorge) so the elite is not a surprise.
- Checkpoints: descent, tarn rim, hall entrance, shrine (before the fight and after). Optional under-falls ledge pocket (Shadow Warrior plus small cache) kept as the chapter's one optional pocket.
- Landmark: waterfall mist and sound from the ridge, shrine cone hill in fog. Difficulty 3.
- Performance: first waterfall and first interior in the project. Build each alone and measure before content (D step 5).

### Mission 4: The cold courtyard (OPTIONAL; gorge approach plus compound)
- Areas: river gorge approach trail 18 m wide (the levels report's cliff-foot gorge, cave dropped), the compound: ruined family courtyard 45 m (shared courtyard, low table with a left meal, repaired door, shrine bench with a child's toy), gate, roofline for the archer. The compound is the levels report's optional "sunken courtyard" pocket C, promoted to a full area; its Sorcerer is dropped (not built, needs ground indicators).
- Placeholders: survivor NPC (a woman and her grandfather, unnamed), snares and walls, gate.
- Checkpoints: gorge start, courtyard gate. Walk about 3 min plus a held-out fight. Difficulty 3.
- Landmark: a lit shrine bench lantern visible down the gorge. If skipped, nothing downstream breaks (F3).

### Mission 5: The Forest Guardian (Guardian valley, from Drowned Terraces)
- Areas: valley entry with territory marks (scratched bark, nests, an untouched fence, a collapsed bridge as a fallen pillar), terrace 1 = gauntlet pocket (shallow flooded steps, 30 m), one 3-6 m cascade (the second cascade and terrace 3 are dropped), terrace 2 = boss arena (colonnade, obsidian pillars as cover, 40 m), exit pocket at the former terrace 3 spot (quiet pocket, see hint placement F1).
- Choice before the boss without a UI popup: sneak the ledge along the cascade or confront; either way a fight happens, the choice changes the arena (levels and story agree).
- Checkpoints: valley entry, between terraces (before the gauntlet), boss door (no post inside the boss fight; phases below half health are the safety valve), exit pocket (most important: a death at the hint must not replay the pack).
- Landmark: gold-trimmed colonnade pillars seen from the entry. Hooded stranger on the far ridge (PROPOSED, G2). Difficulty 4.
- Performance: one cascade in view at once (the report's worst case of two is removed).

### Mission 6: Back at camp
- Area: the hub only. Beats: optional night defence, fire talk (each of Maren, Torvan, Ysa, Haddu and, if mission 4 was done, the newcomer, gets one sentence), brief answer from the hero, hook (Haddu's record, second store or the stranger: G2).
- Checkpoint: the fire. Chapter-end card then Continue to camp, Start an Open World run, or Return to title (playthrough report; Open World relationship is G5).

### Level pieces dropped or merged
| Levels-report piece | Fate |
|---|---|
| Missions 1-7 structure | Cut to 6; M2 Mossbank, M3 Tarn, M5 reuse areas; "Gate of the fallen" and "Obsidian causeway" removed from chapter 1 |
| Mossbank optional pocket A (hunter's camp) | Promoted to Ysa's hollow (critical path) |
| Hollow Cliff cave (M4) | Merged into mission 3 as the flooded root hall; the cave stays the single interior piece to build and measure |
| Cliff-foot gorge, fisher's ledge | Gorge becomes mission 4's approach; fisher's ledge dropped |
| Drowned Terraces (M5) | Becomes the Guardian valley: terraces 1 and 2 kept, cascade 1 kept, cascade 2 and terrace 3 dropped; the colonnade is the boss arena |
| Obsidian Causeway and gatehouse (M6) | Dropped from chapter 1, parked for chapter 2 |
| Optional pocket C (sunken courtyard, Sorcerer) | Promoted into mission 4; Sorcerer dropped |
| Gate Yard arena (M7) | Dropped; its "boss arena with pillar cover" role is taken by terrace 2 |
| Fillers for unbuilt enemies | Raider filler marked PLACEHOLDER until each exists (levels report rule) |

---

## D. Playthrough and build order

Each step is testable alone; the owner's order is kept, with missions 2, 4, 6 slotted in (PROPOSED). Phase moves need owner approval.

0. **Owed checks first (before any new work).**
   - **C51:** hero arm-clearance check (the idle/hands fix written, still unverified). Run with `-NagaraHeroQAShots`, look at the screenshots.
   - **C52:** Vajra Breaker Astra check on `Lvl_AstraArena`: it failed once, then passed 4 runs, cause not found. Repeat several times.
   - Also owed: full unit suite and Blueprint compile (CHANGELOG, still owed). Log any new skipped check in `Docs/OpenChecks.md`.
1. **Shell gaps** (playthrough report, shortest path 1-3): pause menu, death screen that waits for input with Retry (last checkpoint) and Return to Title, Story checkpoints (extend `CombatCheckpointVolume` with a `Nagara*` class; the template is not edited), mission and objective state with a guide light and one-line objective. **Save is held here:** the owner's decision says it needs its own phase approval (Phase 6) after the shell work.
2. **Look: mood pass** (section E), run alongside or just after step 1 so later maps are judged under the final mood. No downloads.
3. **`Lvl_Mission1`:** mission 1 route (1a-1d) plus the hub camp on existing pieces; wire Story Mode on the mode screen (it is a greyed placeholder today). Camp layout is handcrafted.
4. **NPCs and dialogue:** Maren and Torvan first (placeholder models), then Ysa and Haddu; minimal dialogue, no script written here.
5. **Mission 3 pieces and relic:** build the waterfall and the root-hall interior alone, measure, then the elite, the relic pickup and Haddu's table. Mission 2 (trail, Shadow Warrior or raider fillers, Ysa escort) is built before this because it precedes it in play.
6. **Mission 4** (optional, cheapest to cut), then **mission 5:** guardian valley, gauntlet, then the boss (blocked on a four-legged model and rig: record as a risk, owner to approve any asset source).
7. **Mission 6 and chapter-end card:** night defence, fire talk, unlock, Continue/Open World/Title card.
8. **Phase 6 save** when approved: autosave at checkpoints and on quit, one slot (current mission, last checkpoint id, flags, difficulty). Resume goes to the last checkpoint, never mid-fight.

Not covered by any report and left out: audio, music, first-launch splash and safety notice (playthrough checklist item 6, MISSING), difficulty first-start pick. They are noted so they are not forgotten; add to `Docs/OpenChecks.md` if the owner wants them tracked.

---

## E. Look plan

Mood pass (APPROVED first step; cost S each, no downloads). Profile numbers in `NagaraBiome.cpp` and the post-process volume in `ApplyAtmosphere` only. Compare with `-NagaraSeed=N` so differences are the look, not the map.

| Order | Fix | Notes |
|---|---|---|
| 1 | Fog density and distance, Highland first | Raise ground-level fog, add a far distance so the horizon fades to teal at about 150-250 m, Highland matches Deepwood's darkness, sun warm gold and lower, sky-light low |
| 2 | Grading | Teal shadows, gold highlights, vignette about 0.4, bloom threshold so gold trim blooms and grass does not, fixed exposure range |
| 3 | Taller, denser trees along the route (step A) | Trunks closer and narrower within 30-40 m of the route; PLACEHOLDER |
| 4 | Sky haze plus Astra and marker emissive fix | Lower sky blue, raise haze; L4 ground marker to gold unless it is a true Astra cue; emerald stays only on Astra and the player |

Afterwards, only in this order: (a) review screenshots and the 28 FPS floor; (b) the owner approves the CC0 tall-tree download list (conifers or tall hardwoods, 4K with LODs; no download before approval); (c) trail painting with edge clutter (needs the closed-world path work); (d) pocket rings, obsidian and gold material, canopy-shadow layer, hero rim light and sword socket (C44). The pocket layout in `Docs/Design/2026-11-16-dark-forest-look-design.md` still needs its own owner sign-off. Waterfall and cave pieces are tied to missions 3 and 5 (section D).

Risks: darkness hurts readability of enemies, red tells and black armour, so check a combat shot after each pass; volumetric fog is the most expensive item (lower resolution before cutting trees); 4K tree sets cost memory on 4 GB (LODs, instancing); pockets keep two walkable openings.

---

## F. Conflicts

### Resolved
| # | Conflict | Resolution | Source |
|---|---|---|---|
| R1 | Mission count: story 6, levels 7, playthrough 5 | 6, per owner. Levels re-cut (section C); playthrough's 5-mission table superseded | Decisions line 35; story section 2; levels section 1; playthrough section 2 |
| R2 | Relic placement: the 2026-11-23 map plan puts the shrine and an elite in mission 1 | Shrine and first relic in mission 3 (story and mission 1 brief). Levels report already moved it (F5 of its own) | Mission 1 brief "Rewards"; story M3; levels section 3 shrine note |
| R3 | Boss mission number: Decisions row says "Mission 4 boss" but the 6-mission list puts the Guardian at mission 5 | Guardian is mission 5 (the named list wins). The row's number is stale: the owner may want it corrected (this pass does not edit it) | Decisions lines 35 and 37 |
| R4 | Hub enemy-free (levels) vs night defence in "Back at camp" (story) | Hub stays safe except an optional short night defence in mission 6 | Levels section 2; story M6 |
| R5 | Torvan at the forge yard in mission 1 only (levels) vs at the camp forge in mission 2 (story) | Forge yard in mission 1; at the camp from mission 2 (levels recommended the hub) | Levels decision 7; story M2 |
| R6 | Two cascades in one terrace area (levels, worst FPS case) | One cascade in mission 5; second dropped | Levels section 7 |
| R7 | First elite: warden or Demon Knight | Warden placeholder now, swap when Demon Knight exists | Levels decision 3 |
| R8 | First reunited survivor: playthrough says at the end, story says Ysa in mission 2 | Ysa in mission 2; survivors stay reunited (APPROVED CANON) | Story M2; playthrough section 3 |
| R9 | Levels report's checkpoint wording ("back to the last post") vs mission 1 brief ("wake point") | In mission 1 before the camp is reached, wake point or last post both work (the camp is unreachable yet); see F2 for after | Mission 1 brief acceptance; levels decision 2 |

### Flagged (owner or director input needed)
| # | Flag | Why it is not decided here | Source |
|---|---|---|---|
| F1 | **First loop hint.** Canon says mission 5. The story report put it in mission 6 (its own Decision 5, and its text says "as the mission 1 brief says", which is a mismatch). The levels report put it in mission 5. In the old 5-mission list mission 5 was "Back at camp"; in the 6 cut it is the boss. | The mission 1 brief says "the first hint comes in mission 5" and Decisions line 38 repeats "a mission 5 reveal", so the number is binding and mission 6 would break it. The mission number now points at a different mission than when the brief was written, so the owner should confirm the intent. Recommend: mission 5, as a quiet physical clue in the exit pocket after the boss (no NPC memory, nothing says who remembers). Content and form stay OPEN (G1). Missions 1-4 and 6 carry no new loop clue. | Mission 1 brief "Canon"; Decisions lines 38, 43; story section 7 D5; levels section 7 |
| F2 | **Death return point and Retry.** Decisions has both "retry from last checkpoint" and "return point: the camp". The mission 1 brief says death returns to the wake point. | Two different behaviours. Needs the owner to say which applies where (G2). Camp-as-refuge and checkpoint banking are OPEN in canon. | Decisions lines 38-39, 43; mission 1 brief; playthrough section 2 |
| F3 | **Optional mission 4 leaves gaps.** Story: Torvan's lead-in to mission 5, the garden gain, the mission 6 fire line and "second survivor" all come from mission 4. | If skipped, mission 5 needs another giver (the camp together, per story) and mission 6 needs a no-survivor variant. This is story wording, so it is not written here (G3). | Decisions line 35; story M4-M6 |
| F4 | **Hooded stranger.** Appears at missions 2, 3, 5 in the story report. Purpose, side and identity are OPEN. | The owner has not chosen. No exposition, no identity hints. Not an approved canon fact. | Decisions line 43; story Decision 4 |
| F5 | **Saving vs "shell gaps first".** The build order lists save among the shell gaps but the saving decision says it needs its own phase approval. | Step 1 builds pause, death screen, checkpoints. Save waits for the Phase 6 go-ahead (brief rule: moving between phases needs approval). | Decisions lines 40-41; playthrough section 2 |
| F6 | **Camp-as-refuge, checkpoint banking, who remembers.** Not settled by any report or decision. | OPEN canon items, labeled so. No NPC reacts as if remembering a death. | Story section 5; Decisions line 43 |
| F7 | **Map split.** The 2026-11-23 plan folds missions 1-3 into one `Lvl_Mission1`; the levels report chains stretches through a hub. | A technical choice (one map with stretches vs several maps) for the technical director. This proposal assumes `Lvl_Mission1` = mission 1 plus hub. | Playthrough section 0; levels section 0 |
| F8 | **Approved-canon impact.** Cutting five to six missions changes an owner-approved list; the owner made that choice. Nothing else here changes approved canon: relic stays plain with Astra link OPEN; Guardian stays unexplained; kingdom name, fall, loop cause, identity remain OPEN. | Logging the changes in the Story Bible summary is the owner's step (story section 8). | Decisions line 35 |
| F9 | **Look doc sign-off.** The pocket layout still needs its own approval, and any tall-tree download needs approval first. | Brief rule: ask before any download. | Decisions line 34 |

---

## G. Open owner decisions (not covered by 2026-11-25)

1. **First loop hint: placement and form.**
   - A. Mission 5, small physical clue in the exit pocket (the fire lit before the player lights it, an item he never put down). **Recommended:** meets the brief's number and keeps who-remembers OPEN.
   - B. Mission 6 fire scene (reads as the original intent if "Back at camp" was meant). Needs the owner to amend the brief's number.
   - C. Mission 5, NPC line that reads two ways ("you came back"). Risks implying memory.
2. **What "return after death" means.**
   - A. Retry puts him at the last checkpoint inside the mission; the camp is where he returns when he abandons a mission or after finishing one. **Recommended:** fewest repeat walks, loop stays unexplained.
   - B. Every death returns to the camp (story report's recommendation after mission 2). More walking, strongest "camp is the anchor" feel.
   - C. Always the wake point of the current mission (mission 1 brief wording).
3. **Mission 4 dependencies.**
   - A. Optional; mission 5 comes from the camp together, mission 6 has a variant if skipped. **Recommended.**
   - B. Required in practice (always offered, same rewards).
   - C. Cut it for the first release (drop to 5 playable missions plus camp).
4. **Hooded stranger.**
   - A. Never explained in chapter 1; a watcher who leaves a mark. **Recommended.**
   - B. A frightened specialist survivor.
   - C. Recognises the sword or forehead mark (hints at identity; needs owner care).
5. **Story Mode and Open World relationship.**
   - A. Open World available from the start, Story recommended first. **Recommended.**
   - B. Open World locked until chapter 1 is done.
   - C. Story only for now.
6. **Checkpoint banking (OPEN canon).**
   - A. Story keeps everything; Open World loses run-only items. **Recommended.**
   - B. Bank at the camp only.
   - C. Bank at every checkpoint.
7. **Who teaches the first fight.** A. Torvan at the forge **(Recommended)**; B. Maren; C. a training dummy only.
8. **Objective guidance.** A. Guide light plus a one-line objective **(Recommended)**; B. compass marker; C. text only.
9. **Mission 1 placeholders.** What the first light is (lantern / fire / other, recommend lantern); whether the first two enemies stay raider + beast (recommend two raiders until a beast model exists); whether Maren says "stranger" (recommend yes).
10. **Look follow-ups.** Highland: keep rocky but dark (recommended) or join the forest look. Darkness floor: enemies and red tells readable in a combat shot (recommended; owner judges from screenshots). Tall-tree download list: approve after the mood pass shows what stand-ins can carry (recommended).
11. **Missing boss model.** The Forest Guardian needs a four-legged model and rig. Options: A. approve a download or Meshy/own-model route, listed for approval; B. reuse the existing raider rig scaled up as a placeholder; C. cut the boss for the first release. Recommended: B until the owner approves a source.

---

## H. Acceptance checks per build step

All use existing checks; no new tooling. Shortcuts from `CLAUDE.md`: `Nagara/Tools/build_and_test.ps1 -Tests Nagara`, `Nagara/Tools/run_game.ps1`; run from PowerShell. Screenshots shrunk to 1024 px, at most 6 per pass. Every step ends with a `CHANGELOG.md` entry and any skipped check added to `Docs/OpenChecks.md`. Where no scripted check exists, the check is a hands-on test in the running game and the result is reported plainly.

| Step | Checks | Pass |
|---|---|---|
| 0 Owed checks | C51: `Lvl_ForestRun` (or the hero QA level) with `-NagaraHeroQAShots`, look at the shots. C52: Astra check on `Lvl_AstraArena`, repeated 5+ runs. Full unit suite, `CompileAllBlueprints` | Hands not through the torso; Breaker hits and pushes every run; suite and compile clean |
| 1 Shell gaps | Build + unit tests + Blueprint compile. Hands-on: pause and resume, die with Retry returning to the checkpoint, Return to Title. `-NagaraCombatCheck` and `-NagaraRouteCheck` still pass (no regression) | Death screen waits for a button; no run reset in Story |
| 2 Mood pass | `-NagaraMapCheck` (read `NAGARA_ATMOS`, FPS and `NAGARA_MEM` lines) with a fixed `-NagaraSeed=N`; shots at L1 start, L1 forest, L3 start, L4 plus one `-NagaraCombatCheck` shot | At least 28 FPS, video memory under about 3.1 GB, Highland no longer tan, red tells still readable |
| 3 `Lvl_Mission1` | `-NagaraRouteCheck` on the new map; `-NagaraShot` for wake, bridge, camp; `-NagaraRunCheck` not relevant. Run enemy-AI scenes several times | Wake to camp walkable with no softlock; gate opens and stays open; mission 1 brief acceptance list passes |
| 4 NPCs and dialogue | Build and tests; hands-on talk to each NPC; route check still passes | Interaction does not break combat or the route check |
| 5 Mission 2 and 3 | `-NagaraCombatCheck` on the pack and the elite arena (several runs); frame check at the waterfall and the root hall (build and measure each alone first); hands-on relic pickup | At least 28 FPS in each; no pop-in as stretches load; relic recorded, plain tool, no emerald glow |
| 6 Missions 4 and 5 | Combat check on courtyard ambush and the boss, repeated; frame check with one cascade; screenshots of arena, landmark, fight | Boss has clear tells; 2 attackers at once at most; exit pocket checkpoint holds |
| 7 Mission 6 and end card | Hands-on full play-through of chapter 1 from the title, no help; map check on the hub | Chapter completes with no softlock; end card choices work |
| 8 Save (after Phase 6 approval) | Hands-on: quit mid-mission, Continue resumes at the last checkpoint; tests and compile | Resume never mid-fight; settings kept |

Not in these checks and noted plainly: audio and music, first-launch setup screens, packaged-build performance on the 4 GB card (see release roadmap, packaged build is a later phase).
