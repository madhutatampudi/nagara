// NAGARA - session Story progression, checkpoints, flags, and survivors.

#include "NagaraStorySubsystem.h"

DEFINE_LOG_CATEGORY_STATIC(LogNagaraStory, Log, All);

void UNagaraStorySubsystem::StartStorySession(int32 StartMission)
{
	State = FNagaraStorySnapshot();
	State.PlayMode = ENagaraPlayMode::Story;
	State.Chapter = 1;
	State.MissionIndex = FMath::Max(1, StartMission);
	State.BeatIndex = 0;
	UE_LOG(LogNagaraStory, Display, TEXT("NAGARA_STORY started Chapter 1 Mission %d session"), State.MissionIndex);
}

void UNagaraStorySubsystem::StartOpenWorldSession()
{
	// Preserve reunited survivors across Story <-> OpenWorld within the session
	TSet<FName> KeptSurvivors = State.ReunitedSurvivors;
	State = FNagaraStorySnapshot();
	State.PlayMode = ENagaraPlayMode::OpenWorld;
	State.ReunitedSurvivors = MoveTemp(KeptSurvivors);
}

void UNagaraStorySubsystem::ResetSession()
{
	State = FNagaraStorySnapshot();
}

void UNagaraStorySubsystem::SetMissionProgress(int32 NewMission, int32 NewBeat)
{
	if (NewMission > State.MissionIndex || (NewMission == State.MissionIndex && NewBeat > State.BeatIndex))
	{
		State.MissionIndex = NewMission;
		State.BeatIndex = NewBeat;
	}
}

bool UNagaraStorySubsystem::TrySetCheckpoint(FName Id, int32 Mission, int32 Beat, const FTransform& Transform, bool bIsCampHub, bool bAllowRevisit)
{
	if (bIsCampHub)
	{
		State.bHasCamp = true;
		State.CampCheckpointId = Id;
		State.CampTransform = Transform;
	}
	if (!NagaraStoryRules::ShouldAdvanceCheckpoint(State.MissionIndex, State.BeatIndex, Mission, Beat, State.bHasCheckpoint, bAllowRevisit))
	{
		return false;
	}
	State.bHasCheckpoint = true;
	State.ActiveCheckpointId = Id;
	State.MissionIndex = FMath::Max(State.MissionIndex, Mission);
	State.BeatIndex = FMath::Max(State.BeatIndex, Beat);
	State.CheckpointTransform = Transform;
	UE_LOG(LogNagaraStory, Display, TEXT("NAGARA_STORY checkpoint '%s' M%d B%d"), *Id.ToString(), State.MissionIndex, State.BeatIndex);
	return true;
}

bool UNagaraStorySubsystem::MarkLineHeard(FName LineId)
{
	if (LineId.IsNone() || State.HeardLines.Contains(LineId))
	{
		return false;
	}
	State.HeardLines.Add(LineId);
	return true;
}

int32 UNagaraStorySubsystem::RecordCheckpointDeath()
{
	const FName Key = State.ActiveCheckpointId.IsNone() ? FName(TEXT("Start")) : State.ActiveCheckpointId;
	int32& Count = State.CheckpointDeaths.FindOrAdd(Key);
	++Count;
	return Count;
}

int32 UNagaraStorySubsystem::GetCheckpointDeaths(FName Id) const
{
	const int32* Found = State.CheckpointDeaths.Find(Id);
	return Found ? *Found : 0;
}

void UNagaraStorySubsystem::AddStoryBoon(FName BoonId)
{
	if (const FNagaraBoonDef* Def = NagaraBoonRules::FindDef(BoonId))
	{
		int32& Rank = State.StoryBoonRanks.FindOrAdd(BoonId);
		Rank = FMath::Min(Rank + 1, Def->MaxRank);
	}
}
