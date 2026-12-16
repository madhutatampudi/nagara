// NAGARA - route state.

#include "NagaraRouteSubsystem.h"
#include "NagaraRoomModule.h"
#include "NagaraMissionSites.h"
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

void UNagaraRouteSubsystem::QueueForestLine(FName Id, const FText& Text, float Seconds, bool bWorker)
{
	if (!bForestDraft || ForestSeen.Contains(Id)) { return; }
	ForestSeen.Add(Id);
	ForestLines.Add(FForestLine{ Id, Text, Seconds, bWorker });
}

void UNagaraRouteSubsystem::BeginForestDraft()
{
	if (bForestDraft || !FParse::Param(FCommandLine::Get(), TEXT("NagaraForestDraft"))) { return; }
	bForestDraft = true;
	ForestStart = Now();
	SetObjective(NSLOCTEXT("ForestDraft", "Goal", "Find who keeps the hill flame burning"));
}

void UNagaraRouteSubsystem::TickForestDraft(bool bOnDeck)
{
	if (!bForestDraft) { return; }
	if (bOnDeck && !bReachedDeck)
	{
		bReachedDeck = true;
		if (bMetWorker)
		{
			QueueForestLine(TEXT("BR02"), NSLOCTEXT("ForestDraft", "BR02", "Still holding. Your family did good work."), 3.6f);
		}
		else
		{
			QueueForestLine(TEXT("BR01"), NSLOCTEXT("ForestDraft", "BR01", "Step over the beams. How do I know that?"), 4.f);
		}
	}
	if (ForestSeen.IsEmpty() && Now() - ForestStart >= 5.0)
	{
		// A direct river start bypasses the clearing. Leave room for the first footfall.
		static const bool bRiverStart = FParse::Param(FCommandLine::Get(), TEXT("NagaraPreviewBridge"))
			|| FParse::Param(FCommandLine::Get(), TEXT("NagaraBridgeCheck"));
		if (!bRiverStart)
		{
			QueueForestLine(TEXT("WA01"), NSLOCTEXT("ForestDraft", "WA01", "Someone has to bring oil up that hill."), 3.8f);
		}
	}
	if (!ForestLines.IsEmpty() && GetWhisperAge() >= GetWhisperDuration() + 0.25f)
	{
		const FForestLine& L = ForestLines[0];
		ShowWhisper(L.bWorker ? NSLOCTEXT("ForestDraft", "Worker", "Bridge worker") : NSLOCTEXT("ForestDraft", "Hero", "Warrior"), L.Text, L.Seconds);
		UE_LOG(LogNagaraRoute, Display, TEXT("NAGARA_DRAFT %s %.1fs %s"), *L.Id.ToString(), L.Seconds, *L.Text.ToString());
		ForestLines.RemoveAt(0);
	}
}

void UNagaraRouteSubsystem::ForestMissionDone(ENagaraMissionKind Kind, bool bQuiet)
{
	if (!bForestDraft) { return; }
	switch (Kind)
	{
	case ENagaraMissionKind::Rescue:
		if (bMetWorker) { return; }
		bMetWorker = true;
		if (bQuiet)
		{
			QueueForestLine(TEXT("RE01"), NSLOCTEXT("ForestDraft", "RE01", "Easy. That board squeaks worse than I do."), 3.8f, true);
		}
		else
		{
			QueueForestLine(TEXT("RE02"), NSLOCTEXT("ForestDraft", "RE02", "Move your elbow. I can stand."), 3.1f, true);
		}
		QueueForestLine(TEXT("RE03"), NSLOCTEXT("ForestDraft", "RE03", "My mother laid that bridge. I drove the pegs."), 4.2f, true);
		QueueForestLine(TEXT("RE04"), NSLOCTEXT("ForestDraft", "RE04", "Between us, we had exactly no votes."), 3.7f, true);
		break;
	case ENagaraMissionKind::Bounty:
		QueueForestLine(TEXT("BO01"), NSLOCTEXT("ForestDraft", "BO01", "Let's see who collects the toll tomorrow."), 3.7f);
		break;
	case ENagaraMissionKind::ShrineTrial:
		QueueForestLine(TEXT("SH01"), NSLOCTEXT("ForestDraft", "SH01", "All that fighting for ten paces of ground."), 4.f);
		break;
	case ENagaraMissionKind::CacheHunt:
		QueueForestLine(TEXT("CA01"), NSLOCTEXT("ForestDraft", "CA01", "I'd trade the lot for a handful of nails."), 4.f);
		break;
	default: break;
	}
}

void UNagaraRouteSubsystem::ForestHallCleared()
{
	if (!bForestDraft) { return; }
	if (bMetWorker)
	{
		QueueForestLine(TEXT("HA02"), NSLOCTEXT("ForestDraft", "HA02", "Next time, we ask the bridge crew first."), 4.f);
	}
	else
	{
		QueueForestLine(TEXT("HA01"), NSLOCTEXT("ForestDraft", "HA01", "Who sat here when the doors were open?"), 4.f);
	}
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
