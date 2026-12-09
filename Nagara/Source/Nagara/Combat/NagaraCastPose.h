// NAGARA - hand-keyed Astra cast poses (2026-11-30; owner chose hand-made cast animation, no download). The four Astras
// had no cast animation at all (their FNagaraAstraSpec::Anim is empty). Each cast is a short list of keys, written by hand:
// where the sword hand sits relative to the chest, which way the blade points, whether the off hand joins the grip, how far
// the hips sink and the chest pitches and twists. The hero anim layer eases between the keys and reaches them with IK.
// Pure rules (unit tests: Nagara.Combat.CastPose). Directions are the hero's: X forward, Y right, Z up.

#pragma once

#include "CoreMinimal.h"
#include "NagaraAstraTypes.h"

/** One key of a cast pose, at Time seconds after the cast starts */
struct FNagaraCastKey
{
	float Time = 0.f;
	/** sword hand relative to the chest (spine_03): forward, right, up (cm) */
	FVector Hand = FVector(34.f, 10.f, 6.f);
	/** blade direction: forward, right, up (normalised when used) */
	FVector Blade = FVector(0.15f, -0.65f, 0.75f);
	/** 0 = the off hand hangs free, 1 = it joins the grip (two-handed) */
	float OffHand = 0.f;
	/** hips drop (cm); chest pitch, + forward (deg); shoulders twist, + to the right (deg) */
	float Sink = 0.f;
	float Pitch = 0.f;
	float Twist = 0.f;
};

/** A sampled pose (the key fields without the time) */
struct FNagaraCastPoseSample
{
	FVector Hand = FVector::ZeroVector;
	FVector Blade = FVector::UpVector;
	float OffHand = 0.f;
	float Sink = 0.f;
	float Pitch = 0.f;
	float Twist = 0.f;
};

namespace NagaraCastPose
{
	/** The pose T seconds into the cast: eased (smoothstep) between the two keys around T, held at the first and last key */
	FNagaraCastPoseSample Sample(const TArray<FNagaraCastKey>& Keys, float T);

	/** How much the cast pose shows T seconds in: eases in over BlendIn, holds, eases out over the last BlendOut of CastTime */
	float Weight(float T, float CastTime, float BlendIn, float BlendOut);

	/** The hand-keyed poses for one Astra (times fit the default specs' CastTime and ImpactDelay) */
	const TArray<FNagaraCastKey>& KeysFor(ENagaraAstraType Type);

	/** The key closest to the Astra's impact (for checks): the pose the blow lands in */
	const FNagaraCastKey& ImpactKey(ENagaraAstraType Type, float ImpactDelay);
}
