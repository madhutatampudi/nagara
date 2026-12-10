// NAGARA - boss phase 1 on a stand-in body (M2 step 2). PLACEHOLDER name. See NagaraBoss.h.

#include "NagaraBoss.h"
#include "NagaraBossRules.h"
#include "NagaraEnemyCoordinatorSubsystem.h"
#include "Components/CapsuleComponent.h"
#include "Components/SkeletalMeshComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Components/WidgetComponent.h"
#include "CombatLifeBar.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "Kismet/GameplayStatics.h"
#include "UObject/ConstructorHelpers.h"

DEFINE_LOG_CATEGORY_STATIC(LogNagaraBoss, Log, All);

namespace
{
	/** Copies one UPROPERTY by name between two objects of different classes (the template's fields are protected) */
	void CopyProp(UObject* Dst, const UObject* Src, FName Name)
	{
		const FProperty* P = Src->GetClass()->FindPropertyByName(Name);
		const FProperty* Q = Dst->GetClass()->FindPropertyByName(Name);
		if (P && Q && P->SameType(Q))
		{
			P->CopyCompleteValue(Q->ContainerPtrToValuePtr<void>(Dst), P->ContainerPtrToValuePtr<void>(Src));
		}
	}

	FNagaraBossHit MakeHit(float Time, ENagaraBossShape Shape, float A, float B, float Angle, float Fwd, float Damage, float Knock)
	{
		FNagaraBossHit H;
		H.TimeAfterTell = Time; H.Shape = Shape; H.SizeA = A; H.SizeB = B; H.AngleDeg = Angle; H.ForwardOffset = Fwd;
		H.Damage = Damage; H.Knockback = Knock;
		return H;
	}

	double PointSegmentDist2D(const FVector& P, const FVector& A, const FVector& B)
	{
		const FVector2D P2(P.X, P.Y), A2(A.X, A.Y), B2(B.X, B.Y);
		const FVector2D AB = B2 - A2;
		const double L2 = AB.SizeSquared();
		const double T = L2 > KINDA_SMALL_NUMBER ? FMath::Clamp(FVector2D::DotProduct(P2 - A2, AB) / L2, 0.0, 1.0) : 0.0;
		return FVector2D::Distance(P2, A2 + AB * T);
	}
}

ANagaraBoss::ANagaraBoss()
{
	// no AI controller and no template StateTree: the boss drives itself (UsesBasePressure = false) and stays passive for life
	AIControllerClass = nullptr;
	AutoPossessAI = EAutoPossessAI::Disabled;
	bPassive = true;
	UCharacterMovementComponent* Move = GetCharacterMovement();
	Move->bRunPhysicsWithNoController = true;
	Move->bUseControllerDesiredRotation = false;
	Move->bOrientRotationToMovement = false;
	EnemyDisplayName = NSLOCTEXT("NagaraBoss", "BossName", "GRAVE-CLAW SCUTTLER"); // PLACEHOLDER

	TetherRope = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("TetherRope"));
	TetherRope->SetupAttachment(RootComponent);
	TetherRope->SetUsingAbsoluteLocation(true);
	TetherRope->SetUsingAbsoluteRotation(true);
	TetherRope->SetUsingAbsoluteScale(true);
	TetherRope->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	TetherRope->SetGenerateOverlapEvents(false);
	TetherRope->SetCastShadow(false);
	TetherRope->SetHiddenInGame(true);
	{
		static ConstructorHelpers::FObjectFinder<UStaticMesh> CubeFinder(TEXT("/Engine/BasicShapes/Cube"));
		if (CubeFinder.Succeeded())
		{
			TetherRope->SetStaticMesh(CubeFinder.Object);
		}
	}

	MaxHP = Tuning.EliteBaseHP * Tuning.HPMultiplier;

	// A1..A4 from design 05 section 5 (PLACEHOLDER tuning)
	{
		FNagaraBossAttack A1;
		A1.Name = TEXT("ClawRake"); A1.TellTime = 0.45f; A1.RecoveryTime = 0.9f;
		A1.Hits.Add(MakeHit(0.f, ENagaraBossShape::Arc, 320.f, 0.f, 90.f, 0.f, 12.f, 150.f));
		A1.Hits.Add(MakeHit(0.53f, ENagaraBossShape::Arc, 320.f, 0.f, 90.f, 0.f, 12.f, 150.f));
		BossAttacks.Add(A1);

		FNagaraBossAttack A2;
		A2.Name = TEXT("MaceDrop"); A2.TellTime = 0.70f; A2.bRedTell = true; A2.bGuardBreak = true; A2.bPerfectBlockable = true; A2.TokenCost = 2; A2.RecoveryTime = 1.6f;
		A2.Hits.Add(MakeHit(0.2f, ENagaraBossShape::Circle, 150.f, 0.f, 360.f, 150.f, 26.f, 250.f)); // active at 0.9 s from the tell start
		BossAttacks.Add(A2);

		FNagaraBossAttack A3;
		A3.Name = TEXT("ChainLash"); A3.TellTime = 0.60f; A3.RecoveryTime = 0.8f;
		A3.Hits.Add(MakeHit(0.f, ENagaraBossShape::Ring, 250.f, 650.f, 270.f, 0.f, 16.f, 300.f));
		BossAttacks.Add(A3);

		FNagaraBossAttack A4;
		A4.Name = TEXT("GraveGrab"); A4.TellTime = 0.60f; A4.bRedTell = true; A4.bUnblockable = true; A4.TokenCost = 2;
		A4.StopTrackingBeforeFire = 0.15f; A4.LungeDistance = 500.f; A4.LungeSpeed = 2000.f; A4.LungeWidth = 150.f;
		A4.MissRecoveryTime = 2.f; A4.PinTime = 1.8f; A4.RecoveryTime = 0.6f;
		A4.PinStabs.Add(MakeHit(0.f, ENagaraBossShape::Circle, 0.f, 0.f, 360.f, 0.f, 10.f, 0.f));
		A4.PinStabs.Add(MakeHit(0.55f, ENagaraBossShape::Circle, 0.f, 0.f, 360.f, 0.f, 10.f, 0.f));
		A4.PinStabs.Add(MakeHit(1.1f, ENagaraBossShape::Circle, 0.f, 0.f, 360.f, 0.f, 15.f, 0.f));
		BossAttacks.Add(A4);
	}
}

void ANagaraBoss::SetBodyFrom(const ANagaraEnemy* Template)
{
	if (!Template)
	{
		return;
	}
	USkeletalMeshComponent* M = GetMesh();
	const USkeletalMeshComponent* TM = Template->GetMesh();
	if (M && TM)
	{
		M->SetSkeletalMesh(TM->GetSkeletalMeshAsset());
		M->SetAnimInstanceClass(const_cast<USkeletalMeshComponent*>(TM)->GetAnimClass());
		M->SetRelativeTransform(TM->GetRelativeTransform());
		for (int32 i = 0; i < TM->GetNumMaterials(); ++i)
		{
			M->SetMaterial(i, TM->GetMaterial(i));
		}
	}
	if (const UCapsuleComponent* TC = Template->GetCapsuleComponent())
	{
		GetCapsuleComponent()->SetCapsuleSize(TC->GetUnscaledCapsuleRadius(), TC->GetUnscaledCapsuleHalfHeight());
	}
	for (const TCHAR* Name : { TEXT("ComboAttackMontage"), TEXT("ComboSectionNames"), TEXT("ChargedAttackMontage"), TEXT("ChargeLoopSection"),
		TEXT("ChargeAttackSection"), TEXT("PelvisBoneName"), TEXT("DeathRemovalTime"), TEXT("MeleeTraceDistance"), TEXT("MeleeTraceRadius") })
	{
		CopyProp(this, Template, FName(Name));
	}
	LightHitReacts = Template->LightHitReacts;
	HeavyHitReact = Template->HeavyHitReact;
	MediumHitReacts = Template->MediumHitReacts;
	BackHitReact = Template->BackHitReact;
	// the template's BeginPlay needs a life-bar widget (it check()s for it); the boss hides the bar and shows its own HUD bar
	UWidgetComponent* Bar = FindComponentByClass<UWidgetComponent>();
	const UWidgetComponent* TBar = Template->FindComponentByClass<UWidgetComponent>();
	if (Bar && TBar)
	{
		Bar->SetWidgetClass(TBar->GetWidgetClass());
		Bar->SetDrawSize(TBar->GetDrawSize());
		Bar->SetWidgetSpace(TBar->GetWidgetSpace());
		Bar->SetRelativeLocation(TBar->GetRelativeLocation());
	}
	if (GetCharacterMovement() && Template->GetCharacterMovement())
	{
		GetCharacterMovement()->MaxAcceleration = Template->GetCharacterMovement()->MaxAcceleration;
		GetCharacterMovement()->BrakingDecelerationWalking = Template->GetCharacterMovement()->BrakingDecelerationWalking;
	}
	SetActorScale3D(FVector(Tuning.BodyScale));
}

FVector ANagaraBoss::AdjustedForBody(const FVector& Loc) const
{
	return Loc + FVector(0.f, 0.f, GetCapsuleComponent()->GetUnscaledCapsuleHalfHeight() * Tuning.BodyScale - 90.f);
}

void ANagaraBoss::BeginPlay()
{
	// one place for the boss numbers; before the base BeginPlay, which fills health and poise from them
	MaxHP = Tuning.EliteBaseHP * Tuning.HPMultiplier; // never ApplyEliteTuning or a spawner's scaling: that rescales HP and the blade
	MaxPosture = Tuning.MaxPosture;
	PostureDrainRate = Tuning.PostureDrainRate;
	PostureDrainDelay = Tuning.PostureDrainDelay;
	PostureBreakTime = Tuning.PostureBreakTime;
	FinisherHealthShare = Tuning.FinisherHealthShare;
	MaxPoise = 1000000.f; // the boss never flinches from poise: only a perfect block, a posture break or the transition stagger it
	GuardChance = 0.f;
	bPassive = true;
	Attacks.Reset();
	for (const FNagaraBossAttack& A : BossAttacks)
	{
		FNagaraEnemyAttackSpec S;
		S.TellTime = A.TellTime;
		S.bGuardBreak = A.bGuardBreak;
		S.TokenCost = A.TokenCost;
		Attacks.Add(S);
	}
	SetActorScale3D(FVector(Tuning.BodyScale));
	Super::BeginPlay();
	if (!bTetherCentreSet)
	{
		TetherCentre = GetActorLocation();
		bTetherCentreSet = true;
	}
	State = ENagaraBossState::Asleep;
	UE_LOG(LogNagaraBoss, Log, TEXT("NAGARA_BOSS spawned: HP %.0f posture %.0f tether %.0f cm at (%.0f, %.0f)"), MaxHP, MaxPosture, Tuning.TetherRadius, TetherCentre.X, TetherCentre.Y);
}

void ANagaraBoss::SetTetherCentre(const FVector& Centre)
{
	TetherCentre = Centre;
	bTetherCentreSet = true;
}

void ANagaraBoss::DebugSetHPShare(float Share)
{
	CurrentHP = MaxHP * FMath::Clamp(Share, 0.f, 1.f);
	if (LifeBarWidget)
	{
		LifeBarWidget->SetLifePercentage(CurrentHP / MaxHP);
	}
}

void ANagaraBoss::DebugResetState()
{
	AbortAttack();
	if (State != ENagaraBossState::Asleep && State != ENagaraBossState::Dead)
	{
		State = ENagaraBossState::Idle;
	}
	bMissedGrabRecovery = false;
}

void ANagaraBoss::Wake()
{
	if (State != ENagaraBossState::Asleep || !IsCombatAlive())
	{
		return;
	}
	State = ENagaraBossState::Waking;
	StateEnd = GetWorld()->GetTimeSeconds() + Tuning.WakeHold;
	UE_LOG(LogNagaraBoss, Log, TEXT("NAGARA_BOSS wake: %.1f s intro hold"), Tuning.WakeHold);
}

bool ANagaraBoss::ForceAttack(int32 Index)
{
	if (!IsCombatAlive() || !BossAttacks.IsValidIndex(Index))
	{
		return false;
	}
	if (State == ENagaraBossState::Asleep || State == ENagaraBossState::Waking)
	{
		State = ENagaraBossState::Idle;
	}
	AbortAttack();
	return TryStartAttack(Index, false);
}

bool ANagaraBoss::TryStartAttack(int32 Index, bool bUseToken)
{
	if (!BossAttacks.IsValidIndex(Index) || !GetWorld())
	{
		return false;
	}
	const FNagaraBossAttack& A = BossAttacks[Index];
	if (bUseToken)
	{
		UNagaraEnemyCoordinatorSubsystem* Coord = GetWorld()->GetSubsystem<UNagaraEnemyCoordinatorSubsystem>();
		if (Coord && !Coord->TryAcquireAttackToken(this, A.TokenCost, false))
		{
			return false;
		}
		bHoldingAttackToken = Coord != nullptr;
		HeldTokenCost = A.TokenCost;
	}
	const double Now = GetWorld()->GetTimeSeconds();
	StartTell(Index, A.bRedTell);
	CurAttack = Index;
	State = ENagaraBossState::Tell;
	StateStart = Now;
	TellEnd = Now + FMath::Max(GetTellTime(Index), 0.42f);
	LastTellStartTime = Now;
	LastFirstHitTime = -100.0;
	LastAttackIndex = Index;
	if (Index == NagaraBossRules::A4)
	{
		LastA4Time = Now;
	}
	History.Add(Index);
	if (History.Num() > 8)
	{
		History.RemoveAt(0);
	}
	UE_LOG(LogNagaraBoss, Log, TEXT("NAGARA_BOSS tell %s start t=%.2f fire in %.2f s"), *A.Name.ToString(), Now, TellEnd - Now);
	return true;
}

void ANagaraBoss::FireAttack()
{
	const FNagaraBossAttack& A = BossAttacks[CurAttack];
	CancelTellAndReleaseToken(); // tell light off, token freed (adds arrive in step 3)
	FireTime = GetWorld()->GetTimeSeconds();
	if (A.LungeDistance > 0.f)
	{
		LastFirstHitTime = FireTime; // the lunge is the first active frame
	}
	NextHitIdx = 0;
	bGrabCaught = false;
	PlayScriptedSwing(A.bRedTell); // looks only; DoAttackTrace is empty, so the elite swing never hits by itself
	if (A.LungeDistance > 0.f)
	{
		State = ENagaraBossState::Lunging;
		LungeTravelled = 0.f;
		LungeDir = GetActorForwardVector().GetSafeNormal2D();
	}
	else
	{
		State = ENagaraBossState::Active;
	}
}

bool ANagaraBoss::HeroInShape(const FNagaraBossHit& H, const FVector& HeroLoc) const
{
	const FVector Loc = GetActorLocation();
	if (FMath::Abs(HeroLoc.Z - Loc.Z) > 220.f)
	{
		return false;
	}
	const FVector Fwd = GetActorForwardVector().GetSafeNormal2D();
	const FVector Off(HeroLoc.X - Loc.X, HeroLoc.Y - Loc.Y, 0.f);
	const float Dist = Off.Size();
	const float R = Tuning.HeroRadius;
	const float CosHalf = FMath::Cos(FMath::DegreesToRadians(H.AngleDeg * 0.5f));
	const bool bAngle = H.AngleDeg >= 360.f || Dist < 1.f || FVector::DotProduct(Fwd, Off / FMath::Max(Dist, 0.01f)) >= CosHalf;
	switch (H.Shape)
	{
	case ENagaraBossShape::Arc:
		return bAngle && Dist - R <= H.SizeA;
	case ENagaraBossShape::Ring:
		return bAngle && Dist >= H.SizeA && Dist - R <= H.SizeB;
	case ENagaraBossShape::Circle:
	{
		const FVector C = Loc + Fwd * H.ForwardOffset;
		return FVector::Dist2D(HeroLoc, C) - R <= H.SizeA;
	}
	case ENagaraBossShape::Line:
	{
		const float Along = FVector::DotProduct(Fwd, Off);
		const float Side = FMath::Abs(FVector::DotProduct(FVector::CrossProduct(FVector::UpVector, Fwd), Off));
		return Along >= 0.f && Along <= H.SizeA && Side <= H.SizeB * 0.5f + R;
	}
	}
	return false;
}

ENagaraHitResult ANagaraBoss::DeliverHit(const FNagaraBossAttack& A, const FNagaraBossHit& H, APawn* Hero, bool bIsStab)
{
	const double Now = GetWorld()->GetTimeSeconds();
	if (!bIsStab && LastFirstHitTime < LastTellStartTime)
	{
		LastFirstHitTime = Now;
	}
	INagaraCombatTarget* CT = Cast<INagaraCombatTarget>(Hero);
	if (!CT || !CT->IsCombatAlive())
	{
		return ENagaraHitResult::Ignored;
	}
	if (!bIsStab && !HeroInShape(H, Hero->GetActorLocation()))
	{
		UE_LOG(LogNagaraBoss, Log, TEXT("NAGARA_BOSS %s hit missed (hero outside the shape, %.0f cm)"), *A.Name.ToString(), FVector::Dist2D(Hero->GetActorLocation(), GetActorLocation()));
		return ENagaraHitResult::Ignored;
	}
	FNagaraHit Hit;
	Hit.Damage = H.Damage;
	Hit.PoiseDamage = H.Damage;
	Hit.Knockback = H.Knockback;
	Hit.bGuardBreak = A.bGuardBreak;
	Hit.bUnblockable = A.bUnblockable || bIsStab;
	Hit.bPerfectBlockable = A.bPerfectBlockable;
	Hit.Instigator = this;
	Hit.Origin = GetActorLocation();
	Hit.ImpactPoint = Hero->GetActorLocation();
	const ENagaraHitResult R = CT->ReceiveCombatHit(Hit);
	UE_LOG(LogNagaraBoss, Log, TEXT("NAGARA_BOSS %s %s landed on the hero: %s (damage %.0f)"), *A.Name.ToString(), bIsStab ? TEXT("stab") : TEXT("hit"), *UEnum::GetValueAsString(R), H.Damage);
	return R;
}

void ANagaraBoss::AbortAttack()
{
	CancelTellAndReleaseToken();
	PinnedHero.Reset();
	bGrabCaught = false;
	if (State == ENagaraBossState::Tell || State == ENagaraBossState::Active || State == ENagaraBossState::Lunging
		|| State == ENagaraBossState::Pinning || State == ENagaraBossState::Recovery || State == ENagaraBossState::Tidy)
	{
		State = ENagaraBossState::Idle;
		NextAttackTime = GetWorld()->GetTimeSeconds() + FMath::FRandRange(Tuning.CadenceMin, Tuning.CadenceMax) * 0.5;
	}
	bMissedGrabRecovery = false;
}

void ANagaraBoss::EndAttack(float RecoveryTime, bool bMissedGrab)
{
	CancelTellAndReleaseToken();
	PinnedHero.Reset();
	State = ENagaraBossState::Recovery;
	StateEnd = GetWorld()->GetTimeSeconds() + RecoveryTime;
	bMissedGrabRecovery = bMissedGrab;
	++AttacksSinceTidy;
	UE_LOG(LogNagaraBoss, Log, TEXT("NAGARA_BOSS recovery %.1f s%s"), RecoveryTime, bMissedGrab ? TEXT(" (missed grab: back hits add posture)") : TEXT(""));
}

void ANagaraBoss::BeginTransition()
{
	if (State == ENagaraBossState::Dead || Phase >= 2)
	{
		return;
	}
	AbortAttack();
	Phase = 2;
	State = ENagaraBossState::Transition;
	TransitionEnd = GetWorld()->GetTimeSeconds() + Tuning.TransitionTime;
	SetPostureValue(0.f);
	ForceStagger(Tuning.TransitionTime, nullptr);
	// PLACEHOLDER: step 3 builds the real transition (rope snap beat, torches, adds). Phase 1 moves continue untethered after it
	UE_LOG(LogNagaraBoss, Log, TEXT("NAGARA_BOSS phase 2 placeholder: the rope snaps, %.1f s invulnerable, then untethered"), Tuning.TransitionTime);
}

float ANagaraBoss::ModifyIncomingDamage(float Amount)
{
	if (State == ENagaraBossState::Asleep || State == ENagaraBossState::Transition)
	{
		return 0.f;
	}
	if (Phase == 1 && Tuning.bPhaseClamp)
	{
		const float Allowed = NagaraBossRules::ClampPhaseDamage(CurrentHP, Amount, MaxHP, Tuning.Phase2At);
		if (Allowed < Amount || CurrentHP - Amount <= MaxHP * Tuning.Phase2At + 0.01f)
		{
			BeginTransition();
		}
		return Allowed;
	}
	return Amount;
}

void ANagaraBoss::ModifyIncomingHit(const FNagaraHit& Hit, float& InOutDamageScale, float& InOutPostureScale) const
{
	if (Hit.bFromAstra)
	{
		InOutDamageScale *= Tuning.AstraDamageScale; // posture from Astras stays at full value
	}
	if (State == ENagaraBossState::Recovery && bMissedGrabRecovery)
	{
		const FVector ToHit = (Hit.Origin - GetActorLocation()).GetSafeNormal2D();
		if (FVector::DotProduct(GetActorForwardVector().GetSafeNormal2D(), ToHit) < -0.35f)
		{
			InOutPostureScale *= Tuning.BackHitPostureScale;
		}
	}
}

void ANagaraBoss::HandleDeath()
{
	State = ENagaraBossState::Dead;
	PinnedHero.Reset();
	if (TetherRope)
	{
		TetherRope->SetHiddenInGame(true);
	}
	Super::HandleDeath(); // normal death for now (the kneel is step 3)
	UE_LOG(LogNagaraBoss, Log, TEXT("NAGARA_BOSS defeated"));
	OnBossDefeated.Broadcast();
}

void ANagaraBoss::FaceHero(APawn* Hero, float DeltaSeconds, float RateScale)
{
	if (!Hero)
	{
		return;
	}
	const FVector To = (Hero->GetActorLocation() - GetActorLocation()).GetSafeNormal2D();
	if (To.IsNearlyZero())
	{
		return;
	}
	const float Yaw = FMath::FixedTurn(GetActorRotation().Yaw, To.Rotation().Yaw, Tuning.TurnRate * RateScale * DeltaSeconds);
	SetActorRotation(FRotator(0.f, Yaw, 0.f));
}

void ANagaraBoss::SetWalk(bool bWalking, const FVector& Dir)
{
	UCharacterMovementComponent* Move = GetCharacterMovement();
	Move->MaxWalkSpeed = bWalking ? Tuning.WalkSpeed : 0.f;
	if (bWalking)
	{
		AddMovementInput(Dir.GetSafeNormal2D(), 1.f);
	}
}

void ANagaraBoss::ApplyTether()
{
	if (!IsTethered())
	{
		return;
	}
	const FVector Loc = GetActorLocation();
	const FVector Clamped = NagaraBossRules::ClampToCircle(Loc, TetherCentre, Tuning.TetherRadius);
	if (!Clamped.Equals(Loc, 0.1f))
	{
		SetActorLocation(Clamped, false, nullptr, ETeleportType::TeleportPhysics);
		const FVector Out = FVector(Clamped.X - TetherCentre.X, Clamped.Y - TetherCentre.Y, 0.f).GetSafeNormal();
		UCharacterMovementComponent* Move = GetCharacterMovement();
		const float Outward = FVector::DotProduct(Move->Velocity, Out);
		if (Outward > 0.f)
		{
			Move->Velocity -= Out * Outward;
		}
	}
}

void ANagaraBoss::UpdateRope()
{
	if (!TetherRope)
	{
		return;
	}
	const bool bShow = IsTethered() && State != ENagaraBossState::Dead;
	TetherRope->SetHiddenInGame(!bShow);
	if (!bShow)
	{
		return;
	}
	const FVector A = TetherCentre + FVector(0.f, 0.f, 60.f);
	const FVector B = GetActorLocation();
	const FVector D = B - A;
	const float Len = D.Size();
	if (Len < 1.f)
	{
		return;
	}
	TetherRope->SetWorldLocationAndRotation((A + B) * 0.5f, D.Rotation());
	TetherRope->SetWorldScale3D(FVector(Len / 100.f, 0.04f, 0.04f));
}

void ANagaraBoss::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);
	if (LifeBarComp)
	{
		LifeBarComp->SetHiddenInGame(true); // the HUD shows a top-of-screen boss bar instead
	}
	if (!IsCombatAlive() || !GetWorld())
	{
		UpdateRope();
		return;
	}
	const double Now = GetWorld()->GetTimeSeconds();
	APawn* Hero = UGameplayStatics::GetPlayerPawn(this, 0);
	const INagaraCombatTarget* HeroCT = Cast<INagaraCombatTarget>(Hero);
	const bool bHeroAlive = Hero && HeroCT && HeroCT->IsCombatAlive();

	if (State == ENagaraBossState::Asleep)
	{
		SetWalk(false, FVector::ZeroVector);
	}
	else if (State == ENagaraBossState::Transition)
	{
		SetWalk(false, FVector::ZeroVector);
		if (Now >= TransitionEnd)
		{
			State = ENagaraBossState::Idle;
			NextAttackTime = Now + 1.0;
			UE_LOG(LogNagaraBoss, Log, TEXT("NAGARA_BOSS phase 2 placeholder over: untethered"));
		}
	}
	else if (IsStaggered())
	{
		SetWalk(false, FVector::ZeroVector);
		if (State == ENagaraBossState::Tell || State == ENagaraBossState::Active || State == ENagaraBossState::Lunging || State == ENagaraBossState::Pinning)
		{
			UE_LOG(LogNagaraBoss, Log, TEXT("NAGARA_BOSS staggered: attack %d cut short"), CurAttack);
			AbortAttack();
		}
	}
	else
	{
		switch (State)
		{
		case ENagaraBossState::Waking:
			SetWalk(false, FVector::ZeroVector);
			FaceHero(Hero, DeltaSeconds, 0.5f);
			if (Now >= StateEnd)
			{
				State = ENagaraBossState::Idle;
				NextAttackTime = Now + 0.8;
			}
			break;

		case ENagaraBossState::Idle:
		{
			if (bHeroAlive)
			{
				FaceHero(Hero, DeltaSeconds);
			}
			const float Dist = bHeroAlive ? FVector::Dist2D(Hero->GetActorLocation(), GetActorLocation()) : 0.f;
			if (bAutoAttack && bHeroAlive && Now >= NextAttackTime)
			{
				const int32 Pick = NagaraBossRules::ChooseAttack(Dist / 100.f, Phase, History, float(Now - LastA4Time), FMath::FRand(),
					BossAttacks.IsValidIndex(NagaraBossRules::A4) ? BossAttacks[NagaraBossRules::A4].LungeDistance / 100.f : 5.f, Tuning.A4Cooldown);
				if (Pick != NagaraBossRules::NoAttack && TryStartAttack(Pick, true))
				{
					SetWalk(false, FVector::ZeroVector);
					break;
				}
			}
			if (bAutoAttack && bHeroAlive && Dist > Tuning.ApproachStop)
			{
				SetWalk(true, Hero->GetActorLocation() - GetActorLocation());
			}
			else
			{
				SetWalk(false, FVector::ZeroVector);
			}
			break;
		}

		case ENagaraBossState::Tell:
		{
			SetWalk(false, FVector::ZeroVector);
			const FNagaraBossAttack& A = BossAttacks[CurAttack];
			if (bHeroAlive && Now < TellEnd - A.StopTrackingBeforeFire)
			{
				FaceHero(Hero, DeltaSeconds);
			}
			if (Now >= TellEnd)
			{
				FireAttack();
			}
			break;
		}

		case ENagaraBossState::Active:
		{
			SetWalk(false, FVector::ZeroVector);
			const FNagaraBossAttack& A = BossAttacks[CurAttack];
			while (NextHitIdx < A.Hits.Num() && Now >= FireTime + A.Hits[NextHitIdx].TimeAfterTell)
			{
				DeliverHit(A, A.Hits[NextHitIdx], Hero, false);
				++NextHitIdx;
			}
			if (NextHitIdx >= A.Hits.Num())
			{
				EndAttack(A.RecoveryTime, false);
			}
			break;
		}

		case ENagaraBossState::Lunging:
		{
			SetWalk(false, FVector::ZeroVector);
			const FNagaraBossAttack& A = BossAttacks[CurAttack];
			const FVector Prev = GetActorLocation();
			const float Step = FMath::Min(A.LungeSpeed * DeltaSeconds, A.LungeDistance - LungeTravelled);
			AddActorWorldOffset(LungeDir * Step, true);
			ApplyTether();
			const FVector Cur = GetActorLocation();
			const float Moved = FVector::Dist2D(Prev, Cur);
			LungeTravelled += Moved;
			const bool bStopped = Moved < Step * 0.5f || LungeTravelled >= A.LungeDistance - 1.f;
			if (bHeroAlive && FMath::Abs(Hero->GetActorLocation().Z - Cur.Z) < 220.f
				&& PointSegmentDist2D(Hero->GetActorLocation(), Prev, Cur) <= A.LungeWidth * 0.5f + Tuning.HeroRadius)
			{
				// the catch is the first stab, resolved by the hero's own rules: a dodge (i-frames) lets the lunge pass, a block does not help
				const ENagaraHitResult R = A.PinStabs.Num() > 0 ? DeliverHit(A, A.PinStabs[0], Hero, true) : ENagaraHitResult::Ignored;
				if (R == ENagaraHitResult::Hit || R == ENagaraHitResult::GuardBroken)
				{
					bGrabCaught = true;
					State = ENagaraBossState::Pinning;
					CatchTime = Now;
					NextHitIdx = 1;
					PinnedHero = Hero;
					if (INagaraCombatTarget* CT = Cast<INagaraCombatTarget>(Hero)) { CT->ForceStagger(A.PinTime, this); }
					UE_LOG(LogNagaraBoss, Log, TEXT("NAGARA_BOSS grab caught the hero after %.0f cm: pinned %.1f s"), LungeTravelled, A.PinTime);
				}
				else if (bStopped)
				{
					EndAttack(A.MissRecoveryTime, true);
				}
			}
			else if (bStopped)
			{
				EndAttack(A.MissRecoveryTime, true);
			}
			break;
		}

		case ENagaraBossState::Pinning:
		{
			SetWalk(false, FVector::ZeroVector);
			const FNagaraBossAttack& A = BossAttacks[CurAttack];
			while (NextHitIdx < A.PinStabs.Num() && Now >= CatchTime + A.PinStabs[NextHitIdx].TimeAfterTell)
			{
				DeliverHit(A, A.PinStabs[NextHitIdx], Hero, true);
				++NextHitIdx;
				// a stab's own hit-stun is shorter than the pin: hold the hero for the rest of it
				const float Left = float(CatchTime + A.PinTime - Now);
				if (Left > 0.05f && bHeroAlive)
				{
					if (INagaraCombatTarget* CT = Cast<INagaraCombatTarget>(Hero)) { CT->ForceStagger(Left, this); }
				}
			}
			if (Now >= CatchTime + A.PinTime)
			{
				EndAttack(A.RecoveryTime, false);
			}
			break;
		}

		case ENagaraBossState::Recovery:
			SetWalk(false, FVector::ZeroVector);
			if (Now >= StateEnd)
			{
				bMissedGrabRecovery = false;
				if (Phase == 1 && Tuning.TidyEvery > 0 && AttacksSinceTidy >= Tuning.TidyEvery)
				{
					AttacksSinceTidy = 0;
					State = ENagaraBossState::Tidy;
					StateEnd = Now + Tuning.TidyTime;
					UE_LOG(LogNagaraBoss, Log, TEXT("NAGARA_BOSS tidy: %.1f s free punish"), Tuning.TidyTime);
				}
				else
				{
					State = ENagaraBossState::Idle;
					NextAttackTime = Now + FMath::FRandRange(Tuning.CadenceMin, Tuning.CadenceMax);
				}
			}
			break;

		case ENagaraBossState::Tidy:
			SetWalk(false, FVector::ZeroVector);
			if (Now >= StateEnd)
			{
				State = ENagaraBossState::Idle;
				NextAttackTime = Now + 0.5;
			}
			break;

		default:
			break;
		}
	}

	ApplyTether();
	UpdateRope();
}
