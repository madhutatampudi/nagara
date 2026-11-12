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
};
