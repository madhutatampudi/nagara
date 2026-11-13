// NAGARA - forest traps. Kinematic (no rigid bodies), so they cost nothing in the physics budget.
// Both hurt anything that takes combat hits, so the player can lure raiders into them.
// Hits go through the normal hit rules: dodging through a trap avoids it, blocking softens it.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "NagaraPhysicsInterfaces.h"
#include "NagaraTraps.generated.h"

class UBoxComponent;
class UStaticMeshComponent;

/** Shared hit cooldown so a trap hits each victim once per pass */
USTRUCT()
struct FNagaraTrapHitMemory
{
	GENERATED_BODY()

	TMap<TWeakObjectPtr<AActor>, double> LastHit;

	bool CanHit(AActor* Victim, double Now, float Cooldown) const;
	void Remember(AActor* Victim, double Now) { LastHit.Add(Victim, Now); }
};

/** Log hanging from ropes that swings across the path */
UCLASS()
class ANagaraSwingTrap : public AActor, public INagaraActivatable
{
	GENERATED_BODY()

public:

	ANagaraSwingTrap();

	virtual void Tick(float DeltaSeconds) override;
	virtual void SetActivated_Implementation(bool bActive, AActor* ActivatedBy) override { bRunning = bActive; }

	/** Swing half-angle (degrees) */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Trap", meta=(ClampMin=0, ClampMax=85))
	float Amplitude = 60.f;

	/** Seconds for a full back-and-forth swing */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Trap", meta=(ClampMin=0.5, Units="s"))
	float Period = 3.2f;

	/** 0-1 offset into the swing, to desynchronise several traps */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Trap", meta=(ClampMin=0, ClampMax=1))
	float PhaseOffset = 0.f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Trap", meta=(ClampMin=0))
	float Damage = 20.f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Trap", meta=(ClampMin=0))
	float Knockback = 800.f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Trap", meta=(ClampMin=0))
	float Launch = 250.f;

	/** Height of the rope pivot above the actor origin (cm) */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Trap", meta=(ClampMin=100, Units="cm"))
	float PivotHeight = 650.f;

	/** Rope length from pivot to log centre (cm) */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Trap", meta=(ClampMin=50, Units="cm"))
	float RopeLength = 520.f;

	/** World location of the log right now */
	FVector GetLogLocation() const;

	/** Materials for generated rooms (placed traps set them in the editor) */
	void SetTrapMaterials(UMaterialInterface* LogMat, UMaterialInterface* RopeMat);

protected:

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Components")
	TObjectPtr<USceneComponent> Root;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Components")
	TObjectPtr<USceneComponent> Pivot;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Components")
	TObjectPtr<UStaticMeshComponent> Rope;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Components")
	TObjectPtr<UStaticMeshComponent> Log;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Components")
	TObjectPtr<UBoxComponent> HitBox;

	virtual void OnConstruction(const FTransform& Transform) override;

private:

	void LayoutParts();

	bool bRunning = true;
	FVector PrevLogLocation = FVector::ZeroVector;
	FNagaraTrapHitMemory Memory;
};

/** Floor plate whose spikes warn, shoot up and retract on a cycle */
UCLASS()
class ANagaraSpikeTrap : public AActor, public INagaraActivatable
{
	GENERATED_BODY()

public:

	ANagaraSpikeTrap();

	virtual void Tick(float DeltaSeconds) override;
	virtual void SetActivated_Implementation(bool bActive, AActor* ActivatedBy) override { bRunning = bActive; }

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Trap", meta=(ClampMin=0, Units="s"))
	float RestTime = 1.6f;

	/** Spikes peek out first so the player can react */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Trap", meta=(ClampMin=0, Units="s"))
	float WarnTime = 0.6f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Trap", meta=(ClampMin=0, Units="s"))
	float UpTime = 0.8f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Trap", meta=(ClampMin=0, Units="s"))
	float DownTime = 0.4f;

	/** Seconds added to the clock, to stagger neighbouring plates */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Trap", meta=(Units="s"))
	float CycleOffset = 0.f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Trap", meta=(ClampMin=0))
	float Damage = 15.f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Trap", meta=(ClampMin=0))
	float Launch = 350.f;

	/** Height the spikes rise to (cm) */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Trap", meta=(ClampMin=10, Units="cm"))
	float SpikeHeight = 90.f;

	/** Materials for generated rooms (placed traps set them in the editor) */
	void SetTrapMaterials(UMaterialInterface* BaseMat, UMaterialInterface* SpikeMat);

protected:

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Components")
	TObjectPtr<UBoxComponent> Area;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Components")
	TObjectPtr<UStaticMeshComponent> Base;

	/** Holds the spikes; moved up and down as one */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Components")
	TObjectPtr<USceneComponent> SpikeRoot;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Components")
	TArray<TObjectPtr<UStaticMeshComponent>> Spikes;

private:

	bool bRunning = true;
	FNagaraTrapHitMemory Memory;
};
