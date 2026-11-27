# NAGARA — Decision Log

Decisions made by the user that change or extend the original brief (`NAGARA_Claude_Code_Project_Brief.md`). The brief itself is left unedited, and **this log takes precedence where they differ.**

| Date | Decision | Replaces / affects | Notes |
|---|---|---|---|
| 2026-11-12 | **PC (Windows) first, mobile port later** | Brief §3 platform "Android and iOS", §13 targets, Phase 8 | The mobile port becomes a later phase after the PC game works. Android and iOS are still final targets. |
| 2026-11-12 | **PC rendering: Lumen + Nanite, port-aware** | Hardware targeting changed from Mobile/Scalable to **Desktop/Maximum** | Nanite meshes keep auto-generated fallback meshes for mobile. Lighting is set up separately for mobile at port time. Scalability presets must reach 60 FPS on a mid-range PC. |
| 2026-11-12 | Primary input: keyboard, mouse and gamepad | Brief §6.4 (touch layout) | The touch-control code stays in place for the port (`bForceTouchControls` to test on PC). |
| 2026-11-12 | Art direction: black, gold and emerald dark mythic fantasy (proposed) | Brief §17 open decision 5 | See `ArtDirection.md`. |
| 2026-11-12 | Phase gates are assessed on PC; phone profiling moves to the mobile port phase | Brief §15 Phase 2 and Phase 8 gates | Follows from PC-first. |
| 2026-11-22 | **Story Mode is built on the handcrafted route `Lvl_ForgottenForest`** (owner's choice; the open world `Lvl_ForestWorldV2` stays the Open World mode) | Story Mode map; menu entry is greyed COMING SOON until built | Story Mode chapter 1 uses the proposed 5 missions (Waking in the ruins, The camp, The sunken shrine, The Forest Guardian as a placeholder boss, Back at camp) and the proposed NPCs (Maren, Torvan, Ysa, Old Haddu, the hooded stranger), approved as working placeholders on 2026-11-22. The camp-as-refuge question and checkpoint banking stay OPEN. Story Mode hub: **a camp at the forest's edge** where the NPCs gather and missions start (owner's choice, 2026-11-22; option 1 of 3). Story Mode opens with **Awakening in the forest** (owner's choice, 2026-11-22): the hero wakes in the ruined forest with no memories and one clear goal. Names and the exact first objective are PLACEHOLDER until approved. Hub, NPCs, loot and character customisation are not yet decided. Placeholder NPC models until the owner has better ones. |
| 2026-11-16 | **Loot structure: relics plus survivors** (owner chose option A of three) | Extends brief §4.1 and §10, Story Bible §6.3; rejects a carried-home meta-currency (B) and rarity-tier gear (C) as the structure | **Run:** relics that change how moves work (not plain stat boosts), from bosses (pick one of three), elites, secrets and side quests, with a pool per biome; a small run-only currency spent at shrines mid-run, lost on death (§4.1 unchanged). **Permanent:** Astra upgrade levels, gear and story records, and survivors reunited at a refuge who each give a service. **Story follow-ups decided the same day** (Story Bible §2A.5): relics are the forest specialists' tools, and reunited survivors stay reunited when time returns. **Still OPEN:** why relics carry Astra, why reunions survive the loop and whether survivors remember, the refuge's identity, checkpoint banking, all names and numbers. Not implemented; Phase 6 is not approved. |

## Port-aware rules (so the mobile port stays possible)
1. Game logic never depends on Lumen, Nanite or Virtual Shadow Maps. They only affect visuals.
2. Physics stays capped by the physics budget manager. PC gets higher caps (console variables), and mobile gets lower ones via device profiles later.
3. Hero characters and enemies (skinned meshes, which Nanite doesn't cover) keep traditional LODs.
4. Every gameplay action stays routed through the `Do*` functions, so touch UI can drive it.
5. Profile on PC now. Profile on phones when the port phase starts.

## Performance targets (PC, provisional)
| Hardware | Target | Measured so far |
|---|---|---|
| Mid-range laptop (dev machine: Ryzen 7 6800H, RTX 3050 Ti 4 GB, 16 GB RAM) | 60 FPS at 1080p on "High" scalability (`scalability 2`) | Physics arena: ~110 FPS High, ~63 FPS Epic (`scalability 3`) |
| Minimum spec | To be set after profiling | — |

## Owner decisions, 2026-11-25 ("go with your recommendation")

The owner accepted the recommended option for each open point in the studio round 1 reports (`Docs/Plans/2026-11-25-studio-round1-*.md`). Status: APPROVED by owner. Nothing is built yet; each build step still follows the phase order in the brief.

| Item | Decision | Replaces / affects |
|---|---|---|
| Look | First step is the cheap mood pass (fog density and distance, teal/gold grading with vignette and bloom, sky haze, Astra and marker emissive fix, taller denser trees). No downloads. Pockets, trails and the tree download list come after, and the download needs owner approval first. | `Docs/Design/2026-11-16-dark-forest-look-design.md` (still needs its own sign-off on the pocket layout) |
| Story mission count | 6 missions: Waking in the ruins, The camp, The sunken shrine, The cold courtyard (optional, brings in the angry newcomer survivor), The Forest Guardian, Back at camp. | Replaces the approved 5 in the 2026-11-22 Story Mode entry above |
| First relic | A plain forest worker's survey tool with no Astra link. The Astra and specialist link stays OPEN. | Relic canon, Story Bible §2A.5 (OPEN item unchanged) |
| Forest Guardian | A territorial beast guarding something. Killing it or driving it off is neither good nor evil. | Mission 4 boss (placeholder) |
| Story death | Retry from the last checkpoint, nothing lost. The loop stays a mission 5 reveal. | Story Mode only; Open World run reset is unchanged |
| Return point after death | The camp. | Story Mode |
| Saving | Autosave at checkpoints and on quit, one slot. Starting this needs its own phase approval after the shell work. | Phase 6 (not yet approved to start) |
| Build order | Shell gaps first (pause, death screen with Retry, checkpoints, save), then `Lvl_Mission1`, then NPCs, relic and boss. | Playthrough plan |

Still OPEN (not covered by this decision): checkpoint banking, how Story Mode and Open World relate, objective guidance, the hooded stranger's purpose, the first loop hint, and who teaches the first fight.
