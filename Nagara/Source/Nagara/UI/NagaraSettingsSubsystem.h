// NAGARA - re-applies the player's "Live" settings (audio, look, vibration, brightness, colour filter, subtitles)
// after every map load, including the reload that starts each new loop. No ini change needed: game-instance
// subsystems are created automatically. Does nothing when the settings class is not switched (fail-closed).

#pragma once

#include "CoreMinimal.h"
#include "Subsystems/GameInstanceSubsystem.h"
#include "NagaraSettingsSubsystem.generated.h"

UCLASS()
class UNagaraSettingsSubsystem : public UGameInstanceSubsystem
{
	GENERATED_BODY()

public:
	virtual void Initialize(FSubsystemCollectionBase& Collection) override;
	virtual void Deinitialize() override;

private:
	void HandlePostLoadMap(UWorld* World);
	FDelegateHandle PostLoadMapHandle;
};
