// NAGARA - settings re-apply after map loads. See the header.

#include "NagaraSettingsSubsystem.h"
#include "NagaraGameUserSettings.h"
#include "Engine/GameInstance.h"
#include "Engine/World.h"
#include "UObject/UObjectGlobals.h"

void UNagaraSettingsSubsystem::Initialize(FSubsystemCollectionBase& Collection)
{
	Super::Initialize(Collection);
	PostLoadMapHandle = FCoreUObjectDelegates::PostLoadMapWithWorld.AddUObject(this, &UNagaraSettingsSubsystem::HandlePostLoadMap);
}

void UNagaraSettingsSubsystem::Deinitialize()
{
	FCoreUObjectDelegates::PostLoadMapWithWorld.Remove(PostLoadMapHandle);
	Super::Deinitialize();
}

void UNagaraSettingsSubsystem::HandlePostLoadMap(UWorld* World)
{
	if (!World || World->GetGameInstance() != GetGameInstance())
	{
		return;
	}
	if (UNagaraGameUserSettings* Settings = UNagaraGameUserSettings::Get())
	{
		Settings->ApplyRuntime(World);
	}
}
