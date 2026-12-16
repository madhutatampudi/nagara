// NAGARA - first enemy.

#include "NagaraEnemy.h"
#include "NagaraEnemyCoordinatorSubsystem.h"
#include "NagaraAudioSubsystem.h"
#include "Kismet/GameplayStatics.h"
#include "Components/WidgetComponent.h"
#include "NagaraPhysicsSubsystem.h"
#include "AIController.h"
#include "BrainComponent.h"
#include "CombatLifeBar.h"
#include "Animation/AnimInstance.h"
#include "Animation/AnimMontage.h"
#include "Components/CapsuleComponent.h"
#include "Components/PointLightComponent.h"
#include "Components/SkeletalMeshComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/World.h"
#include "Engine/StaticMesh.h"
#include "UObject/ConstructorHelpers.h"
#include "GameFramework/CharacterMovementComponent.h"

DEFINE_LOG_CATEGORY_STATIC(LogNagaraEnemy, Log, All);

static UBrainComponent* FindBrain(const APawn* Pawn);

namespace
{
	void MarkEnemyUnwalkable(USceneComponent* Root, USkeletalMeshComponent* Mesh)
	{
		for (UPrimitiveComponent* Comp : { Cast<UPrimitiveComponent>(Root), Cast<UPrimitiveComponent>(Mesh) })
		{
			if (Comp)
			{
				Comp->CanCharacterStepUpOn = ECB_No;
				Comp->SetWalkableSlopeOverride(FWalkableSlopeOverride(WalkableSlope_Unwalkable, 0.f));
			}
		}
	}
}

ANagaraEnemy::ANagaraEnemy()
{
	// Our handler runs instead of ACombatEnemy::AttackMontageEnded (the montage end delegate copies this binding when an attack starts)
	OnAttackMontageEnded.Unbind();
	OnAttackMontageEnded.BindUObject(this, &ANagaraEnemy::NagaraAttackMontageEnded);

	GuardShield = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("GuardShield"));
	GuardShield->SetupAttachment(RootComponent);
	GuardShield->SetRelativeLocation(FVector(55.f, 0.f, 10.f));
	GuardShield->SetRelativeRotation(FRotator(90.f, 0.f, 0.f));
	GuardShield->SetRelativeScale3D(FVector(1.1f, 1.1f, 0.02f));
	GuardShield->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	GuardShield->SetCastShadow(false);
	GuardShield->SetHiddenInGame(true);
	GuardShield->ComponentTags.Add(TEXT("NagaraGuard"));

	WeaponMesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("WeaponMesh"));
	WeaponMesh->SetupAttachment(GetMesh(), WeaponSocket);
	WeaponMesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	WeaponMesh->SetGenerateOverlapEvents(false);
	WeaponMesh->SetCastShadow(false);
	WeaponMesh->SetRelativeTransform(WeaponOffset);
	{
		static ConstructorHelpers::FObjectFinder<UStaticMesh> BladeFinder(TEXT("/Game/Combat/Meshes/SM_RaiderBlade"));
		if (BladeFinder.Succeeded())
		{
			WeaponMesh->SetStaticMesh(BladeFinder.Object);
		}
	}

	TellLight = CreateDefaultSubobject<UPointLightComponent>(TEXT("TellLight"));
	TellLight->SetupAttachment(WeaponMesh);
	TellLight->SetRelativeLocation(FVector(50.f, 0.f, 0.f));
	TellLight->SetAttenuationRadius(340.f);
	TellLight->SetIntensity(0.f);
	TellLight->SetCastShadows(false);
	TellLight->SetVisibility(false);

	// Never let the player step or root-motion climb onto an enemy capsule or mesh
	MarkEnemyUnwalkable(GetCapsuleComponent(), GetMesh());

	MaxHP = 90.f;
}

void ANagaraEnemy::BeginPlay()
{
	Super::BeginPlay();
	// ground marks (blood, the Astras' cracks and seals) must not paint the fighters standing on them
	ForEachComponent<UMeshComponent>(false, [](UMeshComponent* M) { M->SetReceivesDecals(false); });
	MarkEnemyUnwalkable(GetCapsuleComponent(), GetMesh());
	if (WeaponMesh)
	{
		// BP-tuned offset (scale is left alone: ApplyEliteTuning may have enlarged the blade)
		WeaponMesh->SetRelativeLocationAndRotation(WeaponOffset.GetLocation(), WeaponOffset.GetRotation());
	}
	// the template sets CurrentHP in its constructor; per-instance MaxHP overrides (elite enemies) need it here
	CurrentHP = MaxHP;
	Poise = MaxPoise;
	OrbitDir = FMath::RandBool() ? 1.f : -1.f;
	NextAttackDelay = FMath::FRandRange(MinAttackDelay, MaxAttackDelay);
	LifeBarComp = FindComponentByClass<UWidgetComponent>(); // the template's life bar (private there)
	SavedMaxWalkSpeed = GetCharacterMovement()->MaxWalkSpeed;
	if (UNagaraEnemyCoordinatorSubsystem* Coord = GetWorld() ? GetWorld()->GetSubsystem<UNagaraEnemyCoordinatorSubsystem>() : nullptr)
	{
		Coord->RegisterEnemy(this);
	}
	if (bPassive)
	{
		LockAI();
	}
}

void ANagaraEnemy::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	CancelTellAndReleaseToken();
	if (UNagaraEnemyCoordinatorSubsystem* Coord = GetWorld() ? GetWorld()->GetSubsystem<UNagaraEnemyCoordinatorSubsystem>() : nullptr)
	{
		Coord->UnregisterEnemy(this);
	}
	Super::EndPlay(EndPlayReason);
}

float ANagaraEnemy::GetTellProgress() const
{
	if (ActiveTell == ENagaraEnemyTell::None || !GetWorld())
	{
		return 0.f;
	}
	const double Len = FMath::Max(TellFireTime - TellStartTime, 0.05);
	return FMath::Clamp(float((GetWorld()->GetTimeSeconds() - TellStartTime) / Len), 0.f, 1.f);
}

const TArray<FNagaraEnemyAttackSpec>& ANagaraEnemy::GetAttackSpecs() const
{
	if (Attacks.Num() > 0)
	{
		return Attacks;
	}
	// the two legacy attacks, rebuilt from the fields each call so a per-instance change to them still counts
	LegacyAttacks.SetNum(2, EAllowShrinking::No);
	LegacyAttacks[0].TellTime = NormalTellDuration;
	LegacyAttacks[0].Damage = 0.f; // 0 = SwingDamage
	LegacyAttacks[0].bGuardBreak = false;
	LegacyAttacks[0].TokenCost = NormalTokenCost;
	LegacyAttacks[1].TellTime = ChargedTellDuration;
	LegacyAttacks[1].Damage = 0.f; // 0 = ChargedSwingDamage
	LegacyAttacks[1].bGuardBreak = true;
	LegacyAttacks[1].TokenCost = ChargedTokenCost;
	return LegacyAttacks;
}

float ANagaraEnemy::GetTellTime(int32 AttackIndex) const
{
	const TArray<FNagaraEnemyAttackSpec>& Specs = GetAttackSpecs();
	return Specs.IsValidIndex(AttackIndex) ? Specs[AttackIndex].TellTime : NormalTellDuration;
}

void ANagaraEnemy::PlayScriptedSwing(bool bCharged)
{
	bIsAttacking = false;
	if (bCharged) { DoAIChargedAttack(); } else { DoAIComboAttack(); }
}

float ANagaraEnemy::GetMontageSectionStartTime(const UAnimMontage* Montage, int32 SectionIndex)
{
	if (!Montage || !Montage->CompositeSections.IsValidIndex(SectionIndex))
	{
		return -1.f;
	}
	return static_cast<float>(Montage->CompositeSections[SectionIndex].GetTime());
}

void ANagaraEnemy::ApplyEliteTuning()
{
	MaxPoise = 60.f;
	GuardChance = 0.4f;
	FinisherHealthShare = EliteFinisherHealthShare;
	if (WeaponMesh)
	{
		WeaponMesh->SetRelativeScale3D(WeaponOffset.GetScale3D() * EliteWeaponScale);
	}
}

void ANagaraEnemy::StartTell(int32 AttackIndex, bool bForceRed)
{
	if (!GetWorld())
	{
		return;
	}
	const TArray<FNagaraEnemyAttackSpec>& Specs = GetAttackSpecs();
	ActiveAttackIndex = Specs.IsValidIndex(AttackIndex) ? AttackIndex : 0;
	const bool bCharged = bForceRed || (Specs.IsValidIndex(ActiveAttackIndex) && Specs[ActiveAttackIndex].bGuardBreak);
	ActiveTell = bCharged ? ENagaraEnemyTell::ChargedRed : ENagaraEnemyTell::NormalGold;
	TellStartTime = GetWorld()->GetTimeSeconds();
	TellFireTime = TellStartTime + GetTellTime(ActiveAttackIndex);
	NagaraAudio::Play(this, bCharged ? ENagaraSound::EnemyTellHeavy : ENagaraSound::EnemyTell, GetActorLocation());
	if (TellLight)
	{
		TellLight->SetLightColor(bCharged ? FLinearColor(1.f, 0.14f, 0.10f) : FLinearColor(1.f, 0.78f, 0.22f));
		TellLight->SetIntensity(bCharged ? 5500.f : 3200.f);
		TellLight->SetVisibility(true);
	}
}

void ANagaraEnemy::FireTelegraphedAttack(APawn* Target)
{
	const TArray<FNagaraEnemyAttackSpec>& Specs = GetAttackSpecs();
	const bool bCharged = Specs.IsValidIndex(ActiveAttackIndex) && Specs[ActiveAttackIndex].bGuardBreak;
	ActiveTell = ENagaraEnemyTell::None;
	if (TellLight)
	{
		TellLight->SetVisibility(false);
		TellLight->SetIntensity(0.f);
	}
	if (Target)
	{
		FRotator Facing = (Target->GetActorLocation() - GetActorLocation()).GetSafeNormal2D().Rotation();
		Facing.Pitch = 0.f;
		SetActorRotation(Facing);
	}
	NagaraAudio::Play(this, ENagaraSound::EnemySwing, GetActorLocation());
	if (bCharged)
	{
		DoAIChargedAttack();
	}
	else
	{
		DoAIComboAttack();
	}
	TimeInReach = 0.f;
	NextAttackDelay = FMath::FRandRange(MinAttackDelay, MaxAttackDelay);
}

void ANagaraEnemy::CancelTellAndReleaseToken()
{
	ActiveTell = ENagaraEnemyTell::None;
	if (TellLight)
	{
		TellLight->SetVisibility(false);
		TellLight->SetIntensity(0.f);
	}
	if (bHoldingAttackToken)
	{
		bHoldingAttackToken = false;
		if (UNagaraEnemyCoordinatorSubsystem* Coord = GetWorld() ? GetWorld()->GetSubsystem<UNagaraEnemyCoordinatorSubsystem>() : nullptr)
		{
			Coord->ReleaseAttackToken(this, HeldTokenCost, false);
		}
	}
}

void ANagaraEnemy::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);

	const double Now = GetWorld()->GetTimeSeconds();
	if (!bStaggered)
	{
		const float EffRegen = NagaraEnemyRules::ComputeEffectivePoiseRegen(PoiseRegenRate, CurrentHP / FMath::Max(MaxHP, 1.f), MinPoiseRegenScale);
		Poise = NagaraCombat::RegenPoise(Poise, MaxPoise, EffRegen, float(Now - LastHitTime), PoiseRegenDelay, DeltaSeconds);
		Posture = NagaraEnemyRules::DrainPosture(Posture, PostureDrainRate, float(Now - LastHitTime), PostureDrainDelay, DeltaSeconds);
	}

	if (bStaggered && Now >= StaggerEndTime)
	{
		bStaggered = false;
		Poise = MaxPoise;
		// the opening closes with the stagger; a broken posture starts again from empty
		bFinisherOpen = false;
		bBeingFinished = false;
		if (Posture >= MaxPosture)
		{
			Posture = 0.f;
		}
		if (!bGuarding && !bPassive && IsCombatAlive())
		{
			UnlockAI();
		}
	}
	if (bGuarding && Now >= GuardEndTime)
	{
		EndGuard();
	}
	if (Now < ShakenUntil && !bShakenSlow)
	{
		UnshakenAttackDelay = NextAttackDelay;
		NextAttackDelay *= 1.43f;
		bShakenSlow = true;
	}
	else if (bShakenSlow && Now >= ShakenUntil)
	{
		NextAttackDelay = UnshakenAttackDelay;
		bShakenSlow = false;
	}
	// the template shows every life bar all the time, through walls: only show it for enemies that are
	// awake (or already hurt) and close to the player
	APawn* PlayerPawn = nullptr;
	if (LifeBarComp && IsCombatAlive())
	{
		PlayerPawn = UGameplayStatics::GetPlayerPawn(this, 0);
		const float ShowDistSq = FMath::Square(LifeBarShowDistance);
		const bool bNear = PlayerPawn && FVector::DistSquared(PlayerPawn->GetActorLocation(), GetActorLocation()) < ShowDistSq;
		const bool bAsleepAndUnhurt = bPassive && CurrentHP >= MaxHP;
		LifeBarComp->SetHiddenInGame(!bNear || bAsleepAndUnhurt);
	}

	// state trace for diagnosing idle enemies (LogNagaraEnemy Verbose)
	if (!bPassive && IsCombatAlive() && UE_LOG_ACTIVE(LogNagaraEnemy, Verbose))
	{
		StateTraceTime += DeltaSeconds;
		if (StateTraceTime > 2.f)
		{
			StateTraceTime = 0.f;
			const UAnimInstance* TraceAnim = GetMesh()->GetAnimInstance();
			const UAnimMontage* Montage = TraceAnim ? TraceAnim->GetCurrentActiveMontage() : nullptr;
			const APawn* TraceHero = PlayerPawn ? PlayerPawn : UGameplayStatics::GetPlayerPawn(this, 0);
			const FVector Gap = TraceHero ? TraceHero->GetActorLocation() - GetActorLocation() : FVector::ZeroVector;
			UE_LOG(LogNagaraEnemy, Verbose, TEXT("NAGARA_STATE %s locked %d staggered %d guarding %d attacking %d montage %s engaged %.1fs walk %.0f distance %.0f dz %.0f speed %.0f reach %.0f"),
				*GetName(), bAILocked, bStaggered, bGuarding, bIsAttacking, *GetNameSafe(Montage), TimeInReach, GetCharacterMovement()->MaxWalkSpeed,
				TraceHero ? Gap.Size2D() : -1.0, Gap.Z, GetVelocity().Size2D(), GetSimpleCollisionRadius() + 34.f + AttackReach);
		}
	}

	// Attack pressure + Attack Token coordination + Tell flash (the boss runs its own, see UsesBasePressure)
	if (!UsesBasePressure())
	{
		// nothing: the subclass owns attack choice, movement and tells
	}
	else if (!bPassive && !bAILocked && !bStaggered && !bGuarding && IsCombatAlive())
	{
		const UAnimInstance* Anim = GetMesh()->GetAnimInstance();
		const bool bMontagePlaying = Anim && Anim->IsAnyMontagePlaying();
		AttackStuckTime = (bIsAttacking && !bMontagePlaying) ? AttackStuckTime + DeltaSeconds : 0.f;
		if (AttackStuckTime > 1.f)
		{
			AttackStuckTime = 0.f;
			CancelTellAndReleaseToken();
			AttackMontageEnded(nullptr, true);
		}
		else if (!bIsAttacking && ActiveTell == ENagaraEnemyTell::None && bHoldingAttackToken)
		{
			CancelTellAndReleaseToken();
		}

		APawn* Target = PlayerPawn ? PlayerPawn : UGameplayStatics::GetPlayerPawn(this, 0);
		const INagaraCombatTarget* TargetCombat = Cast<INagaraCombatTarget>(Target);
		const float Reach = GetSimpleCollisionRadius() + 34.f + AttackReach;
		const bool bInReach = TargetCombat && TargetCombat->IsCombatAlive()
			&& FVector::DistSquared2D(Target->GetActorLocation(), GetActorLocation()) < FMath::Square(Reach);
		const bool bEngaged = TargetCombat && TargetCombat->IsCombatAlive()
			&& FVector::DistSquared2D(Target->GetActorLocation(), GetActorLocation()) < FMath::Square(EngageDistance);
		TimeInReach = bEngaged ? TimeInReach + DeltaSeconds : 0.f;

		if (ActiveTell != ENagaraEnemyTell::None)
		{
			if (Target)
			{
				const FVector ToTarget = (Target->GetActorLocation() - GetActorLocation()).GetSafeNormal2D();
				if (!ToTarget.IsNearlyZero())
				{
					const FRotator Cur = GetActorRotation();
					SetActorRotation(FMath::RInterpTo(Cur, FRotator(0.f, ToTarget.Rotation().Yaw, 0.f), DeltaSeconds, 10.f));
				}
			}
			if (Now >= TellFireTime)
			{
				FireTelegraphedAttack(Target);
			}
		}
		else if (bEngaged && !bInReach && !bIsAttacking && TimeInReach >= NextAttackDelay + 0.5f)
		{
			AddMovementInput((Target->GetActorLocation() - GetActorLocation()).GetSafeNormal2D(), 1.f);
		}
		else if (bInReach && !bIsAttacking && TimeInReach >= NextAttackDelay)
		{
			const bool bWantCharged = FMath::FRand() < ChargedAttackChance;
			// the single charged-or-not draw stays; custom Attacks lists map it to index 1 (guard-break) or 0
			const int32 AttackIdx = bWantCharged ? 1 : 0;
			const TArray<FNagaraEnemyAttackSpec>& AtkSpecs = GetAttackSpecs();
			const int32 Cost = AtkSpecs.IsValidIndex(AttackIdx) ? AtkSpecs[AttackIdx].TokenCost : (bWantCharged ? ChargedTokenCost : NormalTokenCost);
			UNagaraEnemyCoordinatorSubsystem* Coord = GetWorld()->GetSubsystem<UNagaraEnemyCoordinatorSubsystem>();
			const bool bAcquired = !Coord || Coord->TryAcquireAttackToken(this, Cost, false);
			if (bAcquired)
			{
				bHoldingAttackToken = (Coord != nullptr);
				HeldTokenCost = Cost;
				StartTell(AttackIdx);
			}
			else if (Target)
			{
				// Token pool busy: circle smoothly around target instead of dogpiling
				const FVector ToTarget = (Target->GetActorLocation() - GetActorLocation()).GetSafeNormal2D();
				const FVector Strafe = FVector::CrossProduct(ToTarget, FVector::UpVector) * OrbitDir;
				AddMovementInput(Strafe, 0.55f);
			}
		}
	}
	else
	{
		TimeInReach = 0.f;
		AttackStuckTime = 0.f;
		CancelTellAndReleaseToken();
	}

	if (bPassive && IsCombatAlive())
	{
		if (!bAILocked)
		{
			LockAI();
		}
		// the StateTree may start after BeginPlay (on possession); keep it paused
		UBrainComponent* Brain = FindBrain(this);
		if (Brain && Brain->IsRunning() && !Brain->IsPaused())
		{
			Brain->PauseLogic(TEXT("NagaraPassive"));
		}
	}
}

// ------------------------------------------------------------------ AI lock (stagger / guard / passive)

static UBrainComponent* FindBrain(const APawn* Pawn)
{
	const AAIController* AI = Pawn ? Cast<AAIController>(Pawn->GetController()) : nullptr;
	return AI ? AI->FindComponentByClass<UBrainComponent>() : nullptr;
}

void ANagaraEnemy::LockAI()
{
	CancelTellAndReleaseToken();
	if (bAILocked)
	{
		return;
	}
	bAILocked = true;
	bIsAttacking = true; // DoAIComboAttack / DoAIChargedAttack ignore requests while this is set
	// the template StateTree tasks set walk speed and move orders themselves, so pause the tree too
	if (UBrainComponent* Brain = FindBrain(this))
	{
		Brain->PauseLogic(TEXT("NagaraLock"));
	}
	if (AAIController* AI = Cast<AAIController>(GetController()))
	{
		AI->StopMovement();
	}
	SavedMaxWalkSpeed = GetCharacterMovement()->MaxWalkSpeed;
	GetCharacterMovement()->MaxWalkSpeed = 0.f;
}

void ANagaraEnemy::UnlockAI()
{
	if (!bAILocked)
	{
		return;
	}
	bAILocked = false;
	bIsAttacking = false;
	GetCharacterMovement()->MaxWalkSpeed = SavedMaxWalkSpeed;
	if (UBrainComponent* Brain = FindBrain(this))
	{
		Brain->ResumeLogic(TEXT("NagaraLock"));
	}
	// release a StateTree attack task that was waiting on the interrupted attack
	if (bPendingAttackComplete)
	{
		bPendingAttackComplete = false;
		OnAttackCompleted.ExecuteIfBound();
	}
}

void ANagaraEnemy::NagaraAttackMontageEnded(UAnimMontage* Montage, bool bInterrupted)
{
	CancelTellAndReleaseToken();
	if (bAILocked)
	{
		bPendingAttackComplete = true; // report it when the stagger/guard ends
		return;
	}
	AttackMontageEnded(Montage, bInterrupted);
}

// ------------------------------------------------------------------ guard

void ANagaraEnemy::NotifyDanger(const FVector& DangerLocation, AActor* DangerSource)
{
	// passive dummies and staggered / guarding enemies don't run the template's evade reaction
	if (bPassive || bAILocked || !IsCombatAlive())
	{
		return;
	}
	Super::NotifyDanger(DangerLocation, DangerSource);

	const double Now = GetWorld()->GetTimeSeconds();
	if (!IsCombatAlive() || bStaggered || bGuarding || Now < NextGuardAllowedTime || bPassive)
	{
		return;
	}
	if (bIsAttacking && !bAILocked)
	{
		return; // committed to a swing
	}
	if (FMath::FRand() < GuardChance)
	{
		StartGuard();
		if (DangerSource)
		{
			const FVector To = (DangerSource->GetActorLocation() - GetActorLocation()).GetSafeNormal2D();
			SetActorRotation(FRotator(0.f, To.Rotation().Yaw, 0.f));
		}
	}
}

void ANagaraEnemy::SetPassive(bool bNewPassive)
{
	bPassive = bNewPassive;
	if (bPassive)
	{
		LockAI();
		return;
	}
	if (!IsCombatAlive())
	{
		return;
	}
	// Tick may also have paused the tree under the passive reason
	if (UBrainComponent* Brain = FindBrain(this))
	{
		Brain->ResumeLogic(TEXT("NagaraPassive"));
	}
	if (!bStaggered && !bGuarding)
	{
		UnlockAI();
	}
}

void ANagaraEnemy::StartGuard()
{
	const double Now = GetWorld()->GetTimeSeconds();
	bGuarding = true;
	GuardEndTime = Now + GuardTime;
	NextGuardAllowedTime = Now + GuardTime + GuardCooldown;
	GuardShield->SetHiddenInGame(false);
	LockAI();
}

void ANagaraEnemy::EndGuard()
{
	bGuarding = false;
	GuardShield->SetHiddenInGame(true);
	if (!bStaggered && !bPassive && IsCombatAlive())
	{
		UnlockAI();
	}
}

// ------------------------------------------------------------------ being hit

ENagaraHitResult ANagaraEnemy::ReceiveCombatHit(const FNagaraHit& Hit)
{
	if (!IsCombatAlive())
	{
		return ENagaraHitResult::Ignored;
	}
	LastHitTime = GetWorld()->GetTimeSeconds();
	const FVector Away = (GetActorLocation() - Hit.Origin).GetSafeNormal2D();
	const FVector ToAttacker = -Away;
	LastHitToAttacker = ToAttacker;
	const bool bFacing = FVector::DotProduct(GetActorForwardVector().GetSafeNormal2D(), ToAttacker) > 0.3f;

	// the finisher's blow: only on an enemy that was open to it (an earned opening); it ignores guard and poise
	if (Hit.bFinisher && (bBeingFinished || IsOpenToFinisher()))
	{
		bFinisherOpen = false;
		bBeingFinished = false;
		Posture = 0.f;
		ApplyHP(NagaraEnemyRules::FinisherDamage(MaxHP, FinisherHealthShare, Hit.Damage));
		if (IsCombatAlive())
		{
			Stagger(StaggerTime, true); // a tough enemy (share < 1) reels and recovers
			ReceivedDamage(Hit.Damage, Hit.ImpactPoint, Away);
		}
		else if (GetMesh()->IsSimulatingPhysics())
		{
			GetMesh()->AddImpulse(Away * (Hit.Knockback + 200.f) + FVector::UpVector * 250.f, NAME_None, true);
		}
		return ENagaraHitResult::Hit;
	}

	ENagaraHitResult Result = ENagaraHitResult::Hit;
	float Damage = Hit.Damage;
	if (GetWorld()->GetTimeSeconds() < MarkedUntil)
	{
		Damage *= 1.15f;
	}
	if (Hit.AppliedStatus == 1 && Hit.StatusSeconds > 0.f)
	{
		ShakenUntil = FMath::Max(ShakenUntil, GetWorld()->GetTimeSeconds() + Hit.StatusSeconds);
	}
	else if (Hit.AppliedStatus == 2 && Hit.StatusSeconds > 0.f)
	{
		MarkedUntil = FMath::Max(MarkedUntil, GetWorld()->GetTimeSeconds() + Hit.StatusSeconds);
	}
	bool bStagger = false;
	bool bOpenFinisher = false;
	float PostureGain = Hit.PoiseDamage;
	{
		float DmgScale = 1.f, PostureScale = 1.f;
		ModifyIncomingHit(Hit, DmgScale, PostureScale);
		Damage *= DmgScale;
		PostureGain *= PostureScale;
	}

	if (bGuarding && bFacing)
	{
		if (Hit.bGuardBreak)
		{
			Result = ENagaraHitResult::GuardBroken;
			Damage *= GuardBreakDamageMultiplier;
			EndGuard();
			bStagger = true;
			bOpenFinisher = true; // breaking a guard earns the opening
		}
		else
		{
			Result = ENagaraHitResult::Blocked;
			Damage *= GuardDamageMultiplier;
			PostureGain *= BlockedPostureScale;
		}
	}
	else if (bStaggered)
	{
		// Enemies staggered open take amplified punish damage until their posture recovers
		Damage *= StaggerDamageMultiplier;
	}
	else
	{
		bStagger = NagaraEnemyRules::ApplyPoiseDamageHoldBreak(Poise, Hit.PoiseDamage);
	}
	// a full posture meter breaks the enemy open (more than one string's worth of hits)
	const bool bPostureBreak = !bFinisherOpen && NagaraEnemyRules::AddPosture(Posture, PostureGain, MaxPosture);

	ApplyHP(Damage);

	if (IsCombatAlive())
	{
		const float KnockScale = (Result == ENagaraHitResult::Blocked) ? 0.3f : 1.f;
		LaunchCharacter(Away * Hit.Knockback * KnockScale + FVector::UpVector * (bStagger ? Hit.Launch : 0.f), true, bStagger && Hit.Launch > 0.f);

		if (bPostureBreak)
		{
			Stagger(PostureBreakTime, true);
			OpenToFinisher(PostureBreakTime);
		}
		else if (bStagger)
		{
			Stagger(StaggerTime, true);
			if (bOpenFinisher)
			{
				OpenToFinisher(StaggerTime);
			}
		}
		else if (Result == ENagaraHitResult::Hit && !bIsAttacking)
		{
			// light hits flinch an idle enemy but don't cancel its swings (poise does that); the flinch matches where the blow
			// came from and how hard it was (2026-11-30)
			PlayReact(ReactClip(int32(NagaraEnemyRules::PickHitReact(GetActorForwardVector(), ToAttacker, Hit.PoiseDamage, false,
				MediumReactPoise))));
		}
		ReceivedDamage(Damage, Hit.ImpactPoint, Away);
	}
	else if (GetMesh()->IsSimulatingPhysics())
	{
		GetMesh()->AddImpulse((Away * Hit.Knockback + FVector::UpVector * 200.f), NAME_None, true);
	}
	return Result;
}

void ANagaraEnemy::ForceStagger(float Duration, AActor* Source)
{
	if (IsCombatAlive())
	{
		if (Source)
		{
			LastHitToAttacker = (Source->GetActorLocation() - GetActorLocation()).GetSafeNormal2D();
		}
		Stagger(Duration, true);
	}
}

bool ANagaraEnemy::IsOpenToFinisher() const
{
	return bFinisherOpen && !bBeingFinished && IsCombatAlive() && GetWorld() && GetWorld()->GetTimeSeconds() < FinisherOpenEndTime;
}

void ANagaraEnemy::OpenToFinisher(float Duration)
{
	if (!IsCombatAlive() || Duration <= 0.f)
	{
		return;
	}
	const double Now = GetWorld()->GetTimeSeconds();
	if (!bStaggered)
	{
		Stagger(Duration, true);
	}
	StaggerEndTime = FMath::Max(StaggerEndTime, Now + Duration);
	bFinisherOpen = true;
	FinisherOpenEndTime = Now + Duration;
}

void ANagaraEnemy::BeginFinisher(AActor* By, float HoldTime)
{
	if (!IsCombatAlive())
	{
		return;
	}
	bBeingFinished = true;
	bFinisherOpen = false;
	if (!bStaggered)
	{
		Stagger(HoldTime, true);
	}
	StaggerEndTime = FMath::Max(StaggerEndTime, GetWorld()->GetTimeSeconds() + HoldTime);
	GetCharacterMovement()->StopMovementImmediately();
	if (By)
	{
		const FVector ToBy = (By->GetActorLocation() - GetActorLocation()).GetSafeNormal2D();
		if (!ToBy.IsNearlyZero())
		{
			SetActorRotation(FRotator(0.f, ToBy.Rotation().Yaw, 0.f));
		}
	}
}

void ANagaraEnemy::Stagger(float Duration, bool bHeavy)
{
	CancelTellAndReleaseToken();
	if (bGuarding)
	{
		bGuarding = false;
		GuardShield->SetHiddenInGame(true);
	}
	LockAI();
	bStaggered = true;
	Poise = 0.f;
	++StaggerCount;
	StaggerEndTime = GetWorld()->GetTimeSeconds() + Duration;

	if (UAnimInstance* Anim = GetMesh()->GetAnimInstance())
	{
		if (ComboAttackMontage) { Anim->Montage_Stop(0.1f, ComboAttackMontage); }
		if (ChargedAttackMontage) { Anim->Montage_Stop(0.1f, ChargedAttackMontage); }
	}
	const NagaraEnemyRules::EHitReact Kind = NagaraEnemyRules::PickHitReact(GetActorForwardVector(), LastHitToAttacker, 0.f, bHeavy,
		MediumReactPoise);
	PlayReact(ReactClip(int32(Kind)));
	// a heavy stagger knocks the enemy back a step, on top of the blow's own knockback (2026-11-30). Added to a launch already
	// pending this frame: a second LaunchCharacter would replace it (that cut the Astras' knockback to the stumble alone)
	if (bHeavy && HeavyStumble > 0.f && !LastHitToAttacker.IsNearlyZero())
	{
		const FVector Push = -LastHitToAttacker * HeavyStumble;
		UCharacterMovementComponent* Move = GetCharacterMovement();
		if (Move && !Move->PendingLaunchVelocity.IsNearlyZero())
		{
			Move->PendingLaunchVelocity += Push;
		}
		else
		{
			LaunchCharacter(Push, false, false);
		}
	}
}

UAnimSequenceBase* ANagaraEnemy::ReactClip(int32 Kind) const
{
	auto Light = [this]() -> UAnimSequenceBase*
	{
		return LightHitReacts.Num() > 0 ? LightHitReacts[FMath::RandRange(0, LightHitReacts.Num() - 1)].Get() : nullptr;
	};
	switch (NagaraEnemyRules::EHitReact(Kind))
	{
	case NagaraEnemyRules::EHitReact::Back:
		return BackHitReact ? BackHitReact.Get() : (HeavyHitReact ? HeavyHitReact.Get() : Light());
	case NagaraEnemyRules::EHitReact::Heavy:
		return HeavyHitReact ? HeavyHitReact.Get() : Light();
	case NagaraEnemyRules::EHitReact::Medium:
		return MediumHitReacts.Num() > 0 ? MediumHitReacts[FMath::RandRange(0, MediumHitReacts.Num() - 1)].Get() : Light();
	default:
		return Light();
	}
}

void ANagaraEnemy::PlayReact(UAnimSequenceBase* AnimAsset)
{
	UAnimInstance* Anim = GetMesh()->GetAnimInstance();
	if (Anim && AnimAsset)
	{
		LastReactMontage = Anim->PlaySlotAnimationAsDynamicMontage(AnimAsset, TEXT("DefaultSlot"), 0.08f, 0.2f);
		LastReactAnim = AnimAsset;
	}
}

bool ANagaraEnemy::IsPlayingReact(const UAnimSequenceBase* AnimAsset) const
{
	const UAnimInstance* Anim = GetMesh() ? GetMesh()->GetAnimInstance() : nullptr;
	const UAnimMontage* Montage = LastReactMontage.Get();
	return AnimAsset && Anim && Montage && LastReactAnim.Get() == AnimAsset && Anim->Montage_IsPlaying(Montage);
}

void ANagaraEnemy::ApplyHP(float Amount)
{
	if (Amount <= 0.f || !IsCombatAlive())
	{
		return;
	}
	Amount = ModifyIncomingDamage(Amount);
	if (Amount <= 0.f)
	{
		return;
	}
	CurrentHP = FMath::Max(0.f, CurrentHP - Amount);
	if (CurrentHP <= 0.f)
	{
		HandleDeath();
	}
	else if (LifeBarWidget)
	{
		LifeBarWidget->SetLifePercentage(CurrentHP / MaxHP);
	}
}

void ANagaraEnemy::ApplyDamage(float Damage, AActor* DamageCauser, const FVector& DamageLocation, const FVector& DamageImpulse)
{
	// template damage sources (lava floor etc.) go through the same rules
	FNagaraHit Hit;
	Hit.Damage = Damage;
	Hit.PoiseDamage = Damage;
	Hit.Knockback = DamageImpulse.Size2D();
	Hit.Instigator = DamageCauser;
	Hit.Origin = DamageCauser ? DamageCauser->GetActorLocation() : DamageLocation;
	Hit.ImpactPoint = DamageLocation;
	ReceiveCombatHit(Hit);
}

float ANagaraEnemy::TakeDamage(float Damage, FDamageEvent const& DamageEvent, AController* EventInstigator, AActor* DamageCauser)
{
	// engine damage (e.g. UGameplayStatics::ApplyDamage) - no partial ragdoll, NAGARA rules only
	const float Before = CurrentHP;
	ApplyHP(Damage);
	return Before - CurrentHP;
}

void ANagaraEnemy::HandleDeath()
{
	CancelTellAndReleaseToken();
	bGuarding = false;
	bStaggered = false;
	GuardShield->SetHiddenInGame(true);
	NagaraAudio::Play(this, ENagaraSound::EnemyDeath, GetActorLocation());
	Super::HandleDeath(); // full ragdoll, life bar hidden, removal timer

	// the death ragdoll counts against the physics budget (oldest ragdolls freeze beyond the cap)
	if (UNagaraPhysicsSubsystem* Physics = GetWorld()->GetSubsystem<UNagaraPhysicsSubsystem>())
	{
		Physics->RegisterRagdoll(GetMesh());
	}
	UE_LOG(LogNagaraEnemy, Log, TEXT("%s defeated"), *GetName());
}

// ------------------------------------------------------------------ attacking

ENagaraHitResult ANagaraEnemy::DeliverSwingTo(AActor* Target, bool bChargedSwing)
{
	INagaraCombatTarget* CT = Cast<INagaraCombatTarget>(Target);
	if (!CT || !CT->IsCombatAlive())
	{
		return ENagaraHitResult::Ignored;
	}
	FNagaraHit Hit;
	Hit.Damage = bChargedSwing ? ChargedSwingDamage : SwingDamage;
	{
		// an attack's own Damage (> 0) wins over the enemy-wide field; legacy specs carry 0, so nothing changes for them
		const TArray<FNagaraEnemyAttackSpec>& Specs = GetAttackSpecs();
		const int32 Idx = bChargedSwing ? 1 : 0;
		if (Specs.IsValidIndex(Idx) && Specs[Idx].Damage > 0.f)
		{
			Hit.Damage = Specs[Idx].Damage;
		}
	}
	Hit.PoiseDamage = Hit.Damage;
	Hit.Knockback = bChargedSwing ? 500.f : MeleeKnockbackImpulse;
	Hit.Launch = bChargedSwing ? 200.f : 0.f;
	Hit.bGuardBreak = bChargedSwing;
	Hit.Instigator = this;
	Hit.Origin = GetActorLocation();
	Hit.ImpactPoint = Target->GetActorLocation();
	return CT->ReceiveCombatHit(Hit);
}

void ANagaraEnemy::DoAttackTrace(FName DamageSourceBone)
{
	if (bStaggered || !IsCombatAlive())
	{
		return;
	}
	const FVector Start = GetMesh()->GetSocketLocation(DamageSourceBone);
	const FVector End = Start + GetActorForwardVector() * MeleeTraceDistance;
	FCollisionQueryParams Params(SCENE_QUERY_STAT(NagaraEnemyTrace), false, this);
	TArray<FHitResult> Hits;
	const FVector SweepStart = NagaraEnemyRules::SwingSweepStart(Start, GetActorLocation(), GetActorForwardVector());
	GetWorld()->SweepMultiByObjectType(Hits, SweepStart, End, FQuat::Identity, FCollisionObjectQueryParams(ECC_Pawn),
		FCollisionShape::MakeSphere(MeleeTraceRadius), Params);

	const UAnimInstance* Anim = GetMesh()->GetAnimInstance();
	const bool bCharged = Anim && ChargedAttackMontage && Anim->Montage_IsPlaying(ChargedAttackMontage);
	UE_LOG(LogNagaraEnemy, Verbose, TEXT("NAGARA_TRACE %s swing from bone %s at height %.0f: %d pawn hits"),
		*GetName(), *DamageSourceBone.ToString(), Start.Z - (GetActorLocation().Z - GetSimpleCollisionHalfHeight()), Hits.Num());
	if (const APawn* Aim = UE_LOG_ACTIVE(LogNagaraEnemy, Verbose) ? UGameplayStatics::GetPlayerPawn(this, 0) : nullptr)
	{
		// where the player stood in this enemy's own space (X ahead, Y right), and where the blow was swept
		const FTransform Frame(GetActorRotation(), GetActorLocation());
		const FVector Player = Frame.InverseTransformPosition(Aim->GetActorLocation());
		const FVector Hand = Frame.InverseTransformPosition(Start);
		UE_LOG(LogNagaraEnemy, Verbose, TEXT("NAGARA_SWING %s: player ahead %.0f right %.0f up %.0f cm, %.0f deg off facing; hand ahead %.0f right %.0f up %.0f; reach %.0f radius %.0f; controller %.0f deg off body; charged %d"),
			*GetName(), Player.X, Player.Y, Player.Z, FMath::RadiansToDegrees(FMath::Atan2(Player.Y, Player.X)), Hand.X, Hand.Y, Hand.Z,
			MeleeTraceDistance, MeleeTraceRadius, FRotator::NormalizeAxis(GetControlRotation().Yaw - GetActorRotation().Yaw), bCharged);
	}

	TSet<AActor*> Done;
	for (const FHitResult& H : Hits)
	{
		AActor* A = H.GetActor();
		if (!A || Done.Contains(A) || !A->ActorHasTag(FName("Player")))
		{
			continue;
		}
		Done.Add(A);
		if (Cast<INagaraCombatTarget>(A))
		{
			DeliverSwingTo(A, bCharged);
		}
		else if (ICombatDamageable* D = Cast<ICombatDamageable>(A))
		{
			D->ApplyDamage(MeleeDamage, this, H.ImpactPoint, H.ImpactNormal * -MeleeKnockbackImpulse + FVector::UpVector * MeleeLaunchImpulse);
		}
	}
}

void ANagaraEnemy::ResetForTest()
{
	CancelTellAndReleaseToken();
	CurrentHP = MaxHP;
	Poise = MaxPoise;
	Posture = 0.f;
	bFinisherOpen = false;
	bBeingFinished = false;
	LastHitTime = -100.0;
	bStaggered = false;
	bGuarding = false;
	TimeInReach = 0.f;
	AttackStuckTime = 0.f;
	GuardShield->SetHiddenInGame(true);
	if (LifeBarWidget)
	{
		LifeBarWidget->SetLifePercentage(1.f);
	}
	if (!bPassive)
	{
		UnlockAI();
	}
}

void ANagaraEnemy::ResetEncounterEnemy(const FTransform& HomeTransform, bool bPutToSleep)
{
	if (!IsCombatAlive())
	{
		return;
	}
	CancelTellAndReleaseToken();
	CurrentHP = MaxHP;
	Poise = MaxPoise;
	Posture = 0.f;
	bFinisherOpen = false;
	bBeingFinished = false;
	LastHitTime = -100.0;
	bStaggered = false;
	bGuarding = false;
	GuardShield->SetHiddenInGame(true);
	TimeInReach = 0.f;
	AttackStuckTime = 0.f;
	if (UAnimInstance* Anim = GetMesh()->GetAnimInstance())
	{
		Anim->Montage_Stop(0.1f);
	}
	SetActorLocationAndRotation(HomeTransform.GetLocation(), HomeTransform.Rotator(), false, nullptr, ETeleportType::TeleportPhysics);
	if (GetCharacterMovement())
	{
		GetCharacterMovement()->StopMovementImmediately();
	}
	if (LifeBarWidget)
	{
		LifeBarWidget->SetLifePercentage(1.f);
	}
	SetPassive(bPutToSleep);
}
