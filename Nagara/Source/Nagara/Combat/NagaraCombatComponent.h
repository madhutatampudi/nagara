// NAGARA - player combat: data-driven sword combos, charged heavy, block / perfect block, dodge, stagger, health and the Astra.

#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "NagaraCombatTypes.h"
#include "NagaraAstraTypes.h"
#include "NagaraItems.h"
#include "NagaraCombatComponent.generated.h"

class ACharacter;
class UAnimInstance;
class UAnimMontage;
class UAnimSequenceBase;
class UNagaraComboData;
class UPrimitiveComponent;
class ANagaraAstraBurst;
class ANagaraAstraEffect;
class ANagaraHitSparks;

DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FNagaraCombatStepEvent, FName, StepName);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FNagaraCombatHitEvent, ENagaraHitResult, Result);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_TwoParams(FNagaraCombatHealthEvent, float, CurrentHP, float, MaxHP);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FNagaraAstraEvent, ENagaraAstraType, Astra);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FNagaraAstraGlowEvent, float, Intensity);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_TwoParams(FNagaraAstraRumbleEvent, float, Intensity, float, Duration);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FNagaraVajraStormEvent, bool, bEmpowered);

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

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Combat|Dodge")
	TObjectPtr<UAnimSequenceBase> DodgeBackAnim;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Combat|Dodge")
	TObjectPtr<UAnimSequenceBase> DodgeLeftAnim;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Combat|Dodge")
	TObjectPtr<UAnimSequenceBase> DodgeRightAnim;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Combat|Dodge", meta=(ClampMin=0.1))
	float DodgeAnimRate = 1.4f;

	/** Sekiro sword-guard & deflect animations */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Combat|Block")
	TObjectPtr<UAnimSequenceBase> BlockRaiseAnim;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Combat|Block")
	TObjectPtr<UAnimSequenceBase> BlockDeflectAnim;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Combat|Block")
	TObjectPtr<UAnimSequenceBase> BlockHitAnim;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Combat|Block")
	TObjectPtr<UAnimSequenceBase> BlockGuardBreakAnim;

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

	/** Melee blows throw sparks (gold) or an emerald ring (guarded) from one pooled effect actor. Off = no melee sparks. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Combat|Feel")
	bool bMeleeHitSparks = true;

	// ---------------- Legacy Agni burst (orange prototype; kept working, used only if bUseLegacyAgniAstra) ----------------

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

	// ---------------- The four Astras (story bible §16.1; emerald with gold accents) ----------------

	/** true = E fires the old orange Agni burst above instead of the four Astras (bible §2A.2: prototype, not canon) */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Combat|Astras")
	bool bUseLegacyAgniAstra = false;

	/** Vajra Breaker, Serpent's Reach, Divine Bastion, Vajra Storm (slots 1..4) */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Combat|Astras", meta=(TitleProperty="Name"))
	TArray<FNagaraAstraSpec> AstraSpecs;

	/** Astra energy: charged by landing attacks and blocking, slow regeneration (bible §16) */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Combat|Astras|Energy", meta=(ClampMin=1))
	float MaxAstraEnergy = 100.f;

	/** Energy at the start of a run / after a respawn */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Combat|Astras|Energy", meta=(ClampMin=0))
	float StartAstraEnergy = 50.f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Combat|Astras|Energy", meta=(ClampMin=0))
	float AstraEnergyPerHit = 5.f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Combat|Astras|Energy", meta=(ClampMin=0))
	float AstraEnergyPerBlock = 6.f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Combat|Astras|Energy", meta=(ClampMin=0))
	float AstraEnergyPerPerfectBlock = 15.f;

	/** Energy per second, always on (slow) */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Combat|Astras|Energy", meta=(ClampMin=0))
	float AstraEnergyRegen = 1.5f;

	/** Scales every Astra camera shake and FOV punch (accessibility / reduced motion; 0 = off) */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Combat|Astras|Feel", meta=(ClampMin=0, ClampMax=2))
	float AstraCameraShakeScale = 1.f;

	/** Fired when an Astra is cast (press) and when it lands (impact) */
	UPROPERTY(BlueprintAssignable, Category="Combat|Events")
	FNagaraAstraEvent OnAstraCast;

	UPROPERTY(BlueprintAssignable, Category="Combat|Events")
	FNagaraAstraEvent OnAstraImpact;

	/** Eye / forehead / armour-gem glow hook (bible §7.3): Intensity eases back to 0 by itself */
	UPROPERTY(BlueprintAssignable, Category="Combat|Events")
	FNagaraAstraGlowEvent OnAstraGlow;

	/** Controller / phone haptics hook, fired with every Astra feel moment */
	UPROPERTY(BlueprintAssignable, Category="Combat|Events")
	FNagaraAstraRumbleEvent OnAstraRumble;

	/** Vajra Storm empowered state began / ended: hook for the divine-warrior armour and helmet (needs art) */
	UPROPERTY(BlueprintAssignable, Category="Combat|Events")
	FNagaraVajraStormEvent OnVajraStormChanged;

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
	/** E / RB: casts the selected Astra (or the legacy Agni burst) */
	void Astra();

	/** Casts one Astra (keys 1-4, D-pad, touch buttons) and selects it. Returns false if not ready / not enough energy. */
	UFUNCTION(BlueprintCallable, Category="Combat|Astras")
	bool CastAstra(ENagaraAstraType Type);

	UFUNCTION(BlueprintCallable, Category="Combat|Astras")
	void SelectAstra(ENagaraAstraType Type);

	/** Steps the selection by +1 / -1 */
	UFUNCTION(BlueprintCallable, Category="Combat|Astras")
	void CycleAstra(int32 Direction);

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

	// ---------------- Astra queries ----------------

	UFUNCTION(BlueprintPure, Category="Combat|Astras") ENagaraAstraType GetSelectedAstra() const { return SelectedAstra; }
	UFUNCTION(BlueprintPure, Category="Combat|Astras") float GetAstraEnergy() const { return AstraEnergy; }
	UFUNCTION(BlueprintPure, Category="Combat|Astras") float GetMaxAstraEnergy() const { return MaxAstraEnergy; }
	UFUNCTION(BlueprintPure, Category="Combat|Astras") float GetAstraSlotCooldown(ENagaraAstraType Type) const;
	/** 1 = just cast, 0 = ready */
	UFUNCTION(BlueprintPure, Category="Combat|Astras") float GetAstraSlotCooldownFraction(ENagaraAstraType Type) const;
	UFUNCTION(BlueprintPure, Category="Combat|Astras") bool CanCastAstra(ENagaraAstraType Type) const;
	UFUNCTION(BlueprintPure, Category="Combat|Astras") bool IsBarrierActive() const;
	UFUNCTION(BlueprintPure, Category="Combat|Astras") float GetBarrierHP() const { return IsBarrierActive() ? BarrierHP : 0.f; }
	UFUNCTION(BlueprintPure, Category="Combat|Astras") float GetEmpoweredRemaining() const;
	/** Type of the Astra being cast right now (valid while GetState() == CastingAstra) */
	UFUNCTION(BlueprintPure, Category="Combat|Astras") ENagaraAstraType GetCastingAstra() const { return CastingType; }

	/** Spec for a type, or null */
	const FNagaraAstraSpec* FindAstraSpec(ENagaraAstraType Type) const;

	UFUNCTION(BlueprintCallable, Category="Combat|Astras")
	void AddAstraEnergy(float Amount);

	/** Upgrade level 1..3 */
	UFUNCTION(BlueprintCallable, Category="Combat|Astras")
	void SetAstraLevel(ENagaraAstraType Type, int32 Level);

	// ---------------- called by the Astra effect actors ----------------

	/**
	 *  Applies one Astra hit: damage (level, run and empower multipliers applied here), poise, knockback along PushDir,
	 *  impact impulse for breakables / ragdolls, and a tumbling impulse for loose props. Returns true if a fighter was hit.
	 */
	bool ApplyAstraHit(AActor* Target, UPrimitiveComponent* HitComponent, const FNagaraAstraSpec& Spec, float BaseDamage, float ForceScale,
		const FVector& PushDir, const FVector& ImpactPoint);

	/** Hit-stop, camera punch and shake, rumble hook, sound, glow. Scale multiplies the camera parts. */
	void PlayAstraFeel(const FNagaraAstraFeel& Feel, const FVector& Location, float Scale, AActor* HitActor);

	/** The Divine Bastion dome went away (shattered or destroyed) */
	void NotifyBarrierEnded(ANagaraAstraEffect* Barrier);

	/** Movement speed multiplier for the current state (the character applies it) */
	float GetMoveSpeedScale() const;

	/** True if movement input should be ignored entirely */
	bool BlocksMovementInput() const;

	/** Names of every attack step started, oldest first (runtime checks and debugging) */
	const TArray<FName>& GetStepHistory() const { return StepHistory; }

	/** Melee hit sparks actor (null until the first blow that needs one) */
	class ANagaraHitSparks* GetHitSparks() const { return HitSparks.Get(); }
	ENagaraHitResult GetLastHitResult() const { return LastHitResult; }

	/** Short combat message for the HUD ("BLOCKED", "GUARD BROKEN"...) and when it was raised */
	const FString& GetFeedbackText() const { return FeedbackText; }
	FLinearColor GetFeedbackColor() const { return FeedbackColor; }
	float GetFeedbackAge() const { return float(Now() - FeedbackTime); }

	/** Full heal and back to idle (respawn and tests) */
	void ResetCombat();

	/** Teleports owner back to RespawnTransform (restoring walking) and resets combat cleanly */
	void Respawn();

	/** Clears held block / heavy / buffered inputs cleanly when opening Pause or modal UI */
	void ResetHeldInputs();

	/** Raises a timed HUD combat feedback callout (e.g. Parry, Rested, Boon) */
	void SetFeedback(const FString& Text, const FLinearColor& Color);

	/** Restores health (not while dead) */
	UFUNCTION(BlueprintCallable, Category="Combat")
	void Heal(float Amount);

	/** Adds permanent/run Max HP bonus (and heals the delta if alive) */
	void AddMaxHP(float Delta, bool bHealDelta = true);

	// ---------------- quick-slot items (the run subsystem holds the counts; this applies the effect) ----------------

	/** The items' numbers (PROPOSED; Docs/Design/2026-11-28-hud-and-items-design.md) */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Combat|Items")
	FNagaraItemTuning ItemTuning;

	/** Uses Item when allowed (Held is how many the run carries) and returns why not otherwise (None: used) */
	NagaraItems::EBlock UseItem(ENagaraItem Item, int32 Held);
	/** Seconds left of the Herb Pouch's speed and of the Ration's healing (0 when not active) */
	float GetHerbRemaining() const;
	float GetRationRemaining() const;

	/** Applies a picked Specialist Boon by Id (scales stacks up to MaxRank) */
	void ApplyBoon(FName BoonId);
	int32 GetBoonRank(FName BoonId) const;
	const TMap<FName, int32>& GetActiveBoons() const { return ActiveBoonRanks; }
	void ClearBoons();

	const FNagaraDeathTelemetry& GetDeathTelemetry() const { return DeathTelemetry; }
	void SetTrapDamageContext(const FText& TrapName);

	// ---------------- run modifiers (pickups and relics set these; reset each run) ----------------

	/** Scales all damage the owner deals */
	UPROPERTY(BlueprintReadWrite, Category="Combat|Run") float DamageMultiplier = 1.f;

	/** Scales all damage the owner takes (below 1 = tougher) */
	UPROPERTY(BlueprintReadWrite, Category="Combat|Run") float DamageTakenMultiplier = 1.f;

	/** Scales movement speed outside attacks and blocks */
	UPROPERTY(BlueprintReadWrite, Category="Combat|Run") float SpeedMultiplier = 1.f;

	/** Scales incoming Astra energy gain */
	UPROPERTY(BlueprintReadWrite, Category="Combat|Run") float AstraEnergyGainMultiplier = 1.f;

	/** Scales Astra cooldowns (0.75 = 25% faster recharge) */
	UPROPERTY(BlueprintReadWrite, Category="Combat|Run") float AstraCooldownMultiplier = 1.f;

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
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;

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
	void NotifyDangerAhead();
	void ApplyStepToActor(AActor* Target, UPrimitiveComponent* HitComponent, const FNagaraAttackStep& Step, const FVector& ImpactPoint);
	void ApplyDamageAmount(float Amount);
	void Stagger(float Duration, bool bHeavy);
	void Die();
	void DoAstraBurst();
	void LegacyAgniAstra();
	int32 AstraIndex(ENagaraAstraType Type) const;
	void DoAstraImpact();
	void TickAstraMotion(float ElapsedBefore, float DeltaTime);
	void EndAstraMotion();
	void StartAstraHitStop(const FNagaraAstraFeel& Feel, AActor* HitActor);
	void TickAstraHitStop();
	void EndAstraHitStop();
	float GetEmpowerScale() const;
	void HitStop(AActor* Other);
	void PlayReact(UAnimSequenceBase* Anim, float Rate = 1.f);
	void SpawnFX(TSubclassOf<ANagaraAstraBurst> FXClass, const FVector& Location, float Radius);
	void PlayMeleeHitFX(const FVector& Location, bool bBlocked);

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
	double LastDodgeCounterTime = -100.0;
	double LastPerfectBlockTime = -100.0;
	double LastHurtTime = -100.0;
	/** Quick-slot items: when the Herb Pouch's speed and the Ration's healing end, and the last use */
	double HerbEndTime = -1.0;
	double RationEndTime = -1.0;
	double LastItemUseTime = -100.0;
	FVector DodgeDir = FVector::ForwardVector;

	double StateEndTime = 0.0;
	double AstraReadyTime = 0.0;
	bool bAstraBurstPending = false;
	double AstraBurstTime = 0.0;

	// four Astras
	TArray<double> AstraSlotReadyTime;
	float AstraEnergy = 50.f;
	ENagaraAstraType SelectedAstra = ENagaraAstraType::VajraBreaker;
	ENagaraAstraType CastingType = ENagaraAstraType::VajraBreaker;
	bool bAstraImpactPending = false;
	double AstraImpactTime = 0.0;
	double AstraCastStart = 0.0;
	FVector AstraAimDir = FVector::ForwardVector;
	bool bAstraHovering = false;
	bool bAstraSlamming = false;
	TWeakObjectPtr<UAnimMontage> AstraMontage;

	double EmpoweredEndTime = -1.0;
	float EmpowerMultiplier = 1.f;

	TWeakObjectPtr<ANagaraAstraEffect> ActiveBarrier;
	float BarrierHP = 0.f;
	float BarrierLeak = 0.f;

	// Astra hit-stop runs on real time so the freeze itself cannot stretch it
	double HitStopEndReal = 0.0;
	bool bAstraHitStopActive = false;
	bool bGlobalHitStopActive = false;
	float SavedGlobalDilation = 1.f;
	TArray<TWeakObjectPtr<AActor>> HitStopActors;

	/** Melee hit sparks actor, made on the first blow that needs one */
	TWeakObjectPtr<ANagaraHitSparks> HitSparks;

	ENagaraHitResult LastHitResult = ENagaraHitResult::Ignored;
	FTransform RespawnTransform;

	/** Owner component tagged "NagaraGuard", shown while blocking */
	TWeakObjectPtr<UPrimitiveComponent> GuardVisual;

	void ApplyBoonRadialStrike(float Radius, float Damage, float PoiseDamage, bool bGuardBreak, AActor* ExcludeActor = nullptr);

	FNagaraDeathTelemetry DeathTelemetry;
	TMap<FName, int32> ActiveBoonRanks;
	float BaseMaxHP = 100.f;

	bool bDefaultOrientToMovement = true;
	bool bDefaultUseControllerDesiredRotation = false;
};
