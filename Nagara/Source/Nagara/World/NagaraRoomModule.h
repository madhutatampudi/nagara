// NAGARA - a handcrafted room module: bounds, metadata and entrance/exit sockets (brief 7.4).
// In Phase 4 the room's geometry is placed around it in the level; Phase 5 will spawn modules from this metadata.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "NagaraWorldTypes.h"
#include "NagaraRoomModule.generated.h"

class UBoxComponent;

UCLASS()
class ANagaraRoomModule : public AActor
{
	GENERATED_BODY()

public:

	ANagaraRoomModule();

	/** Position on the main route (0 = start) */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Room")
	int32 RouteIndex = 0;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Room")
	ENagaraRoomType RoomType = ENagaraRoomType::Path;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Room")
	FName Biome = TEXT("ForgottenForest");

	/** 1 (easy) to 5 (hard) */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Room", meta=(ClampMin=1, ClampMax=5))
	int32 Difficulty = 1;

	/** Banner title shown on first entry */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Room")
	FText DisplayName;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Room")
	FText Subtitle;

	/** Objective line shown while the player is in this room */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Room")
	FText Objective;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Room")
	TArray<FName> LandmarkTags;

	/** Entrance sockets, relative to the room. X points into the room. The first is the respawn point. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Room|Sockets", meta=(MakeEditWidget))
	TArray<FTransform> Entrances;

	/** Exit sockets, relative to the room. X points out of the room. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Room|Sockets", meta=(MakeEditWidget))
	TArray<FTransform> Exits;

	UFUNCTION(BlueprintPure, Category="Room")
	FTransform GetEntranceWorld(int32 Index = 0) const;

	UFUNCTION(BlueprintPure, Category="Room")
	FTransform GetExitWorld(int32 Index = 0) const;

	UBoxComponent* GetBounds() const { return Bounds; }

	FNagaraRoomInfo MakeInfo() const;

protected:

	/** Room area; entering it reports to the route subsystem and sets the respawn point */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Components")
	TObjectPtr<UBoxComponent> Bounds;

	virtual void BeginPlay() override;

	UFUNCTION()
	void OnBoundsOverlap(UPrimitiveComponent* OverlappedComp, AActor* OtherActor, UPrimitiveComponent* OtherComp,
		int32 OtherBodyIndex, bool bFromSweep, const FHitResult& SweepResult);
};
