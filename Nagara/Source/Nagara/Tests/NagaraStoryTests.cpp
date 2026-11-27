// NAGARA - unit tests for Story rules, CLI guardrails, Enemy coordinator tokens, telegraph timing, posture, and Boons.

#include "Misc/AutomationTest.h"
#include "NagaraCLI.h"
#include "NagaraEnemyRules.h"
#include "NagaraStoryTypes.h"

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FNagaraCLIFlagsTest, "Nagara.Story.CLIFlags", EAutomationTestFlags_ApplicationContextMask | EAutomationTestFlags::EngineFilter)
bool FNagaraCLIFlagsTest::RunTest(const FString& Parameters)
{
	// Reproduction seeds (-NagaraSeed=N) must NEVER suppress UI screens or death modals in play!
	TestFalse(TEXT("-NagaraSeed alone is not an automated check"), NagaraCLI::IsAutomatedCheck(TEXT("-game -NagaraSeed=1234 -windowed")));
	TestTrue(TEXT("-NagaraCombatCheck is automated"), NagaraCLI::IsAutomatedCheck(TEXT("-game -NagaraCombatCheck -NagaraSeed=1234")));
	TestTrue(TEXT("-NagaraMapCheck is automated"), NagaraCLI::IsAutomatedCheck(TEXT("-game -NagaraMapCheck")));
	TestTrue(TEXT("-NagaraTutorialCheck is automated"), NagaraCLI::IsAutomatedCheck(TEXT("-game -NagaraTutorialCheck")));
	TestTrue(TEXT("-NagaraStoryCheck is automated"), NagaraCLI::IsAutomatedCheck(TEXT("-game -NagaraStoryCheck")));
	TestTrue(TEXT("-NagaraUIShot is automated"), NagaraCLI::IsAutomatedCheck(TEXT("-game -NagaraUIShot")));
	TestTrue(TEXT("-NagaraBenchmark is automated"), NagaraCLI::IsAutomatedCheck(TEXT("-game -NagaraBenchmark")));
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FNagaraEnemyRulesTest, "Nagara.Combat.EnemyRules", EAutomationTestFlags_ApplicationContextMask | EAutomationTestFlags::EngineFilter)
bool FNagaraEnemyRulesTest::RunTest(const FString& Parameters)
{
	FNagaraTokenConfig Cfg;
	Cfg.MaxAttackTokens = 2;
	Cfg.MaxRangedTokens = 1;
	Cfg.GlobalStaggerGap = 0.45f;

	FNagaraTokenPoolState Pool;
	TestTrue(TEXT("First melee token acquired"), NagaraEnemyRules::TryAcquireToken(Pool, 1, false, 1.0, Cfg));
	TestFalse(TEXT("Stagger gap blocks instant simultaneous grant"), NagaraEnemyRules::TryAcquireToken(Pool, 1, false, 1.1, Cfg));
	TestTrue(TEXT("Second melee token acquired after gap"), NagaraEnemyRules::TryAcquireToken(Pool, 1, false, 1.6, Cfg));
	TestFalse(TEXT("Third token exceeds pool cap of 2"), NagaraEnemyRules::TryAcquireToken(Pool, 1, false, 2.2, Cfg));

	NagaraEnemyRules::ReleaseToken(Pool, 1, false);
	TestTrue(TEXT("Charged 2-cost blocked while 1 token in use"), !NagaraEnemyRules::CanAcquireToken(Pool, 2, false, 3.0, Cfg));
	NagaraEnemyRules::ReleaseToken(Pool, 1, false);
	TestTrue(TEXT("Charged 2-cost acquired when pool free"), NagaraEnemyRules::TryAcquireToken(Pool, 2, false, 3.0, Cfg));

	// 30-FPS fairness gate: tells < 0.36s fail; default normal 0.36s and charged 0.56s pass
	TestFalse(TEXT("Sub-reaction tell 0.20s is unfair"), NagaraEnemyRules::IsTellTimingFair(0.20f));
	TestTrue(TEXT("Normal tell 0.36s passes 30-FPS fairness"), NagaraEnemyRules::IsTellTimingFair(0.36f));
	TestTrue(TEXT("Charged tell 0.56s passes 30-FPS fairness"), NagaraEnemyRules::IsTellTimingFair(0.56f));

	// Posture hold-break keeps Poise at 0 on break and scales regen down gently at low HP
	float Poise = 20.f;
	TestFalse(TEXT("Partial hit reduces poise without breaking"), NagaraEnemyRules::ApplyPoiseDamageHoldBreak(Poise, 12.f));
	TestEqual(TEXT("Poise after partial hit"), Poise, 8.f);
	TestTrue(TEXT("Final hit breaks poise"), NagaraEnemyRules::ApplyPoiseDamageHoldBreak(Poise, 15.f));
	TestEqual(TEXT("Poise held at 0 while staggered"), Poise, 0.f);
	TestTrue(TEXT("Low-HP poise regen slows toward MinScale"),
		NagaraEnemyRules::ComputeEffectivePoiseRegen(10.f, 0.f, 0.35f) < NagaraEnemyRules::ComputeEffectivePoiseRegen(10.f, 1.f, 0.35f));

	// Off-screen indicator visibility and angle semantics
	const FNagaraDangerArcSample Ahead = NagaraHUDMath::ComputeOffscreenIndicator(
		FVector2D(1.f, 0.f), FVector2D(0.f, 1.f), FVector2D(400.f, 50.f), 403.f, 0.5f, false);
	TestFalse(TEXT("On-screen enemy ahead shows no offscreen arrow"), Ahead.bVisible);

	const FNagaraDangerArcSample Behind = NagaraHUDMath::ComputeOffscreenIndicator(
		FVector2D(1.f, 0.f), FVector2D(0.f, 1.f), FVector2D(-350.f, 0.f), 350.f, 0.8f, true);
	TestTrue(TEXT("Guard-break attacker behind player shows offscreen indicator"), Behind.bVisible);
	TestTrue(TEXT("Guard-break flag preserved for crimson double-chevron"), Behind.bGuardBreak);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FNagaraBoonAndStoryRulesTest, "Nagara.Story.BoonAndCheckpointRules", EAutomationTestFlags_ApplicationContextMask | EAutomationTestFlags::EngineFilter)
bool FNagaraBoonAndStoryRulesTest::RunTest(const FString& Parameters)
{
	// Drafting returns 3 unique eligible cards and respects MaxRank caps
	TMap<FName, int32> Owned;
	Owned.Add(TEXT("LightningRiposte"), 3); // already max rank -> excluded
	FRandomStream Rng(42);
	const TArray<FName> Picks = NagaraBoonRules::RollDraft(NagaraBoonRules::DefaultPool(), Owned, true, Rng, 3);
	TestEqual(TEXT("Draft offers 3 cards"), Picks.Num(), 3);
	TestFalse(TEXT("Maxed boon excluded from draft"), Picks.Contains(TEXT("LightningRiposte")));
	TestTrue(TEXT("Draft choices are distinct"), Picks[0] != Picks[1] && Picks[1] != Picks[2] && Picks[0] != Picks[2]);

	// Monotonic checkpoint rule: never silently backtracks on older trigger without bAllowRevisit
	TestTrue(TEXT("First checkpoint always accepted"), NagaraStoryRules::ShouldAdvanceCheckpoint(1, 0, 1, 0, false));
	TestTrue(TEXT("Later beat in same mission accepted"), NagaraStoryRules::ShouldAdvanceCheckpoint(1, 1, 1, 3, true));
	TestFalse(TEXT("Earlier beat rejected when not revisiting"), NagaraStoryRules::ShouldAdvanceCheckpoint(1, 3, 1, 1, true));
	TestTrue(TEXT("Hub camp allows explicit backtrack when flagged"), NagaraStoryRules::ShouldAdvanceCheckpoint(1, 4, 1, 1, true, true));

	// Mode separation on death tips: Story mode must never output loop/Astra-meta pressure language on guard-break/flank
	const FText GuardBreakTip = NagaraStoryRules::PickDeathCoachingTip(ENagaraPlayMode::Story, ENagaraHitResult::GuardBroken, true, false, 80.f, false);
	TestTrue(TEXT("Guard-break tip mentions dodging red strikes"), GuardBreakTip.ToString().Contains(TEXT("dodge")));
	TestFalse(TEXT("Story tip never mentions loop"), GuardBreakTip.ToString().Contains(TEXT("loop"), ESearchCase::IgnoreCase));
	return true;
}
