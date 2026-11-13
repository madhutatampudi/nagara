// NAGARA - player combat: data-driven sword combos, charged heavy, block / perfect block, dodge, stagger, health and the Astra.

#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "NagaraCombatTypes.h"
#include "NagaraCombatComponent.generated.h"

class ACharacter;
class UAnimInstance;
class UAnimMontage;
class UAnimSequenceBase;
class UNagaraComboData;
class UPrimitiveComponent;
class ANagaraAstraBurst;

DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FNagaraCombatStepEvent, FName, StepName);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FNagaraCombatHitEvent, ENagaraHitResult, Result);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_TwoParams(FNagaraCombatHealthEvent, float, CurrentHP, float, MaxHP);

UCLASS(ClassGroup=(Nagara), meta=(BlueprintSpawnableComponent))
class UNagaraCombatComponent : public UActorComponent
{
	GENERATED_BODY()

public:

	UNagaraCombatComponent();

	// ---------------- Tuning ----------------

	/** The weapon's combo string */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Combat")
	TObjectPtr<UNagaraComboData> ComboData;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Combat")
	FNagaraDefenseTuning Defense;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Combat|Health", meta=(ClampMin=1))
	float MaxHP = 100.f;

	/** Global attack animation speed (1 = authored speed). Above 1 feels snappier. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Combat|Combo", meta=(ClampMin=0.5, ClampMax=2))
	float AttackSpeedScale = 1.2f;

	/** How fast the character turns toward its attack / block target (higher = snappier) */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Combat|Targeting", meta=(ClampMin=1))
	float FacingInterpSpeed = 20.f;

	/** While blocking, the guard turns to face the nearest enemy inside this radius (else the camera direction) */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Combat|Block", meta=(ClampMin=0, Units="cm"))
	float BlockTrackRadius = 700.f;

	/** Movement speed multiplier while attacking */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Combat|Movement", meta=(ClampMin=0, ClampMax=1))
	float AttackMoveScale = 0.15f;

	/** Movement speed multiplier while blocking */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Combat|Movement", meta=(ClampMin=0, ClampMax=1))
	float BlockMoveScale = 0.45f;

	/** Attacks turn toward the nearest enemy inside this radius... */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Combat|Targeting", meta=(ClampMin=0, Units="cm"))
	float SoftLockRadius = 450.f;

	/** ...and inside this cone (full angle) around the stick / facing direction */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Combat|Targeting", meta=(ClampMin=0, ClampMax=360))
	float SoftLockAngle = 120.f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Combat|Dodge", meta=(ClampMin=0, Units="cm/s"))
	float DodgeSpeed = 1100.f;

	/** Seconds the dodge drives the character at DodgeSpeed */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Combat|Dodge", meta=(ClampMin=0, Units="s"))
	float DodgeDriveTime = 0.28f;

	/** Total dodge time before control returns */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Combat|Dodge", meta=(ClampMin=0, Units="s"))
	float DodgeDuration = 0.45f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Combat|Dodge", meta=(ClampMin=0, Units="s"))
	float DodgeCooldown = 0.3f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Combat|Dodge")
	TObjectPtr<UAnimSequenceBase> DodgeAnim;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Combat|Dodge", meta=(ClampMin=0.1))
	float DodgeAnimRate = 1.4f;

	/** Hit-stun after an unblocked hit */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Combat|Reactions", meta=(ClampMin=0, Units="s"))
	float HitStunTime = 0.35f;

	/** Stagger after the guard is broken */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Combat|Reactions", meta=(ClampMin=0, Units="s"))
	float GuardBreakStunTime = 1.0f;

	/** Stagger given to an attacker whose hit was perfect-blocked */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Combat|Reactions", meta=(ClampMin=0, Units="s"))
	float PerfectBlockStaggerTime = 1.5f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Combat|Reactions")
	TArray<TObjectPtr<UAnimSequenceBase>> LightHitReacts;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Combat|Reactions")
	TObjectPtr<UAnimSequenceBase> HeavyHitReact;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Combat|Reactions")
	TObjectPtr<UAnimSequenceBase> DeathAnim;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Combat|Reactions", meta=(ClampMin=0, Units="s"))
	float RespawnDelay = 3.f;

	/** Brief freeze of attacker and target when a hit lands (0 = off) */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Combat|Feel", meta=(ClampMin=0, Units="s"))
	float HitStopDuration = 0.04f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Combat|Feel", meta=(ClampMin=0.01, ClampMax=1))
	float HitStopDilation = 0.05f;

	/** Small flash spawned on a perfect block */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Combat|Feel")
	TSubclassOf<ANagaraAstraBurst> PerfectBlockFXClass;

	// ---------------- Astra (Agni-inspired prototype) ----------------

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Combat|Astra", meta=(ClampMin=0, Units="s"))
	float AstraCooldown = 8.f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Combat|Astra", meta=(ClampMin=0, Units="cm"))
	float AstraRadius = 650.f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Combat|Astra", meta=(ClampMin=0))
	float AstraDamage = 25.f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Combat|Astra", meta=(ClampMin=0))
	float AstraPoiseDamage = 40.f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Combat|Astra", meta=(ClampMin=0, Units="cm/s"))
	float AstraKnockback = 900.f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Combat|Astra", meta=(ClampMin=0, Units="cm/s"))
	float AstraLaunch = 450.f;

	/** Impulse sent to breakables / ragdoll dummies in the blast */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Combat|Astra", meta=(ClampMin=0))
	float AstraImpactImpulse = 45000.f;

	/** Speed given to loose physics props in the blast */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Combat|Astra", meta=(ClampMin=0, Units="cm/s"))
	float AstraPropSpeed = 900.f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Combat|Astra", meta=(ClampMin=0, Units="s"))
	float AstraCastTime = 0.6f;

	/** Delay from pressing the Astra to the blast */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Combat|Astra", meta=(ClampMin=0, Units="s"))
	float AstraBurstDelay = 0.25f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Combat|Astra")
	TObjectPtr<UAnimSequenceBase> AstraAnim;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Combat|Astra")
	TSubclassOf<ANagaraAstraBurst> AstraFXClass;

	// ---------------- Events ----------------

	UPROPERTY(BlueprintAssignable, Category="Combat|Events")
	FNagaraCombatStepEvent OnStepStarted;

	UPROPERTY(BlueprintAssignable, Category="Combat|Events")
	FNagaraCombatHitEvent OnHitReceived;

	UPROPERTY(BlueprintAssignable, Category="Combat|Events")
	FNagaraCombatHealthEvent OnHealthChanged;

	// ---------------- Inputs (routed from the character's Do* functions) ----------------

	void LightAttack();
	void HeavyAttackStart();
	void HeavyAttackEnd();
	void BlockStart();
	void BlockEnd();
	void Dodge();
	void Astra();

	// ---------------- Montage notify hooks (ICombatAttacker on the owner) ----------------

	void HandleAttackTrace();
	void HandleCheckCombo();
	void HandleCheckChargedAttack();

	// ---------------- Being hit ----------------

	ENagaraHitResult ReceiveHit(const FNagaraHit& Hit);
	void ForceStagger(float Duration, AActor* Source);

	// ---------------- Queries ----------------

	UFUNCTION(BlueprintPure, Category="Combat") ENagaraCombatState GetState() const { return State; }
	UFUNCTION(BlueprintPure, Category="Combat") float GetHP() const { return HP; }
	UFUNCTION(BlueprintPure, Category="Combat") float GetMaxHP() const { return MaxHP; }
	UFUNCTION(BlueprintPure, Category="Combat") bool IsAlive() const { return State != ENagaraCombatState::Dead; }
	UFUNCTION(BlueprintPure, Category="Combat") float GetAstraCooldownRemaining() const;
	UFUNCTION(BlueprintPure, Category="Combat") FName GetCurrentStepName() const;

	/** Movement speed multiplier for the current state (the character applies it) */
	float GetMoveSpeedScale() const;

	/** True if movement input should be ignored entirely */
	bool BlocksMovementInput() const;

	/** Names of every attack step started, oldest first (runtime checks and debugging) */
	const TArray<FName>& GetStepHistory() const { return StepHistory; }
	ENagaraHitResult GetLastHitResult() const { return LastHitResult; }

	/** Short combat message for the HUD ("BLOCKED", "GUARD BROKEN"...) and when it was raised */
	const FString& GetFeedbackText() const { return FeedbackText; }
	FLinearColor GetFeedbackColor() const { return FeedbackColor; }
	float GetFeedbackAge() const { return float(Now() - FeedbackTime); }

	/** Full heal and back to idle (respawn and tests) */
	void ResetCombat();

	/** Restores health (not while dead) */
	UFUNCTION(BlueprintCallable, Category="Combat")
	void Heal(float Amount);

	// ---------------- run modifiers (pickups and relics set these; reset each run) ----------------

	/** Scales all damage the owner deals */
	UPROPERTY(BlueprintReadWrite, Category="Combat|Run") float DamageMultiplier = 1.f;

	/** Scales all damage the owner takes (below 1 = tougher) */
	UPROPERTY(BlueprintReadWrite, Category="Combat|Run") float DamageTakenMultiplier = 1.f;

	/** Scales movement speed outside attacks and blocks */
	UPROPERTY(BlueprintReadWrite, Category="Combat|Run") float SpeedMultiplier = 1.f;

	/** Terrain effect on movement (wading through a ford); set every frame by the level, 1 = none */
	UPROPERTY(BlueprintReadWrite, Category="Combat|Run") float EnvironmentSpeedScale = 1.f;

	/** Sets health directly, clamped to 1..MaxHP (carrying health from one level to the next) */
	void SetHealth(float NewHP);

	/** False = stay down after death; a run manager decides what happens (the loop) */
	UPROPERTY(BlueprintReadWrite, Category="Combat|Run") bool bRespawnOnDeath = true;

	/** Fired once when the owner dies */
	FSimpleMulticastDelegate OnDied;

	/** Brings the Astra closer to ready */
	UFUNCTION(BlueprintCallable, Category="Combat")
	void ReduceAstraCooldown(float Seconds);

	/** Overrides where the player respawns */
	void SetRespawnTransform(const FTransform& T) { RespawnTransform = T; }

	virtual void TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction) override;

protected:

	virtual void BeginPlay() override;

private:

	ACharacter* GetCharacter() const;
	UAnimInstance* GetAnim() const;
	double Now() const;

	void SetState(ENagaraCombatState NewState);
	void PressAttack(ENagaraAttackInput Input);
	bool StartStep(int32 StepIndex, bool bForceRestart);
	void StartCharge();
	void ResolveCharge();
	bool TryChain(bool bForceRestart);
	int32 ResolveOpenerStep(ENagaraAttackInput Input) const;
	void ReturnToNeutral();
	void EnterBlock();
	void StopAttackAnims();
	void FaceBestTarget();
	AActor* FindTarget(const FVector& Desired, float Radius, float ConeDegrees) const;
	void SetDesiredYawToward(const AActor* Target, bool bSnap);
	void SetFeedback(const FString& Text, const FLinearColor& Color);
	void NotifyDangerAhead();
	void ApplyStepToActor(AActor* Target, UPrimitiveComponent* HitComponent, const FNagaraAttackStep& Step, const FVector& ImpactPoint);
	void ApplyDamageAmount(float Amount);
	void Stagger(float Duration, bool bHeavy);
	void Die();
	void Respawn();
	void DoAstraBurst();
	void HitStop(AActor* Other);
	void PlayReact(UAnimSequenceBase* Anim, float Rate = 1.f);
	void SpawnFX(TSubclassOf<ANagaraAstraBurst> FXClass, const FVector& Location, float Radius);

	void OnAttackBlendingOut(UAnimMontage* Montage, bool bInterrupted, int32 Id);

	ENagaraCombatState State = ENagaraCombatState::Idle;
	float HP = 100.f;

	int32 CurrentStep = INDEX_NONE;
	int32 PlayId = 0;
	double StepStartTime = 0.0;
	float DesiredYaw = 0.f;
	bool bHasDesiredYaw = false;
	FString FeedbackText;
	FLinearColor FeedbackColor = FLinearColor::White;
	double FeedbackTime = -100.0;
	TArray<FName> StepHistory;
	TSet<TWeakObjectPtr<AActor>> HitThisStep;

	double LastAttackInputTime = 0.0;
	ENagaraAttackInput BufferedInput = ENagaraAttackInput::None;

	bool bHeavyHeld = false;
	bool bChargeActive = false;
	bool bCharged = false;
	bool bPressDuringCharge = false;
	int32 ChargeLoops = 0;

	bool bBlockHeld = false;
	double BlockStartTime = 0.0;

	double DodgeStartTime = 0.0;
	double LastDodgeEndTime = -100.0;
	double LastPerfectBlockTime = -100.0;
	FVector DodgeDir = FVector::ForwardVector;

	double StateEndTime = 0.0;
	double AstraReadyTime = 0.0;
	bool bAstraBurstPending = false;
	double AstraBurstTime = 0.0;

	ENagaraHitResult LastHitResult = ENagaraHitResult::Ignored;
	FTransform RespawnTransform;

	/** Owner component tagged "NagaraGuard", shown while blocking */
	TWeakObjectPtr<UPrimitiveComponent> GuardVisual;

	bool bDefaultOrientToMovement = true;
	bool bDefaultUseControllerDesiredRotation = false;
};
