// World 1 NPCs keep their idle sequence running underneath a small upper-body layer.
#pragma once

#include "CoreMinimal.h"
#include "Animation/AnimSingleNodeInstance.h"
#include "NagaraNpcAnimInstance.generated.h"

UCLASS(Transient)
class UNagaraNpcAnimInstance : public UAnimSingleNodeInstance
{
	GENERATED_BODY()

public:
	void ReactToHero();

protected:
	virtual FAnimInstanceProxy* CreateAnimInstanceProxy() override;

private:
	friend struct FNagaraNpcAnimProxy;
	double ReactionStart = -10.0;
};
