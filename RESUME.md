# Side missions resume (branch claude/swarm-missions)

Done (committed): pure rules + unit tests (World/NagaraSideMissionRules.*, Tests/NagaraSideMissionTests.cpp); actors, nagara.Mission command, -NagaraMissionCheck (World/NagaraSideMission.*); hook in NagaraMapGenerator.cpp (include + SpawnAll call).
In progress (advisor review fixes, nothing compiled yet):
- rename shadowing: SpawnAll local Terrain -> TerrainActor; SpawnWave(int32 Wave) -> InWave in header
- prefix anon-namespace helpers (Flat, MissionCommand, test aliases S/E/ExpectEq)
- console cmd: use CreateLambda(&Fn); EndPlay guard Reason==Destroyed
- check: count reward via members stored by GiveReward (not loot actors); PlaceHero should call Terrain->UpdateAround; re-place hero ~1.5 s after teleport; heal hero in check
- objective line only while Active; restore on Failed too; drop cache Found objective
Next: report. Lead must add TEXT("NagaraMissionCheck") to Combat/NagaraCLI.h CheckSwitches.
Known: bounty/shrine use trail-end sites (no Keep/StoneCircle landmark link verified); no portcullis, red-ring slam, hold-to-free, boon pick, visible ring (debug draw only).
