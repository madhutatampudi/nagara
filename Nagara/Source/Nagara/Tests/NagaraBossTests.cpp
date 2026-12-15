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

// ---- phase 2 (step 3): selection, desperation, adds, stun, second wind

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FNagaraBossPhase2BandsTest, "Nagara.Boss.Rules.Phase2Bands", NagaraBossTestFlags)
bool FNagaraBossPhase2BandsTest::RunTest(const FString&)
{
	const TArray<int32> None;
	// phase 1 never picks A5 or A6, whatever the hug time or distance
	for (int32 i = 0; i < 20; ++i)
	{
		const float R = i / 20.f;
		const int32 Close = ChooseAttack(1.5f, 1, None, 99.f, R, 5.f, 8.f, 30.f, 99.f);
		const int32 Mid = ChooseAttack(6.5f, 1, None, 99.f, R, 5.f, 8.f, 30.f, 99.f);
		TestTrue(TEXT("phase 1 close: A1 or A2 only"), Close == A1 || Close == A2);
		TestTrue(TEXT("phase 1 mid: A2, A3 or A4 only"), Mid == A2 || Mid == A3 || Mid == A4);
	}
	// phase 2 never picks A3
	for (int32 i = 0; i < 40; ++i)
	{
		const float R = i / 40.f;
		TestNotEqual(TEXT("phase 2 mid has no A3"), ChooseAttack(5.f, 2, None, 99.f, R), int32(A3));
		TestNotEqual(TEXT("phase 2 close has no A3"), ChooseAttack(1.5f, 2, None, 99.f, R, 5.f, 8.f, 10.f, 99.f), int32(A3));
	}
	// close, no hug: A1 62.5 / A2 37.5 like phase 1 (A6 drops out and the rest renormalise)
	TestEqual(TEXT("p2 close, no hug, 0.62 -> A1"), ChooseAttack(1.5f, 2, None, 99.f, 0.62f), int32(A1));
	TestEqual(TEXT("p2 close, no hug, 0.63 -> A2"), ChooseAttack(1.5f, 2, None, 99.f, 0.63f), int32(A2));
	TestNotEqual(TEXT("p2 close, no hug, never A6"), ChooseAttack(1.5f, 2, None, 99.f, 0.99f), int32(A6));
	// close, hugged for 5 s, A6 off cooldown: A1 50 / A2 30 / A6 20 in index order
	TestEqual(TEXT("p2 hug, 0.49 -> A1"), ChooseAttack(1.5f, 2, None, 99.f, 0.49f, 5.f, 8.f, 5.f, 99.f), int32(A1));
	TestEqual(TEXT("p2 hug, 0.60 -> A2"), ChooseAttack(1.5f, 2, None, 99.f, 0.60f, 5.f, 8.f, 5.f, 99.f), int32(A2));
	TestEqual(TEXT("p2 hug, 0.90 -> A6"), ChooseAttack(1.5f, 2, None, 99.f, 0.90f, 5.f, 8.f, 5.f, 99.f), int32(A6));
	// the hug rule: needs more than 4 s, and A6 at most every 12 s
	TestNotEqual(TEXT("exactly 4 s of hugging is not enough"), ChooseAttack(1.5f, 2, None, 99.f, 0.99f, 5.f, 8.f, 4.f, 99.f), int32(A6));
	TestNotEqual(TEXT("A6 11 s ago is still on cooldown"), ChooseAttack(1.5f, 2, None, 99.f, 0.99f, 5.f, 8.f, 9.f, 11.f), int32(A6));
	TestEqual(TEXT("A6 12 s ago is back"), ChooseAttack(1.5f, 2, None, 99.f, 0.99f, 5.f, 8.f, 9.f, 12.f), int32(A6));
	// mid: under 6 m no scuttle; from 6 m A5 50 of 100 (A2 20, A4 30, A5 50)
	TestNotEqual(TEXT("5 m: no A5 yet"), ChooseAttack(5.f, 2, None, 99.f, 0.99f, 7.f), int32(A5));
	TestEqual(TEXT("6.5 m, 0.99 -> A5"), ChooseAttack(6.5f, 2, None, 99.f, 0.99f, 7.f), int32(A5));
	TestEqual(TEXT("6.5 m, 0.05 -> A2"), ChooseAttack(6.5f, 2, None, 99.f, 0.05f, 7.f), int32(A2));
	// far: A5 70 / A4 30 inside the phase 2 lunge reach (7 m); beyond it A5 only
	TestEqual(TEXT("8 m, A4 out of reach: always A5"), ChooseAttack(8.f, 2, None, 99.f, 0.99f, 7.f), int32(A5));
	TestEqual(TEXT("far, 0.5 -> A5"), ChooseAttack(7.f, 2, None, 99.f, 0.5f, 7.5f), int32(A5));
	// at most two scuttles in a row, then something else (or nothing when far: the boss closes in)
	const TArray<int32> TwoA5 = { A5, A5 };
	for (int32 i = 0; i < 20; ++i)
	{
		TestNotEqual(TEXT("A5 never a third time in a row"), ChooseAttack(6.5f, 2, TwoA5, 99.f, i / 20.f, 7.f), int32(A5));
	}
	TestEqual(TEXT("far, A5 A5 and A4 out of reach -> none"), ChooseAttack(9.f, 2, TwoA5, 99.f, 0.5f, 7.f), int32(NoAttack));
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FNagaraBossDesperationTest, "Nagara.Boss.Rules.DesperationStringAndTimes", NagaraBossTestFlags)
bool FNagaraBossDesperationTest::RunTest(const FString&)
{
	const float Max = 1320.f;
	TestFalse(TEXT("phase 1 is never desperate"), IsDesperate(1, Max * 0.1f, Max));
	TestFalse(TEXT("26% is not desperate"), IsDesperate(2, Max * 0.26f, Max));
	TestTrue(TEXT("25% is desperate"), IsDesperate(2, Max * 0.25f, Max));
	TestTrue(TEXT("10% is desperate"), IsDesperate(2, Max * 0.10f, Max));
	TestFalse(TEXT("dead is not desperate"), IsDesperate(2, 0.f, Max));
	// the string is rake, rake, mace drop, then it ends
	TestEqual(TEXT("string step 0"), DesperationStringAttack(0), int32(A1));
	TestEqual(TEXT("string step 1"), DesperationStringAttack(1), int32(A1));
	TestEqual(TEXT("string step 2"), DesperationStringAttack(2), int32(A2));
	TestEqual(TEXT("string ends"), DesperationStringAttack(3), int32(NoAttack));
	TestEqual(TEXT("string is not negative"), DesperationStringAttack(-1), int32(NoAttack));
	// cadence by phase
	float Lo = 0.f, Hi = 0.f;
	CadenceRange(1, false, Lo, Hi); TestTrue(TEXT("phase 1 cadence 1.4-2.4"), Lo == 1.4f && Hi == 2.4f);
	CadenceRange(2, false, Lo, Hi); TestTrue(TEXT("phase 2 cadence 1.0-1.8"), Lo == 1.0f && Hi == 1.8f);
	CadenceRange(2, true, Lo, Hi);  TestTrue(TEXT("desperation cadence 0.8-1.4"), Lo == 0.8f && Hi == 1.4f);
	// tells: x1.15 faster, never under 0.42 s
	TestTrue(TEXT("1.0 s tell at x1.15 is about 0.87"), FMath::IsNearlyEqual(ScaledTell(1.0f, 1.15f), 1.0f / 1.15f, 0.001f));
	TestEqual(TEXT("0.45 s tell at x1.15 is held at the 0.42 floor"), ScaledTell(0.45f, 1.15f), 0.42f);
	TestEqual(TEXT("no speed-up leaves a tell alone"), ScaledTell(0.6f, 1.f), 0.6f);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FNagaraBossAddsTest, "Nagara.Boss.Rules.AddWavesAndCap", NagaraBossTestFlags)
bool FNagaraBossAddsTest::RunTest(const FString&)
{
	TestEqual(TEXT("above 55%: no wave"), NextAddWave(0.60f, 0), -1);
	TestEqual(TEXT("at 55%: wave 0"), NextAddWave(0.55f, 0), 0);
	TestEqual(TEXT("wave 0 once only"), NextAddWave(0.50f, 1), -1);
	TestEqual(TEXT("at 30%: wave 1"), NextAddWave(0.30f, 1), 1);
	TestEqual(TEXT("wave 1 once only"), NextAddWave(0.10f, 2), -1);
	TestEqual(TEXT("a big hit to 20% fires the waves one at a time: first wave 0"), NextAddWave(0.20f, 0), 0);
	TestEqual(TEXT("...then wave 1"), NextAddWave(0.20f, 1), 1);
	TestEqual(TEXT("wave 0 brings two looters"), AddsInWave(0), 2);
	TestEqual(TEXT("wave 1 brings one"), AddsInWave(1), 1);
	TestEqual(TEXT("room for all"), AddsToSpawn(2, 0), 2);
	TestEqual(TEXT("cap of 3 alive: only one fits beside two"), AddsToSpawn(2, 2), 1);
	TestEqual(TEXT("cap reached: none"), AddsToSpawn(1, 3), 0);
	TestEqual(TEXT("over the cap: none, never negative"), AddsToSpawn(1, 5), 0);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FNagaraBossStunAndSecondWindTest, "Nagara.Boss.Rules.StunAndSecondWind", NagaraBossTestFlags)
bool FNagaraBossStunAndSecondWindTest::RunTest(const FString&)
{
	TestTrue(TEXT("a wall or pillar stuns"), ScuttleEndsInStun(true, false));
	TestFalse(TEXT("running into a pawn is no stun"), ScuttleEndsInStun(true, true));
	TestFalse(TEXT("an unobstructed charge is no stun"), ScuttleEndsInStun(false, false));
	TestEqual(TEXT("stun adds 80 posture"), StunPosture(50.f, 80.f, 300.f), 130.f);
	TestEqual(TEXT("stun never fills the meter by itself"), StunPosture(280.f, 80.f, 300.f), 299.f);
	TestTrue(TEXT("first death: second wind"), SecondWindAvailable(0));
	TestFalse(TEXT("second death: normal death"), SecondWindAvailable(1));
	TestFalse(TEXT("none allowed: no second wind"), SecondWindAvailable(0, 0));
	return true;
}

#endif
