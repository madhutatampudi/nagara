// NAGARA - spawns boulders at a point (top of a ramp) on an interval or in bursts for stress tests.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "NagaraBoulderSpawner.generated.h"

class ANagaraBoulder;
class UBillboardComponent;

UCLASS()
class ANagaraBoulderSpawner : public AActor
{
	GENERATED_BODY()

public:

	ANagaraBoulderSpawner();

	/** Spawns Count boulders at once (stress test). Raises the live limit to fit them. */
	UFUNCTION(BlueprintCallable, Category="Spawner")
	void SpawnBurst(int32 Count);

	/** Removes every boulder this spawner created */
	UFUNCTION(BlueprintCallable, Category="Spawner")
	void ClearBoulders();

	int32 GetAliveCount() const { return Alive.Num(); }

protected:

	UPROPERTY(VisibleAnywhere, Category="Components")
	TObjectPtr<USceneComponent> Root;

	/** Boulder Blueprint to spawn */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Spawner")
	TSubclassOf<ANagaraBoulder> BoulderClass;

	/** Seconds between automatic spawns (0 = only bursts) */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Spawner", meta=(ClampMin=0, Units="s"))
	float SpawnInterval = 2.5f;

	/** Most boulders alive from this spawner; the oldest is removed beyond it */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Spawner", meta=(ClampMin=1))
	int32 MaxAlive = 8;

	/** Seconds a boulder lives */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Spawner", meta=(ClampMin=1, Units="s"))
	float Lifetime = 20.f;

	/** Random horizontal scatter around the spawn point (cm) */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Spawner", meta=(ClampMin=0, Units="cm"))
	float ScatterRadius = 120.f;

	virtual void BeginPlay() override;

private:

	void SpawnOne();
	void SpawnOneAtLimit();
	void SpawnBurstStep();
	void Trim(int32 Limit);

	TArray<TWeakObjectPtr<AActor>> Alive;
	FTimerHandle SpawnTimer;
	FTimerHandle BurstTimer;
	int32 CurrentLimit = 0;
	int32 PendingBurst = 0;
	static constexpr float BurstInterval = 0.1f;
};
