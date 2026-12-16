// NAGARA - foot lock rules (NagaraFootLock.h): a planted foot holds its spot in the world while the body moves at a
// different speed than the clip, lets go smoothly when it lifts, and lets go at once when the body gets too far. Pure.

#include "Misc/AutomationTest.h"
#include "NagaraFootLock.h"

#if WITH_DEV_AUTOMATION_TESTS

namespace
{
	constexpr EAutomationTestFlags NagaraFootLockTestFlags = EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter;
	constexpr float FootLockTestDt = 1.f / 60.f;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FNagaraFootLockHoldTest, "Nagara.Hero.FootLock.HoldsPlantedFoot", NagaraFootLockTestFlags)
bool FNagaraFootLockHoldTest::RunTest(const FString&)
{
	// the body moves at 300 cm/s but the clip's planted foot slides back at only 250 cm/s (a 50 cm/s skate without the lock)
	FNagaraFootLockParams P;
	FNagaraFootLockState S;
	FVector Landed = FVector::ZeroVector;
	float WorstSlide = 0.f;
	for (int32 i = 0; i <= 18; ++i)   // 0.3 s of stance
	{
		const float T = i * FootLockTestDt;
		const FTransform C2W(FVector(300.f * T, 0.f, 0.f));
		const FVector Clip(20.f - 250.f * T, 10.f, 10.f);
		const FVector World = C2W.TransformPosition(NagaraFootLock::Update(S, Clip, C2W, FootLockTestDt, true, P));
		if (i == 0) { Landed = World; }
		WorstSlide = FMath::Max(WorstSlide, FVector::Dist2D(World, Landed));
	}
	TestTrue(TEXT("the foot locked once"), S.bLocked && S.Locks == 1);
	TestTrue(FString::Printf(TEXT("a planted foot holds its spot (worst slide %.3f cm, want < 0.01)"), WorstSlide), WorstSlide < 0.01f);

	// lift-off: the clip raises the foot; the correction (15 cm by now) eases back to the clip within a few tenths of a second
	const float Before = S.Offset.Size();
	FVector Last = FVector::ZeroVector, LastClip = FVector::ZeroVector;
	for (int32 i = 19; i <= 19 + 24; ++i)   // 0.4 s of swing
	{
		const float T = i * FootLockTestDt;
		const FTransform C2W(FVector(300.f * T, 0.f, 0.f));
		LastClip = FVector(20.f - 250.f * 0.3f + 400.f * (T - 0.3f), 10.f, 25.f);
		Last = NagaraFootLock::Update(S, LastClip, C2W, FootLockTestDt, true, P);
	}
	TestTrue(FString::Printf(TEXT("lifted, the correction was there (%.1f cm)"), Before), !S.bLocked && Before > 10.f);
	TestTrue(FString::Printf(TEXT("and eased back to the clip (%.2f cm left, want < 0.5)"), FVector::Dist(Last, LastClip)), FVector::Dist(Last, LastClip) < 0.5f);
	TestEqual(TEXT("the height always comes from the clip"), Last.Z, LastClip.Z);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FNagaraFootLockBreakTest, "Nagara.Hero.FootLock.LetsGoWhenTooFar", NagaraFootLockTestFlags)
bool FNagaraFootLockBreakTest::RunTest(const FString&)
{
	FNagaraFootLockParams P;
	const FVector Clip(0.f, 10.f, 10.f);

	// a sudden jump (dodge, respawn): the body moves 60 cm in one frame while the foot is down. The lock lets go at once
	// instead of stretching the leg, and the foot stays near where the clip puts it.
	{
		FNagaraFootLockState S;
		NagaraFootLock::Update(S, Clip, FTransform::Identity, FootLockTestDt, true, P);
		TestTrue(TEXT("jump: locked first"), S.bLocked);
		const FVector Out = NagaraFootLock::Update(S, Clip, FTransform(FVector(60.f, 0.f, 0.f)), FootLockTestDt, true, P);
		TestTrue(TEXT("jump: let go at once"), !S.bLocked);
		TestTrue(FString::Printf(TEXT("jump: the foot stays near the clip (%.1f cm, want <= MaxOffset)"), FVector::Dist(Out, Clip)), FVector::Dist(Out, Clip) <= P.MaxOffset);
	}

	// a slow drift (an in-place turn, a shove): the body creeps away at 120 cm/s while the clip holds the foot still, so the
	// foot still counts as down. Once the body is MaxOffset away the lock breaks, and it does not lock again until the foot
	// has lifted (no stutter through a long contact).
	{
		FNagaraFootLockState S;
		int32 i = 0;
		for (; i < 40 && S.Breaks == 0; ++i)
		{
			NagaraFootLock::Update(S, Clip, FTransform(FVector(120.f * i * FootLockTestDt, 0.f, 0.f)), FootLockTestDt, true, P);
		}
		TestTrue(FString::Printf(TEXT("drift: broke once (%d breaks after %d frames)"), S.Breaks, i), S.Breaks == 1 && !S.bLocked);
		for (int32 k = 0; k < 20; ++k, ++i)
		{
			NagaraFootLock::Update(S, Clip, FTransform(FVector(120.f * i * FootLockTestDt, 0.f, 0.f)), FootLockTestDt, true, P);
		}
		TestTrue(FString::Printf(TEXT("drift: still down, no new lock until the foot lifts (%d locks)"), S.Locks), !S.bLocked && S.Locks == 1);
		const FTransform Here(FVector(120.f * i * FootLockTestDt, 0.f, 0.f));
		NagaraFootLock::Update(S, Clip + FVector(0.f, 0.f, 20.f), Here, FootLockTestDt, true, P);   // lift
		NagaraFootLock::Update(S, Clip, Here, FootLockTestDt, true, P);                            // down again
		TestTrue(FString::Printf(TEXT("drift: after a lift it locks again (%d locks)"), S.Locks), S.bLocked && S.Locks == 2);
	}
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FNagaraFootLockSwingTest, "Nagara.Hero.FootLock.WaitsForTouchDown", NagaraFootLockTestFlags)
bool FNagaraFootLockSwingTest::RunTest(const FString&)
{
	// a walk: the swinging foot comes down into the height band while still moving forward over the ground (body 200 cm/s,
	// foot +300 cm/s relative to the body = 500 cm/s over the ground). Seen in game 2026-11-30: locking it then overstretched
	// the lock and broke it every step. It must wait until the foot has landed (stopped over the ground), then hold it.
	FNagaraFootLockParams P;
	FNagaraFootLockState S;
	FVector Clip(0.f, 10.f, 10.f);
	for (int32 i = 0; i < 40; ++i)   // 0.67 s of stance to settle the remembered height
	{
		const float T = i * FootLockTestDt;
		Clip = FVector(-200.f * T, 10.f, 10.f);
		NagaraFootLock::Update(S, Clip, FTransform(FVector(200.f * T, 0.f, 0.f)), FootLockTestDt, true, P);
	}
	const int32 LocksBefore = S.Locks;
	float T0 = 39 * FootLockTestDt;
	for (int32 i = 1; i <= 36; ++i)   // 0.6 s of swing: up 12 cm, forward 300 cm/s relative to the body, back down
	{
		const float T = T0 + i * FootLockTestDt;
		const float Phase = float(i) / 36.f;
		Clip += FVector(300.f * FootLockTestDt, 0.f, 0.f);
		Clip.Z = 10.f + 12.f * FMath::Sin(PI * Phase);
		NagaraFootLock::Update(S, Clip, FTransform(FVector(200.f * T, 0.f, 0.f)), FootLockTestDt, true, P);
		if (S.bLocked) { AddError(FString::Printf(TEXT("locked mid-swing at %.0f%% (height %.1f cm) while moving 500 cm/s over the ground"), Phase * 100.f, Clip.Z - 10.f)); break; }
	}
	T0 += 36 * FootLockTestDt;
	FVector Landed = FVector::ZeroVector;
	float Worst = 0.f;
	for (int32 i = 1; i <= 30; ++i)   // stance again: the foot moves back under the body at the body's speed
	{
		const float T = T0 + i * FootLockTestDt;
		Clip += FVector(-200.f * FootLockTestDt, 0.f, 0.f);
		Clip.Z = 10.f;
		const FTransform C2W(FVector(200.f * T, 0.f, 0.f));
		const FVector World = C2W.TransformPosition(NagaraFootLock::Update(S, Clip, C2W, FootLockTestDt, true, P));
		if (i == 1) { Landed = World; }
		Worst = FMath::Max(Worst, FVector::Dist2D(World, Landed));
	}
	TestTrue(FString::Printf(TEXT("locked once after touch-down (%d new locks, %d breaks)"), S.Locks - LocksBefore, S.Breaks), S.Locks - LocksBefore == 1 && S.Breaks == 0);
	TestTrue(FString::Printf(TEXT("and held it (worst slide %.2f cm, want < 0.5)"), Worst), Worst < 0.5f);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FNagaraFootLockLowReleaseTest, "Nagara.Hero.FootLock.NoSlideOnRelease", NagaraFootLockTestFlags)
bool FNagaraFootLockLowReleaseTest::RunTest(const FString&)
{
	// the first step from standing (seen in game 2026-11-30: an 11.7 cm slide): the lock lets go because the clip starts
	// moving the foot, but the foot is still on the ground. Easing the correction out there drags the foot along the
	// ground. The correction must hold while the foot is low and ease out once it is in the air.
	FNagaraFootLockParams P;
	FNagaraFootLockState S;
	FVector Clip(0.f, 10.f, 10.f);
	for (int32 i = 0; i < 30; ++i)   // standing, locked; the body creeps 9 cm (a start) so there is a correction to keep
	{
		NagaraFootLock::Update(S, Clip, FTransform(FVector(18.f * i * FootLockTestDt, 0.f, 0.f)), FootLockTestDt, true, P);
	}
	const FTransform Body(FVector(18.f * 29 * FootLockTestDt, 0.f, 0.f));
	const float Held = S.Offset.Size();
	for (int32 i = 1; i <= 6; ++i)   // the clip slides the still-low foot forward fast (the step starts): the lock lets go
	{
		Clip += FVector(500.f * FootLockTestDt, 0.f, 0.f);
		NagaraFootLock::Update(S, Clip, Body, FootLockTestDt, true, P);
	}
	TestTrue(FString::Printf(TEXT("released (a correction of %.1f cm was held)"), Held), !S.bLocked && Held > 5.f);
	TestTrue(FString::Printf(TEXT("while the foot is still low the correction holds (%.2f of %.2f cm)"), S.Offset.Size(), Held), S.Offset.Size() > Held * 0.95f);
	for (int32 i = 1; i <= 24; ++i)   // now it lifts: the correction eases out in the air
	{
		Clip += FVector(500.f * FootLockTestDt, 0.f, 0.f);
		Clip.Z = 10.f + 10.f * FMath::Min(1.f, i / 6.f);
		NagaraFootLock::Update(S, Clip, Body, FootLockTestDt, true, P);
	}
	TestTrue(FString::Printf(TEXT("in the air it eases out (%.2f cm left, want < 0.5)"), S.Offset.Size()), S.Offset.Size() < 0.5f);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FNagaraGaitEaseTest, "Nagara.Hero.FootLock.FrameRateIndependentWeight", NagaraFootLockTestFlags)
bool FNagaraGaitEaseTest::RunTest(const FString&)
{
	float At60 = 0.f;
	for (int32 Frame = 0; Frame < 3; ++Frame)
	{
		At60 = NagaraFootLock::EaseGait(At60, 1.f, FootLockTestDt, 18.f);
	}
	TestEqual(TEXT("preserve the original 60 Hz weight"), At60, 0.657f, 0.0001f);
	TestEqual(TEXT("one 50 ms frame matches three at 60 Hz"),
		NagaraFootLock::EaseGait(0.f, 1.f, 0.05f, 18.f), At60, 0.0001f);
	TestEqual(TEXT("a paused gait stays still"), NagaraFootLock::EaseGait(-1.f, 1.f, 0.f, 18.f), -1.f);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FNagaraFootLockLandingTest, "Nagara.Hero.FootLock.ResumeAfterDodge", NagaraFootLockTestFlags)
bool FNagaraFootLockLandingTest::RunTest(const FString&)
{
	FNagaraFootLockState S;
	const FNagaraFootLockParams P;
	const FVector Floor(0.f, 10.f, 10.f), Dropped(0.f, 10.f, -8.f);
	auto Tick = [&](const FVector& Foot, bool bGrounded)
	{
		NagaraFootLock::Update(S, Foot, FTransform::Identity, FootLockTestDt, bGrounded, P);
	};
	Tick(Dropped, false);
	TestFalse(TEXT("airborne spawn does not set the floor"), S.bInit);
	Tick(Floor, true);
	TestTrue(TEXT("first contact plants"), S.bLocked);
	Tick(Dropped, false);
	TestFalse(TEXT("dodge releases lock"), S.bLocked);
	TestEqual(TEXT("dodge cannot lower the standing floor"), S.MinZ, 10.f);
	Tick(Floor, true);
	TestTrue(TEXT("plant again immediately on a stationary landing"), S.bLocked && S.Locks == 2);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FNagaraFootLockVelocityTest, "Nagara.Hero.FootLock.WaitForRealLift", NagaraFootLockTestFlags)
bool FNagaraFootLockVelocityTest::RunTest(const FString&)
{
	FNagaraFootLockState S;
	FNagaraFootLockParams P;
	P.MaxOffset = 2.f;
	auto Tick = [&](float X, float Height)
	{
		NagaraFootLock::Update(S, FVector(X, 0.f, Height), FTransform::Identity, FootLockTestDt, true, P);
	};
	for (int32 X = 0; X <= 3; ++X) { Tick(float(X), 10.f); }
	TestTrue(TEXT("a slow drift breaks the plant"), S.Breaks == 1 && S.bWaitLift);
	Tick(13.f, 10.f);
	Tick(13.f, 10.f);
	TestTrue(TEXT("a speed spike cannot double-count a footfall"), !S.bLocked && S.Locks == 1);
	Tick(13.f, 18.f);
	Tick(13.f, 10.f);
	TestTrue(TEXT("the next genuine step can plant"), S.bLocked && S.Locks == 2);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FNagaraFootLockInactiveTest, "Nagara.Hero.FootLock.OffInTheAir", NagaraFootLockTestFlags)
bool FNagaraFootLockInactiveTest::RunTest(const FString&)
{
	// in the air (or with the layer off) the foot follows the clip and never locks
	FNagaraFootLockParams P;
	FNagaraFootLockState S;
	for (int32 i = 0; i < 30; ++i)
	{
		const FVector Clip(100.f * i * FootLockTestDt, 0.f, 10.f);
		const FVector Out = NagaraFootLock::Update(S, Clip, FTransform(FVector(300.f * i * FootLockTestDt, 0.f, 0.f)), FootLockTestDt, false, P);
		if (!Out.Equals(Clip, 0.001f)) { AddError(FString::Printf(TEXT("frame %d moved the foot off the clip"), i)); break; }
	}
	TestEqual(TEXT("never locked"), S.Locks, 0);
	return true;
}

#endif
