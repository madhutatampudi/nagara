// NAGARA - physics budget manager: activation by distance, active-body cap, ragdoll cap, debris lifetime, stats.

#pragma once

#include "CoreMinimal.h"
#include "Subsystems/WorldSubsystem.h"
#include "NagaraPhysicsSubsystem.generated.h"

class UNagaraPhysicsObjectComponent;
class USkeletalMeshComponent;

/** Snapshot of physics budget usage (shown by nagara.Physics.Debug 1 and written to CSV profiles) */
USTRUCT(BlueprintType)
struct FNagaraPhysicsStats
{
	GENERATED_BODY()

	UPROPERTY(BlueprintReadOnly, Category="Physics") int32 RegisteredBodies = 0;
	UPROPERTY(BlueprintReadOnly, Category="Physics") int32 SimulatingBodies = 0;
	UPROPERTY(BlueprintReadOnly, Category="Physics") int32 AwakeBodies = 0;
	UPROPERTY(BlueprintReadOnly, Category="Physics") int32 ActiveRagdolls = 0;
	UPROPERTY(BlueprintReadOnly, Category="Physics") int32 Debris = 0;
	UPROPERTY(BlueprintReadOnly, Category="Physics") int32 MaxActiveBodies = 0;
};

/**
 *  One per game world. Budgets are console variables so PC/mobile device profiles can differ:
 *    nagara.Physics.MaxActiveBodies, .MaxRagdolls, .MaxDebris, .DebrisLifetime,
 *    .ActivationRadius, .RagdollSettleTime, .Debug
 */
UCLASS()
class UNagaraPhysicsSubsystem : public UTickableWorldSubsystem
{
	GENERATED_BODY()

public:

	// Registration -------------------------------------------------

	void RegisterObject(UNagaraPhysicsObjectComponent* Object);
	void UnregisterObject(UNagaraPhysicsObjectComponent* Object);

	/** Debris actors are destroyed after the lifetime, or oldest-first when over the cap */
	UFUNCTION(BlueprintCallable, Category="Nagara|Physics")
	void RegisterDebris(AActor* DebrisActor);

	/** Starts tracking a ragdoll. Freezes the oldest active ragdoll(s) if this would exceed the cap. */
	UFUNCTION(BlueprintCallable, Category="Nagara|Physics")
	void RegisterRagdoll(USkeletalMeshComponent* RagdollMesh);

	/** Stops tracking a ragdoll (e.g. the character got back up) */
	UFUNCTION(BlueprintCallable, Category="Nagara|Physics")
	void UnregisterRagdoll(USkeletalMeshComponent* RagdollMesh);

	UFUNCTION(BlueprintPure, Category="Nagara|Physics")
	FNagaraPhysicsStats GetStats() const { return Stats; }

	// UTickableWorldSubsystem ----------------------------------------

	virtual void Tick(float DeltaTime) override;
	virtual TStatId GetStatId() const override;
	virtual bool DoesSupportWorldType(const EWorldType::Type WorldType) const override;

private:

	void UpdateActivation();
	void UpdateDebris();
	void UpdateRagdolls();
	void UpdateStats();
	void DrawDebug() const;
	bool GetViewerLocation(FVector& OutLocation) const;

	struct FDebrisEntry
	{
		TWeakObjectPtr<AActor> Actor;
		double SpawnTime = 0.0;
	};

	struct FRagdollEntry
	{
		TWeakObjectPtr<USkeletalMeshComponent> Mesh;
		double StartTime = 0.0;
	};

	TArray<TWeakObjectPtr<UNagaraPhysicsObjectComponent>> Objects;
	TArray<FDebrisEntry> DebrisList;      // oldest first
	TArray<FRagdollEntry> ActiveRagdolls; // oldest first

	FNagaraPhysicsStats Stats;
	float ActivationAccumulator = 0.f;
};
