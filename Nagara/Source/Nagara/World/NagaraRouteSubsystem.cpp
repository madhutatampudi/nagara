// NAGARA - route state.

#include "NagaraRouteSubsystem.h"
#include "NagaraRoomModule.h"
#include "Engine/World.h"

DEFINE_LOG_CATEGORY_STATIC(LogNagaraRoute, Log, All);

double UNagaraRouteSubsystem::Now() const
{
	const UWorld* World = GetWorld();
	return World ? World->GetTimeSeconds() : 0.0;
}

void UNagaraRouteSubsystem::ShowBanner(const FText& Title, const FText& Subtitle, float Duration)
{
	BannerTitle = Title;
	BannerSubtitle = Subtitle;
	BannerDuration = FMath::Max(Duration, 0.1f);
	BannerTime = Now();
}

float UNagaraRouteSubsystem::GetBannerAge() const
{
	return float(Now() - BannerTime);
}

void UNagaraRouteSubsystem::ShowWhisper(const FText& Speaker, const FText& Line, float Duration)
{
	WhisperSpeaker = Speaker;
	WhisperLine = Line;
	WhisperDuration = FMath::Max(Duration, 0.25f);
	WhisperTime = Now();
}

float UNagaraRouteSubsystem::GetWhisperAge() const
{
	return float(Now() - WhisperTime);
}

void UNagaraRouteSubsystem::SetGuideTarget(const FVector& WorldLoc, bool bHasTarget)
{
	GuideTarget = WorldLoc;
	bHasGuideTarget = bHasTarget;
}

void UNagaraRouteSubsystem::NotifyRoomEntered(ANagaraRoomModule* Room)
{
	if (!Room || CurrentRoom.Get() == Room)
	{
		return;
	}
	CurrentRoom = Room;
	const bool bFirstVisit = !VisitedRooms.Contains(Room);
	VisitedRooms.Add(Room);
	if (RouteStartTime < 0.0)
	{
		RouteStartTime = Now();
	}
	if (bFirstVisit && !Room->DisplayName.IsEmpty())
	{
		ShowBanner(Room->DisplayName, Room->Subtitle);
	}
	if (!Room->Objective.IsEmpty() && !bRouteComplete)
	{
		ObjectiveText = Room->Objective;
	}
	UE_LOG(LogNagaraRoute, Display, TEXT("NAGARA_ROUTE entered room %d '%s' (%d visited)"),
		Room->RouteIndex, *Room->DisplayName.ToString(), VisitedRooms.Num());
}

void UNagaraRouteSubsystem::NotifySecretFound(const FText& Name)
{
	++SecretsFound;
	ShowBanner(NSLOCTEXT("Nagara", "SecretFound", "SECRET FOUND"), Name, 3.f);
	UE_LOG(LogNagaraRoute, Display, TEXT("NAGARA_ROUTE secret found: %s"), *Name.ToString());
}

void UNagaraRouteSubsystem::NotifyRouteComplete()
{
	if (bRouteComplete)
	{
		return;
	}
	bRouteComplete = true;
	RouteEndTime = Now();
	const float Seconds = GetRouteTime();
	const FText Sub = FText::FromString(FString::Printf(TEXT("Time %d:%02d   Secrets %d"), int32(Seconds) / 60, int32(Seconds) % 60, SecretsFound));
	ShowBanner(NSLOCTEXT("Nagara", "RouteComplete", "ROUTE COMPLETE"), Sub, 1.0e6f);
	ObjectiveText = NSLOCTEXT("Nagara", "RouteDone", "The forest falls quiet. (Esc to quit)");
	UE_LOG(LogNagaraRoute, Display, TEXT("NAGARA_ROUTE complete in %.1fs, secrets %d"), Seconds, SecretsFound);
}

float UNagaraRouteSubsystem::GetRouteTime() const
{
	if (RouteStartTime < 0.0)
	{
		return 0.f;
	}
	return float((bRouteComplete ? RouteEndTime : Now()) - RouteStartTime);
}
