# Nagara project state · 14 December 2026

**World 1 is the active vertical slice.** A Windows development package exists in the project records, and newer editor builds have a functioning first boss phase, fixed World 1 trails and sites, and local playtest logging. The latest World 1 map check passed 28 of 29 stages. Sightlines remains the repeatable failure. The current slice still needs a manual playthrough from the title to a boss kill or death and a package that incorporates the later changes.

## What the graph and project show

I queried the December 8 Graphify export for combat, character, map generation, story, run progression and canon. The report lists 35,872 nodes and 78,438 edges, with roughly 13% inferred. I used source files, the December 12 changelog and December 13 run artifacts for changes made after the export. The Graphify HTML tab was unavailable in the browser surface, so I used the same export through Graphify CLI. The graph still indexes the parked EngineWire plugin and predates the new playtest subsystem.

| Area | Current implementation |
| --- | --- |
| World and traversal | `Lvl_ForestWorldV2` is the main open-world map. `ANagaraMapGenerator` coordinates level build, terrain, forest scattering, streaming and mission sites. The world definitions supply a fixed trail and site seed per world. Per-run loot variation remains. World 1 has branching trails, camps, landmarks, a hill city, the temple and the boss hall. Other world layouts exist, with further development deferred behind World 1. |
| Combat and animation | `ANagaraCharacter` drives the hero and `UNagaraCombatComponent` owns combat state, hits and Astra casts. The playable kit includes light, heavy and charged attacks, block and perfect block, dodge, posture, finishers, four Astras and hard lock. Raiders have per-attack timing data and Warden tuning. Later passes added armed attacks, blade arcs, and gait and idle changes. Owner review of animation, attack readability and the lock marker remains open. |
| Boss | `ANagaraBoss` implements the placeholder Grave-Claw Scuttler's first phase. Crossing the entrance plane closes the seal and wakes the boss. Its death opens both passages. The automated check begins inside the hall, so the walk from the street into the hall and in-hall camera framing still need manual verification. Phase 2, adds and second wind remain later work. |
| Run and progression | `UNagaraRunSubsystem` handles level advancement, death loops, carry effects, boons and inventory. The latest check exercised camp rewards, item drops, equipping, stash, keeping one item on death, carrying buffs into level 2, and resetting temporary power on a death loop. `UNagaraStorySubsystem` separately tracks story checkpoints, flags, heard lines and reunited survivors. Camp NPC services, specialist relics as fully playable content, and the planned progression expansion remain open. |
| Game shell and local QA | The project has a title screen and mode selection, pause, settings, loading, death and boon screens. `UNagaraPlaytestLog` records local session and level lifecycle events, deaths and stuck events, and labels automated rows. The repository-root `Tools/playtest_summary.py` is the summary entry point. Three stuck-rule unit tests passed. At inspection, the playtest files and player-controller edits were working-tree changes on top of `d99dcf8`. A packaged shell and gamepad walkthrough remains owed. |
| Canon | NAGARA is an original, mythology-inspired forest kingdom. The Great City grew around the Tree of Life and the kingdom was governed through a generational covenant. The memoryless warrior bears a black greatsword and emerald Astras. Death loops, reunited survivors persist, and the approved ending direction is breaking the Yuga cycle. The living story bible and recorded owner choices determine canon. The proposed character sheets, barks, shrine stories and ambient life are design material. |

## Verification evidence

| Evidence | Result |
| --- | --- |
| World 1 MapCheck, December 13 at 05:10 IST | **28/29.** Sightlines failed at 27.5% of 592 rays beyond 100 m against a 20% limit, with a 600 m longest ray against a 400 m limit. Layout took 4,829 ms. NavReach was 10/10, perf was 30/30/30 FPS, and VRAM peaks were 2,330 MB and 2,002 MB across the two loops with zero over budget. CityFight and all three boss checks passed. |
| Adjacent December 13 MapCheck | **27/29.** The same Sightlines failure and a 5,462 ms Layout failure. CityFight has also missed at close range intermittently in earlier runs, per OpenChecks C106. |
| December 12 focused terrain verification | **51/51** across Plan, Terrain, Hills, Trails, Shape and Layouts. The natural relief improved the open-ray share from 52.6% to 27.5% while preserving the checked navigation paths. |
| Local playtest logging | **3/3** `Nagara.Playtest.Stuck` tests passed in the saved log. Saved lifecycle rows are from automated checks. Manual behavior and telemetry for a real playthrough remain unverified. |
| December 9 Windows development package | **24/25** recorded for the packaged World 1 map check, with first-build Layout failing. The title booted. This package predates hard lock, the first boss phase and the newest terrain and logging changes. The 20-minute packaged playthrough, trail preset in the cooked game and repeat package checks remain owed. |

I reviewed saved test evidence for the game state. This session's live checks targeted the editor MCP connections.

## Editor connections and skill import

| Codex server | Configuration and live result |
| --- | --- |
| `nagara-unreal` | Uses Epic's built-in Unreal MCP, already enabled for the editor in `Nagara.uproject`. Registered in Codex at `http://127.0.0.1:8000/mcp`. The Nagara editor booted with `-ModelContextProtocolStartServer`. Its protocol handshake and four tool-discovery and dispatch entries responded. To start the listener in an ordinary editor session, run `ModelContextProtocol.StartServer 8000` in the Unreal console. [Epic Unreal MCP documentation](https://dev.epicgames.com/documentation/unreal-engine/unreal-mcp-in-unreal-editor) |
| `nagara-blender` | Uses the existing community MCP for Blender add-on with a pinned `mcp-for-blender==2.2.6` stdio bridge and client telemetry disabled. The live add-on reported protocol 16 on Blender 5.2.3 LTS. Codex's bridge listed nine tools and successfully read the startup scene. This uses loopback port 9877, leaving the default port 9876 available for the separate Blender Lab extension. In future Blender sessions, set the community add-on's panel port to 9877 and start its server. [MCP for Blender documentation](https://github.com/ahujasid/mcp-for-blender) |

Both registrations are in the user-level Codex config and are loaded when Codex starts a new MCP session. The smoke tests used the configured transports directly. The existing tools in this open conversation were established before the install.

The project now has 120 skill bundles, including 118 copied and verified against their source and the two existing Nagara bundles. I scanned 238 accessible Nagara Claude log files. The inventory records skill references and the source of each imported bundle. Claude-only integrations and the unavailable Claude API bundle are itemized there. Some copied plugin instructions still depend on Claude-specific integrations.

## Sources

- [Graphify report](../graphify-out/GRAPH_REPORT.md) · [Interactive export](../graphify-out/graph.html) · [Graphify JSON](../graphify-out/graph.json) · [Saved state query](../graphify-out/memory/query_20261214_161029_e772a25c_what_is_the_current_nagara_game_state_after_checki.md)
- [Project changelog](../../CHANGELOG.md) · [OpenChecks](../../Docs/OpenChecks.md) · [Owner decisions](../../Docs/Decisions.md) · [Slice plan](../../Docs/Design/2026-12-08-design-round/02-next-plan.md)
- [Story bible](../Narrative/NAGARA_Master_Story_Bible_Claude_Code.md) · [Approved kingdom decisions](../Narrative/PHASE_A_KINGDOM_DECISIONS.md)
- [Latest World 1 check](../Saved/Profiling/NagaraMapCheck_20261213_051017.csv) · [Earlier World 1 check](../Saved/Profiling/NagaraMapCheck_20261213_050426.csv) · [Playtest test log](../Saved/Logs/PlaytestTests.log)
- [Skill inventory](NagaraSkillInventory-2026-12-14.md)
