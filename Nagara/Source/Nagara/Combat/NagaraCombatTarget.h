// NAGARA - anything that takes sword hits with block / dodge / stagger rules (player and enemies).

#pragma once

#include "CoreMinimal.h"
#include "UObject/Interface.h"
#include "NagaraCombatTypes.h"
#include "NagaraCombatTarget.generated.h"

UINTERFACE(MinimalAPI, NotBlueprintable)
class UNagaraCombatTarget : public UInterface
{
	GENERATED_BODY()
};

class INagaraCombatTarget
{
	GENERATED_BODY()

public:

	/** Resolves and applies a hit; returns what happened */
	virtual ENagaraHitResult ReceiveCombatHit(const FNagaraHit& Hit) = 0;

	/** Forces a stagger, e.g. after the target's attack was perfect-blocked */
	virtual void ForceStagger(float Duration, AActor* Source) = 0;

	/** True while the target can still be hit */
	virtual bool IsCombatAlive() const = 0;

	/** True while a finisher can be done on the target: an earned opening (perfect-block stagger, guard break, posture break) */
	virtual bool IsOpenToFinisher() const { return false; }

	/** Opens the target to a finisher for Duration seconds; it stays staggered at least that long */
	virtual void OpenToFinisher(float Duration) {}

	/** A finisher has started on the target: it turns to face By and holds still for HoldTime seconds, until the blow lands */
	virtual void BeginFinisher(AActor* By, float HoldTime) {}
};
