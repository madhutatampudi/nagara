// NAGARA - scripted runtime check of the Phase 4 handcrafted route. Validates the room graph and navigation,
// then walks the player through every room, trap, puzzle, fight and the goal, and samples frame rate.
// Runs when the game starts with -NagaraRouteCheck (or bRunInPlay).

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "NagaraRouteCheck.generated.h"

class ANagaraCharacter;
class ANagaraRoomModule;
class ANagaraEncounter;
class ANagaraPressurePlate;
class ANagaraPushableBlock;
class ANagaraGate;
class ANagaraBreakableActor;
class ANagaraRouteGoal;
class ANagaraSpikeTrap;
class ANagaraSwingTrap;

UCLASS()
class ANagaraRouteCheck : public AActor
{
	GENERATED_BODY()

public:

	ANagaraRouteCheck();

	UPROPERTY(EditInstanceOnly, Category="Check") TObjectPtr<ANagaraEncounter> GladeEncounter;
	UPROPERTY(EditInstanceOnly, Category="Check") TObjectPtr<ANagaraEncounter> ShrineEncounter;
	UPROPERTY(EditInstanceOnly, Category="Check") TObjectPtr<ANagaraPressurePlate> PuzzlePlate;
	UPROPERTY(EditInstanceOnly, Category="Check") TObjectPtr<ANagaraPushableBlock> PuzzleBlock;
	UPROPERTY(EditInstanceOnly, Category="Check") TObjectPtr<ANagaraGate> PuzzleGate;
	UPROPERTY(EditInstanceOnly, Category="Check") TObjectPtr<ANagaraBreakableActor> SecretWall;
	UPROPERTY(EditInstanceOnly, Category="Check") TObjectPtr<ANagaraRouteGoal> SecretRelic;
	UPROPERTY(EditInstanceOnly, Category="Check") TObjectPtr<ANagaraSpikeTrap> SpikeTrap;
	UPROPERTY(EditInstanceOnly, Category="Check") TObjectPtr<ANagaraSwingTrap> SwingTrap;
	UPROPERTY(EditInstanceOnly, Category="Check") TObjectPtr<ANagaraRouteGoal> Goal;

	/** Average frame rate the perf samples must reach */
	UPROPERTY(EditAnywhere, Category="Check") float MinAverageFPS = 60.f;

	UPROPERTY(EditAnywhere, Category="Check") bool bRunInPlay = false;
	UPROPERTY(EditAnywhere, Category="Check") bool bQuitWhenDone = true;

	virtual void Tick(float DeltaSeconds) override;

protected:

	virtual void BeginPlay() override;

private:

	enum class EStage : uint8
	{
		Warmup, Validate, RoomTour, Perf, Secret, Glade, Spikes, Swing, Puzzle, Shrine, Goal, Done
	};

	struct FRow
	{
		FString Name;
		bool bPass = false;
		FString Detail;
	};

	void EnterStage(EStage NewStage);
	void Record(const FString& Name, bool bPass, const FString& Detail);
	void Teleport(const FVector& Location, const FVector& LookAt);
	void Screenshot(const FString& Tag);
	void Finish();
	float PlayerHP() const;
	void HealPlayer();
	bool RunEncounterStage(ANagaraEncounter* Encounter, const FString& Name, double T);

	bool bActive = false;
	bool bLaunchedFromCommandLine = false;
	EStage Stage = EStage::Warmup;
	double StageStart = 0.0;
	int32 Step = 0;
	double StepTime = 0.0;

	TWeakObjectPtr<ANagaraCharacter> Player;
	TArray<TWeakObjectPtr<ANagaraRoomModule>> Rooms;

	float HPBefore = 0.f;
	float ClosestEnemy = 1.0e9f;
	// puzzle diagnostics: block-to-plate distance and hero position when the push starts
	float StartBlockDist = 0.f;
	FVector StartHeroPos = FVector::ZeroVector;
	int32 RoomCursor = 0;
	int32 RoomsOk = 0;
	FString RoomsDetail;

	// perf sampling
	TArray<FVector> PerfSpots;
	TArray<FVector> PerfLooks;
	TArray<int32> PerfRooms;
	int32 PerfCursor = 0;
	double PerfSampleStart = 0.0;
	int32 PerfFrames = 0;
	float PerfWorstMs = 0.f;
	FString PerfDetail;
	float PerfLowestAvg = 1000.f;

	double FinishTime = 0.0;
	TArray<FRow> Rows;
};
