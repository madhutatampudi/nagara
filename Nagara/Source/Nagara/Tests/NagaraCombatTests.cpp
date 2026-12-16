// NAGARA - Phase 3 automation tests: combo transitions, input buffering, block / perfect block / guard break,
// dodge invulnerability, poise and stagger, and the combat assets.

#include "Misc/AutomationTest.h"
#include "NagaraCombatTypes.h"
#include "NagaraComboData.h"
#include "NagaraCharacter.h"
#include "NagaraCombatComponent.h"
#include "NagaraEnemy.h"
#include "Animation/AnimMontage.h"
#include "Engine/Blueprint.h"

#if WITH_DEV_AUTOMATION_TESTS

namespace
{
	constexpr EAutomationTestFlags NagaraCombatTestFlags = EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter;

	int32 Find(const TArray<FNagaraAttackStep>& Steps, const TCHAR* Name)
	{
		return Steps.IndexOfByPredicate([Name](const FNagaraAttackStep& S) { return S.Name == FName(Name); });
	}
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FNagaraEnemySwingSweepTest, "Nagara.Combat.EnemySwingSweep", NagaraCombatTestFlags)
bool FNagaraEnemySwingSweepTest::RunTest(const FString&)
{
	// measured 2026-12-15 on world 1: a charged lunge put the hand 166 cm ahead with the hero only 71 cm ahead, and missed
	const FVector Fwd = FVector::ForwardVector;
	const FVector Lunge = NagaraEnemyRules::SwingSweepStart(FVector(166.f, -19.f, 32.f), FVector::ZeroVector, Fwd);
	TestTrue(TEXT("a lunge's sweep begins at the body, level with the hand"), Lunge.Equals(FVector(0.f, -19.f, 32.f), 0.01f));
	TestTrue(TEXT("a hand behind the body keeps its own start"),
		NagaraEnemyRules::SwingSweepStart(FVector(-20.f, 10.f, 5.f), FVector::ZeroVector, Fwd).Equals(FVector(-20.f, 10.f, 5.f), 0.01f));
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FNagaraComboFlowTest, "Nagara.Combat.Combo.LightLightHeavyFinisher", NagaraCombatTestFlags)
bool FNagaraComboFlowTest::RunTest(const FString&)
{
	TArray<FNagaraAttackStep> S;
	int32 Light = 0, Heavy = 0, Charged = 0;
	NagaraCombat::MakeDefaultSwordCombo(S, Light, Heavy, Charged);
	using E = ENagaraAttackInput;

	// brief §6.2: Light -> Light -> Heavy -> Finisher
	int32 Cur = NagaraCombat::ResolveNextStep(S, INDEX_NONE, E::Light, Light, Heavy);
	TestEqual(TEXT("light opener"), Cur, Find(S, TEXT("Light1")));
	Cur = NagaraCombat::ResolveNextStep(S, Cur, E::Light, Light, Heavy);
	TestEqual(TEXT("second light"), Cur, Find(S, TEXT("Light2")));
	Cur = NagaraCombat::ResolveNextStep(S, Cur, E::Heavy, Light, Heavy);
	TestEqual(TEXT("heavy in string"), Cur, Find(S, TEXT("Heavy")));
	Cur = NagaraCombat::ResolveNextStep(S, Cur, E::Light, Light, Heavy);
	TestEqual(TEXT("finisher"), Cur, Find(S, TEXT("Finisher")));
	TestEqual(TEXT("string ends after finisher"), NagaraCombat::ResolveNextStep(S, Cur, E::Light, Light, Heavy), int32(INDEX_NONE));

	// three lights end the light string
	Cur = Find(S, TEXT("Light3"));
	TestEqual(TEXT("no fourth light"), NagaraCombat::ResolveNextStep(S, Cur, E::Light, Light, Heavy), int32(INDEX_NONE));
	TestEqual(TEXT("heavy after third light"), NagaraCombat::ResolveNextStep(S, Cur, E::Heavy, Light, Heavy), Find(S, TEXT("Heavy")));

	// heavy from idle, charged step exists and breaks guards
	TestEqual(TEXT("heavy opener"), NagaraCombat::ResolveNextStep(S, INDEX_NONE, E::Heavy, Light, Heavy), Find(S, TEXT("Heavy")));
	TestTrue(TEXT("charged step valid"), S.IsValidIndex(Charged));
	TestTrue(TEXT("charged breaks guard"), S[Charged].bGuardBreak);
	TestEqual(TEXT("no input -> none"), NagaraCombat::ResolveNextStep(S, INDEX_NONE, E::None, Light, Heavy), int32(INDEX_NONE));

	// finisher is the strongest normal attack and always breaks a fresh enemy's poise (30)
	TestTrue(TEXT("finisher damage > heavy"), S[Find(S, TEXT("Finisher"))].Damage > S[Find(S, TEXT("Heavy"))].Damage);
	TestTrue(TEXT("finisher poise >= 30"), S[Find(S, TEXT("Finisher"))].PoiseDamage >= 30.f);
	// every link points at a real step
	for (const FNagaraAttackStep& Step : S)
	{
		TestTrue(*FString::Printf(TEXT("%s light link"), *Step.Name.ToString()), Step.NextOnLight == INDEX_NONE || S.IsValidIndex(Step.NextOnLight));
		TestTrue(*FString::Printf(TEXT("%s heavy link"), *Step.Name.ToString()), Step.NextOnHeavy == INDEX_NONE || S.IsValidIndex(Step.NextOnHeavy));
	}
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FNagaraMoreCombosTest, "Nagara.Combat.Combo.ExtraStrings", NagaraCombatTestFlags)
bool FNagaraMoreCombosTest::RunTest(const FString&)
{
	TArray<FNagaraAttackStep> S;
	int32 Light = 0, Heavy = 0, Charged = 0;
	NagaraCombat::MakeDefaultSwordCombo(S, Light, Heavy, Charged);
	using E = ENagaraAttackInput;
	auto Walk = [&](std::initializer_list<E> Inputs)
	{
		int32 Cur = INDEX_NONE;
		FString Seq;
		for (E In : Inputs)
		{
			Cur = NagaraCombat::ResolveNextStep(S, Cur, In, Light, Heavy);
			Seq += (S.IsValidIndex(Cur) ? S[Cur].Name.ToString() : FString(TEXT("-"))) + TEXT(" ");
		}
		return Seq.TrimEnd();
	};

	TestEqual(TEXT("L H L"), Walk({ E::Light, E::Heavy, E::Light }), FString(TEXT("Light1 RisingSlash Skyfall")));
	TestEqual(TEXT("H H H"), Walk({ E::Heavy, E::Heavy, E::Heavy }), FString(TEXT("Heavy Cleave Earthshaker")));
	TestEqual(TEXT("H L"), Walk({ E::Heavy, E::Light }), FString(TEXT("Heavy Finisher")));
	TestEqual(TEXT("L L H L still the finisher"), Walk({ E::Light, E::Light, E::Heavy, E::Light }), FString(TEXT("Light1 Light2 Heavy Finisher")));
	TestEqual(TEXT("L L L unchanged"), Walk({ E::Light, E::Light, E::Light }), FString(TEXT("Light1 Light2 Light3")));

	const FNagaraAttackStep& Rising = S[NagaraCombat::SwordStep::RisingSlash];
	const FNagaraAttackStep& Quake = S[NagaraCombat::SwordStep::Earthshaker];
	TestTrue(TEXT("rising slash launches"), Rising.Launch >= 500.f);
	TestTrue(TEXT("earthshaker is an area hit"), Quake.AreaRadius > 0.f);
	TestTrue(TEXT("earthshaker breaks guards"), Quake.bGuardBreak);
	TestTrue(TEXT("dash strike lunges"), S[NagaraCombat::SwordStep::DashStrike].Lunge > 0.f);
	TestTrue(TEXT("riposte is the strongest light opener"), S[NagaraCombat::SwordStep::Riposte].Damage > S[NagaraCombat::SwordStep::Finisher].Damage);

	// openers by situation
	NagaraCombat::FOpenerSteps O;
	O.LightStart = Light; O.HeavyStart = Heavy;
	O.Riposte = NagaraCombat::SwordStep::Riposte;
	O.DodgeCounter = NagaraCombat::SwordStep::EvasiveSlash;
	O.Sprint = NagaraCombat::SwordStep::DashStrike;
	NagaraCombat::FOpenerContext C;
	TestEqual(TEXT("plain light"), NagaraCombat::ResolveOpener(S, E::Light, C, O), int32(Light));
	C.bSprinting = true;
	TestEqual(TEXT("sprint light"), NagaraCombat::ResolveOpener(S, E::Light, C, O), O.Sprint);
	C.bDodgeCounterWindow = true;
	TestEqual(TEXT("dodge counter beats sprint"), NagaraCombat::ResolveOpener(S, E::Light, C, O), O.DodgeCounter);
	C.bRiposteWindow = true;
	TestEqual(TEXT("riposte beats everything"), NagaraCombat::ResolveOpener(S, E::Light, C, O), O.Riposte);
	TestEqual(TEXT("heavy ignores light openers"), NagaraCombat::ResolveOpener(S, E::Heavy, C, O), int32(Heavy));
	O.Riposte = INDEX_NONE;
	TestEqual(TEXT("missing riposte falls back"), NagaraCombat::ResolveOpener(S, E::Light, C, O), O.DodgeCounter);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FNagaraInputBufferTest, "Nagara.Combat.Combo.InputBuffer", NagaraCombatTestFlags)
bool FNagaraInputBufferTest::RunTest(const FString&)
{
	TestTrue(TEXT("fresh inside window"), NagaraCombat::IsInputFresh(10.0, 9.7, 0.45f));
	TestFalse(TEXT("stale after window"), NagaraCombat::IsInputFresh(10.0, 9.5, 0.45f));
	TestFalse(TEXT("no input"), NagaraCombat::IsInputFresh(10.0, 0.0, 0.45f));
	TestFalse(TEXT("future input ignored"), NagaraCombat::IsInputFresh(10.0, 10.5, 0.45f));
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FNagaraBlockRulesTest, "Nagara.Combat.Defence.BlockAndPerfectBlock", NagaraCombatTestFlags)
bool FNagaraBlockRulesTest::RunTest(const FString&)
{
	FNagaraDefenseTuning T;
	FNagaraDefenseState D;
	D.bBlocking = true;
	D.FacingDot = 1.f;

	D.BlockHeldTime = 0.5f;
	FNagaraHitOutcome O = NagaraCombat::ResolveIncomingHit(D, 20.f, false, T);
	TestEqual(TEXT("late block = Blocked"), O.Result, ENagaraHitResult::Blocked);
	TestEqual(TEXT("block damage x0.25"), O.Damage, 5.f);

	D.BlockHeldTime = 0.1f;
	O = NagaraCombat::ResolveIncomingHit(D, 20.f, false, T);
	TestEqual(TEXT("early block = PerfectBlocked"), O.Result, ENagaraHitResult::PerfectBlocked);
	TestEqual(TEXT("perfect block no damage"), O.Damage, 0.f);
	TestTrue(TEXT("perfect block staggers attacker"), O.bStaggerAttacker);

	T.bPerfectBlockEnabled = false;
	O = NagaraCombat::ResolveIncomingHit(D, 20.f, false, T);
	TestEqual(TEXT("perfect block can be switched off"), O.Result, ENagaraHitResult::Blocked);
	T.bPerfectBlockEnabled = true;

	// guard break beats any block, even a perfectly timed one
	O = NagaraCombat::ResolveIncomingHit(D, 20.f, true, T);
	TestEqual(TEXT("guard break"), O.Result, ENagaraHitResult::GuardBroken);
	TestEqual(TEXT("guard break damage x0.6"), O.Damage, 12.f);
	TestTrue(TEXT("guard break staggers defender"), O.bStaggerDefender);

	// attacks from behind are not blocked
	D.BlockHeldTime = 0.5f;
	D.FacingDot = -1.f;
	O = NagaraCombat::ResolveIncomingHit(D, 20.f, false, T);
	TestEqual(TEXT("hit from behind"), O.Result, ENagaraHitResult::Hit);
	TestEqual(TEXT("full damage from behind"), O.Damage, 20.f);

	// cone edge: 160 deg cone covers +-80 deg
	TestTrue(TEXT("75 deg inside cone"), NagaraCombat::IsInsideBlockCone(FMath::Cos(FMath::DegreesToRadians(75.f)), T));
	TestFalse(TEXT("85 deg outside cone"), NagaraCombat::IsInsideBlockCone(FMath::Cos(FMath::DegreesToRadians(85.f)), T));
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FNagaraDodgeRulesTest, "Nagara.Combat.Defence.DodgeIFrames", NagaraCombatTestFlags)
bool FNagaraDodgeRulesTest::RunTest(const FString&)
{
	FNagaraDefenseTuning T;
	FNagaraDefenseState D;
	D.bDodging = true;

	D.DodgeElapsed = 0.0f;
	TestEqual(TEXT("before i-frames"), NagaraCombat::ResolveIncomingHit(D, 10.f, false, T).Result, ENagaraHitResult::Hit);
	D.DodgeElapsed = 0.15f;
	TestEqual(TEXT("inside i-frames"), NagaraCombat::ResolveIncomingHit(D, 10.f, true, T).Result, ENagaraHitResult::Dodged);
	TestEqual(TEXT("dodge takes no damage"), NagaraCombat::ResolveIncomingHit(D, 10.f, false, T).Damage, 0.f);
	D.DodgeElapsed = 0.4f;
	TestEqual(TEXT("after i-frames"), NagaraCombat::ResolveIncomingHit(D, 10.f, false, T).Result, ENagaraHitResult::Hit);

	FNagaraDefenseState Dead;
	Dead.bDead = true;
	TestEqual(TEXT("dead ignores hits"), NagaraCombat::ResolveIncomingHit(Dead, 10.f, false, T).Result, ENagaraHitResult::Ignored);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FNagaraPoiseTest, "Nagara.Combat.Stagger.Poise", NagaraCombatTestFlags)
bool FNagaraPoiseTest::RunTest(const FString&)
{
	float Poise = 30.f;
	TestFalse(TEXT("light 1"), NagaraCombat::ApplyPoiseDamage(Poise, 8.f, 30.f));
	TestFalse(TEXT("light 2"), NagaraCombat::ApplyPoiseDamage(Poise, 8.f, 30.f));
	TestFalse(TEXT("light 3"), NagaraCombat::ApplyPoiseDamage(Poise, 12.f, 30.f));
	TestEqual(TEXT("poise left after a light string"), Poise, 2.f);
	TestTrue(TEXT("next hit staggers"), NagaraCombat::ApplyPoiseDamage(Poise, 8.f, 30.f));
	TestEqual(TEXT("poise refills after stagger"), Poise, 30.f);

	TestEqual(TEXT("no regen during delay"), NagaraCombat::RegenPoise(10.f, 30.f, 10.f, 1.0f, 1.5f, 1.f), 10.f);
	TestEqual(TEXT("regen after delay"), NagaraCombat::RegenPoise(10.f, 30.f, 10.f, 2.0f, 1.5f, 1.f), 20.f);
	TestEqual(TEXT("regen clamps"), NagaraCombat::RegenPoise(28.f, 30.f, 10.f, 2.0f, 1.5f, 1.f), 30.f);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FNagaraHitWindowTest, "Nagara.Combat.HitTiming.Window", NagaraCombatTestFlags)
bool FNagaraHitWindowTest::RunTest(const FString&)
{
	float S = 0.f, E = 0.f;
	TestTrue(TEXT("a hit frame inside the section gives a window"), NagaraCombat::ComputeHitWindow(0.30f, 0.12f, 0.10f, 0.f, 1.f, S, E));
	TestEqual(TEXT("window opens Lead before the hit frame"), S, 0.18f, 1.e-4f);
	TestEqual(TEXT("window closes Trail after the hit frame"), E, 0.40f, 1.e-4f);

	TestTrue(TEXT("a hit frame near the section start still gives a window"), NagaraCombat::ComputeHitWindow(1.05f, 0.12f, 0.10f, 1.f, 2.f, S, E));
	TestEqual(TEXT("window never opens before its section"), S, 1.f, 1.e-4f);
	TestTrue(TEXT("a hit frame near the section end still gives a window"), NagaraCombat::ComputeHitWindow(1.95f, 0.12f, 0.10f, 1.f, 2.f, S, E));
	TestEqual(TEXT("window never runs past its section"), E, 2.f, 1.e-4f);

	TestFalse(TEXT("no hit frame (-1): no window, the old sweep stays in charge"), NagaraCombat::ComputeHitWindow(-1.f, 0.12f, 0.10f, 0.f, 1.f, S, E));
	TestFalse(TEXT("an empty section: no window"), NagaraCombat::ComputeHitWindow(0.5f, 0.12f, 0.10f, 1.f, 1.f, S, E));
	TestTrue(TEXT("negative lead and trail count as zero"), NagaraCombat::ComputeHitWindow(0.5f, -1.f, 0.05f, 0.f, 1.f, S, E) && FMath::IsNearlyEqual(S, 0.5f));
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FNagaraAttackTurnTest, "Nagara.Combat.HitTiming.AttackTurn", NagaraCombatTestFlags)
bool FNagaraAttackTurnTest::RunTest(const FString&)
{
	const float Single = NagaraCombat::AttackTurnAlpha(1.f / 60.f, 20.f);
	TestEqual(TEXT("60 Hz keeps the original turn rate"), Single, 1.f / 3.f, 0.0001f);
	const float Slow = NagaraCombat::AttackTurnAlpha(1.f / 20.f, 20.f);
	TestTrue(TEXT("a 50 ms frame still eases toward the target"), Slow > Single && Slow < 1.f);
	TestEqual(TEXT("one 20 Hz frame matches three 60 Hz frames"), Slow, 1.f - FMath::Pow(1.f - Single, 3.f), 0.0001f);
	TestEqual(TEXT("no time elapsed preserves facing"), NagaraCombat::AttackTurnAlpha(0.f, 20.f), 0.f);
	TestEqual(TEXT("instant turn setting preserved"), NagaraCombat::AttackTurnAlpha(0.02f, 0.f), 1.f);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FNagaraBladeIntervalTest, "Nagara.Combat.HitTiming.FrameClipping", NagaraCombatTestFlags)
bool FNagaraBladeIntervalTest::RunTest(const FString&)
{
	float From = 0.f, To = 0.f;
	auto Clip = [&](float A, float B) { return NagaraCombat::ClipBladeInterval(A, B, 0.20f, 0.24f, From, To); };
	TestFalse(TEXT("windup ends at window start"), Clip(0.15f, 0.20f));
	TestTrue(TEXT("first partial frame"), Clip(0.18f, 0.22f));
	TestEqual(TEXT("enter halfway through the frame"), From, 0.5f, 0.0001f);
	TestEqual(TEXT("end on the current pose"), To, 1.f);
	TestTrue(TEXT("last partial frame"), Clip(0.22f, 0.26f));
	TestEqual(TEXT("start on the previous pose"), From, 0.f);
	TestEqual(TEXT("leave halfway through the frame"), To, 0.5f, 0.0001f);
	TestTrue(TEXT("hitch spans the whole window"), Clip(0.18f, 0.26f));
	TestEqual(TEXT("hitch excludes windup"), From, 0.25f, 0.0001f);
	TestEqual(TEXT("hitch excludes recovery"), To, 0.75f, 0.0001f);
	TestFalse(TEXT("paused montage"), Clip(0.22f, 0.22f));
	TestFalse(TEXT("section jump backwards"), Clip(0.23f, 0.21f));
	TestFalse(TEXT("recovery"), Clip(0.24f, 0.27f));
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FNagaraSwingTrailTierTest, "Nagara.Combat.BladeTrail.Tier", NagaraCombatTestFlags)
bool FNagaraSwingTrailTierTest::RunTest(const FString&)
{
	// thresholds as on the combat component: heavy from 15 poise, special from 35
	TestEqual(TEXT("a light swing (8 poise) gets the light trail"), NagaraCombat::SwingTrailTier(8.f, false, false, 15.f, 35.f), 0);
	TestEqual(TEXT("a heavy swing (20 poise) gets the heavy trail"), NagaraCombat::SwingTrailTier(20.f, false, false, 15.f, 35.f), 1);
	TestEqual(TEXT("exactly the heavy threshold is heavy"), NagaraCombat::SwingTrailTier(15.f, false, false, 15.f, 35.f), 1);
	TestEqual(TEXT("a big blow (45 poise) gets the special trail"), NagaraCombat::SwingTrailTier(45.f, true, false, 15.f, 35.f), 2);
	TestEqual(TEXT("a guard break is at least heavy"), NagaraCombat::SwingTrailTier(5.f, true, false, 15.f, 35.f), 1);
	TestEqual(TEXT("a finisher is always special"), NagaraCombat::SwingTrailTier(0.f, false, true, 15.f, 35.f), 2);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FNagaraBladeSweepTest, "Nagara.Combat.HitTiming.BladeSweep", NagaraCombatTestFlags)
bool FNagaraBladeSweepTest::RunTest(const FString&)
{
	TestEqual(TEXT("a short move is one piece"), NagaraCombat::BladeSubsteps(20.f, 25.f, 12), 1);
	TestEqual(TEXT("a 60 cm move in 25 cm pieces is 3 pieces"), NagaraCombat::BladeSubsteps(60.f, 25.f, 12), 3);
	TestEqual(TEXT("a huge move is capped"), NagaraCombat::BladeSubsteps(10000.f, 25.f, 12), 12);
	TestEqual(TEXT("a zero piece length never divides by zero"), NagaraCombat::BladeSubsteps(100.f, 0.f, 12), 1);

	// a 100 cm blade turning 90 degrees about a still grip between two frames
	const FVector Grip(0.f, 0.f, 0.f);
	const FVector Tip0(100.f, 0.f, 0.f);
	const FVector Tip1(0.f, 100.f, 0.f);
	TestTrue(TEXT("alpha 0 is last frame's blade"), NagaraCombat::BladePointAt(Grip, Tip0, Grip, Tip1, 0.f, 1.f).Equals(Tip0, 0.01f));
	TestTrue(TEXT("alpha 1 is this frame's blade"), NagaraCombat::BladePointAt(Grip, Tip0, Grip, Tip1, 1.f, 1.f).Equals(Tip1, 0.01f));
	const FVector Mid = NagaraCombat::BladePointAt(Grip, Tip0, Grip, Tip1, 0.5f, 1.f);
	TestEqual(TEXT("halfway through the arc the tip keeps its full reach (a straight line would cut in to 71 cm)"), float(Mid.Size()), 100.f, 0.5f);
	TestTrue(TEXT("halfway through the arc the tip points at 45 degrees"), Mid.GetSafeNormal().Equals(FVector(1.f, 1.f, 0.f).GetSafeNormal(), 0.01f));
	TestTrue(TEXT("along 0 is the grip"), NagaraCombat::BladePointAt(Grip, Tip0, Grip, Tip1, 0.5f, 0.f).Equals(Grip, 0.01f));
	TestEqual(TEXT("along 0.5 is half the blade"), float(NagaraCombat::BladePointAt(Grip, Tip0, Grip, Tip1, 0.5f, 0.5f).Size()), 50.f, 0.5f);

	// step-in toward a target the last hit knocked back
	TestEqual(TEXT("a target inside striking distance: no step-in"), NagaraCombat::AttackStepInDistance(150.f, 165.f, 90.f), 0.f);
	TestEqual(TEXT("a target 47 cm beyond striking distance: step in 47 cm"), NagaraCombat::AttackStepInDistance(212.f, 165.f, 90.f), 47.f, 0.01f);
	TestEqual(TEXT("a far target: the step-in is capped"), NagaraCombat::AttackStepInDistance(400.f, 165.f, 90.f), 90.f);
	TestEqual(TEXT("max 0 turns the step-in off"), NagaraCombat::AttackStepInDistance(400.f, 165.f, 0.f), 0.f);

	// the grip slides as well (a lunge): the grip point follows a straight line
	const FVector G1(40.f, 0.f, 0.f);
	TestTrue(TEXT("a sliding grip moves in a line"), NagaraCombat::BladePointAt(Grip, Tip0, G1, G1 + FVector(100.f, 0.f, 0.f), 0.5f, 0.f).Equals(FVector(20.f, 0.f, 0.f), 0.01f));
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FNagaraFinisherRulesTest, "Nagara.Combat.Finisher.Rules", NagaraCombatTestFlags)
bool FNagaraFinisherRulesTest::RunTest(const FString&)
{
	// who can be finished
	TestTrue(TEXT("open, alive, close and in front: yes"), NagaraCombat::CanStartFinisher(true, true, 200.f, 1.f, 280.f, 140.f));
	TestFalse(TEXT("not open (no earned stagger): no"), NagaraCombat::CanStartFinisher(false, true, 200.f, 1.f, 280.f, 140.f));
	TestFalse(TEXT("dead: no"), NagaraCombat::CanStartFinisher(true, false, 200.f, 1.f, 280.f, 140.f));
	TestFalse(TEXT("out of range: no"), NagaraCombat::CanStartFinisher(true, true, 300.f, 1.f, 280.f, 140.f));
	TestFalse(TEXT("behind the hero: no"), NagaraCombat::CanStartFinisher(true, true, 200.f, -1.f, 280.f, 140.f));
	TestTrue(TEXT("60 degrees off inside a 140 degree cone: yes"), NagaraCombat::CanStartFinisher(true, true, 200.f, FMath::Cos(FMath::DegreesToRadians(60.f)), 280.f, 140.f));
	TestFalse(TEXT("80 degrees off outside a 140 degree cone: no"), NagaraCombat::CanStartFinisher(true, true, 200.f, FMath::Cos(FMath::DegreesToRadians(80.f)), 280.f, 140.f));

	// posture meter
	float Posture = 0.f;
	TestFalse(TEXT("posture 40 of 100 does not break"), NagaraEnemyRules::AddPosture(Posture, 40.f, 100.f));
	TestTrue(TEXT("posture reaching 100 breaks"), NagaraEnemyRules::AddPosture(Posture, 60.f, 100.f));
	TestEqual(TEXT("posture never passes its max"), Posture, 100.f);
	TestEqual(TEXT("no drain during the delay"), NagaraEnemyRules::DrainPosture(50.f, 12.f, 1.f, 2.f, 1.f), 50.f);
	TestEqual(TEXT("drains after the delay"), NagaraEnemyRules::DrainPosture(50.f, 12.f, 3.f, 2.f, 1.f), 38.f);
	TestEqual(TEXT("drain stops at zero"), NagaraEnemyRules::DrainPosture(5.f, 12.f, 3.f, 2.f, 1.f), 0.f);

	// finisher damage
	TestEqual(TEXT("share 1 deals full max health (kills)"), NagaraEnemyRules::FinisherDamage(100.f, 1.f, 35.f), 100.f);
	TestEqual(TEXT("a boss share of 0.3 deals 30% of max health"), NagaraEnemyRules::FinisherDamage(500.f, 0.3f, 35.f), 150.f);
	TestEqual(TEXT("never less than the swing itself"), NagaraEnemyRules::FinisherDamage(50.f, 0.1f, 35.f), 35.f);
	TestEqual(TEXT("an elite share of 0.5 deals half of max health"), NagaraEnemyRules::FinisherDamage(220.f, 0.5f, 35.f), 110.f);
	TestEqual(TEXT("a boss share of 0.15 deals 15% of max health"), NagaraEnemyRules::FinisherDamage(1000.f, 0.15f, 35.f), 150.f);

	// hard lock rules
	TestTrue(TEXT("lock holds on a live, near, visible target"), NagaraCombat::HardLockHolds(true, 1000.f, 2500.f, 0.f, 1.5f));
	TestFalse(TEXT("lock breaks when the target is dead"), NagaraCombat::HardLockHolds(false, 1000.f, 2500.f, 0.f, 1.5f));
	TestFalse(TEXT("lock breaks beyond max range"), NagaraCombat::HardLockHolds(true, 2600.f, 2500.f, 0.f, 1.5f));
	TestTrue(TEXT("lock survives a short loss of sight"), NagaraCombat::HardLockHolds(true, 1000.f, 2500.f, 1.4f, 1.5f));
	TestFalse(TEXT("lock breaks after more than 1.5 s without sight"), NagaraCombat::HardLockHolds(true, 1000.f, 2500.f, 1.6f, 1.5f));
	TestEqual(TEXT("chest at 40% from the top aims 10% of the fov below the chest"), NagaraCombat::LockCameraPitch(0.f, 60.f, 0.4f), -6.f);
	TestEqual(TEXT("chest at centre needs no offset"), NagaraCombat::LockCameraPitch(5.f, 60.f, 0.5f), 5.f);

	// souls-like: one full L L H L string must not open a free finisher with the shipped numbers; two strings may
	TArray<FNagaraAttackStep> S;
	int32 Light = 0, Heavy = 0, Charged = 0;
	NagaraCombat::MakeDefaultSwordCombo(S, Light, Heavy, Charged);
	float StringPosture = 0.f;
	for (const TCHAR* Name : { TEXT("Light1"), TEXT("Light2"), TEXT("Heavy"), TEXT("Finisher") })
	{
		const int32 I = Find(S, Name);
		StringPosture += S.IsValidIndex(I) ? S[I].PoiseDamage : 0.f;
	}
	const float MaxPosture = GetDefault<ANagaraEnemy>()->MaxPosture;
	TestTrue(FString::Printf(TEXT("one L L H L string (%.0f posture) stays under an enemy's max posture (%.0f)"), StringPosture, MaxPosture), StringPosture < MaxPosture);
	TestTrue(TEXT("two strings break it"), StringPosture * 2.f >= MaxPosture);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FNagaraHitReactRulesTest, "Nagara.Combat.HitReact.Rules", NagaraCombatTestFlags)
bool FNagaraHitReactRulesTest::RunTest(const FString&)
{
	// 2026-11-30 (owner: stronger impact reactions): the reaction follows where the blow came from and how hard it was
	using NagaraEnemyRules::EHitReact;
	const FVector Facing(1.f, 0.f, 0.f);
	const FVector Front(1.f, 0.f, 0.f), Behind(-1.f, 0.2f, 0.f), Side(0.f, 1.f, 0.f);
	TestTrue(TEXT("a light hit from the front plays the light reaction"), NagaraEnemyRules::PickHitReact(Facing, Front, 4.f, false, 12.f) == EHitReact::Light);
	TestTrue(TEXT("a hit with medium poise damage plays the medium reaction"), NagaraEnemyRules::PickHitReact(Facing, Front, 15.f, false, 12.f) == EHitReact::Medium);
	TestTrue(TEXT("a heavy blow from the front plays the heavy reaction"), NagaraEnemyRules::PickHitReact(Facing, Front, 0.f, true, 12.f) == EHitReact::Heavy);
	TestTrue(TEXT("a light hit from behind plays the back reaction"), NagaraEnemyRules::PickHitReact(Facing, Behind, 4.f, false, 12.f) == EHitReact::Back);
	TestTrue(TEXT("a heavy blow from behind plays the back reaction too"), NagaraEnemyRules::PickHitReact(Facing, Behind, 0.f, true, 12.f) == EHitReact::Back);
	TestTrue(TEXT("a hit from the side is not from behind"), NagaraEnemyRules::PickHitReact(Facing, Side, 4.f, false, 12.f) == EHitReact::Light);
	TestTrue(TEXT("height does not matter: an attacker above and behind is still behind"),
		NagaraEnemyRules::PickHitReact(Facing, FVector(-1.f, 0.f, 3.f), 4.f, false, 12.f) == EHitReact::Back);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FNagaraCombatAssetsTest, "Nagara.Combat.Assets.Wiring", NagaraCombatTestFlags)
bool FNagaraCombatAssetsTest::RunTest(const FString&)
{
	const UNagaraComboData* Combo = LoadObject<UNagaraComboData>(nullptr, TEXT("/Game/Combat/Data/DA_SwordCombo.DA_SwordCombo"));
	if (!TestNotNull(TEXT("DA_SwordCombo"), Combo))
	{
		return false;
	}
	TestEqual(TEXT("full moveset"), Combo->Steps.Num(), int32(NagaraCombat::SwordStep::Count));
	TestTrue(TEXT("openers wired"), Combo->Steps.IsValidIndex(Combo->SprintStep) && Combo->Steps.IsValidIndex(Combo->DodgeCounterStep) && Combo->Steps.IsValidIndex(Combo->RiposteStep));
	for (const FNagaraAttackStep& Step : Combo->Steps)
	{
		TestNotNull(*FString::Printf(TEXT("%s montage"), *Step.Name.ToString()), Step.Montage.Get());
		if (Step.Montage)
		{
			TestTrue(*FString::Printf(TEXT("%s section %s exists"), *Step.Name.ToString(), *Step.Section.ToString()),
				Step.Montage->GetSectionIndex(Step.Section) != INDEX_NONE);
		}
	}
	TestNotNull(TEXT("charge montage"), Combo->ChargeMontage.Get());

	const UBlueprint* Hero = LoadObject<UBlueprint>(nullptr, TEXT("/Game/ThirdPerson/Blueprints/BP_ThirdPersonCharacter.BP_ThirdPersonCharacter"));
	if (TestNotNull(TEXT("hero BP"), Hero) && TestNotNull(TEXT("hero class"), Hero->GeneratedClass.Get()))
	{
		const ANagaraCharacter* CDO = Cast<ANagaraCharacter>(Hero->GeneratedClass->GetDefaultObject());
		if (TestNotNull(TEXT("hero CDO"), CDO))
		{
			TestTrue(TEXT("hero uses DA_SwordCombo"), CDO->GetCombat()->ComboData == Combo);
		}
	}

	const UBlueprint* Raider = LoadObject<UBlueprint>(nullptr, TEXT("/Game/Combat/Blueprints/BP_ForestRaider.BP_ForestRaider"));
	if (TestNotNull(TEXT("BP_ForestRaider"), Raider))
	{
		TestTrue(TEXT("raider is a NagaraEnemy"), Raider->GeneratedClass && Raider->GeneratedClass->IsChildOf(ANagaraEnemy::StaticClass()));
	}
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FNagaraDodgeSpeedCurveTest, "Nagara.Combat.Dodge.SpeedCurve", NagaraCombatTestFlags)
bool FNagaraDodgeSpeedCurveTest::RunTest(const FString&)
{
	const float Peak = 1800.f, Blend = 0.04f, Drive = 0.34f, Pow = 1.2f;
	TestEqual(TEXT("starts at rest"), NagaraCombat::DodgeSpeedAt(0.f, Peak, Blend, Drive, Pow), 0.f);
	TestTrue(TEXT("no one-frame pop"), NagaraCombat::DodgeSpeedAt(1.f / 60.f, Peak, Blend, Drive, Pow) < Peak * 0.5f);
	TestTrue(TEXT("fast by 0.06 s"), NagaraCombat::DodgeSpeedAt(0.06f, Peak, Blend, Drive, Pow) > Peak * 0.6f);
	TestEqual(TEXT("stopped after the drive"), NagaraCombat::DodgeSpeedAt(Drive, Peak, Blend, Drive, Pow), 0.f);
	float Dist = 0.f, Prev = 0.f;
	bool bEases = true;
	for (float T = 0.f; T < Drive; T += 0.001f)
	{
		const float V = NagaraCombat::DodgeSpeedAt(T, Peak, Blend, Drive, Pow);
		Dist += V * 0.001f;
		if (T > Blend && V > Prev + 0.01f) { bEases = false; }
		Prev = V;
	}
	TestTrue(TEXT("eases out after the ramp"), bEases);
	TestTrue(TEXT("travels 240-320 cm"), Dist > 240.f && Dist < 320.f);
	return true;
}

#endif
