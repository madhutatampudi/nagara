// NAGARA - per-world route state: which room the player is in, banners, objective text, secrets and completion.
// Rooms, encounters and goals report here; the HUD reads it.

#pragma once

#include "CoreMinimal.h"
#include "Subsystems/WorldSubsystem.h"
#include "NagaraRouteSubsystem.generated.h"

class ANagaraRoomModule;
enum class ENagaraMissionKind : uint8;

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

	/** Bottom-center non-blocking speaker whisper for story dialogue & companion guidance */
	UFUNCTION(BlueprintCallable, Category="Nagara|Route")
	void ShowWhisper(const FText& Speaker, const FText& Line, float Duration = 4.f);

	// Opt-in World 1 draft. This world owns the entire queue, including replay suppression.
	void BeginForestDraft();
	void TickForestDraft(bool bOnDeck);
	void ForestMissionDone(ENagaraMissionKind Kind, bool bQuiet);
	void ForestHallCleared();
	bool IsForestDraft() const { return bForestDraft; }
	bool HasForestLine(FName Id) const { return ForestSeen.Contains(Id); }
	bool ForestQueueEmpty() const { return ForestLines.IsEmpty(); }

	/** Sets or clears a world-space compass target (First Light, Ember Camp, Shrine, etc.) */
	UFUNCTION(BlueprintCallable, Category="Nagara|Route")
	void SetGuideTarget(const FVector& WorldLoc, bool bHasTarget = true);
	void ClearGuideTarget() { bHasGuideTarget = false; }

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

	const FText& GetWhisperSpeaker() const { return WhisperSpeaker; }
	const FText& GetWhisperLine() const { return WhisperLine; }
	float GetWhisperAge() const;
	float GetWhisperDuration() const { return WhisperDuration; }

	bool HasGuideTarget() const { return bHasGuideTarget; }
	FVector GetGuideTarget() const { return GuideTarget; }

	ANagaraRoomModule* GetCurrentRoom() const { return CurrentRoom.Get(); }
	int32 GetRoomsVisited() const { return VisitedRooms.Num(); }
	int32 GetSecretsFound() const { return SecretsFound; }
	bool IsRouteComplete() const { return bRouteComplete; }
	/** Seconds from entering the first room to the goal (or until now while running) */
	float GetRouteTime() const;

private:

	double Now() const;
	void QueueForestLine(FName Id, const FText& Text, float Seconds, bool bWorker = false);
	struct FForestLine
	{
		FName Id;
		FText Text;
		float Seconds;
		bool bWorker;
	};
	TArray<FForestLine> ForestLines;
	TSet<FName> ForestSeen;
	double ForestStart = 0.0;
	bool bForestDraft = false;
	bool bMetWorker = false;
	bool bReachedDeck = false;

	FText BannerTitle;
	FText BannerSubtitle;
	double BannerTime = -1000.0;
	float BannerDuration = 3.5f;
	FText ObjectiveText;

	FText WhisperSpeaker;
	FText WhisperLine;
	double WhisperTime = -1000.0;
	float WhisperDuration = 4.f;

	bool bHasGuideTarget = false;
	FVector GuideTarget = FVector::ZeroVector;

	TWeakObjectPtr<ANagaraRoomModule> CurrentRoom;
	TSet<TWeakObjectPtr<ANagaraRoomModule>> VisitedRooms;
	int32 SecretsFound = 0;
	bool bRouteComplete = false;
	double RouteStartTime = -1.0;
	double RouteEndTime = -1.0;
};
