// NAGARA - world 1's playable side missions: a bounty, a shrine trial, a rescue and a cache hunt, one actor per mission site
// (NagaraMissionSites). The rules (state machine, waves, reward choice) are pure code in NagaraSideMissionRules.h.
// Text in this feature is short and functional: every string is PLACEHOLDER, not lore.
// Spawned by ANagaraMapGenerator through SpawnAll. Console: nagara.Mission [bounty|shrine|rescue|cache] [start].
// Check: -NagaraMissionCheck (ANagaraSideMissionCheck) starts and completes each one without player input.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "NagaraLoot.h"
#include "NagaraMissionSites.h"
#include "NagaraSideMissionRules.h"
#include "NagaraSideMission.generated.h"

class ANagaraCharacter;
class ANagaraEnemy;
class ANagaraInteractable;
class ANagaraMapGenerator;
class ANagaraTerrain;
class UInstancedStaticMeshComponent;

UCLASS()
class ANagaraSideMission : public AActor
{
	GENERATED_BODY()

public:

	ANagaraSideMission();

	/** One mission actor per playable site of the generator's world, plus the check actor when -NagaraMissionCheck is set.
	 *  Does nothing in a world without mission sites. */
	static void SpawnAll(ANagaraMapGenerator* Gen);

	/** Puts the hero on the ground at a world point (console command and check) */
	void PlaceHero(ANagaraCharacter* Hero, const FVector& At) const;
	/** Where to stand to see the mission without starting it: 35 m from the site, a cache: at its clue stone */
	FVector ApproachPoint() const;
	/** Where to stand to start it: 3 m from the site, a cache: on it */
	FVector EntryPoint() const;

	ENagaraMissionKind GetKind() const { return Site.Kind; }
	ENagaraSideMissionState GetMissionState() const { return State; }
	/** Where the mission stands (a cache: the cache itself); on the ground */
	FVector GetSiteWorld() const { return SiteWorld; }
	/** Cache hunts: where the clue stone stands */
	FVector GetClueWorld() const { return ClueWorld; }
	/** The rescue's captive, once the mission has started */
	ANagaraInteractable* GetCaptive() const { return Captive; }
	/** True once a rescue was freed with no raider woken (for the check) */
	bool WasQuiet() const { return bQuiet; }
	/** Alive enemies this mission spawned */
	int32 CountAlive() const;
	/** Items and gold the last reward gave (for the check) */
	int32 GetRewardItems() const { return RewardItems; }
	int32 GetRewardGold() const { return RewardGold; }
	/** Check helper: kills every enemy this mission spawned, as the hero's blow */
	void KillEnemies(AActor* By);
	/** Console and check helper: starts the mission as if the hero had walked into it (needs a placed hero) */
	void ForceStart();

protected:

	virtual void Tick(float DeltaSeconds) override;
	virtual void EndPlay(const EEndPlayReason::Type Reason) override;

private:

	void Setup(const FNagaraMissionSite& InSite, ANagaraTerrain* InTerrain, TSubclassOf<ANagaraEnemy> InRaiderClass, const FNagaraLootTuning& InTuning);

	/** Applies one event; true when the state changed (and the new state's entry ran) */
	bool Apply(ENagaraSideMissionEvent Event);
	void OnEntered(ENagaraSideMissionState NewState);
	bool CanStart() const;

	void TickHidden(const ANagaraCharacter* Hero);
	void TickFound(const ANagaraCharacter* Hero);
	void TickActive(const ANagaraCharacter* Hero, float DeltaSeconds);

	void BeginActive();
	void SpawnWave(int32 InWave);
	void SpawnBounty();
	void SpawnRescueCamp();
	void GiveReward();

	ANagaraEnemy* SpawnRaider(const FVector& Ground, bool bElite, bool bAsleep, float Yaw);
	/** A ground point round the site: Radius cm away at AngleDeg */
	FVector GroundAround(float Radius, float AngleDeg) const;
	void Announce(const FText& Title, const FText& Subtitle) const;
	void SetObjectiveLine(const FText& Line);
	void RestoreObjectiveLine();
	void StartNow();
	void DestroyEnemies();
	/** The shrine's ground ring: flat segments on the ground at Radius cm; HideRing removes them */
	void ShowRing(float Radius);
	void HideRing();

	FNagaraMissionSite Site;
	FVector SiteWorld = FVector::ZeroVector;
	FVector ClueWorld = FVector::ZeroVector;
	ENagaraSideMissionState State = ENagaraSideMissionState::Hidden;

	TWeakObjectPtr<ANagaraTerrain> Terrain;
	TSubclassOf<ANagaraEnemy> RaiderClass;
	FNagaraLootTuning LootTuning;

	UPROPERTY(Transient) TArray<TObjectPtr<ANagaraEnemy>> Enemies;
	UPROPERTY(Transient) TObjectPtr<ANagaraInteractable> Captive;
	UPROPERTY(Transient) TObjectPtr<UInstancedStaticMeshComponent> RingMarks;

	int32 Wave = 0;
	float OutsideTime = 0.f;
	int32 RaidersWoken = 0;
	bool bQuiet = false;
	/** The objective line to give back when the mission ends */
	FText SavedObjective;
	bool bSavedObjective = false;
	double FailedAt = 0.0;
	int32 RewardItems = 0;
	int32 RewardGold = 0;
};

/** -NagaraMissionCheck: for each of bounty, shrine trial, rescue and cache hunt, puts the hero in sight, checks the mission
 *  is found, puts the hero in the trigger, checks it is active, completes it (kills the enemies, frees the captive, walks onto
 *  the cache) and checks it is done with a reward dropped. Prints NAGARA_CHECK lines and exits. */
UCLASS()
class ANagaraSideMissionCheck : public AActor
{
	GENERATED_BODY()

public:

	ANagaraSideMissionCheck();

protected:

	virtual void BeginPlay() override;
	virtual void Tick(float DeltaSeconds) override;

private:

	void Record(const TCHAR* Name, bool bPass, const FString& Detail);
	ANagaraSideMission* FindMission(ENagaraMissionKind Kind) const;
	void NextStep();

	int32 KindIndex = 0;
	int32 Step = 0;
	double StepStart = 0.0;
	double Warmup = 8.0;
	FVector PlaceAt = FVector::ZeroVector;
	double PlaceUntil = 0.0;
	TWeakObjectPtr<ANagaraSideMission> PlaceBy;
	void Teleport(ANagaraSideMission* M, ANagaraCharacter* Hero, const FVector& At);
	int32 Passed = 0;
	int32 Failed = 0;
};
