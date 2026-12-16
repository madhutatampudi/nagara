// NAGARA - hand-keyed Astra cast poses (see NagaraCastPose.h).

#include "NagaraCastPose.h"

namespace
{
	FNagaraCastKey Key(float Time, const FVector& Hand, const FVector& Blade, float OffHand, float Sink, float Pitch, float Twist)
	{
		FNagaraCastKey K;
		K.Time = Time; K.Hand = Hand; K.Blade = Blade; K.OffHand = OffHand; K.Sink = Sink; K.Pitch = Pitch; K.Twist = Twist;
		return K;
	}

	// the guard-ready pose every cast starts from (the block guard's hand and blade)
	const FVector ReadyHand(34.f, 10.f, 6.f);
	const FVector ReadyBlade(0.15f, -0.65f, 0.75f);
	// where every cast ends: the sword low in front, next to how the hero stands. Ending in the guard threw the blade over
	// the head after each blow and let it drop again.
	const FVector RestHand(30.f, 18.f, -16.f);
	const FVector RestBlade(0.85f, 0.15f, -0.5f);

	// Only carry velocity through a key when both neighbouring segments travel in
	// the same direction. Harmonic means keep short holds and reversals bounded.
	double ThroughSpeed(double Before, double After)
	{
		return Before * After > 0.0 ? 2.0 * Before * After / (Before + After) : 0.0;
	}

	TArray<FNagaraCastKey> MakeBreaker()
	{
		// Vajra Breaker (cast 0.95 s, impact 0.36): both hands take the hilt high behind the head, the hips load, then a
		// committed overhead slam that drives the blade into the ground ahead; the hero stays low through the shockwave.
		return {
			Key(0.00f, ReadyHand, ReadyBlade, 0.f, 0.f, 0.f, 0.f),
			Key(0.24f, FVector(2.f, 6.f, 46.f), FVector(-0.55f, 0.05f, 0.83f), 1.f, 2.f, -9.f, -8.f),   // wind-up: hilt over the head
			Key(0.36f, FVector(52.f, 2.f, -32.f), FVector(0.85f, 0.f, -0.52f), 1.f, 11.f, 18.f, 0.f),   // impact: blade into the ground
			Key(0.58f, FVector(50.f, 2.f, -34.f), FVector(0.8f, 0.f, -0.6f), 1.f, 13.f, 20.f, 0.f),     // hold low
			Key(0.95f, RestHand, RestBlade, 0.f, 0.f, 0.f, 0.f),
		};
	}

	TArray<FNagaraCastKey> MakeSerpent()
	{
		// Serpent's Reach (cast 0.62 s, impact 0.22): a quick coil to the right, a flat sweep across the body that throws the
		// crescent, the blade finishing out to the left.
		return {
			Key(0.00f, ReadyHand, ReadyBlade, 0.f, 0.f, 0.f, 0.f),
			Key(0.12f, FVector(6.f, 44.f, 6.f), FVector(-0.6f, 0.75f, 0.25f), 0.f, 4.f, -3.f, 26.f),     // coil: sword back to the right
			Key(0.22f, FVector(54.f, -4.f, 8.f), FVector(0.25f, -0.96f, 0.1f), 0.f, 6.f, 6.f, -10.f),    // impact: sweeping across
			Key(0.34f, FVector(34.f, -40.f, 6.f), FVector(-0.3f, -0.92f, 0.2f), 0.f, 6.f, 4.f, -30.f),   // follow-through to the left
			Key(0.62f, RestHand, RestBlade, 0.f, 0.f, 0.f, 0.f),
		};
	}

	TArray<FNagaraCastKey> MakeBastion()
	{
		// Divine Bastion (cast 0.5 s, impact 0.14): fast, defensive. Both hands lift the sword point-down and plant it before
		// the body; the hero leans over the hilt while the barrier rises.
		return {
			Key(0.00f, ReadyHand, ReadyBlade, 0.f, 0.f, 0.f, 0.f),
			Key(0.08f, FVector(30.f, 0.f, 16.f), FVector(0.1f, 0.f, -1.f), 1.f, 3.f, -3.f, 0.f),          // lift, point down
			Key(0.14f, FVector(42.f, 0.f, -26.f), FVector(0.15f, 0.f, -1.f), 1.f, 13.f, 12.f, 0.f),       // impact: planted
			Key(0.38f, FVector(42.f, 0.f, -27.f), FVector(0.15f, 0.f, -1.f), 1.f, 14.f, 13.f, 0.f),       // hold over the hilt
			Key(0.50f, RestHand, RestBlade, 0.f, 0.f, 0.f, 0.f),
		};
	}

	TArray<FNagaraCastKey> MakeStorm()
	{
		// Vajra Storm (cast 1.45 s, impact 0.68; the hero rises and hovers for 0.5 s): the sword goes up to the sky through the
		// rise, the chest arches back, then the hero plunges and drives the blade straight down on landing.
		return {
			Key(0.00f, ReadyHand, ReadyBlade, 0.f, 0.f, 0.f, 0.f),
			Key(0.34f, FVector(10.f, 10.f, 62.f), FVector(0.02f, 0.f, 1.f), 0.f, 0.f, -15.f, 0.f),        // sword to the sky
			Key(0.56f, FVector(8.f, 10.f, 64.f), FVector(-0.05f, 0.f, 1.f), 0.f, 0.f, -18.f, 0.f),        // held through the hover
			Key(0.63f, FVector(30.f, 4.f, 30.f), FVector(0.6f, 0.f, -0.8f), 1.f, 4.f, 6.f, 0.f),          // the plunge begins
			Key(0.68f, FVector(44.f, 0.f, -44.f), FVector(0.2f, 0.f, -0.98f), 1.f, 18.f, 26.f, 0.f),      // impact: blade into the ground
			Key(1.00f, FVector(44.f, 0.f, -45.f), FVector(0.2f, 0.f, -0.98f), 1.f, 16.f, 24.f, 0.f),      // hold through the strikes
			Key(1.45f, RestHand, RestBlade, 0.f, 0.f, 0.f, 0.f),
		};
	}
}

FNagaraCastPoseSample NagaraCastPose::Sample(const TArray<FNagaraCastKey>& Keys, float T)
{
	FNagaraCastPoseSample S;
	if (Keys.Num() == 0)
	{
		return S;
	}
	auto From = [](const FNagaraCastKey& K)
	{
		FNagaraCastPoseSample P;
		P.Hand = K.Hand; P.Blade = K.Blade.GetSafeNormal(); P.OffHand = K.OffHand; P.Sink = K.Sink; P.Pitch = K.Pitch; P.Twist = K.Twist;
		return P;
	};
	if (T <= Keys[0].Time)
	{
		return From(Keys[0]);
	}
	for (int32 i = 1; i < Keys.Num(); ++i)
	{
		if (T <= Keys[i].Time)
		{
			const FNagaraCastKey& A = Keys[i - 1];
			const FNagaraCastKey& B = Keys[i];
			const float Span = FMath::Max(B.Time - A.Time, KINDA_SMALL_NUMBER);
			const float Phase = FMath::Clamp((T - A.Time) / Span, 0.f, 1.f);
			const float U = FMath::SmoothStep(0.f, 1.f, Phase);
			const FNagaraCastKey& Prev = Keys[FMath::Max(0, i - 2)];
			const FNagaraCastKey& Next = Keys[FMath::Min(Keys.Num() - 1, i + 1)];
			const double Lead = Span / FMath::Max(A.Time - Prev.Time, KINDA_SMALL_NUMBER);
			const double Trail = Span / FMath::Max(Next.Time - B.Time, KINDA_SMALL_NUMBER);
			auto Curve = [=](double P, double Start, double End, double N)
			{
				return FMath::CubicInterp(Start, ThroughSpeed((Start - P) * Lead, End - Start),
					End, ThroughSpeed(End - Start, (N - End) * Trail), double(Phase));
			};
			for (int32 Axis = 0; Axis < 3; ++Axis)
			{
				S.Hand[Axis] = Curve(Prev.Hand[Axis], A.Hand[Axis], B.Hand[Axis], Next.Hand[Axis]);
			}
			// An eased chord used to concentrate almost an entire reversal in one frame.
			const FVector FromDir = A.Blade.GetSafeNormal();
			const FQuat Arc = FQuat::FindBetweenNormals(FromDir, B.Blade.GetSafeNormal());
			S.Blade = FQuat::Slerp(FQuat::Identity, Arc, U).RotateVector(FromDir);
			S.OffHand = FMath::Lerp(A.OffHand, B.OffHand, U);
			S.Sink = float(Curve(Prev.Sink, A.Sink, B.Sink, Next.Sink));
			S.Pitch = float(Curve(Prev.Pitch, A.Pitch, B.Pitch, Next.Pitch));
			S.Twist = float(Curve(Prev.Twist, A.Twist, B.Twist, Next.Twist));
			return S;
		}
	}
	return From(Keys.Last());
}

float NagaraCastPose::Weight(float T, float CastTime, float BlendIn, float BlendOut)
{
	if (T < 0.f || T > CastTime)
	{
		return 0.f;
	}
	const float In = BlendIn > 0.f ? FMath::SmoothStep(0.f, 1.f, T / BlendIn) : 1.f;
	const float Out = BlendOut > 0.f ? FMath::SmoothStep(0.f, 1.f, (CastTime - T) / BlendOut) : 1.f;
	return FMath::Min(In, Out);
}

const TArray<FNagaraCastKey>& NagaraCastPose::KeysFor(ENagaraAstraType Type)
{
	static const TArray<FNagaraCastKey> Breaker = MakeBreaker();
	static const TArray<FNagaraCastKey> Serpent = MakeSerpent();
	static const TArray<FNagaraCastKey> Bastion = MakeBastion();
	static const TArray<FNagaraCastKey> Storm = MakeStorm();
	switch (Type)
	{
	case ENagaraAstraType::SerpentsReach: return Serpent;
	case ENagaraAstraType::DivineBastion: return Bastion;
	case ENagaraAstraType::VajraStorm:    return Storm;
	default:                              return Breaker;
	}
}

const FNagaraCastKey& NagaraCastPose::ImpactKey(ENagaraAstraType Type, float ImpactDelay)
{
	const TArray<FNagaraCastKey>& Keys = KeysFor(Type);
	int32 Best = 0;
	for (int32 i = 1; i < Keys.Num(); ++i)
	{
		if (FMath::Abs(Keys[i].Time - ImpactDelay) < FMath::Abs(Keys[Best].Time - ImpactDelay)) { Best = i; }
	}
	return Keys[Best];
}
