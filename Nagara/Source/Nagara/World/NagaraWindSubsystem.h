#pragma once

#include "CoreMinimal.h"
#include "Subsystems/WorldSubsystem.h"
#include "NagaraWindSubsystem.generated.h"

class UMaterialParameterCollection;

/** Publishes a shared wind field. Materials advance the gusts with shader time. */
UCLASS()
class UNagaraWindSubsystem : public UWorldSubsystem
{
	GENERATED_BODY()

public:
	void ConfigureWorldOne();

	UFUNCTION(BlueprintCallable, Category="Nagara|Wind")
	void SetWind(FVector Direction, float Strength, float GustFrequency, float GustStrength);

private:
	UPROPERTY(Transient)
	TObjectPtr<UMaterialParameterCollection> Collection;
};
