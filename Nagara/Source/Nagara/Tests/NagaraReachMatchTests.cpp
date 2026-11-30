// NAGARA - attack reach matching (NagaraReachMatch.h): the reference hand position from a pose's rotations and the
// reference bone offsets. Pure.

#include "Misc/AutomationTest.h"
#include "NagaraReachMatch.h"

#if WITH_DEV_AUTOMATION_TESTS

namespace
{
	constexpr EAutomationTestFlags NagaraReachTestFlags = EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FNagaraReachMatchStraightTest, "Nagara.Hero.ReachMatch.StraightArm", NagaraReachTestFlags)
bool FNagaraReachMatchStraightTest::RunTest(const FString&)
{
	// an unrotated arm along X with a 28 cm upper arm and a 26 cm forearm: the hand is 54 cm out along X from the shoulder
	const FVector H = NagaraReachMatch::ReferenceHandFromShoulder(FQuat::Identity, FQuat::Identity,
		FVector(28, 0, 0), FVector(26, 0, 0));
	TestTrue(FString::Printf(TEXT("hand 54 cm out along X (got %s)"), *H.ToString()), H.Equals(FVector(54, 0, 0), 0.01f));
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FNagaraReachMatchBentTest, "Nagara.Hero.ReachMatch.BentElbow", NagaraReachTestFlags)
bool FNagaraReachMatchBentTest::RunTest(const FString&)
{
	// upper arm turned 90 degrees about Z (pointing +Y), forearm turned 180 (pointing -X): elbow at +28 Y, hand 26 back in X
	const FQuat U(FVector::UpVector, PI / 2.f);
	const FQuat L(FVector::UpVector, PI);
	const FVector H = NagaraReachMatch::ReferenceHandFromShoulder(U, L, FVector(28, 0, 0), FVector(26, 0, 0));
	TestTrue(FString::Printf(TEXT("elbow then hand follow each bone's rotation (got %s, want (-26, 28, 0))"), *H.ToString()),
		H.Equals(FVector(-26, 28, 0), 0.01f));
	// the same rotations with longer reference bones reach further: the lengths, not the rotations, set the reach
	const FVector Long = NagaraReachMatch::ReferenceHandFromShoulder(U, L, FVector(33, 0, 0), FVector(30, 0, 0));
	TestTrue(TEXT("longer reference bones put the hand further out"), Long.Size() > H.Size());
	return true;
}

#endif
