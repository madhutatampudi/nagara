// NAGARA - scripted physics benchmark. Place one in a test level; it only runs when the game is
// launched with -NagaraBenchmark (or bRunInPlay is ticked). Runs a fixed sequence of physics events,
// records frame timing per stage, writes a summary CSV to Saved/Profiling, and quits.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "NagaraPhysicsBenchmark.generated.h"

UCLASS()
class ANagaraPhysicsBenchmark : public AActor
{
	GENERATED_BODY()

public:

	ANagaraPhysicsBenchmark();

	virtual void Tick(float DeltaSeconds) override;

protected:

	/** Also run when playing in the editor (no command-line flag needed) */
	UPROPERTY(EditAnywhere, Category="Benchmark")
	bool bRunInPlay = false;

	/** Quit the game when finished (only when launched with -NagaraBenchmark) */
	UPROPERTY(EditAnywhere, Category="Benchmark")
	bool bQuitWhenDone = true;

	virtual void BeginPlay() override;

private:

	struct FStage
	{
		FString Name;
		float Duration = 0.f;          // seconds
		TFunction<void(UWorld*)> OnEnter;
	};

	struct FStageStats
	{
		int32 Frames = 0;
		double FrameMsSum = 0, FrameMsMax = 0;
		double GameMsSum = 0, RenderMsSum = 0, GpuMsSum = 0;
		int32 PeakSimulating = 0, PeakAwake = 0, PeakRagdolls = 0, PeakDebris = 0;
	};

	void EnterStage(int32 Index);
	void Finish();

	// Runtime checks that each arena station actually works (not just exists)
	struct FCheck
	{
		FString Name;
		bool bPass = false;
		FString Detail;
	};
	void AddCheck(const FString& Name, bool bPass, const FString& Detail);
	void StartStationChecks();      // pushes block onto plate, shoves door
	void CheckPuzzleAndDoor();      // gate open? door swung?
	void CheckImpactsBeforeScripted(); // did boulders alone break the wall / knock dummies?
	void CheckWind();               // did crates in the wind zone move?

	TArray<FCheck> Checks;
	bool bDummyHitByBoulder = false;
	bool bScriptedImpactsStarted = false;
	float DoorStartYaw = 0.f;
	FVector DoorStartLocation = FVector::ZeroVector;
	TArray<TPair<TWeakObjectPtr<AActor>, FVector>> WindCrates;

	TArray<FStage> Stages;
	TArray<FStageStats> Results;
	int32 CurrentStage = INDEX_NONE;
	float StageTime = 0.f;
	bool bLaunchedFromCommandLine = false;
	bool bFinished = false;
};
