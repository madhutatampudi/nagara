// NAGARA - boss on a stand-in body (M2 steps 2 and 3). PLACEHOLDER name: the raiders' nickname "Grave-Claw Scuttler".
// Design: Docs/Design/2026-12-08-design-round/05-boss-temple-grave-claw-scuttler.md sections 4-8, 13-14. Rules: NagaraBossRules.h.
//
// The boss runs its own small state machine on top of ANagaraEnemy (which stays passive for the boss's whole life, so the template
// StateTree and the base attack pressure never run). Hits come from timed shape tests in code; the elite montages only play for looks.

#pragma once

#include "CoreMinimal.h"
#include "NagaraEnemy.h"
#include "NagaraBoss.generated.h"

class UStaticMeshComponent;
class UPointLightComponent;

DECLARE_DYNAMIC_MULTICAST_DELEGATE(FNagaraBossDefeated);

UENUM(BlueprintType)
enum class ENagaraBossState : uint8
{
	Asleep,      // passive and untouchable until Wake()
	Waking,      // intro hold, turns to the hero
	Idle,        // walks toward the hero inside the tether and picks an attack
	Tell,        // visible wind-up (gold or red)
	Active,      // timed hit list
	Lunging,     // A4: the grab lunge
	Pinning,     // A4 caught: the hero is held while the stabs land
	Recovery,    // punish window
	Tidy,        // phase 1 free punish window
	Transition,  // 55%: the rope snaps (PLACEHOLDER set piece), invulnerable
	Charging,    // A5: the scuttle charge along a fixed line
	Stunned,     // A5 ended against a wall or pillar: open for PillarStunTime
	Dead,
	Kneeling     // 0 health reached (death beat D1): harmless, any blow from the hero ends it; a timeout ends it too
};

UENUM(BlueprintType)
enum class ENagaraBossShape : uint8
{
	Arc,     // radius A, angle: a fan in front
	Ring,    // inner A, outer B, angle: a fan between two radii (inside the inner radius is safe)
	Circle,  // radius A centred ForwardOffset cm ahead
	Line     // length A, width B straight ahead
};

/** One timed hit of an attack */
USTRUCT(BlueprintType)
struct FNagaraBossHit
{
	GENERATED_BODY()

	/** Seconds after the tell ends (the attack fires) that this hit lands */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Hit", meta=(ClampMin=0, Units="s"))
	float TimeAfterTell = 0.f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Hit")
	ENagaraBossShape Shape = ENagaraBossShape::Arc;

	/** Arc radius / ring inner radius / circle radius / line length (cm) */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Hit", meta=(ClampMin=0, Units="cm"))
	float SizeA = 320.f;

	/** Ring outer radius / line width (cm) */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Hit", meta=(ClampMin=0, Units="cm"))
	float SizeB = 0.f;

	/** Full angle of an arc or ring, centred on the boss's facing (degrees) */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Hit", meta=(ClampMin=0, ClampMax=360, Units="deg"))
	float AngleDeg = 90.f;

	/** Circle centre ahead of the boss (cm) */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Hit", meta=(Units="cm"))
	float ForwardOffset = 0.f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Hit", meta=(ClampMin=0))
	float Damage = 12.f;

	/** Horizontal push on the hero (cm/s) */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Hit", meta=(ClampMin=0, Units="cm/s"))
	float Knockback = 150.f;
};

/** One boss attack as data (design 05 section 5). Index = NagaraBossRules A1..A4 */
USTRUCT(BlueprintType)
struct FNagaraBossAttack
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Attack")
	FName Name;

	/** Seconds of visible tell. Never under 0.42 for the boss */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Attack", meta=(ClampMin=0.42, Units="s"))
	float TellTime = 0.45f;

	/** Red tell light (dodge or perfect block only) instead of gold */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Attack")
	bool bRedTell = false;

	/** Ignores block and perfect block (dodge i-frames still avoid it) */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Attack")
	bool bUnblockable = false;

	/** Goes through a block and staggers the blocker */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Attack")
	bool bGuardBreak = false;

	/** A guard break that a perfect block still beats (A2: risky, rewarded) */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Attack")
	bool bPerfectBlockable = false;

	/** Attack tokens (red 2, gold 1) */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Attack", meta=(ClampMin=1, ClampMax=4))
	int32 TokenCost = 1;

	/** Seconds of recovery after the last hit */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Attack", meta=(ClampMin=0, Units="s"))
	float RecoveryTime = 0.9f;

	/** The boss stops turning to the hero this long before the attack fires (the grab never tracks after its tell) */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Attack", meta=(ClampMin=0, Units="s"))
	float StopTrackingBeforeFire = 0.f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Attack")
	TArray<FNagaraBossHit> Hits;

	// ---- grab (A4): LungeDistance > 0 makes this a lunge-and-grab instead of a hit list ----

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Grab", meta=(ClampMin=0, Units="cm"))
	float LungeDistance = 0.f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Grab", meta=(ClampMin=0, Units="cm/s"))
	float LungeSpeed = 2000.f;

	/** Width of the lunge hit box (cm) */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Grab", meta=(ClampMin=0, Units="cm"))
	float LungeWidth = 150.f;

	/** Recovery after a missed lunge (the boss slides face down); hits from behind then add extra posture */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Grab", meta=(ClampMin=0, Units="s"))
	float MissRecoveryTime = 2.f;

	/** Seconds the caught hero is pinned */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Grab", meta=(ClampMin=0, Units="s"))
	float PinTime = 1.8f;

	/** Stabs while pinned: TimeAfterTell is the time after the catch; spaced over 0.4 s (post-hit i-frames are 0.35 s) */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Grab")
	TArray<FNagaraBossHit> PinStabs;

	// ---- charge (A5): ChargeDistance > 0 makes this a straight charge along the line fixed at the start of the tell ----

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Charge", meta=(ClampMin=0, Units="cm"))
	float ChargeDistance = 0.f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Charge", meta=(ClampMin=0, Units="cm/s"))
	float ChargeSpeed = 900.f;

	/** Width of the charge line (the red floor line and the hit box) */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Charge", meta=(ClampMin=0, Units="cm"))
	float ChargeWidth = 160.f;

	/** The hit on whoever the charge runs through (hero once per charge; adds too) */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Charge")
	FNagaraBossHit ChargeHit;
};

/** Every phase 1 number in one place (design 05 section 13). PLACEHOLDER values until playtest */
USTRUCT(BlueprintType)
struct FNagaraBossTuning
{
	GENERATED_BODY()

	/** An elite's measured health, and the boss's multiple of it (220 x 6 = 1320) */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Boss|Health", meta=(ClampMin=1))
	float EliteBaseHP = 220.f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Boss|Health", meta=(ClampMin=1))
	float HPMultiplier = 6.f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Boss|Posture", meta=(ClampMin=1))
	float MaxPosture = 300.f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Boss|Posture", meta=(ClampMin=0, Units="s"))
	float PostureDrainDelay = 3.f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Boss|Posture", meta=(ClampMin=0))
	float PostureDrainRate = 8.f;

	/** Seconds the boss is open after a posture break */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Boss|Posture", meta=(ClampMin=0.5, Units="s"))
	float PostureBreakTime = 3.f;

	/** Share of max health a finisher takes */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Boss|Posture", meta=(ClampMin=0, ClampMax=1))
	float FinisherHealthShare = 0.15f;

	/** Health share where phase 2 starts; damage never carries health below it while the clamp is on */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Boss|Phase", meta=(ClampMin=0, ClampMax=1))
	float Phase2At = 0.55f;

	/** Off only for the watch-it-fail check (-NagaraBossClamp=0) */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Boss|Phase")
	bool bPhaseClamp = true;

	/** Seconds of the invulnerable placeholder transition */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Boss|Phase", meta=(ClampMin=0, Units="s"))
	float TransitionTime = 4.f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Boss|Tether", meta=(ClampMin=100, Units="cm"))
	float TetherRadius = 1000.f;

	/** Off only for the watch-it-fail check (-NagaraBossTether=0) */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Boss|Tether")
	bool bTetherEnabled = true;

	/** Astra damage scale (design: 0.6). Posture from Astras stays at full value */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Boss|Damage", meta=(ClampMin=0.1, ClampMax=1))
	float AstraDamageScale = 0.6f;

	/** Posture scale for hits from behind during the recovery after a missed grab (+50%) */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Boss|Damage", meta=(ClampMin=1))
	float BackHitPostureScale = 1.5f;

	/** Seconds of idle between one attack's recovery and the next decision (phase 1) */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Boss|Cadence", meta=(ClampMin=0, Units="s"))
	float CadenceMin = 1.4f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Boss|Cadence", meta=(ClampMin=0, Units="s"))
	float CadenceMax = 2.4f;

	/** A4 at most once per this many seconds */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Boss|Cadence", meta=(ClampMin=0, Units="s"))
	float A4Cooldown = 8.f;

	/** Every this-many attacks in phase 1 the boss tidies (a free punish window); 0 = never */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Boss|Cadence", meta=(ClampMin=0))
	int32 TidyEvery = 4;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Boss|Cadence", meta=(ClampMin=0, Units="s"))
	float TidyTime = 1.2f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Boss|Movement", meta=(ClampMin=50, Units="cm/s"))
	float WalkSpeed = 320.f;

	/** The boss stops approaching at this centre-to-centre distance from the hero */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Boss|Movement", meta=(ClampMin=0, Units="cm"))
	float ApproachStop = 220.f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Boss|Movement", meta=(ClampMin=10, Units="deg/s"))
	float TurnRate = 180.f;

	/** Seconds of the wake-up hold */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Boss|Movement", meta=(ClampMin=0, Units="s"))
	float WakeHold = 3.f;

	/** Stand-in body scale on the elite mesh (1.45x the hero) */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Boss|Body", meta=(ClampMin=0.5, ClampMax=3))
	float BodyScale = 1.45f;

	/** Hero capsule radius added to every hit shape (cm) */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Boss|Hits", meta=(ClampMin=0, Units="cm"))
	float HeroRadius = 34.f;

	// ---- phase 2 (design 05 sections 5, 6, 13) ----

	/** The grab lunge in phase 2 (no tether): 7 m */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Boss|Phase2", meta=(ClampMin=0, Units="cm"))
	float Phase2LungeDistance = 700.f;

	/** Seconds the boss is stunned after a charge into a wall or pillar */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Boss|Phase2", meta=(ClampMin=0, Units="s"))
	float PillarStunTime = 2.5f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Boss|Phase2", meta=(ClampMin=0))
	float PillarStunPosture = 80.f;

	/** The scuttle needs the hero at least this far (cm) */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Boss|Phase2", meta=(ClampMin=0, Units="cm"))
	float ScuttleMinDistance = 600.f;

	/** Length of the rope stub left on the floor at the seat after the snap (cm) */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Boss|Phase2", meta=(ClampMin=0, Units="cm"))
	float RopeStubLength = 220.f;

	/** The hero within this distance (cm) for more than SporeHugSeconds earns a spore burst (anti-hugging) */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Boss|Spore", meta=(ClampMin=0, Units="cm"))
	float SporeHugDistance = 300.f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Boss|Spore", meta=(ClampMin=0, Units="s"))
	float SporeHugSeconds = 4.f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Boss|Spore", meta=(ClampMin=0, Units="s"))
	float SporeCooldown = 12.f;

	/** 0 = no fungus patches (the design's first cut) */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Boss|Spore", meta=(ClampMin=0, ClampMax=3))
	int32 SporePatchCount = 3;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Boss|Spore", meta=(ClampMin=0, Units="s"))
	float SporePatchDuration = 6.f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Boss|Spore", meta=(ClampMin=0))
	float SporePatchDps = 5.f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Boss|Spore", meta=(ClampMin=0, Units="cm"))
	float SporePatchRadius = 200.f;

	/** Patches land between these distances (cm) from the boss */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Boss|Spore", meta=(ClampMin=0, Units="cm"))
	float SporePatchMinDist = 300.f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Boss|Spore", meta=(ClampMin=0, Units="cm"))
	float SporePatchMaxDist = 800.f;

	/** Desperation: below this share of max health the mask cracks */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Boss|Desperation", meta=(ClampMin=0, ClampMax=1))
	float DesperationAt = 0.25f;

	/** Attack speed in desperation (tells and recoveries shorten by this; tells never under 0.42 s) */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Boss|Desperation", meta=(ClampMin=1, ClampMax=1.5))
	float DesperationSpeed = 1.15f;

	/** Seconds between the strings' strikes (a chained A1 A1 A2) */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Boss|Desperation", meta=(ClampMin=0, Units="s"))
	float StringGap = 0.15f;

	// ---- adds: Salt Company looters (owner delegation 2026-12-09), the existing raider class with lighter numbers ----

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Boss|Adds", meta=(ClampMin=0, ClampMax=1))
	float AddWave1At = 0.30f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Boss|Adds", meta=(ClampMin=1))
	float AddMaxHP = 60.f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Boss|Adds", meta=(ClampMin=0))
	float AddSwingDamage = 9.f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Boss|Adds", meta=(ClampMin=0))
	float AddChargedSwingDamage = 15.f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Boss|Adds", meta=(ClampMin=0, ClampMax=6))
	int32 AddCap = 3;

	/** Seconds the adds linger after the boss dies (they are made passive; no flee clip yet) before they are removed */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Boss|Adds", meta=(ClampMin=0, Units="s"))
	float AddsLingerAfterDeath = 1.5f;

	/** Death beat D1: seconds the boss kneels at 1 health waiting for the hero's last blow; then it falls on its own (the fight must end) */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Boss|Death", meta=(ClampMin=1, Units="s"))
	float KneelTimeout = 20.f;

	// ---- the transition's lights ----

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Boss|Phase2", meta=(ClampMin=0, ClampMax=1))
	float TorchGutterScale = 0.4f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Boss|Phase2", meta=(ClampMin=0, Units="s"))
	float TorchGutterTime = 1.5f;
};

UCLASS()
class ANagaraBoss : public ANagaraEnemy
{
	GENERATED_BODY()

public:

	ANagaraBoss();

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Boss")
	FNagaraBossTuning Tuning;

	/** A1..A4 (index = NagaraBossRules::A1..A4). Filled with the design's numbers by the constructor */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Boss")
	TArray<FNagaraBossAttack> BossAttacks;

	/** PLACEHOLDER name bar text (the raiders' nickname, not canon) */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Boss")
	FText BossName = NSLOCTEXT("NagaraBoss", "BossName", "GRAVE-CLAW SCUTTLER");

	/** Fired once when the boss dies (the hall opens its doors) */
	UPROPERTY(BlueprintAssignable, Category="Boss")
	FNagaraBossDefeated OnBossDefeated;

	/** Copies mesh, anim blueprint, montages, reactions and life-bar widget from a template enemy class's defaults.
	 *  Call after SpawnActorDeferred and before FinishSpawning. */
	void SetBodyFrom(const ANagaraEnemy* Template);

	/** Ground location -> actor location for this body (the capsule is taller than an elite's) */
	FVector AdjustedForBody(const FVector& GroundLocationForEliteCapsule) const;

	// ---- control ----
	UFUNCTION(BlueprintCallable, Category="Boss") void Wake();
	/** Test hook: starts attack Index now (no token, no cadence), waking the boss first if asleep */
	UFUNCTION(BlueprintCallable, Category="Boss") bool ForceAttack(int32 Index);
	UFUNCTION(BlueprintCallable, Category="Boss") void SetTetherCentre(const FVector& Centre);
	/** Test hook: sets health to Share (0-1) of max */
	UFUNCTION(BlueprintCallable, Category="Boss") void DebugSetHPShare(float Share);
	/** False = the boss only attacks through ForceAttack (scripted checks) */
	void SetAutoAttack(bool bOn) { bAutoAttack = bOn; }
	/** Test hook: back to Idle, no attack running */
	void DebugResetState();
	/** Test hook: phase 2 with no transition (rope gone, untethered, no adds, no clamp), waking the boss first if asleep */
	void DebugEnterPhase2();

	/** World points the adds enter from (the hall's side porches); without them the boss uses two points beside the hall's middle */
	void SetAddPoints(const TArray<FVector>& WorldPoints) { AddPoints = WorldPoints; }

	/** Second wind (once per visit, decided by the map): full health, phase 1, asleep and roped again at Home, the adds gone */
	void ResetForSecondWind(const FTransform& Home);

	// ---- HUD getters (the HUD reads these, never the reverse) ----
	FText GetBossName() const { return BossName; }
	float GetHPFill() const { return MaxHP > 0.f ? FMath::Clamp(CurrentHP / MaxHP, 0.f, 1.f) : 0.f; }
	int32 GetPhase() const { return Phase; }
	bool IsAwake() const { return State != ENagaraBossState::Asleep && State != ENagaraBossState::Dead; }
	ENagaraBossState GetBossState() const { return State; }
	bool HasTransitioned() const { return Phase >= 2; }
	bool IsDesperate() const { return bDesperate; }
	/** Adds alive now (looters that came in with a wave) */
	int32 GetLiveAddCount() const;
	TArray<ANagaraEnemy*> GetLiveAdds() const;
	int32 GetAddWavesSpawned() const { return AddWavesSpawned; }
	int32 GetSporePatchCount() const { return SporePatches.Num(); }
	/** Hero damage dealt by spore patches so far (check hook) */
	float GetSporeDamageDealt() const { return SporeDamageDealt; }
	/** True when the last scuttle ended against a wall or pillar */
	bool LastChargeStunned() const { return bLastChargeStunned; }
	/** Distance (cm) the last scuttle covered */
	float GetLastChargeTravelled() const { return LastChargeTravelled; }
	bool IsTethered() const { return Phase < 2 && Tuning.bTetherEnabled; }
	FVector GetTetherCentre() const { return TetherCentre; }
	float GetTetherRadius() const { return Tuning.TetherRadius; }
	/** Real timestamps of the attack in progress / the last one (world seconds): tell start and the first damage test */
	double GetLastTellStartTime() const { return LastTellStartTime; }
	double GetLastFirstHitTime() const { return LastFirstHitTime; }
	int32 GetLastAttackIndex() const { return LastAttackIndex; }

	virtual void Tick(float DeltaSeconds) override;
	virtual void HandleDeath() override;
	/** The template trace is replaced by the boss's timed shape tests */
	virtual void DoAttackTrace(FName DamageSourceBone) override {}

protected:

	virtual void BeginPlay() override;
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;
	virtual bool UsesBasePressure() const override { return false; }
	virtual void ModifyIncomingHit(const FNagaraHit& Hit, float& InOutDamageScale, float& InOutPostureScale) const override;
	virtual float ModifyIncomingDamage(float Amount) override;

	/** Stand-in rope: a thin stretched cube from the seat anchor to the boss's waist (world space, updated in Tick) */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Components")
	TObjectPtr<UStaticMeshComponent> TetherRope;

	/** Red floor line drawn from the boss along a charge during its tell (PLACEHOLDER: a flat cube, the design wants a decal) */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Components")
	TObjectPtr<UStaticMeshComponent> TellLine;

	/** Red floor ring of the spore burst's tell (PLACEHOLDER: a flat cylinder) */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Components")
	TObjectPtr<UStaticMeshComponent> TellRing;

	/** Fungus patches (PLACEHOLDER flat cylinders; at most 3, shown while their patch lives) */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Components")
	TArray<TObjectPtr<UStaticMeshComponent>> SporePatchMeshes;

private:

	bool TryStartAttack(int32 Index, bool bUseToken);
	void FireAttack();
	/** bShapePreTested: the caller already decided the hero is hit (the charge's own line test), so the shape test is skipped without the stab's unblockable flag */
	ENagaraHitResult DeliverHit(const FNagaraBossAttack& Attack, const FNagaraBossHit& Hit, APawn* Hero, bool bIsStab, bool bShapePreTested = false);
	bool HeroInShape(const FNagaraBossHit& Hit, const FVector& HeroLoc) const;
	/** The same hit on every live add inside the shape: the boss's sweeps do not care who stands there */
	void DeliverHitToAdds(const FNagaraBossAttack& Attack, const FNagaraBossHit& Hit);
	void HitAdd(ANagaraEnemy* Add, const FNagaraBossHit& Hit, bool bGuardBreak);
	float GetLungeDistance(const FNagaraBossAttack& Attack) const;
	/** 1 normally, 1/DesperationSpeed in desperation: hit timings and recoveries */
	float TimeScale() const;
	void EnterDesperation();
	void StartCharge();
	void TickCharging(double Now, float DeltaSeconds, APawn* Hero, bool bHeroAlive);
	void EndCharge(bool bStun);
	void FireSporeBurst();
	void TickSporePatches(double Now, APawn* Hero, bool bHeroAlive);
	void ClearSporePatches();
	void ShowTellMarkers(int32 AttackIndex, bool bOn);
	void SpawnAddWave(int32 Wave, bool bHeld);
	void ActivateAdds();
	void DismissAdds(bool bDestroyNow);
	void StartTorchGutter();
	void TickTorchGutter(double Now);
	void RestoreTorches();
	void AbortAttack();
	void EndAttack(float RecoveryTime, bool bMissedGrab);
	void BeginTransition();
	void FaceHero(APawn* Hero, float DeltaSeconds, float RateScale = 1.f);
	void ApplyTether();
	void UpdateRope();
	void SetWalk(bool bWalking, const FVector& Dir);
	/** D1: the boss stops at 1 health, kneels (the heavy stagger clip, body sunk) and waits for the hero's last blow */
	void BeginKneel();
	/** The mask comes off at death: a gold disc dropped from the head (PLACEHOLDER shape) */
	void DropMask();
	double KneelEnd = 0.0;

	ENagaraBossState State = ENagaraBossState::Asleep;
	int32 Phase = 1;
	bool bAutoAttack = true;
	bool bTetherCentreSet = false;
	FVector TetherCentre = FVector::ZeroVector;

	int32 CurAttack = -1;
	double StateStart = 0.0;
	double TellEnd = 0.0;
	double FireTime = 0.0;
	double StateEnd = 0.0;
	double NextAttackTime = 0.0;
	double TransitionEnd = 0.0;
	double LastA4Time = -100.0;
	double LastTellStartTime = -100.0;
	double LastFirstHitTime = -100.0;
	int32 LastAttackIndex = -1;
	int32 NextHitIdx = 0;
	int32 AttacksSinceTidy = 0;
	bool bMissedGrabRecovery = false;
	bool bGrabCaught = false;
	double CatchTime = 0.0;
	float LungeTravelled = 0.f;
	FVector LungeDir = FVector::ForwardVector;
	TWeakObjectPtr<APawn> PinnedHero;
	TArray<int32> History;

	// ---- phase 2 state ----
	bool bDesperate = false;
	/** Next step of the desperation string (A1 A1 A2); 0 = no string running */
	int32 StringStep = 0;
	/** Seconds the hero has stood within SporeHugDistance */
	float HugSeconds = 0.f;
	double LastA6Time = -100.0;
	/** Where the rope broke (world), for the stub left on the floor */
	FVector RopeSnapPoint = FVector::ZeroVector;
	bool bRopeSnapped = false;

	// charge (A5)
	FVector ChargeDir = FVector::ForwardVector;
	float ChargeTravelled = 0.f;
	float LastChargeTravelled = 0.f;
	bool bChargeHitHero = false;
	bool bLastChargeStunned = false;
	TArray<TWeakObjectPtr<ANagaraEnemy>> ChargeHitAdds;

	// spore patches
	struct FSporePatch
	{
		FVector Centre = FVector::ZeroVector;
		double ExpireAt = 0.0;
		double NextTick = 0.0;
	};
	TArray<FSporePatch> SporePatches;
	float SporeDamageDealt = 0.f;

	// adds
	TSubclassOf<ANagaraEnemy> AddClass;
	TArray<FVector> AddPoints;
	TArray<TWeakObjectPtr<ANagaraEnemy>> Adds;
	int32 AddWavesSpawned = 0;
	/** The hall's axis (the way the boss faced at spawn: toward the entrance), used for the fallback add points */
	FVector HallForward = FVector::ForwardVector;
	FTransform HomeTransform;
	bool bHomeSet = false;

	// the transition's gutter
	struct FDimmedLight
	{
		TWeakObjectPtr<UPointLightComponent> Light;
		float Original = 0.f;
	};
	TArray<FDimmedLight> DimmedLights;
	double TorchRestoreAt = 0.0;
};
