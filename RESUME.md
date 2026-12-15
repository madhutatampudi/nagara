# Side missions resume (branch claude/swarm-missions)

Done (committed): pure rules + unit tests (World/NagaraSideMissionRules.*, Tests/NagaraSideMissionTests.cpp); actors, nagara.Mission command, -NagaraMissionCheck (World/NagaraSideMission.*); hook in NagaraMapGenerator.cpp (include + SpawnAll call).
Review fixes applied (shadowing, prefixes, CreateLambda, EndPlay guard, reward counts, settle after teleport, objective only while Active). Nothing compiled.
Next: report. Lead must add TEXT("NagaraMissionCheck") to Combat/NagaraCLI.h CheckSwitches.
Known: bounty/shrine use trail-end sites (no Keep/StoneCircle landmark link verified); no portcullis, red-ring slam, hold-to-free, boon pick, visible ring (debug draw only).
