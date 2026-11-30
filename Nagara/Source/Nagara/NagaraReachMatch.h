// NAGARA - attack reach matching for bodies on a shared skeleton (2026-11-30). The second hero shares the Eternal Warrior's
// skeleton and animations but his arms are about 10 cm shorter, so every swing traced a tighter, higher arc and the rising
// slash passed over a target the Eternal Warrior hits. The animation's rotations are the same for both bodies; run through
// the skeleton's own (Eternal Warrior) bone lengths they give the hand position the swings were tuned for. During attacks
// the anim layer reaches the sword hand toward that position, taken relative to this body's shoulder.
// Pure rules (unit tests: Nagara.Hero.ReachMatch).

#pragma once

#include "CoreMinimal.h"

namespace NagaraReachMatch
{
	/** Where the hand would be, measured from the shoulder, with the reference arm lengths: this pose's component-space
	 *  rotations of the upper arm and forearm applied to the reference local offsets of the forearm (from the upper arm)
	 *  and the hand (from the forearm). Lay it onto any body's shoulder. */
	FVector ReferenceHandFromShoulder(const FQuat& UpperArmRot, const FQuat& LowerArmRot, const FVector& RefLowerArmOffset,
		const FVector& RefHandOffset);
}
