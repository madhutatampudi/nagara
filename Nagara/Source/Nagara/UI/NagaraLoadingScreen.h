// NAGARA - the loading screen (owner 2026-11-28: "it should have a proper loading screen").
// Shown by the engine's movie player from the start of every map load until the map has loaded. The open world builds
// its land inside the map's BeginPlay, which runs before the load counts as finished, so the screen also covers the
// world build (about 5-6 s). It is drawn on the loading thread, so it keeps animating while the game thread is busy.
// Shows: the game's name, where the player is going (world name or story chapter), a spinner and a controls tip.

#pragma once

#include "CoreMinimal.h"
#include "Subsystems/GameInstanceSubsystem.h"
#include "NagaraLoadingScreen.generated.h"

class UTexture2D;

UCLASS()
class UNagaraLoadingScreenSubsystem : public UGameInstanceSubsystem
{
	GENERATED_BODY()

public:
	virtual void Initialize(FSubsystemCollectionBase& Collection) override;
	virtual void Deinitialize() override;

	/** What the screen says for a map: the world or chapter being entered (pure, so it can be tested) */
	static FText DestinationText(const FString& MapName, int32 WorldIndex);
	/** A controls tip, picked from Seed */
	static FText TipText(uint32 Seed);

private:
	void OnPreLoadMap(const FString& MapName);

	/** Held here so garbage collection during the map load cannot free the picture the loading thread draws */
	UPROPERTY() TObjectPtr<UTexture2D> Backdrop = nullptr;
	FDelegateHandle PreLoadHandle;
	uint32 Loads = 0;
};
