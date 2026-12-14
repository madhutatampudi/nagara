// NAGARA - local playtest log. One JSON line per event (session start/end, level start/end, quit, death, stuck)
// appended to Saved/Playtest/playtest_YYYYMMDD.jsonl and written at once, so a crash keeps what came before.
// No names, paths or machine details: only game time, map, world, level, loop and the hero's position.
// Rows from automated checks are tagged "src":"check" so the summary (Tools/playtest_summary.py) can leave them out.
// -NagaraNoPlaytestLog turns it off.

#pragma once

#include "CoreMinimal.h"
#include "Subsystems/GameInstanceSubsystem.h"
#include "NagaraPlaytestLog.generated.h"

/** Pure rule: the player holds a move input but stays within MinMoveCm of one spot for WindowSeconds of held input.
 *  Time without input does not count (someone away from the keys is not stuck). Fires once, then re-arms after the
 *  player gets MinMoveCm away from where it fired. */
struct FNagaraStuckRule
{
	float WindowSeconds = 45.f;
	float MinMoveCm = 300.f;

	/** Returns true on the update where the player counts as stuck */
	bool Update(float DeltaSeconds, const FVector& Pos, bool bInputHeld);

	FVector Anchor = FVector::ZeroVector;
	float HeldSeconds = 0.f;
	bool bHasAnchor = false;
	bool bFired = false;
};

UCLASS()
class UNagaraPlaytestLog : public UGameInstanceSubsystem
{
	GENERATED_BODY()

public:
	virtual void Initialize(FSubsystemCollectionBase& Collection) override;
	virtual void Deinitialize() override;

	static UNagaraPlaytestLog* Get(const UObject* WorldContext);

	/** Appends one event. Pos is unset when the event has no position. */
	void Log(const UObject* WorldContext, const TCHAR* Event, TOptional<FVector> Pos = {}, const FString& Detail = FString());

	/** The file this session writes to (for checks and tests) */
	const FString& GetFilePath() const { return FilePath; }

private:
	void WriteLine(const FString& Line) const;

	/** World/level/loop read at session and level start and kept for every event of that level: the run subsystem
	 *  moves to the next loop inside the same death broadcast, so reading it at the death would name the next run. */
	int32 CtxWorld = 0, CtxLevel = 0, CtxLoop = 0;

	FString FilePath;
	FString SessionId;
	double SessionStartSeconds = 0.0;
	bool bEnabled = true;
	bool bAutomated = false;
};
