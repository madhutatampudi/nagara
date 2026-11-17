// NAGARA - controller on the title map: applies the saved settings, then opens the title menu (CommonUI).

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/PlayerController.h"
#include "NagaraMenuPlayerController.generated.h"

class UNagaraScreen;

UCLASS()
class ANagaraMenuPlayerController : public APlayerController
{
	GENERATED_BODY()

public:
	ANagaraMenuPlayerController();

protected:
	virtual void BeginPlay() override;

	/** First screen on this map */
	UPROPERTY(EditAnywhere, Category="Menu")
	TSubclassOf<UNagaraScreen> FirstScreenClass;
};
