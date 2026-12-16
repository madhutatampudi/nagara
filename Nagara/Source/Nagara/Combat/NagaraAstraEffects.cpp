// NAGARA - the four Astra effect actors.

#include "NagaraAstraEffects.h"
#include "NagaraAudioSubsystem.h"
#include "NagaraCombatComponent.h"
#include "NagaraCombatTarget.h"
#include "NagaraPhysicsInterfaces.h"
#include "CombatDamageable.h"
#include "Components/InstancedStaticMeshComponent.h"
#include "Components/PointLightComponent.h"
#include "Components/PrimitiveComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/OverlapResult.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"
#include "GameFramework/Character.h"
#include "GameFramework/ProjectileMovementComponent.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "UObject/ConstructorHelpers.h"

namespace
{
	FVector YawDir(float YawDeg)
	{
		const float R = FMath::DegreesToRadians(YawDeg);
		return FVector(FMath::Cos(R), FMath::Sin(R), 0.f);
	}

	FVector RightOf(const FVector& Fwd)
	{
		return FVector(-Fwd.Y, Fwd.X, 0.f);
	}

	UInstancedStaticMeshComponent* MakeExtraISM(AActor* Owner, USceneComponent* Parent, const TCHAR* Name, UStaticMesh* Mesh)
	{
		UInstancedStaticMeshComponent* ISM = Owner->CreateDefaultSubobject<UInstancedStaticMeshComponent>(Name);
		ISM->SetupAttachment(Parent);
		ISM->SetStaticMesh(Mesh);
		ISM->SetCollisionEnabled(ECollisionEnabled::NoCollision);
		ISM->SetGenerateOverlapEvents(false);
		ISM->SetCastShadow(false);
		ISM->SetReceivesDecals(false);
		ISM->SetCanEverAffectNavigation(false);
		ISM->SetMobility(EComponentMobility::Movable);
		return ISM;
	}

	/** Zero-scale instances in world space, ready to be moved every frame */
	void InitExtraISM(UInstancedStaticMeshComponent* ISM, int32 Num, const FVector& At, TArray<FTransform>& OutXf)
	{
		OutXf.Init(FTransform(FQuat::Identity, At, FVector::ZeroVector), Num);
		ISM->ClearInstances();
		ISM->SetNumCustomDataFloats(1);
		for (int32 i = 0; i < Num; ++i)
		{
			ISM->AddInstance(OutXf[i], true);
			ISM->SetCustomDataValue(i, 0, 1.f, false);
		}
	}

	FVector OutwardFrom(const FVector& Center, const FVector& Point, const FVector& Fallback)
	{
		const FVector D = (Point - Center).GetSafeNormal2D();
		return D.IsNearlyZero() ? Fallback : D;
	}
}

// =====================================================================================================================
// 1. Vajra Breaker
// =====================================================================================================================

ANagaraAstra_VajraBreaker::ANagaraAstra_VajraBreaker()
{
	EnergyCapacity = 70;
	GoldCapacity = 60;
	StoneCapacity = 70;
	RingCapacity = 4;
	CrystalCapacity = 60;
	SmokeCapacity = 48;
	LightRadius = 1800.f;
	// palette (C54 polish): pure emerald-jade so additive overlap never washes out white around hero feet
	EnergyColor = FLinearColor(0.03f, 0.78f, 0.32f);
	GoldColor = FLinearColor(0.04f, 0.58f, 0.44f);
	Glow = 2.f;
	Shape->SetStaticMesh(FXMesh(TEXT("SM_FX_Front")));
}

void ANagaraAstra_VajraBreaker::BeginAstra()
{
	Range = Spec.Range * SizeScale;
	WaveTime = Range / FMath::Max(Spec.Speed, 1.f) * 1.35f; // eased front: fast out of the slam, settling at the end
	Front = 0.f;
	LastEmit = 140.f; // begin spike eruptions ahead of hero silhouette so legs stay sharp
	const FVector Feet = Origin;

	// targets are taken once at the slam; the front reaches each in turn
	TArray<FNagaraAstraCandidate> All;
	GatherCandidates(Feet, Range + 100.f, All);
	Candidates.Reset();
	for (const FNagaraAstraCandidate& C : All)
	{
		if (NagaraAstra::IsInsideCone(Feet, Aim, C.Location, Range + 60.f, Spec.ConeDegrees, Spec.Radius))
		{
			Candidates.Add(C);
		}
	}
	const float AimYaw = float(Aim.Rotation().Yaw);

	// the slam: the ground splits, a low wall of force, rock and ink thrown forward
	SpawnMark(CrackTex, Feet + Aim * 120.f, 330.f * SizeScale, AimYaw, 3.6f, 0.12f, 1.8f, EnergyColor, InkGlow * 0.75f);
	SpawnRing(Feet + Aim * 60.f, 40.f, Spec.Radius * 2.f * SizeScale, 0.42f, 85.f);
	SpawnChunks(NagaraAstraPool::Stone, Feet + Aim * 80.f, 16, Aim, 150.f, 520.f, 700.f, 0.08f, 0.26f, 1.4f);
	SpawnSparks(NagaraAstraPool::Gold, Feet + Aim * 150.f + FVector(0, 0, 18.f), 14, 500.f, 1300.f, 0.5f, 0.45f, 0.05f);
	SpawnSmoke(Feet + Aim * 150.f, 10, Aim, 420.f, 45.f, 130.f, 1.f);
	PulseLight(Feet + Aim * 210.f, FMath::Min(Spec.ImpactFeel.LightIntensity, 20000.f), 0.6f);

	// the front itself: a curved blade of force that widens with the cone
	FrontMID = MakeMID(InkMaterial, EnergyColor, InkGlow * 1.3f, StreakTex);
	FrontMID->SetScalarParameterValue(TEXT("PanU"), 1.2f);
	Shape->SetMaterial(0, FrontMID);
	Shape->SetVisibility(true);
}

void ANagaraAstra_VajraBreaker::TickAstra(float Dt)
{
	const float U = FMath::Clamp(Age / FMath::Max(WaveTime, 0.01f), 0.f, 1.f);
	Front = Range * FMath::InterpEaseOut(0.f, 1.f, U, 1.6f);
	const FVector Feet = Origin;

	const FRotator AimRot(0.f, float(Aim.Rotation().Yaw), 0.f);
	const float HalfWidth = FMath::Max(Spec.Radius * 0.8f, Front * FMath::Tan(FMath::DegreesToRadians(Spec.ConeDegrees * 0.5f)));
	const FVector Head = Feet + Aim * Front;
	Shape->SetWorldTransform(FTransform(AimRot, FVector(Head.X, Head.Y, GroundZ(Head) - 10.f),
		FVector(1.3f, HalfWidth / 100.f, FMath::Lerp(1.9f, 1.1f, U)) * FMath::Clamp(Age / 0.08f, 0.2f, 1.f)));
	FrontMID->SetScalarParameterValue(TEXT("Life"), 1.f - FMath::Square(U));
	Shape->SetVisibility(U < 1.f);

	// behind it the ground splits again and again, and obsidian thorns grow out of the split: small near the hero, tall at the end
	while (LastEmit + EmitSpacing <= Front)
	{
		LastEmit += EmitSpacing;
		const float K = LastEmit / Range;
		const FVector Mid = Feet + Aim * LastEmit;
		const FVector Side = RightOf(Aim);
		const float Spread = FMath::Min(HalfWidth, 60.f + LastEmit * 0.32f);
		for (int32 s = -1; s <= 1; ++s)
		{
			const FVector At = Mid + Side * (s * Spread * Rng.FRandRange(0.55f, 1.f)) + Aim * Rng.FRandRange(-20.f, 20.f);
			SpawnCrystal(At, Aim + Side * (s * 0.8f), Rng.FRandRange(14.f, 34.f), (s ? 0.65f : 1.f) * FMath::Lerp(90.f, 230.f, K * K) * Rng.FRandRange(0.8f, 1.15f) * SizeScale,
				Rng.FRandRange(1.0f, 1.4f));
		}
		SpawnChunks(NagaraAstraPool::Stone, FVector(Mid.X, Mid.Y, GroundZ(Mid)), 3, Aim, 100.f, 380.f, 620.f, 0.06f, 0.18f, 1.1f);
		SpawnSparks(NagaraAstraPool::Energy, FVector(Mid.X, Mid.Y, GroundZ(Mid) + 20.f), 3, 300.f, 800.f, 1.f, 0.5f, 0.05f);
		SpawnSmoke(FVector(Mid.X, Mid.Y, GroundZ(Mid)), 2, Aim, 240.f, 40.f, 110.f * (0.6f + K), 0.9f, Spread * 0.7f);
		if (++Splits % 3 == 0)
		{
			SpawnMark(CrackTex, FVector(Mid.X, Mid.Y, GroundZ(Mid)), FMath::Lerp(190.f, 300.f, K) * SizeScale, Rng.FRandRange(0.f, 360.f), 3.2f, 0.1f, 1.8f, EnergyColor, InkGlow * 0.75f);
		}
	}

	// hits as the front reaches them
	for (FNagaraAstraCandidate& C : Candidates)
	{
		if (C.bDone || FVector::Dist2D(Feet, C.Location) > Front + 40.f)
		{
			continue;
		}
		C.bDone = true;
		AActor* A = C.Actor.Get();
		if (!A)
		{
			continue;
		}
		const FVector Radial = OutwardFrom(Feet, C.Location, Aim);
		const FVector Push = (Aim * 0.75f + Radial * 0.25f).GetSafeNormal2D();
		const bool bFighter = ApplyHit(A, C.Comp.Get(), Spec.Damage, 1.f, Push, C.Location, bFirstFighter);
		if (bFighter)
		{
			bFirstFighter = false;
			SpawnSparks(NagaraAstraPool::Gold, C.Location, 8, 300.f, 800.f, 0.5f, 0.45f);
		}
	}
}

// =====================================================================================================================
// 2. Serpent's Reach
// =====================================================================================================================

ANagaraAstra_SerpentsReach::ANagaraAstra_SerpentsReach()
{
	EnergyCapacity = 90;
	GoldCapacity = 40;
	StoneCapacity = 24;
	RingCapacity = 4;
	CrystalCapacity = 14;
	SmokeCapacity = 48;
	LightRadius = 1100.f;
	EnergyColor = FLinearColor(0.04f, 1.f, 0.38f);   // emerald core (Madhu, 17 Nov)
	GoldColor = FLinearColor(0.f, 0.8f, 0.7f);       // accent: teal
	Glow = 4.5f;
	Body = MakeExtraISM(this, Root, TEXT("Body"), FXMesh(TEXT("SM_FX_SerpentLink")));
	Shape->SetStaticMesh(FXMesh(TEXT("SM_FX_SerpentHead")));
}

FVector ANagaraAstra_SerpentsReach::HeadAt(float T, FVector* OutHeading) const
{
	const FVector Right = RightOf(Aim);
	const float W = 2.f * PI * SwayFrequency;
	const float Ramp = FMath::Clamp(T / 0.12f, 0.f, 1.f); // starts on the line, then slithers
	const float Amp = SwayAmplitude * SizeScale * Ramp;
	if (OutHeading)
	{
		*OutHeading = (Aim * Spec.Speed + Right * Amp * W * FMath::Cos(W * T)).GetSafeNormal2D();
	}
	return Origin + Aim * (Spec.Speed * T) + Right * (Amp * FMath::Sin(W * T)) + FVector(0, 0, Height);
}

FVector ANagaraAstra_SerpentsReach::SpineAt(float T) const
{
	// the hit path, laid on the ground it passes over; past its end the serpent leaps and dives into the earth
	const float Dive = FMath::Max(0.f, T - TravelTime);
	FVector P = HeadAt(FMath::Min(T, TravelTime)) + Aim * (Spec.Speed * 0.75f * Dive);
	const float G = FMath::Clamp(T / FMath::Max(TravelTime, 0.01f), 0.f, 1.f) * (Ground.Num() - 1);
	const int32 i = FMath::Min(int32(G), Ground.Num() - 2);
	P.Z = FMath::Lerp(Ground[i], Ground[i + 1], G - i) + Height + 26.f * FMath::Sin(T * 17.f) + 950.f * Dive - 5200.f * Dive * Dive;
	return P;
}

void ANagaraAstra_SerpentsReach::DrawSerpent()
{
	const float Girth = Spec.Radius * SizeScale / 110.f;
	const int32 N = LinkXf.Num();
	for (int32 i = -1; i < N; ++i)
	{
		const float T = Age - (i + 1) * LinkLag;
		const FVector P = SpineAt(FMath::Max(T, 0.f)), Ahead = SpineAt(FMath::Max(T, 0.f) + 0.02f);
		const FQuat Rot = FRotationMatrix::MakeFromXZ(Ahead - P, FVector::UpVector).ToQuat();
		if (i < 0)
		{
			Shape->SetWorldTransform(FTransform(Rot, P, FVector(1.75f * Girth * FMath::Clamp(Age / 0.08f, 0.2f, 1.f))));
			continue;
		}
		// slim neck, thick middle, long tail; links not yet out of the blade stay hidden
		const float K = float(i) / N;
		const float Thick = Girth * (K < 0.25f ? FMath::Lerp(0.62f, 0.95f, K / 0.25f) : FMath::Lerp(0.95f, 0.12f, (K - 0.25f) / 0.75f));
		LinkXf[i] = FTransform(Rot, P, T > 0.f ? FVector(Spec.Speed * LinkLag / 100.f * 1.5f, Thick, Thick) : FVector::ZeroVector);
	}
	Body->BatchUpdateInstancesTransforms(0, LinkXf, true, true, true);
}

void ANagaraAstra_SerpentsReach::BeginAstra()
{
	TravelTime = Spec.Range * SizeScale / FMath::Max(Spec.Speed, 1.f);
	Ground.SetNum(17);
	for (int32 i = 0; i < Ground.Num(); ++i)
	{
		Ground[i] = GroundZ(HeadAt(TravelTime * i / (Ground.Num() - 1)));
	}
	UMaterialInstanceDynamic* Hide = MakeMID(ObsidianMaterial, EnergyColor, InkGlow * 1.3f);
	Body->SetMaterial(0, Hide);
	Shape->SetMaterial(0, Hide);
	InitExtraISM(Body, FMath::Max(Links, 4), Origin, LinkXf);
	Shape->SetVisibility(true);
	PrevHead = HeadAt(0.f);
	const FVector Mouth = PrevHead + Aim * 60.f;
	SpawnSparks(NagaraAstraPool::Energy, Mouth, 14, 350.f, 900.f, 0.2f, 0.4f, 0.06f);
	SpawnSmoke(Mouth, 6, Aim, 420.f, 30.f, 85.f, 0.6f, 20.f);
	SpawnRing(Origin, 30.f, 190.f, 0.35f, 45.f);
	PulseLight(PrevHead, Spec.ImpactFeel.LightIntensity, TravelTime + 0.3f);
}

void ANagaraAstra_SerpentsReach::TickAstra(float Dt)
{
	if (bFinished)
	{
		return;
	}
	DrawSerpent();
	FVector Heading = Aim;
	if (!bDived)
	{
		const float T = FMath::Min(Age, TravelTime);
		FVector Head = HeadAt(T, &Heading);
		Head.Z = SpineAt(T).Z;
		Light->SetWorldLocation(Head);

		// pierce: sweep the crescent from last frame's position to this one
		const float HitR = Spec.Radius * SizeScale;
		FCollisionObjectQueryParams Objects;
		Objects.AddObjectTypesToQuery(ECC_Pawn);
		Objects.AddObjectTypesToQuery(ECC_PhysicsBody);
		Objects.AddObjectTypesToQuery(ECC_WorldDynamic);
		FCollisionQueryParams Params(SCENE_QUERY_STAT(NagaraSerpentsReach), false, this);
		if (Combat.IsValid())
		{
			Params.AddIgnoredActor(Combat->GetOwner());
		}
		TArray<FHitResult> Hits;
		GetWorld()->SweepMultiByObjectType(Hits, PrevHead, Head + FVector(0, 0, 0.1f), FQuat::Identity, Objects, FCollisionShape::MakeSphere(HitR), Params);
		for (const FHitResult& H : Hits)
		{
			AActor* A = H.GetActor();
			UPrimitiveComponent* Comp = H.GetComponent();
			if (!A || A->IsA<ANagaraAstraEffect>())
			{
				continue;
			}
			const bool bFighter = Cast<INagaraCombatTarget>(A) || Cast<ICombatDamageable>(A) || A->Implements<UNagaraImpactReceiver>();
			const bool bProp = Comp && Comp->IsSimulatingPhysics();
			if ((!bFighter && !bProp) || (bFighter && HitActors.Contains(A)) || (!bFighter && HitComps.Contains(Comp)))
			{
				continue;
			}
			if (bFighter)
			{
				HitActors.Add(A);
			}
			else
			{
				HitComps.Add(Comp);
			}
			const FVector At = bFighter ? A->GetActorLocation() : Comp->GetComponentLocation();
			const FVector Push = (NagaraAstra::SideKnockDir(Heading, At - Head) + Heading * 0.35f).GetSafeNormal2D();
			if (ApplyHit(A, Comp, Spec.Damage, 1.f, Push, At, true))
			{
				SpawnSparks(NagaraAstraPool::Gold, At, 10, 300.f, 900.f, 0.3f, 0.4f);
				SpawnSparks(NagaraAstraPool::Energy, At, 8, 200.f, 600.f, 0.2f, 0.4f, 0.07f);
			}
		}

		// it drags ink and torn earth along the ground
		TrailCarry += float(FVector::Dist2D(PrevHead, Head));
		while (TrailCarry >= 95.f)
		{
			TrailCarry -= 95.f;
			const FVector Foot(Head.X, Head.Y, Head.Z - Height);
			SpawnSmoke(Foot, 2, -Heading, 120.f, 45.f, 135.f, 0.9f, 35.f);
			SpawnSparks(NagaraAstraPool::Energy, Head, 2, 150.f, 450.f, 0.3f, 0.5f, 0.05f);
			SpawnSparks(NagaraAstraPool::Gold, Foot, 1, 250.f, 600.f, 0.8f, 0.4f, 0.04f);
		}
		PrevHead = Head;
		bDived = Age >= TravelTime;
		return;
	}

	// the dive: the earth splits where the head goes under, and the body follows it down
	const FVector Head = SpineAt(Age);
	if (!bBurst && Head.Z < Ground.Last())
	{
		bBurst = true;
		const FVector At(Head.X, Head.Y, Ground.Last());
		SpawnMark(CrackTex, At, 230.f * SizeScale, Rng.FRandRange(0.f, 360.f), 2.6f, 0.1f, 1.4f, EnergyColor, InkGlow * 0.75f);
		SpawnRing(At, 30.f, 260.f * SizeScale, 0.42f, 75.f);
		SpawnSmoke(At, 9, FVector::ZeroVector, 360.f, 60.f, 180.f, 1.1f);
		SpawnChunks(NagaraAstraPool::Stone, At, 12, FVector::ZeroVector, 120.f, 380.f, 620.f, 0.07f, 0.2f, 1.2f);
		for (int32 k = 0; k < 7; ++k)
		{
			const FVector Dir = YawDir(k * 51.4f + Rng.FRandRange(-12.f, 12.f));
			SpawnCrystal(At + Dir * 75.f, Dir, Rng.FRandRange(24.f, 42.f), Rng.FRandRange(60.f, 130.f) * SizeScale, Rng.FRandRange(0.8f, 1.1f));
		}
		PulseLight(At, Spec.ImpactFeel.LightIntensity, 0.4f);
	}
	if (Age > TravelTime + LinkXf.Num() * LinkLag + 0.5f)
	{
		Shape->SetVisibility(false);
		Body->SetVisibility(false);
		bFinished = true;
	}
}

// =====================================================================================================================
// 3. Divine Bastion
// =====================================================================================================================

ANagaraAstra_DivineBastion::ANagaraAstra_DivineBastion()
{
	EnergyCapacity = 80;
	GoldCapacity = 50;
	StoneCapacity = 0;
	RingCapacity = 4;
	CrystalCapacity = 18;
	SmokeCapacity = 24;
	LightRadius = 900.f;
	// palette: warm white dome, gold runes (a big translucent dome needs far less emissive)
	EnergyColor = FLinearColor(0.04f, 1.f, 0.38f);   // emerald core (Madhu, 17 Nov)
	GoldColor = FLinearColor(1.f, 0.85f, 0.45f);     // accent: white/gold
	Glow = 2.f;
	Petals = MakeExtraISM(this, Root, TEXT("Petals"), FXMesh(TEXT("SM_FX_Petal")));
}

void ANagaraAstra_DivineBastion::BeginAstra()
{
	Radius = Spec.Radius * SizeScale;
	if (UNagaraCombatComponent* C = Combat.Get())
	{
		if (AActor* Caster = C->GetOwner())
		{
			// the dome travels with the warrior; particles stay in world space
			AttachToActor(Caster, FAttachmentTransformRules::KeepWorldTransform);
		}
	}
	PetalMID = MakeMID(InkMaterial, EnergyColor, PetalGlow, PetalTex);
	PetalMID->SetScalarParameterValue(TEXT("Opacity"), 0.45f);
	PetalMID->SetScalarParameterValue(TEXT("Core"), 0.7f);
	PetalMID->SetScalarParameterValue(TEXT("Ink"), 0.12f);
	Petals->SetMaterial(0, PetalMID);
	InitExtraISM(Petals, PetalCount * 2, GetActorLocation(), PetalXf);
	DrawPetals(1.f, 0.f);

	SpawnMark(SealTex, GetActorLocation(), Radius * 1.15f, 0.f, Spec.Duration + 0.35f, 0.35f, 0.4f, FMath::Lerp(EnergyColor, GoldColor, 0.35f), InkGlow * 0.9f, 22.f, Root);
	SpawnRing(GetActorLocation(), 60.f, Radius * 1.5f, 0.45f, 70.f);
	SpawnSparks(NagaraAstraPool::Gold, GetActorLocation() + FVector(0, 0, 40.f), 16, 300.f, 700.f, 1.2f, 0.6f, 0.05f);
	SpawnSmoke(GetActorLocation(), 10, FVector::ZeroVector, 420.f, 60.f, 170.f, 1.f, 120.f);
	PulseLight(GetActorLocation(), Spec.ImpactFeel.LightIntensity, 0.5f);
	Repel(true);
}

void ANagaraAstra_DivineBastion::DrawPetals(float Open, float Burst)
{
	// two rings of thorn petals hinged on the ground round the hero: Open 1 = laid back, 0 = closed over the head
	const FVector Center = GetActorLocation();
	for (int32 i = 0; i < PetalXf.Num(); ++i)
	{
		const bool bInner = i >= PetalCount;
		const float Yaw = (i % PetalCount + (bInner ? 0.5f : 0.f)) * 360.f / PetalCount + Age * (bInner ? -9.f : 9.f);
		const float S = Radius / 100.f * (bInner ? 0.9f : 1.f) * (1.f + 0.04f * Flash);
		// each petal of a ring closes a beat after its neighbour
		const float Late = FMath::Clamp(Open * 1.25f - 0.25f * ((i * 5) % PetalCount) / float(PetalCount), -0.1f, 1.f);
		const FQuat Turn = FRotator(0.f, Yaw, 0.f).Quaternion();
		const FQuat Rot = Turn * FQuat(FVector::RightVector, FMath::DegreesToRadians(Late * 78.f));
		const FVector Hinge(100.f * S, 0.f, 0.f);
		PetalXf[i] = FTransform(Rot, Center + Turn.RotateVector(Hinge + FVector(Burst * 190.f, 0.f, Burst * 70.f)) - Rot.RotateVector(Hinge), FVector(S));
	}
	Petals->BatchUpdateInstancesTransforms(0, PetalXf, true, true, true);
}

void ANagaraAstra_DivineBastion::Repel(bool bInitialBlast)
{
	const FVector Center = GetActorLocation();
	const AActor* Caster = Combat.IsValid() ? Combat->GetOwner() : nullptr;
	FCollisionObjectQueryParams Objects;
	Objects.AddObjectTypesToQuery(ECC_Pawn);
	Objects.AddObjectTypesToQuery(ECC_PhysicsBody);
	Objects.AddObjectTypesToQuery(ECC_WorldDynamic);
	FCollisionQueryParams Params(SCENE_QUERY_STAT(NagaraBastion), false, this);
	if (Caster)
	{
		Params.AddIgnoredActor(Caster);
	}
	TArray<FOverlapResult> Overlaps;
	GetWorld()->OverlapMultiByObjectType(Overlaps, Center, FQuat::Identity, Objects, FCollisionShape::MakeSphere(Radius), Params);

	TSet<AActor*> Done;
	for (const FOverlapResult& O : Overlaps)
	{
		AActor* A = O.GetActor();
		UPrimitiveComponent* Comp = O.GetComponent();
		if (!A || A == Caster || A->IsA<ANagaraAstraEffect>())
		{
			continue;
		}
		const FVector Out = OutwardFrom(Center, Comp ? Comp->GetComponentLocation() : A->GetActorLocation(), Aim);

		// projectiles heading inward bounce off the dome
		if (UProjectileMovementComponent* PM = A->FindComponentByClass<UProjectileMovementComponent>())
		{
			const FVector N = (A->GetActorLocation() - Center).GetSafeNormal();
			if (FVector::DotProduct(PM->Velocity, N) < 0.f)
			{
				PM->Velocity = (PM->Velocity - 2.f * FVector::DotProduct(PM->Velocity, N) * N) * 0.8f;
				OnBarrierAbsorb(A->GetActorLocation());
			}
			continue;
		}

		const bool bFighter = Cast<INagaraCombatTarget>(A) || Cast<ICombatDamageable>(A);
		if (bFighter)
		{
			if (Done.Contains(A))
			{
				continue;
			}
			Done.Add(A);
			const INagaraCombatTarget* T = Cast<INagaraCombatTarget>(A);
			if (bInitialBlast)
			{
				ApplyHit(A, Comp, Spec.Damage, 1.f, Out, A->GetActorLocation(), false);
			}
			else if (ACharacter* Ch = Cast<ACharacter>(A); Ch && (!T || T->IsCombatAlive()))
			{
				Ch->LaunchCharacter(Out * RepelSpeed, true, false);
			}
		}
		else if (Comp && Comp->IsSimulatingPhysics())
		{
			if (bInitialBlast)
			{
				ApplyHit(A, Comp, 0.f, 0.8f, Out, Comp->GetComponentLocation(), false);
			}
			else
			{
				Comp->AddImpulse((Out + FVector(0, 0, 0.25f)) * (RepelSpeed * 0.35f), NAME_None, true);
			}
		}
	}
}

void ANagaraAstra_DivineBastion::TickAstra(float Dt)
{
	const FVector Center = GetActorLocation();
	if (!bShattered)
	{
		if (Age >= Spec.Duration)
		{
			Shatter();
			return;
		}
		Flash = FMath::Max(0.f, Flash - Dt * 4.f);
		DrawPetals(1.f - NagaraAstra::EaseOutBack(FMath::Min(Age / GrowTime, 1.f), 1.2f) + 0.02f * FMath::Sin(Age * 5.5f), 0.f);

		// the last 0.7 s flicker warns that the barrier is about to go
		const float Left = Spec.Duration - Age;
		const float Flicker = Left < 0.7f ? 0.65f + 0.35f * FMath::Sin(Age * 30.f) : 1.f;
		PetalMID->SetScalarParameterValue(TEXT("Glow"), PetalGlow * (1.f + 2.5f * Flash) * Flicker);

		// motes drift up inside the dome
		MoteCarry += Dt * float(Budget(24, 6));
		while (MoteCarry >= 1.f)
		{
			MoteCarry -= 1.f;
			const FVector P = Center + YawDir(Rng.FRandRange(0.f, 360.f)) * (Radius * Rng.FRandRange(0.5f, 0.95f)) + FVector(0, 0, Rng.FRandRange(5.f, 40.f));
			SpawnParticle(NagaraAstraPool::Energy, P, FVector(0, 0, Rng.FRandRange(60.f, 130.f)), FVector(0.05f), FVector(0.02f), 0.9f, 0.f, 0.5f, 200.f);
		}

		RepelCarry += Dt;
		const float Step = 1.f / FMath::Max(RepelRate, 1.f);
		if (RepelCarry >= Step)
		{
			RepelCarry = FMath::Fmod(RepelCarry, Step);
			Repel(false);
		}
	}
	else
	{
		// the bud is torn open: petals thrown back and burning away
		const float K = FMath::Clamp((Age - ShatterAge) / 0.45f, 0.f, 1.f);
		const float Out = FMath::InterpEaseOut(0.f, 1.f, K, 2.5f);
		DrawPetals(Out * 0.9f, Out);
		PetalMID->SetScalarParameterValue(TEXT("Life"), 1.f - K);
		Petals->SetVisibility(K < 1.f);
	}
}

void ANagaraAstra_DivineBastion::OnBarrierAbsorb(const FVector& From)
{
	if (bShattered)
	{
		return;
	}
	Flash = 1.f;
	const FVector Center = GetActorLocation();
	const FVector P = Center + (From - Center).GetSafeNormal() * Radius;
	SpawnSparks(NagaraAstraPool::Gold, P, 8, 250.f, 600.f, 0.2f, 0.4f);
	SpawnSparks(NagaraAstraPool::Energy, P, 6, 150.f, 400.f, 0.2f, 0.35f, 0.07f);
	PulseLight(P, Spec.HitFeel.LightIntensity, 0.25f);
}

void ANagaraAstra_DivineBastion::BreakBarrier()
{
	Shatter();
}

void ANagaraAstra_DivineBastion::Shatter()
{
	if (bShattered)
	{
		return;
	}
	bShattered = true;
	ShatterAge = Age;
	const FVector Center = GetActorLocation();

	// splinters of the bud, and a thicket of thorns where it stood
	SpawnSparks(NagaraAstraPool::Energy, Center + FVector(0, 0, 90.f), 34, 600.f, 1300.f, 0.15f, 0.6f, 0.08f);
	SpawnSmoke(Center, 12, FVector::ZeroVector, 620.f, 70.f, 220.f, 1.1f, Radius * 0.7f);
	for (int32 k = 0; k < 14; ++k)
	{
		const FVector Dir = YawDir(k * 25.7f + Rng.FRandRange(-8.f, 8.f));
		SpawnCrystal(Center + Dir * Radius * Rng.FRandRange(0.85f, 1.1f), Dir, Rng.FRandRange(28.f, 48.f), Rng.FRandRange(70.f, 150.f) * SizeScale, Rng.FRandRange(0.8f, 1.1f));
	}
	SpawnSparks(NagaraAstraPool::Gold, Center + FVector(0, 0, 60.f), 20, 400.f, 900.f, 0.4f, 0.6f);
	SpawnRing(Center, Radius * 0.8f, Radius * 2.f, 0.45f, 130.f);
	PulseLight(Center, Spec.ImpactFeel.LightIntensity * 1.2f, 0.45f);

	// the shatter shoves everything back
	TArray<FNagaraAstraCandidate> Near;
	GatherCandidates(Center, Radius * 1.6f, Near);
	bool bFirst = true;
	for (const FNagaraAstraCandidate& C : Near)
	{
		if (AActor* A = C.Actor.Get())
		{
			if (ApplyHit(A, C.Comp.Get(), Spec.SecondaryDamage, 1.2f, OutwardFrom(Center, C.Location, Aim), C.Location, bFirst))
			{
				bFirst = false;
			}
		}
	}
	if (UNagaraCombatComponent* Comp = Combat.Get())
	{
		Comp->PlayAstraFeel(Spec.ImpactFeel, Center, 0.7f, nullptr);
		Comp->NotifyBarrierEnded(this);
	}
}

void ANagaraAstra_DivineBastion::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	if (UNagaraCombatComponent* Comp = Combat.Get())
	{
		Comp->NotifyBarrierEnded(this);
	}
	Super::EndPlay(EndPlayReason);
}

// =====================================================================================================================
// 4. Vajra Storm
// =====================================================================================================================

ANagaraAstra_VajraStorm::ANagaraAstra_VajraStorm()
{
	EnergyCapacity = 130;
	GoldCapacity = 90;
	StoneCapacity = 80;
	RingCapacity = 14;
	CrystalCapacity = 80;
	SmokeCapacity = 90;
	BoltCapacity = 24;
	LightRadius = 2600.f;
	// palette: blue storm, white lightning
	EnergyColor = FLinearColor(0.04f, 1.f, 0.38f);   // emerald core (Madhu, 17 Nov)
	GoldColor = FLinearColor(0.7f, 0.85f, 1.f);      // accent: blue/white
	Glow = 5.f;
}

void ANagaraAstra_VajraStorm::BeginAstra()
{
	const float R = Spec.Radius * SizeScale;

	// the slam: sky and earth meet. One bolt down the blade, six round it, three walls, a crown of thorns, ink rolling out
	Bolt(Origin, 26.f, 0.34f);
	for (int32 k = 0; k < 6; ++k)
	{
		Bolt(Origin + YawDir(k * 60.f + Rng.FRandRange(-14.f, 14.f)) * R * Rng.FRandRange(0.35f, 0.6f), 22.f, Rng.FRandRange(0.2f, 0.42f));
	}
	SpawnRing(Origin, 40.f, R * 1.2f, 0.65f, 260.f);
	SpawnRing(Origin, 30.f, R * 0.8f, 0.8f, 130.f, true);
	SpawnRing(Origin, 20.f, R * 0.45f, 0.95f, 190.f);
	for (int32 k = 0; k < 34; ++k)
	{
		const FVector Dir = YawDir(k * 137.5f);
		const float D = FMath::Lerp(0.16f, 0.5f, FMath::Sqrt(k / 34.f));
		if (FVector::DotProduct(Dir, RightOf(Aim)) > 0.72f && D > 0.2f) { continue; } // the cut-scene films the slam from this side
		SpawnCrystal(Origin + Dir * R * D, Dir, Rng.FRandRange(20.f, 44.f), FMath::Lerp(110.f, 270.f, D * 2.f) * Rng.FRandRange(0.75f, 1.2f), Rng.FRandRange(1.5f, 2.3f));
	}
	SpawnChunks(NagaraAstraPool::Stone, Origin, 36, FVector::ZeroVector, 300.f, 950.f, 800.f, 0.1f, 0.34f, 1.7f);
	SpawnSparks(NagaraAstraPool::Energy, Origin + FVector(0, 0, 30.f), 44, 800.f, 1900.f, 0.2f, 0.7f, 0.08f);
	SpawnSparks(NagaraAstraPool::Gold, Origin + FVector(0, 0, 50.f), 26, 600.f, 1400.f, 1.4f, 0.8f, 0.06f);
	SpawnSmoke(Origin, 26, FVector::ZeroVector, 1500.f, 70.f, 230.f, 1.5f, 160.f);
	PulseLight(Origin, Spec.ImpactFeel.LightIntensity, 1.1f);
	SpawnMark(CrackTex, Origin, R * 0.75f, float(Aim.Rotation().Yaw), Spec.Duration + 2.f, 0.16f, 2.f, EnergyColor, InkGlow * 0.8f);

	// shockwave
	TArray<FNagaraAstraCandidate> Near;
	GatherCandidates(Origin, R, Near);
	for (const FNagaraAstraCandidate& C : Near)
	{
		if (AActor* A = C.Actor.Get())
		{
			ApplyHit(A, C.Comp.Get(), Spec.Damage, 1.f, OutwardFrom(Origin, C.Location, Aim), C.Location, false);
		}
	}

	// divine strikes
	TArray<float> Times;
	NagaraAstra::MakeStrikeTimes(Spec.Count, 0.45f, Spec.Duration, int32(GetUniqueID()), Times);
	Strikes.Reset();
	for (float T : Times)
	{
		FStrike S;
		S.Time = T;
		Strikes.Add(S);
	}
}

FVector ANagaraAstra_VajraStorm::PickStrikePoint(int32 Index)
{
	const AActor* Caster = Combat.IsValid() ? Combat->GetOwner() : nullptr;
	const FVector Center = Caster ? Caster->GetActorLocation() : Origin;
	const float R = Spec.Radius * SizeScale;

	// favour enemies not struck recently
	FCollisionQueryParams Params(SCENE_QUERY_STAT(NagaraStormPick), false, this);
	if (Caster)
	{
		Params.AddIgnoredActor(Caster);
	}
	TArray<FOverlapResult> Overlaps;
	GetWorld()->OverlapMultiByObjectType(Overlaps, Center, FQuat::Identity, FCollisionObjectQueryParams(ECC_Pawn), FCollisionShape::MakeSphere(R * 1.15f), Params);
	TArray<AActor*> Fresh;
	int32 Alive = 0;
	for (const FOverlapResult& O : Overlaps)
	{
		AActor* A = O.GetActor();
		const INagaraCombatTarget* T = Cast<INagaraCombatTarget>(A);
		if (!A || A == Caster || !T || !T->IsCombatAlive())
		{
			continue;
		}
		++Alive;
		if (!RecentTargets.Contains(A))
		{
			Fresh.AddUnique(A);
		}
	}
	if (Fresh.Num() == 0 && Alive > 0)
	{
		RecentTargets.Reset();
		return PickStrikePoint(Index);
	}
	FVector P;
	if (Fresh.Num() > 0)
	{
		AActor* Pick = Fresh[Rng.RandRange(0, Fresh.Num() - 1)];
		RecentTargets.Add(Pick);
		P = Pick->GetActorLocation();
	}
	else
	{
		// golden-angle spread so empty-arena strikes ring the warrior evenly
		const float Yaw = float(Index) * 137.5f + Rng.FRandRange(-20.f, 20.f);
		P = Center + YawDir(Yaw) * Rng.FRandRange(250.f, R);
	}
	P.Z = GroundZ(P);
	return P;
}

void ANagaraAstra_VajraStorm::Bolt(const FVector& At, float HeightMetres, float Life)
{
	// the bolt mesh is 1 m tall and jagged: turned at random, so no two look alike
	const float W = HeightMetres * 0.75f;
	SpawnParticle(NagaraAstraPool::Bolt, At - FVector(0, 0, 10.f), FVector::ZeroVector, FVector(W, W, HeightMetres), FVector(W * 0.7f, W * 0.7f, HeightMetres), Life, 0.f, 0.f, 0.f,
		NagaraAstraParticleFlags::NoGrow | NagaraAstraParticleFlags::KeepSize, FRotator(Rng.FRandRange(-5.f, 5.f), Rng.FRandRange(0.f, 360.f), 0.f).Quaternion());
}

void ANagaraAstra_VajraStorm::Strike(FStrike& S)
{
	S.bDone = true;
	const FVector L = S.Location;
	const float SR = Spec.SecondaryRadius * SizeScale;

	// a bolt with an afterimage, the ground split under it, thorns, ink and rubble
	NagaraAudio::Play(this, ENagaraSound::AstraBolt, L);
	Bolt(L, 20.f, 0.24f);
	Bolt(L, 20.f, 0.42f);
	SpawnMark(CrackTex, L, SR * 0.9f, Rng.FRandRange(0.f, 360.f), 2.4f, 0.06f, 1.5f, EnergyColor, InkGlow * 0.8f);
	SpawnRing(L, 20.f, SR * 1.15f, 0.4f, 95.f);
	SpawnSparks(NagaraAstraPool::Gold, L + FVector(0, 0, 20.f), 9, 500.f, 1200.f, 0.8f, 0.5f, 0.05f);
	SpawnSparks(NagaraAstraPool::Energy, L + FVector(0, 0, 20.f), 8, 400.f, 1000.f, 0.4f, 0.45f, 0.06f);
	SpawnChunks(NagaraAstraPool::Stone, L, 6, FVector::ZeroVector, 150.f, 400.f, 600.f, 0.07f, 0.18f, 1.f);
	SpawnSmoke(L, 5, FVector::ZeroVector, 380.f, 60.f, 170.f, 1.f);
	for (int32 k = 0; k < 4; ++k)
	{
		const FVector Dir = YawDir(k * 90.f + Rng.FRandRange(-30.f, 30.f));
		SpawnCrystal(L + Dir * 55.f, Dir, Rng.FRandRange(18.f, 38.f), Rng.FRandRange(70.f, 150.f), Rng.FRandRange(0.8f, 1.2f));
	}
	PulseLight(L, Spec.HitFeel.LightIntensity, 0.35f);

	TArray<FNagaraAstraCandidate> Near;
	GatherCandidates(L, SR, Near);
	for (const FNagaraAstraCandidate& C : Near)
	{
		if (AActor* A = C.Actor.Get())
		{
			ApplyHit(A, C.Comp.Get(), Spec.SecondaryDamage, 0.6f, OutwardFrom(L, C.Location, Aim), C.Location, false);
		}
	}
	if (UNagaraCombatComponent* Comp = Combat.Get())
	{
		Comp->PlayAstraFeel(Spec.HitFeel, L, 1.f, nullptr); // every strike thumps the camera, hit or not
	}
}

void ANagaraAstra_VajraStorm::TickAstra(float Dt)
{
	for (int32 i = 0; i < Strikes.Num(); ++i)
	{
		FStrike& S = Strikes[i];
		if (S.bDone)
		{
			continue;
		}
		if (!S.bTelegraphed && Age >= S.Time - TelegraphTime)
		{
			S.Location = PickStrikePoint(i);
			S.bTelegraphed = true;
			const float SR = Spec.SecondaryRadius * SizeScale;
			SpawnMark(SealTex, S.Location, SR, Rng.FRandRange(0.f, 360.f), TelegraphTime + 0.25f, TelegraphTime * 0.8f, 0.2f, GoldColor, InkGlow * 1.4f, 120.f);
		}
		if (S.bTelegraphed && Age >= S.Time)
		{
			Strike(S);
		}
	}

	// empowered aura around the warrior
	if (const UNagaraCombatComponent* C = Combat.Get())
	{
		const AActor* Caster = C->GetOwner();
		if (Caster && C->GetEmpoweredRemaining() > 0.f)
		{
			AuraCarry += Dt * AuraRate * float(Budget(100, 30)) / 100.f;
			while (AuraCarry >= 1.f)
			{
				AuraCarry -= 1.f;
				const FVector P = Caster->GetActorLocation() + YawDir(Rng.FRandRange(0.f, 360.f)) * Rng.FRandRange(25.f, 60.f) + FVector(0, 0, Rng.FRandRange(-80.f, 60.f));
				const bool bGold = Rng.FRand() < 0.35f;
				SpawnParticle(bGold ? NagaraAstraPool::Gold : NagaraAstraPool::Energy, P, FVector(0, 0, Rng.FRandRange(50.f, 100.f)),
					FVector(0.045f), FVector(0.015f), 1.f, 0.f, 0.4f, 180.f);
			}
		}
	}
}

bool ANagaraAstra_VajraStorm::IsAstraDone() const
{
	for (const FStrike& S : Strikes)
	{
		if (!S.bDone)
		{
			return false;
		}
	}
	const UNagaraCombatComponent* C = Combat.Get();
	return (!C || C->GetEmpoweredRemaining() <= 0.f);
}

// =====================================================================================================================
// The gathering before every Astra
// =====================================================================================================================

ANagaraAstra_Gather::ANagaraAstra_Gather()
{
	EnergyCapacity = 90;
	GoldCapacity = 40;
	StoneCapacity = 24;
	RingCapacity = 0;
	SmokeCapacity = 30;
	LightRadius = 900.f;
	Glow = 4.f;
	// the same light as the Astras themselves (made by phase6_astras.py)
	static ConstructorHelpers::FObjectFinder<UMaterialInterface> Emerald(TEXT("/Game/Combat/Materials/MI_Astra_Emerald.MI_Astra_Emerald"));
	static ConstructorHelpers::FObjectFinder<UMaterialInterface> Gold(TEXT("/Game/Combat/Materials/MI_Astra_Gold.MI_Astra_Gold"));
	EnergyMaterial = Emerald.Object;
	GoldMaterial = Gold.Object;
}

void ANagaraAstra_Gather::BeginAstra()
{
	// the seal writes itself on the ground under the hero and burns away as the blow lands
	const bool bStorm = Spec.Type == ENagaraAstraType::VajraStorm;
	const float R = bStorm ? 430.f : Spec.Type == ENagaraAstraType::DivineBastion ? 190.f : 150.f;
	SpawnMark(SealTex, Origin, R, float(Aim.Rotation().Yaw), Spec.ImpactDelay + (bStorm ? 0.9f : 0.45f), Spec.ImpactDelay * 0.85f, bStorm ? 0.7f : 0.4f, EnergyColor, InkGlow * 1.2f, bStorm ? 60.f : 110.f);
	SpawnSmoke(Origin, bStorm ? 16 : 6, FVector::ZeroVector, bStorm ? 260.f : 140.f, 40.f, bStorm ? 190.f : 100.f, bStorm ? 1.3f : 0.8f, R * 0.5f);
	PulseLight(Origin, bStorm ? 12000.f : 4000.f, Spec.ImpactDelay * 1.3f);
}

void ANagaraAstra_Gather::TickAstra(float Dt)
{
	const AActor* Caster = Combat.IsValid() ? Combat->GetOwner() : nullptr;
	if (!Caster || IsAstraDone())
	{
		return;
	}
	// needles of light pulled in from all round to the chest; for the Storm, broken ground lifts with the hero
	const bool bStorm = Spec.Type == ENagaraAstraType::VajraStorm;
	const FVector Heart = Caster->GetActorLocation() + FVector(0, 0, 35.f);
	Carry += Dt * float(Budget(bStorm ? 90 : 60, 12));
	while (Carry >= 1.f)
	{
		Carry -= 1.f;
		FVector Dir = Rng.VRand();
		Dir.Z = FMath::Abs(Dir.Z) * 0.6f;
		const float D = Rng.FRandRange(140.f, bStorm ? 420.f : 240.f), Life = Rng.FRandRange(0.16f, 0.26f);
		SpawnParticle(Rng.FRand() < 0.3f ? NagaraAstraPool::Gold : NagaraAstraPool::Energy, Heart + Dir * D, -Dir * (D / Life) * 0.85f,
			FVector(0.10f, 0.02f, 0.02f), FVector(0.22f, 0.012f, 0.012f), Life, 0.f, 0.f, 0.f, NagaraAstraParticleFlags::Stretch);
		if (bStorm && Rng.FRand() < 0.2f)
		{
			const float S = Rng.FRandRange(0.05f, 0.2f);
			SpawnParticle(NagaraAstraPool::Stone, Origin + YawDir(Rng.FRandRange(0.f, 360.f)) * Rng.FRandRange(90.f, 380.f), FVector(0, 0, Rng.FRandRange(120.f, 420.f)),
				FVector(S), FVector(S), 0.9f, -120.f, 0.5f, Rng.FRandRange(60.f, 200.f));
		}
	}
}
