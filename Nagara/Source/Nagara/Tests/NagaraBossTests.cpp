// NAGARA - boss rules (pure): attack choice, tether clamp, phase clamp, finisher vs clamp, unblockable hits.

#include "Misc/AutomationTest.h"
#include "NagaraBossRules.h"
#include "NagaraCombatTypes.h"
#include "NagaraEnemyRules.h"

#if WITH_DEV_AUTOMATION_TESTS

namespace
{
	constexpr EAutomationTestFlags NagaraBossTestFlags = EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter;
	using namespace NagaraBossRules;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FNagaraBossAttackBandsTest, "Nagara.Boss.Rules.AttackBands", NagaraBossTestFlags)
bool FNagaraBossAttackBandsTest::RunTest(const FString&)
{
	const TArray<int32> None;
	// under 3 m: A1 62.5 / A2 37.5
	TestEqual(TEXT("close, low roll -> A1"), ChooseAttack(1.5f, 1, None, 99.f, 0.10f), int32(A1));
	TestEqual(TEXT("close, 0.62 roll -> A1 (62.5% share)"), ChooseAttack(1.5f, 1, None, 99.f, 0.62f), int32(A1));
	TestEqual(TEXT("close, 0.63 roll -> A2"), ChooseAttack(1.5f, 1, None, 99.f, 0.63f), int32(A2));
	TestEqual(TEXT("close never picks A3 or A4"), ChooseAttack(2.9f, 1, None, 99.f, 0.99f), int32(A2));
	// 3-7 m: A3 50 / A4 30 / A2 20
	TestEqual(TEXT("mid, 0.40 -> A3"), ChooseAttack(5.f, 1, None, 99.f, 0.40f), int32(A3));
	TestEqual(TEXT("mid, 0.90 -> A4 (weights run in index order: A2 20, A3 50, A4 30)"), ChooseAttack(5.f, 1, None, 99.f, 0.90f), int32(A4));
	TestEqual(TEXT("mid, 0.10 -> A2"), ChooseAttack(5.f, 1, None, 99.f, 0.10f), int32(A2));
	// over 7 m: A4 only inside lunge reach, else nothing
	TestEqual(TEXT("far outside lunge reach -> none (close in)"), ChooseAttack(9.f, 1, None, 99.f, 0.5f), int32(NoAttack));
	TestEqual(TEXT("far but within a longer reach -> A4"), ChooseAttack(7.5f, 1, None, 99.f, 0.5f, 8.f), int32(A4));
	TestEqual(TEXT("far, A4 on cooldown -> none"), ChooseAttack(7.5f, 1, None, 2.f, 0.5f, 8.f), int32(NoAttack));
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FNagaraBossAttackRepeatTest, "Nagara.Boss.Rules.NoThreeInARowAndA4Cooldown", NagaraBossTestFlags)
bool FNagaraBossAttackRepeatTest::RunTest(const FString&)
{
	const TArray<int32> TwoA1 = { A1, A1 };
	for (int32 i = 0; i < 20; ++i)
	{
		TestNotEqual(TEXT("A1 twice in a row is never picked a third time"), ChooseAttack(1.5f, 1, TwoA1, 99.f, i / 20.f), int32(A1));
	}
	const TArray<int32> A1ThenA2 = { A1, A2 };
	TestEqual(TEXT("different last two: A1 allowed again"), ChooseAttack(1.5f, 1, A1ThenA2, 99.f, 0.1f), int32(A1));
	const TArray<int32> TwoA3 = { A3, A3 };
	for (int32 i = 0; i < 20; ++i)
	{
		const int32 Pick = ChooseAttack(5.f, 1, TwoA3, 99.f, i / 20.f);
		TestTrue(TEXT("mid range after A3 A3: A4 or A2"), Pick == A4 || Pick == A2);
	}
	// A4 at most once every 8 s
	for (int32 i = 0; i < 20; ++i)
	{
		TestNotEqual(TEXT("A4 is off for 8 s after the last one"), ChooseAttack(5.f, 1, TArray<int32>(), 7.9f, i / 20.f), int32(A4));
	}
	TestTrue(TEXT("A4 back after 8 s"), ChooseAttack(5.f, 1, TArray<int32>(), 8.f, 0.9f) == A4);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FNagaraBossTetherTest, "Nagara.Boss.Rules.TetherClamp", NagaraBossTestFlags)
bool FNagaraBossTetherTest::RunTest(const FString&)
{
	const FVector C(1000.f, 2000.f, 50.f);
	const FVector Inside(1300.f, 2000.f, 60.f);
	TestEqual(TEXT("inside stays where it is"), ClampToCircle(Inside, C, 1000.f), Inside);
	const FVector Out = ClampToCircle(FVector(3000.f, 2000.f, 70.f), C, 1000.f);
	TestTrue(TEXT("outside is pulled to the edge"), FMath::IsNearlyEqual(FVector::Dist2D(Out, C), 1000.f, 0.5f));
	TestEqual(TEXT("Z is kept"), float(Out.Z), 70.f);
	TestEqual(TEXT("direction is kept"), float(Out.Y), 2000.f);
	TestTrue(TEXT("outside test agrees"), IsOutsideCircle(FVector(3000.f, 2000.f, 0.f), C, 1000.f) && !IsOutsideCircle(Inside, C, 1000.f));
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FNagaraBossPhaseClampTest, "Nagara.Boss.Rules.PhaseClampAndFinisher", NagaraBossTestFlags)
bool FNagaraBossPhaseClampTest::RunTest(const FString&)
{
	const float Max = 1320.f;
	const float Cur60 = Max * 0.60f;
	const float Land = ClampPhaseDamage(Cur60, 2000.f, Max, 0.55f);
	TestEqual(TEXT("a 2000 hit at 60% stops at 55%"), Cur60 - Land, Max * 0.55f);
	TestEqual(TEXT("a small hit is not changed"), ClampPhaseDamage(Cur60, 10.f, Max, 0.55f), 10.f);
	TestEqual(TEXT("at the threshold nothing lands"), ClampPhaseDamage(Max * 0.55f, 50.f, Max, 0.55f), 0.f);
	TestEqual(TEXT("below the threshold nothing lands"), ClampPhaseDamage(Max * 0.40f, 50.f, Max, 0.55f), 0.f);
	// the 15% finisher can never carry HP below the threshold while armed, from any starting HP
	const float Fin = NagaraEnemyRules::FinisherDamage(Max, 0.15f, 35.f);
	TestEqual(TEXT("boss finisher share is 15% of max"), Fin, Max * 0.15f);
	for (float Hp = Max; Hp >= Max * 0.55f; Hp -= 10.f)
	{
		TestTrue(TEXT("finisher through the clamp never crosses 55%"), Hp - ClampPhaseDamage(Hp, Fin, Max, 0.55f) >= Max * 0.55f - 0.01f);
	}
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FNagaraBossUnblockableTest, "Nagara.Boss.Rules.UnblockableHit", NagaraBossTestFlags)
bool FNagaraBossUnblockableTest::RunTest(const FString&)
{
	const FNagaraDefenseTuning Tuning;
	FNagaraDefenseState Block;
	Block.bBlocking = true;
	Block.BlockHeldTime = 0.05f; // inside the perfect-block window
	const FNagaraHitOutcome Normal = NagaraCombat::ResolveIncomingHit(Block, 10.f, false, Tuning, false);
	TestEqual(TEXT("a normal hit into a fresh block is a perfect block"), Normal.Result, ENagaraHitResult::PerfectBlocked);
	const FNagaraHitOutcome Unb = NagaraCombat::ResolveIncomingHit(Block, 10.f, false, Tuning, true);
	TestEqual(TEXT("unblockable ignores the perfect block"), Unb.Result, ENagaraHitResult::Hit);
	TestEqual(TEXT("unblockable deals full damage"), Unb.Damage, 10.f);
	Block.BlockHeldTime = 1.f;
	TestEqual(TEXT("unblockable ignores a held block"), NagaraCombat::ResolveIncomingHit(Block, 10.f, false, Tuning, true).Result, ENagaraHitResult::Hit);
	TestEqual(TEXT("unblockable beats a guard-break block too (still Hit)"), NagaraCombat::ResolveIncomingHit(Block, 10.f, true, Tuning, true).Result, ENagaraHitResult::Hit);
	// A2: a guard break a perfect block beats (boss only); every other guard break stays unparryable
	FNagaraDefenseState Fresh;
	Fresh.bBlocking = true;
	Fresh.BlockHeldTime = 0.05f;
	const FNagaraHitOutcome A2Perfect = NagaraCombat::ResolveIncomingHit(Fresh, 26.f, true, Tuning, false, true);
	TestEqual(TEXT("perfect-blockable guard break into a fresh block is a perfect block"), A2Perfect.Result, ENagaraHitResult::PerfectBlocked);
	TestTrue(TEXT("...and staggers the attacker, no damage"), A2Perfect.bStaggerAttacker && A2Perfect.Damage == 0.f);
	Fresh.BlockHeldTime = 0.5f;
	TestEqual(TEXT("perfect-blockable guard break into a held block is still guard broken"), NagaraCombat::ResolveIncomingHit(Fresh, 26.f, true, Tuning, false, true).Result, ENagaraHitResult::GuardBroken);
	Fresh.BlockHeldTime = 0.05f;
	TestEqual(TEXT("an ordinary guard break (flag off) still beats a fresh block"), NagaraCombat::ResolveIncomingHit(Fresh, 26.f, true, Tuning, false, false).Result, ENagaraHitResult::GuardBroken);
	FNagaraDefenseState Dodge;
	Dodge.bDodging = true;
	Dodge.DodgeElapsed = 0.1f;
	TestEqual(TEXT("dodge i-frames still avoid an unblockable hit"), NagaraCombat::ResolveIncomingHit(Dodge, 10.f, false, Tuning, true).Result, ENagaraHitResult::Dodged);
	Block.BlockHeldTime = 1.f;
	TestEqual(TEXT("a guard-break hit (A2) is still GuardBroken, so perfect block rules are untouched"),
		NagaraCombat::ResolveIncomingHit(Block, 10.f, true, Tuning, false).Result, ENagaraHitResult::GuardBroken);
	return true;
}

#endif
