// NAGARA - foot lock rules (2026-11-30; approved by the owner after the play-rate fix left a slide at jog and sprint).
// While a foot is down, its IK target stays where it landed in the world, so a clip whose planted foot moves unevenly
// (the retargeted jog: 404-591 cm/s within one step) no longer skates. When the foot lifts it is let go smoothly; when the
// body gets too far from the locked spot (a dodge, a sharp turn, a respawn) it is let go at once.
// Pure rules, no actor access (unit tests: Nagara.Hero.FootLock). Used by FNagaraHeroAnimProxy's leg IK step.

#pragma once

#include "CoreMinimal.h"

/** Tuning for the foot lock (all in the hero anim instance's Humanize settings) */
struct FNagaraFootLockParams
{
	/** a foot counts as down while it is within this height of its lowest recent height (cm, component space) */
	float Band = 3.f;
	/** how fast the remembered lowest height rises again when the pose changes (cm/s). The clip's foot height is in
	 *  component space, so slopes never move it; 2026-11-30: 8 cm/s let the band climb ~5 cm through a walk's swing */
	float Forget = 2.f;
	/** a foot also counts as down only while the clip moves it slower than this over the ground (cm/s), plus a share of
	 *  the body's speed (a sprint's planted foot wobbles more), so a foot still swinging forward never locks */
	float StillSpeed = 100.f;
	float StillSpeedPerBody = 0.3f;
	/** how long the foot takes to return to the clip after it lifts (s, time constant) */
	float Release = 0.08f;
	/** a foot let go while still on the ground keeps its correction this long at most, waiting to lift, so it is not
	 *  dragged along the ground (s). 2026-11-30: easing on the ground slid the first step from standing 11.7 cm */
	float HoldLow = 0.35f;
	/** the lock lets go when the locked spot is further than this from where the clip puts the foot (cm) */
	float MaxOffset = 18.f;
	/** Learn the floor from grounded poses and require actual lift after an overstretched plant. */
	bool bGroundedContacts = true;
};

/** One foot's lock state, kept between frames */
struct FNagaraFootLockState
{
	bool bInit = false;
	bool bLocked = false;
	bool bWaitLift = false;                    // after a break, the foot must lift before it can lock again (no stutter)
	FVector LockWorld = FVector::ZeroVector;   // where the foot landed (world)
	FVector Offset = FVector::ZeroVector;      // last applied correction (component space, horizontal)
	FVector PrevClipWorld = FVector::ZeroVector;   // where the clip put the foot last frame (world), for its ground speed
	FVector PrevBody = FVector::ZeroVector;        // the mesh's position last frame (world), for the body's speed
	float MinZ = 0.f;                          // lowest recent foot height (component space)
	float LowSinceRelease = 0.f;               // time a let-go foot has stayed on the ground (s)
	int32 Locks = 0;                           // times this foot has locked (for checks)
	int32 Breaks = 0;                          // times the lock let go because the body got too far
	FVector DebugEvalWorld = FVector::ZeroVector;  // where the leg IK actually put the foot (world, set by the anim layer)
};

namespace NagaraFootLock
{
	/** Match the authored 60 Hz easing without snapping weight shifts on a slow frame. */
	inline float EaseGait(float Value, float Target, float Dt, float Rate)
	{
		if (Dt <= 0.f) { return Value; }
		if (Rate <= 0.f || Rate >= 60.f) { return Target; }
		return FMath::Lerp(Target, Value, FMath::Pow(1.f - Rate / 60.f, Dt * 60.f));
	}

	/** Where the leg IK should put the foot this frame (component space). ClipCS is where the animation puts it;
	 *  ComponentToWorld is the mesh's transform this frame. bActive false (in the air, layer off) lets the foot go. */
	FVector Update(FNagaraFootLockState& State, const FVector& ClipCS, const FTransform& ComponentToWorld, float Dt,
		bool bActive, const FNagaraFootLockParams& Params);
}
