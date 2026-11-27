// NAGARA - session persistence for Story Mode & active mode tracking (pre-Phase 6 USaveGame).
#pragma once

#include "CoreMinimal.h"
#include "Subsystems/GameInstanceSubsystem.h"
#include "NagaraStoryTypes.h"
#include "NagaraStorySubsystem.generated.h"

UCLASS()
class UNagaraStorySubsystem : public UGameInstanceSubsystem
{
	GENERATED_BODY()

public:

	void StartStorySession(int32 StartMission = 1);
	void StartOpenWorldSession();
	void ResetSession();

	ENagaraPlayMode GetPlayMode() const { return State.PlayMode; }
	bool IsStoryActive() const { return State.PlayMode == ENagaraPlayMode::Story; }
	bool IsOpenWorldActive() const { return State.PlayMode == ENagaraPlayMode::OpenWorld; }

	int32 GetChapter() const { return State.Chapter; }
	int32 GetMissionIndex() const { return State.MissionIndex; }
	int32 GetBeatIndex() const { return State.BeatIndex; }
	void SetMissionProgress(int32 NewMission, int32 NewBeat);

	/** Advances checkpoint monotonically unless bAllowRevisit is set; stores hard hub transform too if bIsCampHub. */
	bool TrySetCheckpoint(FName Id, int32 Mission, int32 Beat, const FTransform& Transform, bool bIsCampHub = false, bool bAllowRevisit = false);
	bool HasCheckpoint() const { return State.bHasCheckpoint; }
	FName GetCheckpointId() const { return State.ActiveCheckpointId; }
	FTransform GetCheckpointTransform() const { return State.CheckpointTransform; }
	bool HasCampHub() const { return State.bHasCamp; }
	FTransform GetCampTransform() const { return State.CampTransform; }

	void MarkFlag(FName Flag) { if (!Flag.IsNone()) { State.WorldFlags.Add(Flag); } }
	bool HasFlag(FName Flag) const { return State.WorldFlags.Contains(Flag); }

	void MarkEncounterCleared(FName EncounterId) { if (!EncounterId.IsNone()) { State.ClearedEncounters.Add(EncounterId); } }
	bool IsEncounterCleared(FName EncounterId) const { return State.ClearedEncounters.Contains(EncounterId); }

	void MarkRelicCollected(FName RelicId) { if (!RelicId.IsNone()) { State.CollectedRelics.Add(RelicId); } }
	bool HasRelic(FName RelicId) const { return State.CollectedRelics.Contains(RelicId); }

	void ReuniteSurvivor(FName SurvivorId) { if (!SurvivorId.IsNone()) { State.ReunitedSurvivors.Add(SurvivorId); } }
	bool IsSurvivorReunited(FName SurvivorId) const { return State.ReunitedSurvivors.Contains(SurvivorId); }
	const TSet<FName>& GetReunitedSurvivors() const { return State.ReunitedSurvivors; }

	bool MarkLineHeard(FName LineId);
	bool HasHeardLine(FName LineId) const { return State.HeardLines.Contains(LineId); }

	int32 RecordCheckpointDeath();
	int32 GetCheckpointDeaths(FName Id) const;

	void AddStoryBoon(FName BoonId);
	const TMap<FName, int32>& GetStoryBoons() const { return State.StoryBoonRanks; }

	void SetStoredObjective(const FText& Obj) { State.CurrentObjective = Obj; }
	const FText& GetStoredObjective() const { return State.CurrentObjective; }

	const FNagaraStorySnapshot& GetSnapshot() const { return State; }

private:

	UPROPERTY()
	FNagaraStorySnapshot State;
};
