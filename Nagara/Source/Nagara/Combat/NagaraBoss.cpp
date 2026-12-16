// NAGARA - boss on a stand-in body (M2 steps 2 and 3). PLACEHOLDER name. See NagaraBoss.h.

#include "NagaraBoss.h"
#include "NagaraBossRules.h"
#include "NagaraAudioSubsystem.h"
#include "NagaraEnemyCoordinatorSubsystem.h"
#include "Components/CapsuleComponent.h"
#include "Components/PointLightComponent.h"
#include "Components/SkeletalMeshComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Components/WidgetComponent.h"
#include "CombatLifeBar.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "Kismet/GameplayStatics.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Materials/MaterialInterface.h"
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
	static ConstructorHelpers::FObjectFinder<UStaticMesh> CubeFinder(TEXT("/Engine/BasicShapes/Cube"));
	static ConstructorHelpers::FObjectFinder<UStaticMesh> CylFinder(TEXT("/Engine/BasicShapes/Cylinder"));
	if (CubeFinder.Succeeded())
	{
		TetherRope->SetStaticMesh(CubeFinder.Object);
	}
	// PLACEHOLDER floor markers (no decals yet): a flat cube for the charge line, flat cylinders for the spore ring and the fungus patches
	auto MakeMarker = [this](const TCHAR* Name, UStaticMesh* MarkerMesh) -> UStaticMeshComponent*
	{
		UStaticMeshComponent* C = CreateDefaultSubobject<UStaticMeshComponent>(Name);
		C->SetupAttachment(RootComponent);
		C->SetUsingAbsoluteLocation(true);
		C->SetUsingAbsoluteRotation(true);
		C->SetUsingAbsoluteScale(true);
		C->SetCollisionEnabled(ECollisionEnabled::NoCollision);
		C->SetGenerateOverlapEvents(false);
		C->SetCastShadow(false);
		C->SetHiddenInGame(true);
		if (MarkerMesh)
		{
			C->SetStaticMesh(MarkerMesh);
		}
		return C;
	};
	TellLine = MakeMarker(TEXT("TellLine"), CubeFinder.Succeeded() ? CubeFinder.Object : nullptr);
	TellRing = MakeMarker(TEXT("TellRing"), CylFinder.Succeeded() ? CylFinder.Object : nullptr);
	for (int32 i = 0; i < 3; ++i)
	{
		SporePatchMeshes.Add(MakeMarker(*FString::Printf(TEXT("SporePatch%d"), i), CylFinder.Succeeded() ? CylFinder.Object : nullptr));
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

		// A5 Scuttle Charge (phase 2): red line, 0.8 s tell, 9 m/s for up to 18 m, 20 damage and a knockdown; blocking does not save you
		FNagaraBossAttack A5;
		A5.Name = TEXT("ScuttleCharge"); A5.TellTime = 0.80f; A5.bRedTell = true; A5.bGuardBreak = true; A5.TokenCost = 2; A5.RecoveryTime = 1.0f;
		A5.StopTrackingBeforeFire = 0.80f; // the line is fixed at the start of the tell
		A5.ChargeDistance = 1800.f; A5.ChargeSpeed = 900.f; A5.ChargeWidth = 160.f;
		A5.ChargeHit = MakeHit(0.f, ENagaraBossShape::Line, 0.f, 0.f, 360.f, 0.f, 20.f, 500.f);
		BossAttacks.Add(A5);

		// A6 Spore Burst (phase 2): red ring of 5 m, 1.0 s tell, 18 damage inside, fungus patches left behind
		FNagaraBossAttack A6;
		A6.Name = TEXT("SporeBurst"); A6.TellTime = 1.0f; A6.bRedTell = true; A6.TokenCost = 2; A6.RecoveryTime = 0.7f;
		A6.Hits.Add(MakeHit(0.f, ENagaraBossShape::Circle, 500.f, 0.f, 360.f, 0.f, 18.f, 200.f));
		BossAttacks.Add(A6);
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
	AddClass = Template->GetClass(); // the looters are this same raider class with lighter numbers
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
	HallForward = GetActorForwardVector().GetSafeNormal2D(); // it spawns facing the entrance
	HomeTransform = GetActorTransform();
	bHomeSet = true;
	auto Tint = [](UStaticMeshComponent* C, const FLinearColor& Col)
	{
		if (C && C->GetStaticMesh())
		{
			if (UMaterialInstanceDynamic* M = C->CreateDynamicMaterialInstance(0))
			{
				M->SetVectorParameterValue(TEXT("Color"), Col);
			}
		}
	};
	Tint(TellLine, FLinearColor(1.f, 0.05f, 0.03f));
	Tint(TellRing, FLinearColor(1.f, 0.05f, 0.03f));
	for (UStaticMeshComponent* Patch : SporePatchMeshes) { Tint(Patch, FLinearColor(0.45f, 0.95f, 1.f)); } // teal pushed to blue-white, never emerald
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

void ANagaraBoss::DebugEnterPhase2()
{
	if (State == ENagaraBossState::Asleep || State == ENagaraBossState::Waking)
	{
		State = ENagaraBossState::Idle;
	}
	AbortAttack();
	Phase = 2;
	UE_LOG(LogNagaraBoss, Log, TEXT("NAGARA_BOSS debug: phase 2 entered without the transition"));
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
	if (Index == NagaraBossRules::A6)
	{
		LastA6Time = Now;
		HugSeconds = 0.f;
	}
	if (A.ChargeDistance > 0.f)
	{
		// the line is fixed now: from the boss to where the hero stands at the start of the tell, and it never tracks after
		const APawn* Hero = UGameplayStatics::GetPlayerPawn(this, 0);
		FVector Dir = Hero ? (Hero->GetActorLocation() - GetActorLocation()).GetSafeNormal2D() : FVector::ZeroVector;
		if (Dir.IsNearlyZero())
		{
			Dir = GetActorForwardVector().GetSafeNormal2D();
		}
		ChargeDir = Dir;
		SetActorRotation(FRotator(0.f, Dir.Rotation().Yaw, 0.f));
	}
	ShowTellMarkers(Index, true);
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
	CancelTellAndReleaseToken(); // tell light off, token freed
	ShowTellMarkers(CurAttack, false);
	FireTime = GetWorld()->GetTimeSeconds();
	if (A.LungeDistance > 0.f || A.ChargeDistance > 0.f)
	{
		LastFirstHitTime = FireTime; // the lunge and the charge are the first active frame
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
	else if (A.ChargeDistance > 0.f)
	{
		StartCharge();
	}
	else
	{
		State = ENagaraBossState::Active;
		if (CurAttack == NagaraBossRules::A6)
		{
			FireSporeBurst();
		}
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

ENagaraHitResult ANagaraBoss::DeliverHit(const FNagaraBossAttack& A, const FNagaraBossHit& H, APawn* Hero, bool bIsStab, bool bShapePreTested)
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
	if (!bIsStab && !bShapePreTested && !HeroInShape(H, Hero->GetActorLocation()))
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
	Hit.Launch = A.ChargeDistance > 0.f ? 250.f : 0.f; // the charge knocks the hero down
	Hit.Instigator = this;
	Hit.Origin = GetActorLocation();
	Hit.ImpactPoint = Hero->GetActorLocation();
	const ENagaraHitResult R = CT->ReceiveCombatHit(Hit);
	UE_LOG(LogNagaraBoss, Log, TEXT("NAGARA_BOSS %s %s landed on the hero: %s (damage %.0f)"), *A.Name.ToString(), bIsStab ? TEXT("stab") : TEXT("hit"), *UEnum::GetValueAsString(R), H.Damage);
	return R;
}

void ANagaraBoss::HitAdd(ANagaraEnemy* Add, const FNagaraBossHit& H, bool bGuardBreak)
{
	INagaraCombatTarget* CT = Cast<INagaraCombatTarget>(Add);
	if (!CT || !CT->IsCombatAlive())
	{
		return;
	}
	FNagaraHit Hit;
	Hit.Damage = H.Damage;
	Hit.PoiseDamage = H.Damage;
	Hit.Knockback = H.Knockback;
	Hit.bGuardBreak = bGuardBreak;
	Hit.Instigator = this;
	Hit.Origin = GetActorLocation();
	Hit.ImpactPoint = Add->GetActorLocation();
	const ENagaraHitResult R = CT->ReceiveCombatHit(Hit);
	UE_LOG(LogNagaraBoss, Log, TEXT("NAGARA_BOSS hit on a looter: %s (damage %.0f, looter HP now %.0f)"), *UEnum::GetValueAsString(R), H.Damage, Add->CurrentHP);
}

void ANagaraBoss::DeliverHitToAdds(const FNagaraBossAttack& A, const FNagaraBossHit& H)
{
	for (const TWeakObjectPtr<ANagaraEnemy>& W : Adds)
	{
		ANagaraEnemy* E = W.Get();
		if (E && E->IsCombatAlive() && HeroInShape(H, E->GetActorLocation()))
		{
			HitAdd(E, H, A.bGuardBreak);
		}
	}
}

int32 ANagaraBoss::GetLiveAddCount() const
{
	int32 N = 0;
	for (const TWeakObjectPtr<ANagaraEnemy>& W : Adds)
	{
		if (const ANagaraEnemy* E = W.Get())
		{
			N += E->IsCombatAlive() ? 1 : 0;
		}
	}
	return N;
}

TArray<ANagaraEnemy*> ANagaraBoss::GetLiveAdds() const
{
	TArray<ANagaraEnemy*> Out;
	for (const TWeakObjectPtr<ANagaraEnemy>& W : Adds)
	{
		if (ANagaraEnemy* E = W.Get(); E && E->IsCombatAlive())
		{
			Out.Add(E);
		}
	}
	return Out;
}

float ANagaraBoss::GetLungeDistance(const FNagaraBossAttack& A) const
{
	return (Phase >= 2 && A.LungeDistance > 0.f) ? FMath::Max(A.LungeDistance, Tuning.Phase2LungeDistance) : A.LungeDistance;
}

float ANagaraBoss::TimeScale() const
{
	return bDesperate ? 1.f / FMath::Max(Tuning.DesperationSpeed, 0.01f) : 1.f;
}

void ANagaraBoss::EnterDesperation()
{
	bDesperate = true;
	StringStep = 0;
	// the mask cracks: no new clip. Tells shorten by the speed-up (never under 0.42 s); hit timings and recoveries follow TimeScale()
	for (int32 i = 0; i < Attacks.Num() && i < BossAttacks.Num(); ++i)
	{
		Attacks[i].TellTime = NagaraBossRules::ScaledTell(BossAttacks[i].TellTime, Tuning.DesperationSpeed);
	}
	UE_LOG(LogNagaraBoss, Log, TEXT("NAGARA_BOSS desperation: the mask cracks at %.0f%% health, attacks x%.2f"), GetHPFill() * 100.f, Tuning.DesperationSpeed);
}

void ANagaraBoss::ShowTellMarkers(int32 Index, bool bOn)
{
	const FNagaraBossAttack* A = BossAttacks.IsValidIndex(Index) ? &BossAttacks[Index] : nullptr;
	const FVector Floor = GetActorLocation() - FVector(0.f, 0.f, GetCapsuleComponent()->GetScaledCapsuleHalfHeight() - 4.f);
	if (TellLine)
	{
		const bool bLine = bOn && A && A->ChargeDistance > 0.f;
		TellLine->SetHiddenInGame(!bLine);
		if (bLine)
		{
			// a charge stops at the first wall or pillar, so does the line
			float Len = A->ChargeDistance;
			FCollisionQueryParams Q(SCENE_QUERY_STAT(BossChargeLine), false, this);
			FHitResult H;
			const FVector From = GetActorLocation();
			if (GetWorld()->LineTraceSingleByChannel(H, From, From + ChargeDir * A->ChargeDistance, ECC_WorldStatic, Q))
			{
				Len = H.Distance;
			}
			TellLine->SetWorldLocationAndRotation(Floor + ChargeDir * (Len * 0.5f), ChargeDir.Rotation());
			TellLine->SetWorldScale3D(FVector(Len / 100.f, A->ChargeWidth / 100.f, 0.02f));
		}
	}
	if (TellRing)
	{
		const bool bRing = bOn && A && Index == NagaraBossRules::A6 && A->Hits.Num() > 0;
		TellRing->SetHiddenInGame(!bRing);
		if (bRing)
		{
			const float R = A->Hits[0].SizeA;
			TellRing->SetWorldLocationAndRotation(Floor, FRotator::ZeroRotator);
			TellRing->SetWorldScale3D(FVector(R * 2.f / 100.f, R * 2.f / 100.f, 0.02f));
		}
	}
}

void ANagaraBoss::StartCharge()
{
	State = ENagaraBossState::Charging;
	ChargeTravelled = 0.f;
	bChargeHitHero = false;
	bLastChargeStunned = false;
	ChargeHitAdds.Reset();
	NagaraAudio::Play(this, ENagaraSound::BossCharge, GetActorLocation());
	UE_LOG(LogNagaraBoss, Log, TEXT("NAGARA_BOSS scuttle charge starts toward (%.2f, %.2f)"), ChargeDir.X, ChargeDir.Y);
}

void ANagaraBoss::EndCharge(bool bStun)
{
	const double Now = GetWorld()->GetTimeSeconds();
	LastChargeTravelled = ChargeTravelled;
	bLastChargeStunned = bStun;
	if (bStun)
	{
		State = ENagaraBossState::Stunned;
		NagaraAudio::Play(this, ENagaraSound::BossStun, GetActorLocation());
		StateEnd = Now + Tuning.PillarStunTime;
		SetPostureValue(NagaraBossRules::StunPosture(GetPosture(), Tuning.PillarStunPosture, MaxPosture));
		ForceStagger(Tuning.PillarStunTime, nullptr);
		UE_LOG(LogNagaraBoss, Log, TEXT("NAGARA_BOSS scuttle hit a wall or pillar after %.0f cm: stunned %.1f s, posture %.0f"), ChargeTravelled, Tuning.PillarStunTime, GetPosture());
	}
	else
	{
		UE_LOG(LogNagaraBoss, Log, TEXT("NAGARA_BOSS scuttle ended after %.0f cm (hero %s)"), ChargeTravelled, bChargeHitHero ? TEXT("hit") : TEXT("not hit"));
		EndAttack(BossAttacks[CurAttack].RecoveryTime * TimeScale(), false);
	}
}

void ANagaraBoss::TickCharging(double Now, float DeltaSeconds, APawn* Hero, bool bHeroAlive)
{
	const FNagaraBossAttack& A = BossAttacks[CurAttack];
	const FVector Prev = GetActorLocation();
	const float Step = FMath::Min(A.ChargeSpeed * DeltaSeconds, A.ChargeDistance - ChargeTravelled);
	FHitResult Sweep;
	AddActorWorldOffset(ChargeDir * Step, true, &Sweep);
	const FVector Cur = GetActorLocation();
	const float Moved = FVector::Dist2D(Prev, Cur);
	ChargeTravelled += Moved;
	const float Reach = A.ChargeWidth * 0.5f + Tuning.HeroRadius;
	bool bEnd = false;
	if (bHeroAlive && !bChargeHitHero && FMath::Abs(Hero->GetActorLocation().Z - Cur.Z) < 220.f
		&& PointSegmentDist2D(Hero->GetActorLocation(), Prev, Cur) <= Reach)
	{
		const ENagaraHitResult R = DeliverHit(A, A.ChargeHit, Hero, false, true);
		if (R == ENagaraHitResult::Hit || R == ENagaraHitResult::GuardBroken || R == ENagaraHitResult::Blocked || R == ENagaraHitResult::PerfectBlocked)
		{
			bChargeHitHero = true;
			bEnd = true; // it ran into the hero: it turns and stands
		}
	}
	for (const TWeakObjectPtr<ANagaraEnemy>& W : Adds)
	{
		ANagaraEnemy* E = W.Get();
		if (E && E->IsCombatAlive() && !ChargeHitAdds.Contains(W) && PointSegmentDist2D(E->GetActorLocation(), Prev, Cur) <= Reach)
		{
			ChargeHitAdds.Add(W);
			HitAdd(E, A.ChargeHit, true);
		}
	}
	const bool bBlocked = Sweep.bBlockingHit;
	const bool bPawn = bBlocked && Cast<APawn>(Sweep.GetActor()) != nullptr;
	// a wall or pillar is a blocking hit on something that is not a pawn and is not the floor
	const bool bStatic = bBlocked && !bPawn && FMath::Abs(Sweep.ImpactNormal.Z) < 0.5f;
	const bool bAtEnd = ChargeTravelled >= A.ChargeDistance - 1.f;
	const bool bStalled = Step > 1.f && Moved < Step * 0.5f;
	if (NagaraBossRules::ScuttleEndsInStun(bStatic, bPawn))
	{
		EndCharge(true);
	}
	else if (bEnd || bPawn || bAtEnd || bStalled)
	{
		EndCharge(false);
	}
}

void ANagaraBoss::FireSporeBurst()
{
	NagaraAudio::Play(this, ENagaraSound::BossSpore, GetActorLocation());
	ClearSporePatches();
	const double Now = GetWorld()->GetTimeSeconds();
	const FVector Feet = GetActorLocation() - FVector(0.f, 0.f, GetCapsuleComponent()->GetScaledCapsuleHalfHeight());
	const int32 N = FMath::Min(Tuning.SporePatchCount, SporePatchMeshes.Num());
	for (int32 i = 0; i < N; ++i)
	{
		const float Ang = FMath::DegreesToRadians(FMath::FRandRange(0.f, 360.f));
		const float Dist = FMath::FRandRange(Tuning.SporePatchMinDist, FMath::Max(Tuning.SporePatchMinDist, Tuning.SporePatchMaxDist));
		FSporePatch P;
		P.Centre = Feet + FVector(FMath::Cos(Ang), FMath::Sin(Ang), 0.f) * Dist;
		P.ExpireAt = Now + Tuning.SporePatchDuration;
		P.NextTick = Now + 0.5; // damage ticks once a second after a short grace
		SporePatches.Add(P);
	}
	UE_LOG(LogNagaraBoss, Log, TEXT("NAGARA_BOSS spore burst: %d fungus patches for %.0f s"), SporePatches.Num(), Tuning.SporePatchDuration);
}

void ANagaraBoss::ClearSporePatches()
{
	SporePatches.Reset();
	for (UStaticMeshComponent* M : SporePatchMeshes)
	{
		if (M) { M->SetHiddenInGame(true); }
	}
}

void ANagaraBoss::TickSporePatches(double Now, APawn* Hero, bool bHeroAlive)
{
	if (SporePatches.Num() == 0)
	{
		return;
	}
	INagaraCombatTarget* CT = bHeroAlive ? Cast<INagaraCombatTarget>(Hero) : nullptr;
	for (int32 i = SporePatches.Num() - 1; i >= 0; --i)
	{
		FSporePatch& P = SporePatches[i];
		if (Now >= P.ExpireAt)
		{
			SporePatches.RemoveAt(i);
			continue;
		}
		if (CT && Now >= P.NextTick)
		{
			P.NextTick += 1.0;
			if (FVector::Dist2D(Hero->GetActorLocation(), P.Centre) <= Tuning.SporePatchRadius && FMath::Abs(Hero->GetActorLocation().Z - P.Centre.Z) < 220.f)
			{
				FNagaraHit Hit; // one tick a second (the hero's post-hit i-frames are 0.35 s)
				Hit.Damage = Tuning.SporePatchDps;
				Hit.bUnblockable = true;
				Hit.Instigator = this;
				Hit.Origin = P.Centre;
				Hit.ImpactPoint = Hero->GetActorLocation();
				const ENagaraHitResult R = CT->ReceiveCombatHit(Hit);
				if (R == ENagaraHitResult::Hit)
				{
					SporeDamageDealt += Tuning.SporePatchDps;
				}
				UE_LOG(LogNagaraBoss, Log, TEXT("NAGARA_BOSS spore patch tick: %s (%.0f damage)"), *UEnum::GetValueAsString(R), Tuning.SporePatchDps);
			}
		}
	}
	for (int32 i = 0; i < SporePatchMeshes.Num(); ++i)
	{
		UStaticMeshComponent* M = SporePatchMeshes[i];
		if (!M) { continue; }
		const bool bLive = SporePatches.IsValidIndex(i);
		M->SetHiddenInGame(!bLive);
		if (bLive)
		{
			const float D = Tuning.SporePatchRadius * 2.f / 100.f;
			M->SetWorldLocationAndRotation(SporePatches[i].Centre + FVector(0.f, 0.f, 3.f), FRotator::ZeroRotator);
			M->SetWorldScale3D(FVector(D, D, 0.03f));
		}
	}
}

void ANagaraBoss::SpawnAddWave(int32 Wave, bool bHeld)
{
	AddWavesSpawned = FMath::Max(AddWavesSpawned, Wave + 1);
	UWorld* World = GetWorld();
	if (!World || !AddClass)
	{
		UE_LOG(LogNagaraBoss, Warning, TEXT("NAGARA_BOSS add wave %d skipped: no raider class to copy (SetBodyFrom was not called)"), Wave);
		return;
	}
	const int32 Want = NagaraBossRules::AddsInWave(Wave);
	const int32 Before = GetLiveAddCount();
	const int32 N = NagaraBossRules::AddsToSpawn(Want, Before, Tuning.AddCap);
	// entry points: the map's (the hall's side porches) or two beside the hall's middle, off the seat along the hall axis
	TArray<FVector> Points = AddPoints;
	if (Points.Num() == 0)
	{
		const FVector Side(-HallForward.Y, HallForward.X, 0.f);
		const FVector Mid = TetherCentre + HallForward * 1255.f + FVector(0.f, 0.f, 20.f);
		Points.Add(Mid + Side * 1300.f);
		Points.Add(Mid - Side * 1300.f);
	}
	const APawn* Hero = UGameplayStatics::GetPlayerPawn(this, 0);
	if (Wave >= 1 && Hero && Points.Num() > 1)
	{
		// the single late looter comes in at the point farthest from the hero
		const FVector HeroLoc = Hero->GetActorLocation();
		Points.Sort([HeroLoc](const FVector& A, const FVector& B) { return FVector::DistSquared2D(A, HeroLoc) > FVector::DistSquared2D(B, HeroLoc); });
	}
	int32 Spawned = 0;
	for (int32 i = 0; i < N; ++i)
	{
		const FVector Loc = Points[i % Points.Num()];
		const FVector ToBoss = (GetActorLocation() - Loc).GetSafeNormal2D();
		const FTransform Xf(FRotator(0.f, ToBoss.Rotation().Yaw, 0.f), Loc);
		ANagaraEnemy* E = World->SpawnActorDeferred<ANagaraEnemy>(AddClass, Xf, nullptr, nullptr, ESpawnActorCollisionHandlingMethod::AlwaysSpawn);
		if (!E)
		{
			continue;
		}
		E->bPassive = bHeld; // they walk in during the transition, but only start fighting when it is over
		E->ConfigureStats(Tuning.AddMaxHP, Tuning.AddSwingDamage, Tuning.AddChargedSwingDamage);
		E->EnemyDisplayName = NSLOCTEXT("NagaraBoss", "LooterName", "Looter"); // PLACEHOLDER
		E->FinishSpawning(Xf);
		Adds.Add(E);
		++Spawned;
	}
	UE_LOG(LogNagaraBoss, Log, TEXT("NAGARA_BOSS add wave %d: %d looters (wanted %d, alive before %d, cap %d)%s"), Wave, Spawned, Want, Before, Tuning.AddCap, bHeld ? TEXT(", held until the transition ends") : TEXT(""));
}

void ANagaraBoss::ActivateAdds()
{
	for (const TWeakObjectPtr<ANagaraEnemy>& W : Adds)
	{
		if (ANagaraEnemy* E = W.Get(); E && E->IsCombatAlive() && E->bPassive)
		{
			E->SetPassive(false);
		}
	}
}

void ANagaraBoss::DismissAdds(bool bDestroyNow)
{
	for (const TWeakObjectPtr<ANagaraEnemy>& W : Adds)
	{
		if (ANagaraEnemy* E = W.Get())
		{
			if (bDestroyNow)
			{
				E->Destroy();
			}
			else if (E->IsCombatAlive())
			{
				E->SetPassive(true); // PLACEHOLDER: they should flee out the side porches (needs a clip and a path)
				E->SetLifeSpan(Tuning.AddsLingerAfterDeath);
			}
		}
	}
	Adds.Reset();
}

void ANagaraBoss::StartTorchGutter()
{
	RestoreTorches();
	UWorld* World = GetWorld();
	if (!World)
	{
		return;
	}
	for (TObjectIterator<UPointLightComponent> It; It; ++It)
	{
		UPointLightComponent* L = *It;
		if (!IsValid(L) || L->GetWorld() != World || L->HasAnyFlags(RF_ClassDefaultObject) || !L->IsRegistered())
		{
			continue;
		}
		const AActor* LightOwner = L->GetOwner();
		if (!LightOwner || LightOwner->IsA<APawn>() || FVector::Dist(L->GetComponentLocation(), TetherCentre) > 3500.f)
		{
			continue; // pawns carry their own lights (tells, the hero's)
		}
		FDimmedLight D;
		D.Light = L;
		D.Original = L->Intensity;
		DimmedLights.Add(D);
		L->SetIntensity(D.Original * Tuning.TorchGutterScale);
	}
	TorchRestoreAt = World->GetTimeSeconds() + Tuning.TorchGutterTime;
	UE_LOG(LogNagaraBoss, Log, TEXT("NAGARA_BOSS torches gutter: %d lights to %.0f%% for %.1f s"), DimmedLights.Num(), Tuning.TorchGutterScale * 100.f, Tuning.TorchGutterTime);
}

void ANagaraBoss::TickTorchGutter(double Now)
{
	if (DimmedLights.Num() > 0 && Now >= TorchRestoreAt)
	{
		RestoreTorches();
	}
}

void ANagaraBoss::RestoreTorches()
{
	for (const FDimmedLight& D : DimmedLights)
	{
		if (UPointLightComponent* L = D.Light.Get())
		{
			L->SetIntensity(D.Original);
		}
	}
	DimmedLights.Reset();
}

void ANagaraBoss::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	RestoreTorches();
	DismissAdds(true); // a replaced or removed boss takes its looters with it
	Super::EndPlay(EndPlayReason);
}

void ANagaraBoss::ResetForSecondWind(const FTransform& Home)
{
	if (!IsCombatAlive())
	{
		return;
	}
	AbortAttack();
	RestoreTorches();
	DismissAdds(true);
	ClearSporePatches();
	if (State == ENagaraBossState::Kneeling && GetMesh())
	{
		GetMesh()->AddRelativeLocation(FVector(0.f, 0.f, 45.f));
	}
	ResetEncounterEnemy(bHomeSet ? HomeTransform : Home, true); // full health, posture and poise, back on the seat, passive
	Phase = 1;
	State = ENagaraBossState::Asleep;
	bDesperate = false;
	StringStep = 0;
	HugSeconds = 0.f;
	AddWavesSpawned = 0;
	bRopeSnapped = false;
	LastA4Time = -100.0;
	LastA6Time = -100.0;
	History.Reset();
	AttacksSinceTidy = 0;
	for (int32 i = 0; i < Attacks.Num() && i < BossAttacks.Num(); ++i)
	{
		Attacks[i].TellTime = BossAttacks[i].TellTime;
	}
	UE_LOG(LogNagaraBoss, Log, TEXT("NAGARA_BOSS second wind: reset to full health, phase 1, asleep on the seat"));
}

void ANagaraBoss::AbortAttack()
{
	CancelTellAndReleaseToken();
	ShowTellMarkers(-1, false);
	StringStep = 0;
	PinnedHero.Reset();
	bGrabCaught = false;
	if (State == ENagaraBossState::Tell || State == ENagaraBossState::Active || State == ENagaraBossState::Lunging || State == ENagaraBossState::Charging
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
	// the rope snaps (a stub stays at the seat), the torches gutter, the looters come in held; it is untethered and the clamp is gone after it
	bRopeSnapped = true;
	NagaraAudio::Play(this, ENagaraSound::BossRopeSnap, GetActorLocation());
	RopeSnapPoint = GetActorLocation();
	StringStep = 0;
	StartTorchGutter();
	UE_LOG(LogNagaraBoss, Log, TEXT("NAGARA_BOSS transition: the rope snaps, %.1f s invulnerable, then untethered; looters enter"), Tuning.TransitionTime);
}

float ANagaraBoss::ModifyIncomingDamage(float Amount)
{
	if (State == ENagaraBossState::Asleep || State == ENagaraBossState::Transition)
	{
		return 0.f;
	}
	if (State == ENagaraBossState::Kneeling)
	{
		return FMath::Max(Amount, CurrentHP); // the hero's last blow, whatever its size
	}
	if (Phase == 1 && Tuning.bPhaseClamp)
	{
		const float Allowed = NagaraBossRules::ClampPhaseDamage(CurrentHP, Amount, MaxHP, Tuning.Phase2At);
		if (Allowed < Amount || CurrentHP - Amount <= MaxHP * Tuning.Phase2At + 0.01f)
		{
			BeginTransition();
		}
		Amount = Allowed;
	}
	if (Amount >= CurrentHP && State != ENagaraBossState::Dead && State != ENagaraBossState::Transition)
	{
		BeginKneel(); // D1: it does not fall to this blow; it kneels at 1 health
		return FMath::Max(0.f, CurrentHP - 1.f);
	}
	return Amount;
}

void ANagaraBoss::BeginKneel()
{
	AbortAttack();
	State = ENagaraBossState::Kneeling;
	KneelEnd = GetWorld()->GetTimeSeconds() + Tuning.KneelTimeout;
	SetWalk(false, FVector::ZeroVector);
	ShowTellMarkers(-1, false);
	ClearSporePatches();
	DismissAdds(false);
	ForceStagger(Tuning.KneelTimeout, nullptr); // no kneel clip exists: the heavy stagger clip, then held still
	if (USkeletalMeshComponent* M = GetMesh())
	{
		M->AddRelativeLocation(FVector(0.f, 0.f, -45.f)); // sink the body so it reads as down on its knees
	}
	UE_LOG(LogNagaraBoss, Log, TEXT("NAGARA_BOSS kneels at %.0f health: any blow from the hero ends it, or it falls after %.0f s"), CurrentHP, Tuning.KneelTimeout);
}

void ANagaraBoss::DropMask()
{
	UStaticMesh* Disc = LoadObject<UStaticMesh>(nullptr, TEXT("/Engine/BasicShapes/Cylinder.Cylinder"));
	USkeletalMeshComponent* Body = GetMesh();
	if (!Disc || !Body)
	{
		return;
	}
	const FVector At = Body->DoesSocketExist(TEXT("head")) ? Body->GetSocketLocation(TEXT("head")) : GetActorLocation() + FVector(0.f, 0.f, 90.f);
	UStaticMeshComponent* Mask = NewObject<UStaticMeshComponent>(this, TEXT("FallenMask"));
	Mask->SetStaticMesh(Disc);
	if (UMaterialInterface* Gold = LoadObject<UMaterialInterface>(nullptr, TEXT("/Game/Physics/Materials/MI_Nagara_Gold"), nullptr, LOAD_NoWarn))
	{
		Mask->SetMaterial(0, Gold);
	}
	Mask->SetWorldScale3D(FVector(0.4f, 0.4f, 0.06f));
	Mask->SetWorldLocationAndRotation(At, GetActorRotation() + FRotator(90.f, 0.f, 0.f));
	Mask->SetCastShadow(false);
	Mask->RegisterComponent();
	Mask->SetCollisionProfileName(TEXT("PhysicsActor"));
	Mask->SetSimulatePhysics(true);
	Mask->AddImpulse(GetActorForwardVector() * 120.f, NAME_None, true);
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
	ShowTellMarkers(-1, false);
	ClearSporePatches();
	RestoreTorches();
	DismissAdds(false); // the looters stand down (no flee clip yet) and go
	Super::HandleDeath(); // then the usual ragdoll
	DropMask();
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
	const bool bStub = bRopeSnapped && Phase >= 2 && State != ENagaraBossState::Dead;
	const bool bShow = (IsTethered() && State != ENagaraBossState::Dead) || bStub;
	TetherRope->SetHiddenInGame(!bShow);
	if (!bShow)
	{
		return;
	}
	const FVector A = TetherCentre + FVector(0.f, 0.f, bStub ? 8.f : 60.f);
	FVector B = GetActorLocation();
	if (bStub)
	{
		// the frayed end left on the floor at the seat, pointing where the rope broke
		const FVector Dir = FVector(RopeSnapPoint.X - A.X, RopeSnapPoint.Y - A.Y, 0.f).GetSafeNormal();
		B = A + Dir * Tuning.RopeStubLength;
	}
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

	// A large phase-two hit can cross an add threshold and the kneel threshold together.
	if (Phase >= 2 && State != ENagaraBossState::Kneeling)
	{
		if (!bDesperate && NagaraBossRules::IsDesperate(Phase, CurrentHP, MaxHP, Tuning.DesperationAt))
		{
			EnterDesperation();
		}
		const int32 Wave = NagaraBossRules::NextAddWave(GetHPFill(), AddWavesSpawned, Tuning.Phase2At, Tuning.AddWave1At);
		if (Wave >= 0 && State != ENagaraBossState::Asleep)
		{
			SpawnAddWave(Wave, State == ENagaraBossState::Transition); // outside the hit that crossed the threshold
		}
		HugSeconds = (bHeroAlive && State != ENagaraBossState::Asleep && FVector::Dist2D(Hero->GetActorLocation(), GetActorLocation()) <= Tuning.SporeHugDistance)
			? HugSeconds + DeltaSeconds : 0.f;
		TickSporePatches(Now, Hero, bHeroAlive);
		TickTorchGutter(Now);
	}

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
			ActivateAdds();
			UE_LOG(LogNagaraBoss, Log, TEXT("NAGARA_BOSS transition over: untethered, the looters join in"));
		}
	}
	else if (State == ENagaraBossState::Kneeling)
	{
		SetWalk(false, FVector::ZeroVector);
		if (Now >= KneelEnd)
		{
			ApplyHP(CurrentHP); // the hero walked away: it falls on its own, so the fight ends
		}
	}
	else if (State == ENagaraBossState::Stunned)
	{
		SetWalk(false, FVector::ZeroVector);
		if (Now >= StateEnd)
		{
			State = ENagaraBossState::Idle;
			NextAttackTime = Now + 0.6;
		}
	}
	else if (IsStaggered())
	{
		SetWalk(false, FVector::ZeroVector);
		if (State == ENagaraBossState::Tell || State == ENagaraBossState::Active || State == ENagaraBossState::Lunging || State == ENagaraBossState::Charging || State == ENagaraBossState::Pinning)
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
				// desperation: a started string (rake, rake, mace drop) carries on while the hero is close; otherwise the usual choice
				const bool bStringOn = bDesperate && StringStep > 0 && Dist <= 450.f;
				int32 Pick;
				if (bStringOn)
				{
					Pick = NagaraBossRules::DesperationStringAttack(StringStep);
				}
				else
				{
					StringStep = 0;
					Pick = NagaraBossRules::ChooseAttack(Dist / 100.f, Phase, History, float(Now - LastA4Time), FMath::FRand(),
						BossAttacks.IsValidIndex(NagaraBossRules::A4) ? GetLungeDistance(BossAttacks[NagaraBossRules::A4]) / 100.f : 5.f, Tuning.A4Cooldown,
						HugSeconds >= Tuning.SporeHugSeconds ? HugSeconds : 0.f, float(Now - LastA6Time), Tuning.ScuttleMinDistance / 100.f, Tuning.SporeHugSeconds, Tuning.SporeCooldown);
				}
				if (Pick != NagaraBossRules::NoAttack && TryStartAttack(Pick, true))
				{
					if (bDesperate)
					{
						if (bStringOn)
						{
							++StringStep;
							if (NagaraBossRules::DesperationStringAttack(StringStep) == NagaraBossRules::NoAttack) { StringStep = 0; }
						}
						else if (Pick == NagaraBossRules::A1)
						{
							StringStep = 1;
						}
					}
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
			while (NextHitIdx < A.Hits.Num() && Now >= FireTime + A.Hits[NextHitIdx].TimeAfterTell * TimeScale())
			{
				DeliverHit(A, A.Hits[NextHitIdx], Hero, false);
				DeliverHitToAdds(A, A.Hits[NextHitIdx]); // the sweeps do not care who stands in them
				++NextHitIdx;
			}
			if (NextHitIdx >= A.Hits.Num())
			{
				EndAttack(A.RecoveryTime * TimeScale(), false);
			}
			break;
		}

		case ENagaraBossState::Lunging:
		{
			SetWalk(false, FVector::ZeroVector);
			const FNagaraBossAttack& A = BossAttacks[CurAttack];
			const FVector Prev = GetActorLocation();
			const float LungeMax = GetLungeDistance(A);
			const float Step = FMath::Min(A.LungeSpeed * DeltaSeconds, LungeMax - LungeTravelled);
			AddActorWorldOffset(LungeDir * Step, true);
			ApplyTether();
			const FVector Cur = GetActorLocation();
			const float Moved = FVector::Dist2D(Prev, Cur);
			LungeTravelled += Moved;
			const bool bStopped = Moved < Step * 0.5f || LungeTravelled >= LungeMax - 1.f;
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
					EndAttack(A.MissRecoveryTime * TimeScale(), true);
				}
			}
			else if (bStopped)
			{
				EndAttack(A.MissRecoveryTime * TimeScale(), true);
			}
			break;
		}

		case ENagaraBossState::Charging:
			SetWalk(false, FVector::ZeroVector);
			TickCharging(Now, DeltaSeconds, Hero, bHeroAlive);
			break;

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
				EndAttack(A.RecoveryTime * TimeScale(), false);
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
					float Lo = Tuning.CadenceMin, Hi = Tuning.CadenceMax;
					if (Phase >= 2)
					{
						NagaraBossRules::CadenceRange(Phase, bDesperate, Lo, Hi);
					}
					NextAttackTime = Now + (StringStep > 0 ? double(Tuning.StringGap) : double(FMath::FRandRange(Lo, Hi)));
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
