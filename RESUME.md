# Boss phase 2 resume
Done (all committed, nothing compiled or run, by order): NagaraBossRules.h (A5/A6, bands, desperation, adds, stun, second wind) + unit tests;
NagaraBoss.h/.cpp (transition, A5 charge + pillar stun, A6 spore + patches, desperation, looter adds, sweeps hit adds, torch gutter, rope stub, ResetForSecondWind);
NagaraCombatCheck rows (BossA5Idle..BossA6Blocked, BossTransition, BossTransitionAdds, BossAddWaves, BossSweepHitsAdds, BossScuttlePillar, BossDesperation);
NagaraMapGenerator: second wind hook at top of OnPlayerDied + BossSecondWindsUsed member.
Next: lead builds, runs Nagara.Boss.* tests and -NagaraCombatCheck -NagaraBossOnly, fixes compile errors.
Known problems: unverified compile; D1 kneel, torch stamp, flee clip, camera beats, potion refill left out.
