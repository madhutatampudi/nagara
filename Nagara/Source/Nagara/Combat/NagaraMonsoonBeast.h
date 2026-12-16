// NAGARA - Storm's water elephant. A short-lived visual only. The Astra owns all gameplay.
#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "NagaraMonsoonBeast.generated.h"

class UMaterialInstanceDynamic;
class UStaticMeshComponent;

UCLASS(Transient, NotBlueprintable)
class ANagaraMonsoonBeast : public AActor
{
	GENERATED_BODY()

public:
	ANagaraMonsoonBeast();

	/** Bind before Setup for the first splash. World-space contact, at most two per frame. */
	TFunction<void(const FVector&)> OnPlant;

	/** Origin is the caster's feet at impact. False lets Storm use its painted fallback. */
	bool Setup(FVector Origin, FVector Aim);
	virtual void Tick(float DeltaSeconds) override;

private:
	UPROPERTY(Transient)
	TArray<TObjectPtr<UStaticMeshComponent>> Parts;

	UPROPERTY(Transient)
	TObjectPtr<UMaterialInstanceDynamic> Water;

	UPROPERTY(Transient)
	TObjectPtr<UMaterialInstanceDynamic> Ivory;

	// Contacts are in a fixed frame at the impact point. They stay put even when the caster moves.
	struct FFoot
	{
		int32 Cycle = INDEX_NONE;
		FVector Plant = FVector::ZeroVector;
		FVector Next = FVector::ZeroVector;
		bool bNextGrounded = false;
	};
	FFoot Feet[4];
	float Age = 0.f;
	int32 Contacts = 0;
	int32 GroundHits = 0;
	int32 Splashes = 0;

	FVector GroundedStep(int32 Leg, float Distance, bool& bGrounded);
	void Pose();
};
