// NAGARA - Automated runtime Story Act I verification (-NagaraStoryCheck on Lvl_Mission1).
#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "NagaraStoryCheck.generated.h"

UCLASS()
class ANagaraStoryCheck : public AActor
{
	GENERATED_BODY()

public:

	ANagaraStoryCheck();

protected:

	virtual void BeginPlay() override;
	virtual void Tick(float DeltaSeconds) override;

private:

	enum class EStage : uint8
	{
		Warmup,
		TorvanBoon,
		BridgeCheckpointAndRetry,
		BridgeRaidersClear,
		CourtyardPuzzle,
		EmberCampAndPortal,
		Done
	};

	EStage Stage = EStage::Warmup;
	int32 Step = 0;
	double StageStart = 0.0;
	int32 PassCount = 0;
	int32 FailCount = 0;

	void Record(const TCHAR* Name, bool bPass, const FString& Detail);
	void NextStage(EStage NewStage);
};
