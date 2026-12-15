# Polish helper resume (branch claude/swarm-polish)
All 7 items done and committed; nothing compiled or run (lead does that).
1 shrine ring: instanced ground segments (NagaraSideMission ShowRing/HideRing)
2 minimap + Tab map mission marks (NagaraHUDArt DrawMissionMark; hollow/solid/dot triangles)
3 sites: NOT moved. Raiders' Keep is not in code; the Stone Circle is only a land-plan landmark point (Landmark trail end, keep-clear zone from sites).
4 captive: Manny + MM_Idle via SetNpcCharacter (no bound or kneel clip exists)
5 boss D1: ENagaraBossState::Kneeling, BeginKneel, KneelTimeout 20 s, DropMask
6 second wind: refills HealthPotion to ItemTuning.MaxCarry (NagaraMapGenerator.cpp, 4 lines)
7 Blender: Nagara/Tools/Blender/build_looter_props.py; run: blender -b --factory-startup --python it -- <out> both --render
  outputs in Downloads/Blender/Swarm/props (old ones in props/_old, scratch in props_v2)
