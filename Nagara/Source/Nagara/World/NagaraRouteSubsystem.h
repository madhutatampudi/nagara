// NAGARA - per-world route state: which room the player is in, banners, objective text, secrets and completion.
// Rooms, encounters and goals report here; the HUD reads it.

#pragma once

#include "CoreMinimal.h"
#include "Subsystems/WorldSubsystem.h"
#include "NagaraRouteSubsystem.generated.h"

class ANagaraRoomModule;

UCLASS()
class UNagaraRouteSubsystem : public UWorldSubsystem
{
	GENERATED_BODY()

public:

	/** Large centred title with a smaller subtitle, shown for Duration seconds */
	UFUNCTION(BlueprintCallable, Category="Nagara|Route")
	void ShowBanner(const FText& Title, const FText& Subtitle, float Duration = 3.5f);

	UFUNCTION(BlueprintCallable, Category="Nagara|Route")
	void SetObjective(const FText& Objective) { ObjectiveText = Objective; }

	void NotifyRoomEntered(ANagaraRoomModule* Room);
	void NotifySecretFound(const FText& Name);
	void NotifyRouteComplete();

	// ---------------- HUD / checks ----------------

	const FText& GetBannerTitle() const { return BannerTitle; }
	const FText& GetBannerSubtitle() const { return BannerSubtitle; }
	/** Seconds since the banner was shown; large when there is none */
	float GetBannerAge() const;
	float GetBannerDuration() const { return BannerDuration; }
	const FText& GetObjective() const { return ObjectiveText; }

	ANagaraRoomModule* GetCurrentRoom() const { return CurrentRoom.Get(); }
	int32 GetRoomsVisited() const { return VisitedRooms.Num(); }
	int32 GetSecretsFound() const { return SecretsFound; }
	bool IsRouteComplete() const { return bRouteComplete; }
	/** Seconds from entering the first room to the goal (or until now while running) */
	float GetRouteTime() const;

private:

	double Now() const;

	FText BannerTitle;
	FText BannerSubtitle;
	double BannerTime = -1000.0;
	float BannerDuration = 3.5f;
	FText ObjectiveText;

	TWeakObjectPtr<ANagaraRoomModule> CurrentRoom;
	TSet<TWeakObjectPtr<ANagaraRoomModule>> VisitedRooms;
	int32 SecretsFound = 0;
	bool bRouteComplete = false;
	double RouteStartTime = -1.0;
	double RouteEndTime = -1.0;
};
