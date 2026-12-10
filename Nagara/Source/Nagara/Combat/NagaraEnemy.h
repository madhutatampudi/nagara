// NAGARA - first enemy (Forest Raider). Reuses the template's StateTree combat AI and adds
// NAGARA hit rules: poise / stagger, a chance to guard, guard break, perfect-block stagger, budgeted death ragdoll.

#pragma once

#include "CoreMinimal.h"
#include "CombatEnemy.h"
#include "NagaraCombatTarget.h"
#include "NagaraEnemyRules.h"
#include "NagaraEnemy.generated.h"

class UAnimSequenceBase;
class UPointLightComponent;
class UStaticMeshComponent;

/**
 * One enemy attack as data (enemy doc 2026-11-20 section 4 step 1). Empty ANagaraEnemy::Attacks = the two legacy attacks
 * built from the NormalTellDuration / ChargedTellDuration / token cost / SwingDamage fields, so existing enemies behave as before.
 * ActiveTime and RecoveryTime of 0 mean "driven by the montage", as today; a boss sets them (tell never under 0.42 s for bosses).
 */
USTRUCT(BlueprintType)
struct FNagaraEnemyAttackSpec
{
	GENERATED_BODY()

	/** Seconds of visible tell before the swing (gold or red glow) */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Attack", meta=(ClampMin=0.25, Units="s"))
	float TellTime = 0.36f;

	/** Seconds the hit window is open (0 = the montage decides) */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Attack", meta=(ClampMin=0, Units="s"))
	float ActiveTime = 0.f;

	/** Seconds of recovery after the swing (0 = the montage decides) */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Attack", meta=(ClampMin=0, Units="s"))
	float RecoveryTime = 0.f;

	/** Damage of one hit (0 = the enemy's SwingDamage / ChargedSwingDamage) */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Attack", meta=(ClampMin=0))
	float Damage = 0.f;

	/** Breaks the hero's guard; shown with the red tell */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Attack")
	bool bGuardBreak = false;

	/** Attack tokens this attack takes from the coordinator pool */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Attack", meta=(ClampMin=1, ClampMax=4))
	int32 TokenCost = 1;
};

UCLASS(abstract)
class ANagaraEnemy : public ACombatEnemy, public INagaraCombatTarget
{
	GENERATED_BODY()

public:

	ANagaraEnemy();

	// ---------------- Tuning ----------------

	/** Stagger build-up the enemy can take before it staggers */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Nagara|Poise", meta=(ClampMin=1))
	float MaxPoise = 30.f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Nagara|Poise", meta=(ClampMin=0))
	float PoiseRegenRate = 10.f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Nagara|Poise", meta=(ClampMin=0, Units="s"))
	float PoiseRegenDelay = 1.5f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Nagara|Poise", meta=(ClampMin=0, Units="s"))
	float StaggerTime = 1.2f;

	/** Chance (0-1) to raise a guard when the player starts an attack in front of it */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Nagara|Guard", meta=(ClampMin=0, ClampMax=1))
	float GuardChance = 0.3f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Nagara|Guard", meta=(ClampMin=0, Units="s"))
	float GuardTime = 1.0f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Nagara|Guard", meta=(ClampMin=0, Units="s"))
	float GuardCooldown = 2.5f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Nagara|Guard", meta=(ClampMin=0, ClampMax=1))
	float GuardDamageMultiplier = 0.2f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Nagara|Guard", meta=(ClampMin=0, ClampMax=1))
	float GuardBreakDamageMultiplier = 0.6f;

	/** Damage dealt by the enemy's normal swings */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Nagara|Attack", meta=(ClampMin=0))
	float SwingDamage = 12.f;

	/** Damage dealt by its charged swing, which also breaks the player's guard */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Nagara|Attack", meta=(ClampMin=0))
	float ChargedSwingDamage = 20.f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Nagara|Reactions")
	TArray<TObjectPtr<UAnimSequenceBase>> LightHitReacts;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Nagara|Reactions")
	TObjectPtr<UAnimSequenceBase> HeavyHitReact;

	/** Played (a random entry) on a light hit carrying at least MediumReactPoise poise damage; light reactions when empty */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Nagara|Reactions")
	TArray<TObjectPtr<UAnimSequenceBase>> MediumHitReacts;

	/** Played on a hit or a stagger from behind; the light or heavy reaction when unset */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Nagara|Reactions")
	TObjectPtr<UAnimSequenceBase> BackHitReact;

	/** Poise damage at which a hit plays a medium reaction instead of a light one */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Nagara|Reactions", meta=(ClampMin=0))
	float MediumReactPoise = 12.f;

	/** Extra push away from the attacker on a heavy stagger (cm/s), so the enemy stumbles back a step */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Nagara|Reactions", meta=(ClampMin=0, Units="CentimetersPerSecond"))
	float HeavyStumble = 360.f;   // 280 slid 37 cm on the arena floor; a step is 40-60 cm

	/** True while the reaction montage last started from this clip is still playing (for the combat check) */
	bool IsPlayingReact(const UAnimSequenceBase* AnimAsset) const;

	/** With the player this close (beyond touching distance, cm) the enemy counts as in reach */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Nagara|Attack", meta=(ClampMin=0, Units="cm"))
	float AttackReach = 80.f;

	/** Engaged this long (random between the two) since the last swing: strike as soon as the player is in reach */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Nagara|Attack", meta=(ClampMin=0.1, Units="s"))
	float MinAttackDelay = 1.6f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Nagara|Attack", meta=(ClampMin=0.1, Units="s"))
	float MaxAttackDelay = 3.2f;

	/** The attack timer runs while the player is within this distance */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Nagara|Attack", meta=(ClampMin=100, Units="cm"))
	float EngageDistance = 650.f;

	/** Share of those swings that are the charged, guard-breaking one */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Nagara|Attack", meta=(ClampMin=0, ClampMax=1))
	float ChargedAttackChance = 0.25f;

	/** The life bar is hidden beyond this distance from the player, and while asleep and unhurt */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Nagara|UI", meta=(ClampMin=0, Units="cm"))
	float LifeBarShowDistance = 1800.f;

	/** When true the AI never attacks or moves (scripted checks, training dummy use) */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Nagara|Debug")
	bool bPassive = false;

	// ---------------- INagaraCombatTarget ----------------

	virtual ENagaraHitResult ReceiveCombatHit(const FNagaraHit& Hit) override;
	virtual void ForceStagger(float Duration, AActor* Source) override;
	virtual bool IsCombatAlive() const override { return CurrentHP > 0.f; }
	virtual bool IsOpenToFinisher() const override;
	virtual void OpenToFinisher(float Duration) override;
	virtual void BeginFinisher(AActor* By, float HoldTime) override;

	// ---------------- template overrides ----------------

	virtual void DoAttackTrace(FName DamageSourceBone) override;
	virtual void ApplyDamage(float Damage, AActor* DamageCauser, const FVector& DamageLocation, const FVector& DamageImpulse) override;
	virtual void HandleDeath() override;
	virtual void NotifyDanger(const FVector& DangerLocation, AActor* DangerSource) override;
	virtual float TakeDamage(float Damage, struct FDamageEvent const& DamageEvent, AController* EventInstigator, AActor* DamageCauser) override;
	virtual void Tick(float DeltaSeconds) override;

	// ---------------- queries / test hooks ----------------

	UFUNCTION(BlueprintPure, Category="Nagara") bool IsStaggered() const { return bStaggered; }
	UFUNCTION(BlueprintPure, Category="Nagara") bool IsGuarding() const { return bGuarding; }
	UFUNCTION(BlueprintPure, Category="Nagara") float GetPoise() const { return Poise; }
	UFUNCTION(BlueprintPure, Category="Nagara") float GetMaxHP() const { return MaxHP; }
	int32 GetStaggerCount() const { return StaggerCount; }

	/** Hits a target with one of this enemy's swings (used by the attack trace and by runtime checks) */
	ENagaraHitResult DeliverSwingTo(AActor* Target, bool bChargedSwing);

	/** Full heal, clears stagger and guard */
	void ResetForTest();

	/** Raises the guard now (ignores chance and cooldown) */
	void StartGuard();

	/** Sets toughness and damage before play begins (generated rooms scale enemies by difficulty) */
	void ConfigureStats(float InMaxHP, float InSwingDamage, float InChargedSwingDamage)
	{
		MaxHP = InMaxHP;
		CurrentHP = InMaxHP;
		SwingDamage = InSwingDamage;
		ChargedSwingDamage = InChargedSwingDamage;
	}

	/** Puts the enemy to sleep (no moving or attacking) or wakes it up; encounters use this */
	UFUNCTION(BlueprintCallable, Category="Nagara")
	void SetPassive(bool bNewPassive);

	// ---------------- Telegraph, Tokens & Posture ----------------

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Nagara|Telegraph", meta=(ClampMin=0.25, Units="s"))
	float NormalTellDuration = 0.36f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Nagara|Telegraph", meta=(ClampMin=0.36, Units="s"))
	float ChargedTellDuration = 0.56f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Nagara|Tokens", meta=(ClampMin=1, ClampMax=4))
	int32 NormalTokenCost = 1;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Nagara|Tokens", meta=(ClampMin=1, ClampMax=4))
	int32 ChargedTokenCost = 2;

	/** Per-attack data. Empty = the two legacy attacks from the fields above (index 0 normal, index 1 charged) */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Nagara|Attack")
	TArray<FNagaraEnemyAttackSpec> Attacks;

	/** The attack list in use: Attacks, or the two legacy attacks built from the fields above */
	const TArray<FNagaraEnemyAttackSpec>& GetAttackSpecs() const;

	/** Tell seconds of an attack: the one accessor, so a longer-tells assist can scale it later */
	float GetTellTime(int32 AttackIndex) const;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Nagara|Poise", meta=(ClampMin=0.1, ClampMax=1.0))
	float MinPoiseRegenScale = 0.35f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Nagara|Poise", meta=(ClampMin=1.0, ClampMax=3.0))
	float StaggerDamageMultiplier = 1.6f;

	// ---------------- Posture and finishers (souls-like: a finisher is earned, never free) ----------------

	/** Posture meter: every hit adds its poise damage (blocked hits more); full breaks the enemy open to a finisher. One full L L H L string (76) is not enough. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Nagara|Finisher", meta=(ClampMin=1))
	float MaxPosture = 100.f;

	/** Posture drained per second once the enemy has gone PostureDrainDelay seconds without being hit */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Nagara|Finisher", meta=(ClampMin=0))
	float PostureDrainRate = 12.f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Nagara|Finisher", meta=(ClampMin=0, Units="s"))
	float PostureDrainDelay = 2.f;

	/** Hits the enemy blocks build posture this much faster (pressing a guard breaks it) */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Nagara|Finisher", meta=(ClampMin=0))
	float BlockedPostureScale = 1.5f;

	/** A posture break staggers the enemy and leaves it open to a finisher this long */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Nagara|Finisher", meta=(ClampMin=0.5, Units="s"))
	float PostureBreakTime = 2.5f;

	/** A finisher deals this share of max health (1 = it always kills this enemy; bosses set less) */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Nagara|Finisher", meta=(ClampMin=0, ClampMax=1))
	float FinisherHealthShare = 1.f;

	/** The finisher share a warden (elite) gets: 0.5 = a finisher takes half its max health. Bosses set FinisherHealthShare to 0.15 */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Nagara|Finisher", meta=(ClampMin=0, ClampMax=1))
	float EliteFinisherHealthShare = 0.5f;

	UStaticMeshComponent* GetWeaponMesh() const { return WeaponMesh; }

	/** Clip/QA helper: plays the combo or charged attack even while the enemy is silenced (passive), which keeps bIsAttacking set */
	void PlayScriptedSwing(bool bCharged);

	/** Editor/audit helper (Python cannot read montage sections on UE 5.9): start time of section Index in a montage, -1 if none */
	UFUNCTION(BlueprintCallable, Category="Nagara|Editor")
	static float GetMontageSectionStartTime(const UAnimMontage* Montage, int32 SectionIndex);

	/** Makes this enemy a warden: finisher share, poise, guard. The one place every spawner calls (after ConfigureStats, before FinishSpawning) */
	void ApplyEliteTuning();

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Nagara|Identity")
	FText EnemyDisplayName = NSLOCTEXT("NagaraEnemy", "RaiderName", "Forest Raider");

	UFUNCTION(BlueprintPure, Category="Nagara|Telegraph") ENagaraEnemyTell GetActiveTell() const { return ActiveTell; }
	UFUNCTION(BlueprintPure, Category="Nagara|Telegraph") float GetTellProgress() const;
	/** The posture meter, 0..1 (full = broken open to a finisher); the HUD bar above the enemy */
	UFUNCTION(BlueprintPure, Category="Nagara|Finisher") float GetPostureFill() const { return FMath::Clamp(Posture / FMath::Max(MaxPosture, 1.f), 0.f, 1.f); }
	float GetPosture() const { return Posture; }
	FText GetDisplayName() const { return EnemyDisplayName; }

	/** Resets alive encounter enemy cleanly back to its starting spot (Story checkpoint retry) */
	void ResetEncounterEnemy(const FTransform& HomeTransform, bool bPutToSleep = true);

protected:

	virtual void BeginPlay() override;
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;

	/** The template's life bar widget, looked up at BeginPlay */
	UPROPERTY(Transient)
	TObjectPtr<class UWidgetComponent> LifeBarComp;

	/** Gold disc shown while guarding (tagged NagaraGuard) */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Components")
	TObjectPtr<UStaticMeshComponent> GuardShield;

	/** PLACEHOLDER one-handed blade in the right hand (no collision: the attack trace stays code-driven). Wardens scale it by EliteWeaponScale */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Components")
	TObjectPtr<UStaticMeshComponent> WeaponMesh;

	/** Hand bone the blade attaches to, and its offset from that bone (tuned by eye) */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Nagara|Weapon")
	FName WeaponSocket = TEXT("hand_r");

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Nagara|Weapon")
	FTransform WeaponOffset = FTransform(FRotator(58.4f, -85.6f, 13.9f), FVector(0.f, 0.f, 0.f), FVector(1.f));

	/** Wardens (ApplyEliteTuning) carry a larger blade */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Nagara|Weapon", meta=(ClampMin=0.5, ClampMax=3))
	float EliteWeaponScale = 1.3f;

	/** Pre-swing tell light (gold normal vs crimson guard-break; off when idle). Sits on the blade when there is one */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Components")
	TObjectPtr<UPointLightComponent> TellLight;

	/** Starts the tell light, HUD tell and fire time of attack AttackIndex. bForceRed shows the red tell without a guard break (boss unblockable grab) */
	void StartTell(int32 AttackIndex, bool bForceRed = false);
	void CancelTellAndReleaseToken();
	void ApplyHP(float Amount);

	/** Attack token held for the active tell (the boss acquires its own and sets these so CancelTellAndReleaseToken frees it) */
	bool bHoldingAttackToken = false;
	int32 HeldTokenCost = 1;

	/** False = a subclass (the boss) runs its own attack pressure: Tick skips attack choice, walk-to-target and the stuck cancel */
	virtual bool UsesBasePressure() const { return true; }

	/** Scales for one incoming (non-finisher) hit: damage and posture. Default leaves both alone. The boss applies Astra x0.6 and back-hit posture here */
	virtual void ModifyIncomingHit(const FNagaraHit& Hit, float& InOutDamageScale, float& InOutPostureScale) const {}

	/** The one point every damage source passes (ApplyHP): the boss clamps the phase threshold and ignores damage while invulnerable here */
	virtual float ModifyIncomingDamage(float Amount) { return Amount; }

	/** Posture meter write access for subclasses (a stun adds posture; reset on a phase change) */
	void SetPostureValue(float NewPosture) { Posture = FMath::Clamp(NewPosture, 0.f, MaxPosture); }

private:

	/** Replaces the template's attack-end handler so a stagger can hold the StateTree attack task */
	void NagaraAttackMontageEnded(UAnimMontage* Montage, bool bInterrupted);

	void FireTelegraphedAttack(APawn* Target);

	void Stagger(float Duration, bool bHeavy);
	void LockAI();
	void UnlockAI();
	void EndGuard();
	void PlayReact(UAnimSequenceBase* Anim);

	float Poise = 30.f;
	float Posture = 0.f;
	bool bFinisherOpen = false;
	double FinisherOpenEndTime = 0.0;
	bool bBeingFinished = false;
	double LastHitTime = -100.0;
	bool bStaggered = false;
	double StaggerEndTime = 0.0;
	int32 StaggerCount = 0;
	/** Where the last blow came from (enemy to attacker, ground plane): the stagger's reaction and stumble use it */
	FVector LastHitToAttacker = FVector::ZeroVector;
	/** The reaction montage last started, and the clip it plays */
	TWeakObjectPtr<UAnimMontage> LastReactMontage;
	TWeakObjectPtr<UAnimSequenceBase> LastReactAnim;
	/** The clip for a reaction kind (NagaraEnemyRules::EHitReact as an int), falling back to the light or heavy reaction */
	UAnimSequenceBase* ReactClip(int32 Kind) const;
	bool bGuarding = false;
	double GuardEndTime = 0.0;
	double NextGuardAllowedTime = 0.0;
	bool bAILocked = false;
	bool bPendingAttackComplete = false;
	float SavedMaxWalkSpeed = 0.f;
	float TimeInReach = 0.f;
	float NextAttackDelay = 1.2f;
	/** Shaken (Astra Breaker): attacks come slower until this time */
	double ShakenUntil = 0.0;
	/** Marked (Serpent's Reach): takes extra damage until this time */
	double MarkedUntil = 0.0;
	bool bShakenSlow = false;
	float UnshakenAttackDelay = 1.2f;
	float AttackStuckTime = 0.f;
	float StateTraceTime = 0.f;

	ENagaraEnemyTell ActiveTell = ENagaraEnemyTell::None;
	int32 ActiveAttackIndex = 0;
	mutable TArray<FNagaraEnemyAttackSpec> LegacyAttacks;
	double TellStartTime = 0.0;
	double TellFireTime = 0.0;
	float OrbitDir = 1.f;
};
