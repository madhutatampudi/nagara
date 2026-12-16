// NAGARA - scripted runtime check of Phase 3 combat. Drives the player through its Do* entry points and
// a test enemy, then records PASS/FAIL rows. Runs when the game starts with -NagaraCombatCheck (or bRunInPlay).
// -NagaraAstraCheck (or bAstraOnly) runs only the four Astra checks. -NagaraHitTimingCheck runs only the blade hit-timing stage;
// -NagaraBladeTrace=0 turns the blade trace off (the old sweep) to compare; -NagaraStepIn=N caps the attack step-in (0 = off);
// -NagaraFinisherRange=0 stops finishers; -NagaraMaxPosture=N sets the enemies' posture meter (to watch the finisher stages fail).

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "NagaraCombatCheck.generated.h"

class ANagaraCharacter;
class ANagaraEnemy;
class ANagaraBoss;

UCLASS()
class ANagaraCombatCheck : public AActor
{
	GENERATED_BODY()

public:

	ANagaraCombatCheck();

	/** Enemy Blueprint used for the checks */
	UPROPERTY(EditAnywhere, Category="Check")
	TSubclassOf<ANagaraEnemy> EnemyClass;

	/** Loose props the Vajra Breaker / Vajra Storm checks expect to push */
	UPROPERTY(EditAnywhere, Category="Check")
	TArray<TObjectPtr<AActor>> AstraProps;

	/** Run when Play is pressed in the editor, too */
	UPROPERTY(EditAnywhere, Category="Check")
	bool bRunInPlay = false;

	/** Run only the four Astra checks (also enabled by -NagaraAstraCheck) */
	UPROPERTY(EditAnywhere, Category="Check")
	bool bAstraOnly = false;

	/** Quit the game when finished (only when launched from the command line) */
	UPROPERTY(EditAnywhere, Category="Check")
	bool bQuitWhenDone = true;

	virtual void Tick(float DeltaSeconds) override;

protected:

	virtual void BeginPlay() override;

private:

	enum class EStage : uint8
	{
		Warmup, LightCombo, Flow, MeleeSparks, Blood, Finisher, HeavyString, Charged, Block, PerfectBlock, GuardBreak, Dodge, Breath, PlainHit, HitReacts, Riposte, PostureFinisher, Astra, AstraSerpent, AstraBastion, AstraStorm, HitTiming, Death, AIFight, CrowdFinisher, LockShare, Boss, Done
	};

	double FlowMark = 0.0;
	TArray<FTransform> PropHome; // where the level put the props: earlier stages knock them off the arena
	double FlowWait = 0.0;

	struct FRow
	{
		FString Name;
		bool bPass = false;
		FString Detail;
	};

	void EnterStage(EStage NewStage);
	void Record(const FString& Name, bool bPass, const FString& Detail);
	void PlaceEnemyInFront(ANagaraEnemy* Enemy, float Distance);
	void FacePlayerToward(const FVector& Target);
	bool PlayerIdle() const;
	void Screenshot(const FString& Tag);
	void Finish();
	/** Boss stage: a fresh boss at Ground facing FaceDir, asleep, auto-attack off, tether centred on Ground */
	ANagaraBoss* SpawnBoss(const FVector& Ground, const FVector& FaceDir, float WakeHold);
	void TickBossStage(double T);
	ANagaraEnemy* SpawnEnemy(const FVector& Location, bool bPassive);
	/** Fresh player and dummy, full Astra energy, all slots ready, dummy Distance cm in front */
	void PrepareAstra(float Distance);
	/** Damage one Astra hit of this slot should deal right now (spec damage x level x run multiplier x empower) */
	float ExpectedAstraDamage(int32 Slot, bool bSecondary) const;
	int32 CountMovedProps() const;
	/** Damage a string deals when every one of its swings lands: the sum of the steps' base damage (staggers only add to it) */
	float FullStringDamage(const TArray<FName>& StepNames) const;

	bool bActive = false;
	bool bLaunchedFromCommandLine = false;
	/** -NagaraHitTimingCheck: only the blade hit-timing stage */
	bool bHitTimingOnly = false;
	/** Second dummy behind the player during HitTiming: a swing must never reach it */
	TWeakObjectPtr<ANagaraEnemy> Behind;
	float BehindHPBefore = 0.f;

	/** Finisher stages: a fresh enemy at normal health that the finisher must kill, and what was seen on the way */
	TWeakObjectPtr<ANagaraEnemy> Victim;
	bool bSawFinisherOpen = false;
	bool bSawImpactFrame = false;
	bool bIFrameTested = false;
	bool bParryOk = false;
	/** -NagaraMaxPosture=N for every enemy the check makes (watching NoFreeFinisher fail); <= 0 = the enemy's own */
	float MaxPostureOverride = -1.f;
	FString ParryDetail;
	int32 SwingCount = 0;
	/** Fresh victim Distance cm in front of the hero, at its normal health, passive */
	ANagaraEnemy* SpawnVictim(float Distance);
	EStage Stage = EStage::Warmup;
	double StageStart = 0.0;
	int32 Step = 0;
	FName LastSeenStep;

	TWeakObjectPtr<ANagaraCharacter> Player;
	TWeakObjectPtr<ANagaraEnemy> Enemy;
	TWeakObjectPtr<ANagaraEnemy> Fighter;
	/** CrowdFinisher stage: the second awake attacker, and what was seen while the execution ran */
	TWeakObjectPtr<ANagaraEnemy> Crowd2;
	bool bCrowdFinisherSeen = false;
	/** LockShare stage: the elite the lock is on, the chest screen-height range seen while it ran across the arena, and the lock-held flag */
	TWeakObjectPtr<ANagaraEnemy> LockElite;
	float LockFracMin = 1.f, LockFracMax = 0.f, LockXMin = 1.f, LockXMax = 0.f;
	int32 LockSamples = 0;
	bool bLockHeldThroughRun = true;
	float LockEliteHPBefore = 0.f;
	float CrowdHPAtFinisherEnd = 0.f;
	FVector StartLocation = FVector::ZeroVector;
	/** HitReacts stage: where the enemy stood before the heavy blow, and whether the heavy reaction was playing */
	FVector EnemyStartLocation = FVector::ZeroVector;
	bool bHeavyReactSeen = false;
	FVector StartForward = FVector::ForwardVector;

	float EnemyHPBefore = 0.f;
	float PlayerHPBefore = 0.f;
	int32 StaggersBefore = 0;
	int32 HistoryBefore = 0;
	int32 SparkPeak = 0; // most live melee spark particles seen during the MeleeSparks stage
	// Blood stage: most live droplets seen, splats before, when droplets were first seen, the shot taken, step start
	int32 BloodPeak = 0;
	int32 BloodSplatsBefore = 0;
	float BloodSeenT = -1.f;
	bool bBloodShot = false;
	float BloodStepT = 0.f;
	FVector Mark = FVector::ZeroVector;
	/** Breath stage: dodges that started, whether the last tick was inside a dodge, refusals before the step, the Breath when the swing at zero began */
	int32 BreathDodgeCount = 0;
	bool bBreathWasDodging = false;
	int32 BreathRefusalsBefore = 0;
	float BreathAtSwing = 0.f;
	TArray<FVector> PropStart;
	float ClosestFighter = 1.0e9f;
	float BarrierBefore = 0.f;
	double FinishTime = 0.0;

	// Boss stage (M2 step 2): the boss under test, which row and step, the clock of the attack under test and what was measured
	TWeakObjectPtr<ANagaraBoss> BossActor;
	/** -NagaraBossOnly: run only the Boss stage (fast loop while tuning) */
	bool bBossOnly = false;
	int32 BossRow = 0;
	double BossT0 = 0.0;
	FVector BossCentre = FVector::ZeroVector;
	FVector BossDir = FVector::ForwardVector;
	float BossTell[6] = { -1.f, -1.f, -1.f, -1.f, -1.f, -1.f };
	/** Phase 2 rows: a wall for the charge, the attack order seen, a looter's health before a sweep */
	TWeakObjectPtr<AActor> BossProp;
	TArray<int32> BossSeq;
	double BossSeqLastTell = -100.0;
	float BossAddHPBefore = 0.f;
	float BossStaggerSecs = 0.f;
	float BossMaxDist = 0.f;
	float BossMinDist = 1.0e9f;
	int32 BossStaggersBefore = 0;
	int32 BossPhase = 0;
	bool bBossBlockHeld = false;
	bool bBossActed = false;
	bool bBossActed2 = false;

	TArray<FRow> Rows;
};
