// NAGARA - run pickups: healing, Astra charge and temporary power-ups that last until the loop resets.
// Names and effects are gameplay placeholders, not lore (Story Bible 2A).

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "NagaraPickup.generated.h"

class USphereComponent;
class UStaticMeshComponent;
class UPointLightComponent;
class UStaticMesh;
struct FRandomStream;

UENUM(BlueprintType)
enum class ENagaraPickupType : uint8
{
	Health,       // restores health now
	AstraCharge,  // Astra ready immediately
	Might,        // more damage dealt this run
	Swiftness,    // faster movement this run
	Ward          // less damage taken this run
};

UCLASS()
class ANagaraPickup : public AActor
{
	GENERATED_BODY()

public:

	ANagaraPickup();

	virtual void Tick(float DeltaSeconds) override;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Pickup")
	ENagaraPickupType Type = ENagaraPickupType::Health;

	/** Rare pickups are larger and twice as strong (secret rooms, treasure rooms, elite rewards) */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Pickup")
	bool bRare = false;

	/** When true (Open World shrines / Story altars), touching offers a 1-of-3 Specialist Boon draft */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Pickup")
	bool bBoonDraft = false;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Pickup")
	bool bRareRoll = false;

	UFUNCTION(BlueprintPure, Category="Pickup")
	bool IsCollected() const { return bCollected; }

	/** Seeded choice of pickup. Health is the most common; rare rolls favour the lasting power-ups. */
	static ENagaraPickupType RollType(FRandomStream& Rng, bool bRareRoll);

	static FLinearColor ColorFor(ENagaraPickupType InType);

protected:

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Components")
	TObjectPtr<USphereComponent> Trigger;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Components")
	TObjectPtr<UStaticMeshComponent> Visual;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Components")
	TObjectPtr<UPointLightComponent> Glow;

	virtual void BeginPlay() override;

	UFUNCTION()
	void OnTriggerOverlap(UPrimitiveComponent* OverlappedComp, AActor* OtherActor, UPrimitiveComponent* OtherComp,
		int32 OtherBodyIndex, bool bFromSweep, const FHitResult& SweepResult);

private:

	UPROPERTY() TObjectPtr<UStaticMesh> SphereMesh;
	UPROPERTY() TObjectPtr<UStaticMesh> ConeMesh;
	UPROPERTY() TObjectPtr<UStaticMesh> CubeMesh;

	bool bCollected = false;
	float Phase = 0.f;
};
