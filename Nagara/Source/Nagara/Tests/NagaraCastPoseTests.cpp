// NAGARA - hand-keyed Astra cast poses (Combat/NagaraCastPose.h): easing between keys, the layer's weight, and that each
// Astra's keys fit its gameplay timing (the blow lands on a key) and read as intended (overhead slam, sword to the sky). Pure.

#include "Misc/AutomationTest.h"
#include "NagaraCastPose.h"
#include "NagaraAstraTypes.h"

#if WITH_DEV_AUTOMATION_TESTS

namespace
{
	constexpr EAutomationTestFlags NagaraCastPoseTestFlags = EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FNagaraCastPoseSampleTest, "Nagara.Combat.CastPose.Sample", NagaraCastPoseTestFlags)
bool FNagaraCastPoseSampleTest::RunTest(const FString&)
{
	TArray<FNagaraCastKey> Keys;
	FNagaraCastKey A; A.Time = 0.f; A.Hand = FVector(0.f, 0.f, 0.f); A.Blade = FVector(0.f, 0.f, 1.f); A.Sink = 0.f;
	FNagaraCastKey B; B.Time = 1.f; B.Hand = FVector(10.f, 0.f, 40.f); B.Blade = FVector(1.f, 0.f, 0.f); B.Sink = 10.f;
	Keys.Add(A); Keys.Add(B);
	TestTrue(TEXT("before the first key: the first key"), NagaraCastPose::Sample(Keys, -1.f).Hand.Equals(A.Hand));
	TestTrue(TEXT("at a key: that key"), NagaraCastPose::Sample(Keys, 1.f).Hand.Equals(B.Hand));
	TestTrue(TEXT("after the last key: the last key"), NagaraCastPose::Sample(Keys, 5.f).Hand.Equals(B.Hand));
	const FNagaraCastPoseSample Mid = NagaraCastPose::Sample(Keys, 0.5f);
	TestTrue(FString::Printf(TEXT("halfway is halfway (smoothstep is symmetric): sink %.2f, want 5"), Mid.Sink), FMath::IsNearlyEqual(Mid.Sink, 5.f, 0.01f));
	TestTrue(FString::Printf(TEXT("the blade stays a unit direction (%.3f)"), Mid.Blade.Size()), FMath::IsNearlyEqual(Mid.Blade.Size(), 1.f, 0.001f));
	const float Early = NagaraCastPose::Sample(Keys, 0.1f).Sink;
	TestTrue(FString::Printf(TEXT("eased: 10%% of the way in moves less than 10%% (%.2f < 1)"), Early), Early < 1.f && Early > 0.f);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FNagaraCastArcTest, "Nagara.Combat.CastPose.ContinuousArc", NagaraCastPoseTestFlags)
bool FNagaraCastArcTest::RunTest(const FString&)
{
	const TArray<FNagaraCastKey>& Sweep = NagaraCastPose::KeysFor(ENagaraAstraType::SerpentsReach);
	const float Contact = Sweep[2].Time;
	const double Across = NagaraCastPose::Sample(Sweep, Contact - .001f).Hand.Y
		- NagaraCastPose::Sample(Sweep, Contact + .001f).Hand.Y;
	TestTrue(TEXT("Serpent carries lateral motion through contact"), Across > .4);
	for (const ENagaraAstraType Type : { ENagaraAstraType::VajraBreaker, ENagaraAstraType::SerpentsReach,
		ENagaraAstraType::DivineBastion, ENagaraAstraType::VajraStorm })
	{
		const auto& Keys = NagaraCastPose::KeysFor(Type);
		for (int32 I = 1; I < Keys.Num(); ++I)
		{
			const auto& A = Keys[I - 1];
			const auto& B = Keys[I];
			const auto End = NagaraCastPose::Sample(Keys, B.Time);
			TestTrue(TEXT("No impact or recovery key drift"), End.Hand.Equals(B.Hand, .001)
				&& End.Blade.Equals(B.Blade.GetSafeNormal(), .001));
			const double Arc = FMath::Acos(A.Blade.GetSafeNormal() | B.Blade.GetSafeNormal());
			for (int32 Frame = 1; Frame < 20; ++Frame)
			{
				const float T = Frame / 20.f;
				const auto Pose = NagaraCastPose::Sample(Keys, FMath::Lerp(A.Time, B.Time, T));
				const double Angle = FMath::Acos(A.Blade.GetSafeNormal() | Pose.Blade);
				TestTrue(TEXT("Even angular travel on the eased arc"), FMath::Abs(Angle - Arc * FMath::SmoothStep(0.f, 1.f, T)) < .001);
				for (int32 Axis = 0; Axis < 3; ++Axis)
				{
					TestTrue(TEXT("No overshoot past the authored range"), FMath::IsWithinInclusive(Pose.Hand[Axis],
						FMath::Min(A.Hand[Axis], B.Hand[Axis]) - .001, FMath::Max(A.Hand[Axis], B.Hand[Axis]) + .001));
				}
			}
		}
	}
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FNagaraCastPoseWeightTest, "Nagara.Combat.CastPose.Weight", NagaraCastPoseTestFlags)
bool FNagaraCastPoseWeightTest::RunTest(const FString&)
{
	TestEqual(TEXT("before the cast: 0"), NagaraCastPose::Weight(-0.1f, 1.f, 0.2f, 0.3f), 0.f);
	TestEqual(TEXT("after the cast: 0"), NagaraCastPose::Weight(1.1f, 1.f, 0.2f, 0.3f), 0.f);
	TestEqual(TEXT("in the middle: 1"), NagaraCastPose::Weight(0.5f, 1.f, 0.2f, 0.3f), 1.f);
	const float In = NagaraCastPose::Weight(0.1f, 1.f, 0.2f, 0.3f);
	const float Out = NagaraCastPose::Weight(0.85f, 1.f, 0.2f, 0.3f);
	TestTrue(FString::Printf(TEXT("easing in (%.2f) and out (%.2f) are between 0 and 1"), In, Out), In > 0.f && In < 1.f && Out > 0.f && Out < 1.f);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FNagaraCastPoseTimingTest, "Nagara.Combat.CastPose.FitsAstraTiming", NagaraCastPoseTestFlags)
bool FNagaraCastPoseTimingTest::RunTest(const FString&)
{
	// each Astra's keys run in time order, end at the spec's CastTime and put a key on its ImpactDelay: the blow lands in a
	// keyed pose. A spec timing change without new keys fails here.
	TArray<FNagaraAstraSpec> Specs;
	NagaraAstra::MakeDefaultSpecs(Specs);
	TestEqual(TEXT("four Astras"), Specs.Num(), 4);
	for (const FNagaraAstraSpec& S : Specs)
	{
		const TArray<FNagaraCastKey>& Keys = NagaraCastPose::KeysFor(S.Type);
		TestTrue(FString::Printf(TEXT("%s has keys"), *S.Name.ToString()), Keys.Num() >= 3);
		if (Keys.Num() < 3) { continue; }
		bool bOrdered = true;
		for (int32 i = 1; i < Keys.Num(); ++i) { bOrdered &= Keys[i].Time > Keys[i - 1].Time; }
		TestTrue(FString::Printf(TEXT("%s keys run in time order"), *S.Name.ToString()), bOrdered);
		TestTrue(FString::Printf(TEXT("%s ends at its cast time (%.2f vs %.2f)"), *S.Name.ToString(), Keys.Last().Time, S.CastTime),
			FMath::IsNearlyEqual(Keys.Last().Time, S.CastTime, 0.011f));
		const FNagaraCastKey& Hit = NagaraCastPose::ImpactKey(S.Type, S.ImpactDelay);
		TestTrue(FString::Printf(TEXT("%s has a key on its impact (%.2f vs %.2f)"), *S.Name.ToString(), Hit.Time, S.ImpactDelay),
			FMath::IsNearlyEqual(Hit.Time, S.ImpactDelay, 0.011f));
	}
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FNagaraCastPoseReadsTest, "Nagara.Combat.CastPose.ReadsAsIntended", NagaraCastPoseTestFlags)
bool FNagaraCastPoseReadsTest::RunTest(const FString&)
{
	TArray<FNagaraAstraSpec> Specs;
	NagaraAstra::MakeDefaultSpecs(Specs);
	auto Spec = [&](ENagaraAstraType T) -> const FNagaraAstraSpec& { return *Specs.FindByPredicate([T](const FNagaraAstraSpec& S) { return S.Type == T; }); };
	auto Highest = [](ENagaraAstraType T, float Before)
	{
		float Z = -1000.f;
		for (const FNagaraCastKey& K : NagaraCastPose::KeysFor(T)) { if (K.Time < Before) { Z = FMath::Max(Z, K.Hand.Z); } }
		return Z;
	};

	// Vajra Breaker: an overhead slam: the hilt goes above the head before the blow, and the blade ends pointing down-forward
	{
		const FNagaraAstraSpec& S = Spec(ENagaraAstraType::VajraBreaker);
		const FNagaraCastKey& Hit = NagaraCastPose::ImpactKey(S.Type, S.ImpactDelay);
		TestTrue(FString::Printf(TEXT("Breaker winds up high (%.0f cm above the chest, want > 35)"), Highest(S.Type, S.ImpactDelay)), Highest(S.Type, S.ImpactDelay) > 35.f);
		TestTrue(TEXT("Breaker lands low, blade forward and down, two-handed"), Hit.Hand.Z < -20.f && Hit.Blade.X > 0.f && Hit.Blade.Z < 0.f && Hit.OffHand > 0.9f);
	}
	// Serpent's Reach: a sweep: coiled to the right before the blow, the blade pointing left at it
	{
		const FNagaraAstraSpec& S = Spec(ENagaraAstraType::SerpentsReach);
		const FNagaraCastKey& Hit = NagaraCastPose::ImpactKey(S.Type, S.ImpactDelay);
		float MostRight = -1000.f;
		for (const FNagaraCastKey& K : NagaraCastPose::KeysFor(S.Type)) { if (K.Time < S.ImpactDelay) { MostRight = FMath::Max(MostRight, K.Hand.Y); } }
		TestTrue(FString::Printf(TEXT("Serpent coils right (%.0f cm, want > 30)"), MostRight), MostRight > 30.f);
		TestTrue(TEXT("Serpent sweeps: the blade points left at the blow"), Hit.Blade.GetSafeNormal().Y < -0.8f);
	}
	// Divine Bastion and Vajra Storm: the blade is driven point-down into the ground at the blow
	for (ENagaraAstraType T : { ENagaraAstraType::DivineBastion, ENagaraAstraType::VajraStorm })
	{
		const FNagaraAstraSpec& S = Spec(T);
		const FNagaraCastKey& Hit = NagaraCastPose::ImpactKey(T, S.ImpactDelay);
		TestTrue(FString::Printf(TEXT("%s plants the blade point-down (%.2f, want < -0.9)"), *S.Name.ToString(), Hit.Blade.GetSafeNormal().Z), Hit.Blade.GetSafeNormal().Z < -0.9f);
	}
	// Vajra Storm: the sword is raised to the sky before the plunge
	TestTrue(FString::Printf(TEXT("Storm raises the sword to the sky (%.0f cm, want > 50)"), Highest(ENagaraAstraType::VajraStorm, Spec(ENagaraAstraType::VajraStorm).ImpactDelay)),
		Highest(ENagaraAstraType::VajraStorm, Spec(ENagaraAstraType::VajraStorm).ImpactDelay) > 50.f);
	return true;
}

#endif
