// NAGARA - playtest log stuck rule (NagaraPlaytestLog.h). Pure.

#include "Misc/AutomationTest.h"
#include "NagaraPlaytestLog.h"

#if WITH_DEV_AUTOMATION_TESTS

namespace
{
	constexpr EAutomationTestFlags NagaraPlaytestTestFlags = EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter;

	/** Steps the rule N one-second samples at Pos; returns how many samples fired */
	int32 PlaytestStep(FNagaraStuckRule& Rule, int32 N, const FVector& Pos, bool bInput)
	{
		int32 Fired = 0;
		for (int32 i = 0; i < N; ++i)
		{
			Fired += Rule.Update(1.f, Pos, bInput) ? 1 : 0;
		}
		return Fired;
	}
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FNagaraPlaytestStuckFiresOnceTest, "Nagara.Playtest.Stuck.FiresOnce", NagaraPlaytestTestFlags)
bool FNagaraPlaytestStuckFiresOnceTest::RunTest(const FString&)
{
	FNagaraStuckRule Rule;
	Rule.WindowSeconds = 10.f;
	Rule.MinMoveCm = 300.f;
	// first sample sets the anchor; then 9 held seconds is not yet stuck, the 10th is
	TestEqual(TEXT("not stuck before the window"), PlaytestStep(Rule, 10, FVector::ZeroVector, true), 0);
	TestEqual(TEXT("stuck once the window fills"), PlaytestStep(Rule, 1, FVector(50, 0, 0), true), 1);
	TestEqual(TEXT("fires only once while still in the spot"), PlaytestStep(Rule, 30, FVector(50, 0, 0), true), 0);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FNagaraPlaytestStuckIdleTest, "Nagara.Playtest.Stuck.IdleIsNotStuck", NagaraPlaytestTestFlags)
bool FNagaraPlaytestStuckIdleTest::RunTest(const FString&)
{
	FNagaraStuckRule Rule;
	Rule.WindowSeconds = 10.f;
	// standing still with no move input (away from the keys) never counts
	TestEqual(TEXT("no input, no stuck"), PlaytestStep(Rule, 100, FVector::ZeroVector, false), 0);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FNagaraPlaytestStuckRearmTest, "Nagara.Playtest.Stuck.MovingRearms", NagaraPlaytestTestFlags)
bool FNagaraPlaytestStuckRearmTest::RunTest(const FString&)
{
	FNagaraStuckRule Rule;
	Rule.WindowSeconds = 5.f;
	Rule.MinMoveCm = 300.f;
	TestEqual(TEXT("stuck at the first spot"), PlaytestStep(Rule, 6, FVector::ZeroVector, true), 1);
	// walking 4 m away re-arms; walking steadily (a new spot every sample) never fires
	int32 Fired = 0;
	for (int32 i = 1; i <= 20; ++i)
	{
		Fired += Rule.Update(1.f, FVector(400.f * i, 0, 0), true) ? 1 : 0;
	}
	TestEqual(TEXT("walking is not stuck"), Fired, 0);
	TestEqual(TEXT("stuck again at a new spot"), PlaytestStep(Rule, 6, FVector(8000, 0, 0), true), 1);
	return true;
}

#endif
