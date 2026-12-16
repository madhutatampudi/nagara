// NAGARA - foot lock rules (see NagaraFootLock.h).

#include "NagaraFootLock.h"

FVector NagaraFootLock::Update(FNagaraFootLockState& S, const FVector& ClipCS, const FTransform& C2W, float Dt,
	bool bActive, const FNagaraFootLockParams& P)
{
	Dt = FMath::Max(Dt, 0.f);
	if (!S.bInit)
	{
		if (P.bGroundedContacts && !bActive)
		{
			return ClipCS;
		}
		S.bInit = true;
		S.MinZ = ClipCS.Z;
		S.Offset = FVector::ZeroVector;
		S.bLocked = false;
		S.PrevClipWorld = C2W.TransformPosition(ClipCS);
		S.PrevBody = C2W.GetLocation();
	}
	// lowest recent height: follows the foot down at once, rises slowly (a new pose, a crouch)
	// A dodge or an airborne pose can dip below the standing sole. Learning that height
	// would disable planting for several strides after the character lands.
	if (bActive || !P.bGroundedContacts)
	{
		S.MinZ = FMath::Min(S.MinZ + P.Forget * Dt, ClipCS.Z);
	}
	// how fast the clip moves the foot over the ground, and how fast the body moves (horizontal, cm/s)
	const FVector ClipWorld = C2W.TransformPosition(ClipCS);
	const float FootGround = Dt > 0.f ? FVector::Dist2D(ClipWorld, S.PrevClipWorld) / Dt : 0.f;
	const float Body = Dt > 0.f ? FVector::Dist2D(C2W.GetLocation(), S.PrevBody) / Dt : 0.f;
	S.PrevClipWorld = ClipWorld;
	S.PrevBody = C2W.GetLocation();
	// down = low, and nearly still over the ground (a lifting or landing foot that still swings forward does not count)
	const bool bLow = bActive && (ClipCS.Z - S.MinZ) < P.Band;
	const bool bDown = bLow && FootGround < P.StillSpeed + P.StillSpeedPerBody * Body;

	// A one-frame velocity spike while the foot is low is not a new step.
	if (P.bGroundedContacts ? !bLow : !bDown)
	{
		S.bWaitLift = false;
	}
	if (bDown && !S.bLocked && !S.bWaitLift)
	{
		// touch-down: remember where the foot is now (including any correction still easing out, so nothing jumps)
		S.bLocked = true;
		S.LockWorld = C2W.TransformPosition(ClipCS + S.Offset);
		++S.Locks;
	}
	else if (!bDown && S.bLocked)
	{
		S.bLocked = false;   // lift-off: the offset eases back to the clip below
	}

	if (S.bLocked)
	{
		FVector Want = C2W.InverseTransformPosition(S.LockWorld) - ClipCS;
		Want.Z = 0.f;   // the clip keeps the foot's height and roll; only the slide along the ground is held
		if (Want.Size() > P.MaxOffset)
		{
			// the body has moved too far from the spot (dodge, sharp turn, respawn): let go and ease back
			S.bLocked = false;
			S.bWaitLift = true;
			++S.Breaks;
		}
		else
		{
			S.Offset = Want;
		}
	}
	if (S.bLocked)
	{
		S.LowSinceRelease = 0.f;
	}
	else
	{
		// a let-go foot still on the ground keeps its correction (easing it there would drag the foot along the ground)
		// until it lifts, for HoldLow at most; after a break (the body is far away) or in the air it eases straight out
		S.LowSinceRelease = bLow ? S.LowSinceRelease + Dt : 0.f;
		if (!bLow || S.bWaitLift || S.LowSinceRelease > P.HoldLow)
		{
			const float Keep = P.Release > 0.f ? FMath::Exp(-Dt / P.Release) : 0.f;
			S.Offset *= Keep;   // never larger than MaxOffset (a lock lets go first), so a teleport cannot sweep the foot far
		}
	}
	return ClipCS + S.Offset;
}
