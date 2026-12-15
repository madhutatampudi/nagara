// NAGARA - Breath rules (pure): costs, regen delay, empty lock, sprint drain.

#include "Misc/AutomationTest.h"
#include "NagaraBreathRules.h"

#if WITH_DEV_AUTOMATION_TESTS

namespace
{
	constexpr EAutomationTestFlags NagaraBreathTestFlags = EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter;

	/** Runs the rules forward in 10 ms steps */
	void Advance(FNagaraBreathState& S, const FNagaraBreathTuning& T, float Seconds)
	{
		for (float t = 0.f; t < Seconds - 0.0001f; t += 0.01f) { NagaraBreath::Tick(S, T, 0.01f); }
	}
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FNagaraBreathDodgeTest, "Nagara.Combat.Breath.FourDodgesThenRefused", NagaraBreathTestFlags)
bool FNagaraBreathDodgeTest::RunTest(const FString&)
{
	const FNagaraBreathTuning T;
	FNagaraBreathState S;
	for (int32 i = 0; i < 4; ++i)
	{
		TestTrue(*FString::Printf(TEXT("dodge %d allowed"), i + 1), NagaraBreath::TrySpendDodge(S, T));
	}
	TestEqual(TEXT("four dodges take everything"), S.Value, 0.f);
	TestFalse(TEXT("fifth refused"), NagaraBreath::TrySpendDodge(S, T));
	TestEqual(TEXT("a refused dodge spends nothing"), S.Value, 0.f);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FNagaraBreathRegenTest, "Nagara.Combat.Breath.RegenAfterDelay", NagaraBreathTestFlags)
bool FNagaraBreathRegenTest::RunTest(const FString&)
{
	const FNagaraBreathTuning T;
	FNagaraBreathState S;
	NagaraBreath::TrySpendDodge(S, T); // 75
	Advance(S, T, 0.5f);
	TestEqual(TEXT("no regen inside the 0.6 s delay"), S.Value, 75.f);
	Advance(S, T, 0.2f); // 0.1 s past the delay
	TestEqual(TEXT("35/s after the delay"), S.Value, 75.f + 3.5f, 0.2f);
	Advance(S, T, 5.f);
	TestEqual(TEXT("refill stops at max"), S.Value, T.Max);
	// a second spend inside the delay restarts it
	NagaraBreath::TrySpendDodge(S, T);
	Advance(S, T, 0.5f);
	NagaraBreath::TrySpendDodge(S, T);
	Advance(S, T, 0.5f);
	TestEqual(TEXT("spending again restarts the wait"), S.Value, 50.f);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FNagaraBreathEmptyTest, "Nagara.Combat.Breath.EmptyLock", NagaraBreathTestFlags)
bool FNagaraBreathEmptyTest::RunTest(const FString&)
{
	const FNagaraBreathTuning T;
	FNagaraBreathState S;
	for (int32 i = 0; i < 4; ++i) { NagaraBreath::TrySpendDodge(S, T); }
	TestTrue(TEXT("empty"), NagaraBreath::IsEmpty(S));
	Advance(S, T, 0.9f);
	TestEqual(TEXT("no refill while locked"), S.Value, 0.f);
	TestFalse(TEXT("no dodge at 0.9 s"), NagaraBreath::CanDodge(S, T));
	TestFalse(TEXT("no sprint at 0.9 s"), NagaraBreath::CanSprint(S));
	Advance(S, T, 0.2f); // lock over, refill running
	TestTrue(TEXT("sprint again after the lock"), NagaraBreath::CanSprint(S));
	TestFalse(TEXT("dodge still needs its cost"), NagaraBreath::CanDodge(S, T));
	Advance(S, T, 0.8f); // 0.9 s of refill = 31
	TestTrue(TEXT("dodge back once 25 are refilled"), NagaraBreath::CanDodge(S, T));
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FNagaraBreathSprintTest, "Nagara.Combat.Breath.SprintDrain", NagaraBreathTestFlags)
bool FNagaraBreathSprintTest::RunTest(const FString&)
{
	const FNagaraBreathTuning T;
	FNagaraBreathState S;
	for (int32 i = 0; i < 100; ++i) { NagaraBreath::DrainSprint(S, T, 0.01f); } // 1 s
	TestEqual(TEXT("12 per second"), S.Value, 88.f, 0.01f);
	int32 Frames = 100;
	while (NagaraBreath::DrainSprint(S, T, 0.01f) && Frames < 2000) { ++Frames; }
	TestEqual(TEXT("a full bar lasts about 8.3 s of sprint"), float(Frames) * 0.01f, 100.f / 12.f, 0.05f);
	TestTrue(TEXT("sprint running dry locks it"), NagaraBreath::IsEmpty(S));
	TestFalse(TEXT("no dodge then"), NagaraBreath::CanDodge(S, T));
	return true;
}

#endif // WITH_DEV_AUTOMATION_TESTS
