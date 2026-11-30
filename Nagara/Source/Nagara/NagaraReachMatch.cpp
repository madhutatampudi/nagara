// NAGARA - attack reach matching (see NagaraReachMatch.h).

#include "NagaraReachMatch.h"

FVector NagaraReachMatch::ReferenceHandFromShoulder(const FQuat& UpperArmRot, const FQuat& LowerArmRot, const FVector& RefLowerArmOffset,
	const FVector& RefHandOffset)
{
	// from the shoulder: the elbow is the forearm offset turned by the upper arm, the hand the hand offset turned by the forearm
	const FVector Elbow = UpperArmRot.RotateVector(RefLowerArmOffset);
	return Elbow + LowerArmRot.RotateVector(RefHandOffset);
}
