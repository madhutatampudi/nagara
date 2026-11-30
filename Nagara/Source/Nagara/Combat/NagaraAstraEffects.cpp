// NAGARA - the four Astra effect actors.

#include "NagaraAstraEffects.h"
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
#include "HAL/IConsoleManager.h"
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

	UInstancedStaticMeshComponent* MakeExtraISM(AActor* Owner, USceneComponent* Parent, const TCHAR* Name)
	{
		static ConstructorHelpers::FObjectFinder<UStaticMesh> CubeMesh(TEXT("/Engine/BasicShapes/Cube.Cube"));
		UInstancedStaticMeshComponent* ISM = Owner->CreateDefaultSubobject<UInstancedStaticMeshComponent>(Name);
		ISM->SetupAttachment(Parent);
		ISM->SetStaticMesh(CubeMesh.Object);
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
	EnergyCapacity = 150; // cracks + spikes
	GoldCapacity = 60;
	StoneCapacity = 60;
	RingCapacity = 6;
	LightRadius = 1800.f;
	// palette (C54 polish): pure emerald-jade so additive overlap never washes out white around hero feet
	EnergyColor = FLinearColor(0.03f, 0.78f, 0.32f);
	GoldColor = FLinearColor(0.04f, 0.58f, 0.44f);
	Glow = 0.75f;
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
	const float Half = Spec.ConeDegrees * 0.5f;
	CrackYaw.Reset();
	CrackDone.Reset();
	for (int32 i = 0; i < CrackLines; ++i)
	{
		const float A = CrackLines > 1 ? FMath::Lerp(-Half, Half, float(i) / float(CrackLines - 1)) : 0.f;
		CrackYaw.Add(AimYaw + A * 0.9f + Rng.FRandRange(-4.f, 4.f));
		CrackDone.Add(90.f);
	}

	// the slam itself: hollow shock ring, rock burst, forward sparks, flash, grounded crack fissure disc
	SpawnRing(Feet, 45.f, Spec.Radius * 1.6f * SizeScale, 0.45f, 4.f);
	SpawnRing(Feet, 35.f, Spec.Radius * 1.1f * SizeScale, 0.35f, 3.f, true);
	SpawnChunks(NagaraAstraPool::Stone, Feet + Aim * 80.f, 14, Aim, 150.f, 450.f, 650.f, 0.08f, 0.2f, 1.3f);
	SpawnSparks(NagaraAstraPool::Gold, Feet + Aim * 195.f + FVector(0, 0, 18.f), 6, 420.f, 840.f, 0.5f, 0.4f, 0.025f);
	PulseLight(Feet + Aim * 210.f, FMath::Min(Spec.ImpactFeel.LightIntensity, 10000.f), 0.45f);
	const FVector DecalPos = Feet + Aim * (Range * 0.28f);
	SpawnGroundDecal(FVector(DecalPos.X, DecalPos.Y, GroundZ(DecalPos)), Range * 0.42f, AimYaw);
}

void ANagaraAstra_VajraBreaker::TickAstra(float Dt)
{
	const float U = FMath::Clamp(Age / FMath::Max(WaveTime, 0.01f), 0.f, 1.f);
	Front = Range * FMath::InterpEaseOut(0.f, 1.f, U, 1.6f);
	const FVector Feet = Origin;

	// ground cracks race along each line behind the front
	const float SegLen = 60.f * 100.f / float(Budget(100, 35));
	for (int32 i = 0; i < CrackYaw.Num(); ++i)
	{
		while (CrackDone[i] + SegLen <= Front)
		{
			const float D = CrackDone[i] + SegLen * 0.5f;
			CrackDone[i] += SegLen;
			const float Yaw = CrackYaw[i] + Rng.FRandRange(-14.f, 14.f);
			const FVector Pos = Feet + YawDir(CrackYaw[i]) * D + FVector(0, 0, 3.f);
			const float Width = FMath::Lerp(0.12f, 0.05f, D / Range);
			const FVector S1(SegLen * 1.15f / 100.f, Width, 0.03f);
			SpawnParticle(NagaraAstraPool::Energy, Pos, FVector::ZeroVector, FVector(S1.X * 0.3f, Width * 0.5f, 0.03f), S1,
				1.3f + 0.4f * D / Range, 0.f, 0.f, 0.f, NagaraAstraParticleFlags::FlattenOut | NagaraAstraParticleFlags::NoGrow,
				FRotator(0.f, Yaw, 0.f).Quaternion());
		}
	}

	// vajra spikes, rock and sparks erupt at the front
	const float AimYaw = float(Aim.Rotation().Yaw);
	while (LastEmit + EmitSpacing <= Front)
	{
		LastEmit += EmitSpacing;
		const float Spread = Spec.ConeDegrees * 0.5f * FMath::Min(1.f, LastEmit / 200.f);
		const int32 N = Budget(3);
		for (int32 k = 0; k < N; ++k)
		{
			const float Yaw = AimYaw + Rng.FRandRange(-Spread, Spread);
			const FVector Pos = Feet + YawDir(Yaw) * LastEmit;
			const float Tall = Rng.FRandRange(0.8f, 1.4f) * SizeScale * FMath::Lerp(1.2f, 0.7f, LastEmit / Range);
			const FQuat Tilt = FRotator(Rng.FRandRange(-16.f, -6.f), Yaw, Rng.FRandRange(-12.f, 12.f)).Quaternion();
			// alternate emerald spikes with accent (white/blue lightning) spikes
			SpawnParticle((k % 2) ? NagaraAstraPool::Gold : NagaraAstraPool::Energy, Pos, FVector::ZeroVector, FVector(0.08f, 0.08f, 0.1f), FVector(0.16f, 0.16f, Tall),
				0.55f, 0.f, 0.f, 0.f, NagaraAstraParticleFlags::None, Tilt);
		}
		const FVector Mid = Feet + Aim * LastEmit;
		SpawnChunks(NagaraAstraPool::Stone, Mid, 3, Aim, 100.f, 350.f, 600.f, 0.06f, 0.14f, 1.1f);
		SpawnSparks(NagaraAstraPool::Gold, Mid + FVector(0, 0, 10.f), 3, 300.f, 700.f, 0.8f, 0.5f);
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
	EnergyCapacity = 110;
	GoldCapacity = 40;
	StoneCapacity = 0;
	RingCapacity = 4;
	LightRadius = 1100.f;
	// palette: teal serpent with green glints
	EnergyColor = FLinearColor(0.04f, 1.f, 0.38f);   // emerald core (Madhu, 17 Nov)
	GoldColor = FLinearColor(0.f, 0.8f, 0.7f);       // accent: teal
	Glow = 4.5f;
	Crescent = MakeExtraISM(this, Root, TEXT("Crescent"));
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

void ANagaraAstra_SerpentsReach::DrawCrescent(const FVector& Head, const FVector& Heading, float Scale)
{
	const FVector Side = RightOf(Heading);
	const float R = Spec.Radius * SizeScale * FMath::Max(Scale, 0.f);
	const int32 N = SegmentXf.Num();
	const float SegLen = (2.f * PI * R * (150.f / 360.f)) / FMath::Max(N, 1) / 100.f * 1.3f;
	for (int32 i = 0; i < N; ++i)
	{
		const float A = FMath::DegreesToRadians(FMath::Lerp(-75.f, 75.f, N > 1 ? float(i) / float(N - 1) : 0.5f));
		const FVector Offset = Heading * ((FMath::Cos(A) - 1.f) * R * 0.6f) + Side * (FMath::Sin(A) * R);
		const FVector Tangent = (Heading * (-FMath::Sin(A) * 0.6f) + Side * FMath::Cos(A)).GetSafeNormal();
		const float Taper = 0.04f + 0.2f * FMath::Pow(FMath::Cos(A), 1.5f);
		const FQuat Rot = FRotationMatrix::MakeFromXZ(Tangent, FVector::UpVector).ToQuat();
		SegmentXf[i] = FTransform(Rot, Head + Offset, Scale > 0.f ? FVector(SegLen, Taper * 0.7f, Taper * 1.5f) * Scale : FVector::ZeroVector);
	}
	Crescent->BatchUpdateInstancesTransforms(0, SegmentXf, true, true, true);
}

void ANagaraAstra_SerpentsReach::BeginAstra()
{
	TravelTime = Spec.Range * SizeScale / FMath::Max(Spec.Speed, 1.f);
	if (UMaterialInstanceDynamic* MID = MakeMID(EnergyMaterial, EnergyColor, Glow * 1.4f))
	{
		Crescent->SetMaterial(0, MID);
	}
	InitExtraISM(Crescent, FMath::Max(Segments, 3), Origin, SegmentXf);
	PrevHead = HeadAt(0.f);
	SpawnSparks(NagaraAstraPool::Energy, PrevHead, 10, 250.f, 600.f, 0.2f, 0.35f, 0.07f);
	SpawnSparks(NagaraAstraPool::Gold, PrevHead, 6, 300.f, 700.f, 0.3f, 0.35f);
	PulseLight(PrevHead, Spec.ImpactFeel.LightIntensity, TravelTime + 0.3f);
}

void ANagaraAstra_SerpentsReach::TickAstra(float Dt)
{
	if (bFinished)
	{
		return;
	}
	FVector Heading = Aim;
	if (DissolveAge < 0.f)
	{
		const float T = FMath::Min(Age, TravelTime);
		const FVector Head = HeadAt(T, &Heading);
		const float Grow = FMath::InterpEaseOut(0.f, 1.f, FMath::Clamp(T / 0.1f, 0.f, 1.f), 2.f);
		DrawCrescent(Head, Heading, Grow);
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

		// trail: motes peel off the crescent tips, gold glints every few
		const FVector Side = RightOf(Heading);
		TrailCarry += float(FVector::Dist(PrevHead, Head));
		const float Spacing = 22.f * 100.f / float(Budget(100, 35));
		int32 Count = 0;
		while (TrailCarry >= Spacing)
		{
			TrailCarry -= Spacing;
			for (int32 s = -1; s <= 1; s += 2)
			{
				const FVector Tip = Head + Side * (s * HitR * 0.95f) - Heading * (HitR * 0.45f);
				const FVector Vel = -Heading * 80.f + Side * (s * 60.f) + FVector(0, 0, 40.f) + Rng.VRand() * 30.f;
				SpawnParticle(NagaraAstraPool::Energy, Tip, Vel, FVector(0.07f), FVector(0.03f), 0.45f, 0.f, 3.f, 360.f);
			}
			if ((++Count % 3) == 0)
			{
				SpawnParticle(NagaraAstraPool::Gold, Head - Heading * 30.f + Side * Rng.FRandRange(-HitR, HitR), -Heading * 150.f + FVector(0, 0, 60.f),
					FVector(0.06f, 0.025f, 0.025f), FVector(0.04f, 0.02f, 0.02f), 0.35f, -400.f, 2.f, 0.f, NagaraAstraParticleFlags::Stretch);
			}
		}
		PrevHead = Head;

		if (Age >= TravelTime)
		{
			DissolveAge = Age;
			SpawnSparks(NagaraAstraPool::Energy, Head, 14, 200.f, 500.f, 0.3f, 0.5f, 0.08f);
			SpawnSparks(NagaraAstraPool::Gold, Head, 8, 200.f, 500.f, 0.4f, 0.4f);
		}
	}
	else
	{
		// follow-through: the crescent widens and fades out (eased, never pops)
		const float K = FMath::Clamp((Age - DissolveAge) / 0.22f, 0.f, 1.f);
		const FVector Head = HeadAt(TravelTime, &Heading) + Heading * (K * 60.f);
		DrawCrescent(Head, Heading, FMath::InterpEaseIn(1.f, 0.f, K, 2.f) * (1.f + 0.4f * K));
		if (K >= 1.f)
		{
			DrawCrescent(Head, Heading, 0.f);
			bFinished = true;
		}
	}
}

// =====================================================================================================================
// 3. Divine Bastion
// =====================================================================================================================

ANagaraAstra_DivineBastion::ANagaraAstra_DivineBastion()
{
	EnergyCapacity = 100; // motes + shatter shards
	GoldCapacity = 50;
	StoneCapacity = 0;
	RingCapacity = 4;
	LightRadius = 900.f;
	// palette: warm white dome, gold runes (a big translucent dome needs far less emissive)
	EnergyColor = FLinearColor(0.04f, 1.f, 0.38f);   // emerald core (Madhu, 17 Nov)
	GoldColor = FLinearColor(1.f, 0.85f, 0.45f);     // accent: white/gold
	Glow = 2.f;
	Runes = MakeExtraISM(this, Root, TEXT("Runes"));
	BarrierShader = TSoftObjectPtr<UMaterialInterface>(FSoftObjectPath(
		TEXT("/Game/StylizedBarrierShader/Materials/StylizedBarrierShader/MI/MI_BarrierShader_01.MI_BarrierShader_01")));
}

float ANagaraAstra_DivineBastion::DomeRadius() const
{
	return Radius;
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
	DomeMID = nullptr;
	const IConsoleVariable* FabVFX = IConsoleManager::Get().FindConsoleVariable(TEXT("nagara.FabVFX"));
	if ((!FabVFX || FabVFX->GetInt() != 0) && !BarrierShader.IsNull())
	{
		if (UMaterialInterface* Barrier = BarrierShader.LoadSynchronous())
		{
			DomeMID = UMaterialInstanceDynamic::Create(Barrier, this);
			DomeMID->SetVectorParameterValue(TEXT("Barrier Color"), EnergyColor * 1.6f);
			DomeMID->SetVectorParameterValue(TEXT("Edge Color"), GoldColor * 2.f);
			DomeMID->SetVectorParameterValue(TEXT("Smoke Color"), EnergyColor * 0.6f);
			// the preset's secondary tints and refraction turned the hero inside blue-purple (seen 2026-11-30)
			DomeMID->SetScalarParameterValue(TEXT("Barrier Secondary Color"), 0.f);
			DomeMID->SetScalarParameterValue(TEXT("Smoke Secondary Color"), 0.f);
			DomeMID->SetScalarParameterValue(TEXT("Refraction"), 1.f);
		}
	}
	if (!DomeMID)
	{
		DomeMID = MakeMID(ShapeMaterial, EnergyColor, Glow * 0.5f);
	}
	if (DomeMID)
	{
		Shape->SetMaterial(0, DomeMID);
	}
	Shape->SetRelativeLocation(FVector::ZeroVector); // centred on the feet: the visible half is a dome
	Shape->SetRelativeScale3D(FVector(0.01f));
	Shape->SetVisibility(true);

	RuneMID = MakeMID(GoldMaterial, GoldColor, Glow * 0.9f);
	if (RuneMID)
	{
		Runes->SetMaterial(0, RuneMID);
	}
	InitExtraISM(Runes, RuneCount, GetActorLocation(), RuneXf);

	SpawnRing(GetActorLocation(), 20.f, Radius * 1.3f, 0.45f, 8.f);
	SpawnRing(GetActorLocation(), Radius * 0.9f, Radius * 1.0f, Spec.Duration, 3.f, true); // gold base circle for the whole life
	SpawnSparks(NagaraAstraPool::Gold, GetActorLocation() + FVector(0, 0, 40.f), 16, 300.f, 700.f, 1.2f, 0.6f);
	PulseLight(GetActorLocation(), Spec.ImpactFeel.LightIntensity, 0.5f);
	Repel(true);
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
		const float Grow = NagaraAstra::EaseOutBack(Age / GrowTime, 1.2f);
		const float Breathe = 1.f + 0.025f * FMath::Sin(Age * 5.5f);
		Flash = FMath::Max(0.f, Flash - Dt * 4.f);
		const float Scale = Radius * 2.f / 100.f * Grow * Breathe * (1.f + 0.05f * Flash);
		Shape->SetRelativeScale3D(FVector(FMath::Max(Scale, 0.01f)));
		CollapseFrom = Scale;

		// the last 0.7 s flicker warns that the barrier is about to go
		const float Left = Spec.Duration - Age;
		const float Flicker = Left < 0.7f ? 0.65f + 0.35f * FMath::Sin(Age * 30.f) : 1.f;
		if (DomeMID)
		{
			DomeMID->SetScalarParameterValue(TEXT("Glow"), Glow * 0.5f * (1.f + 2.5f * Flash) * Flicker);
			DomeMID->SetScalarParameterValue(TEXT("Total Intensity"), (1.f + 2.5f * Flash) * Flicker);   // the barrier shader's
		}

		// gold rune tiles orbit the warrior
		const float Base = Age * RuneSpin;
		const float RuneGrow = FMath::Clamp(Grow, 0.f, 1.1f);
		for (int32 i = 0; i < RuneXf.Num(); ++i)
		{
			const float A = Base + 360.f * float(i) / float(FMath::Max(RuneXf.Num(), 1));
			const FVector Dir = YawDir(A);
			const float Z = 70.f + 35.f * FMath::Sin(Age * 2.f + float(i));
			RuneXf[i] = FTransform(FRotator(0.f, A, 0.f).Quaternion(), Center + Dir * (Radius * 0.88f * RuneGrow) + FVector(0, 0, Z),
				FVector(0.03f, 0.22f, 0.32f) * RuneGrow * SizeScale);
		}
		Runes->BatchUpdateInstancesTransforms(0, RuneXf, true, true, true);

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
		// collapse: eased shrink while the shards fly
		const float K = FMath::Clamp((Age - ShatterAge) / 0.15f, 0.f, 1.f);
		Shape->SetRelativeScale3D(FVector(FMath::Max(CollapseFrom * FMath::InterpEaseIn(1.f, 0.f, K, 2.f), 0.001f)));
		for (FTransform& X : RuneXf)
		{
			X.SetScale3D(X.GetScale3D() * (1.f - K));
		}
		Runes->BatchUpdateInstancesTransforms(0, RuneXf, true, true, true);
		if (K >= 1.f)
		{
			Shape->SetVisibility(false);
		}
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

	// shards burst from the dome surface
	const int32 N = Budget(40, 10);
	for (int32 i = 0; i < N; ++i)
	{
		FVector Dir = Rng.VRand();
		Dir.Z = FMath::Abs(Dir.Z) * 0.8f + 0.1f;
		Dir.Normalize();
		SpawnParticle(NagaraAstraPool::Energy, Center + Dir * Radius, Dir * Rng.FRandRange(500.f, 900.f) + FVector(0, 0, 150.f),
			FVector(0.16f, 0.11f, 0.02f), FVector(0.1f, 0.07f, 0.02f), Rng.FRandRange(0.7f, 1.0f), -900.f, 1.2f, Rng.FRandRange(500.f, 900.f),
			NagaraAstraParticleFlags::NoGrow, FQuat(Rng.VRand(), Rng.FRandRange(0.f, PI)));
	}
	SpawnSparks(NagaraAstraPool::Gold, Center + FVector(0, 0, 60.f), 20, 400.f, 900.f, 0.4f, 0.6f);
	SpawnRing(Center, Radius * 0.8f, Radius * 1.8f, 0.4f, 8.f);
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
	EnergyCapacity = 150;
	GoldCapacity = 100;
	StoneCapacity = 80;
	RingCapacity = 28;
	LightRadius = 2600.f;
	// palette: blue storm, white lightning
	EnergyColor = FLinearColor(0.04f, 1.f, 0.38f);   // emerald core (Madhu, 17 Nov)
	GoldColor = FLinearColor(0.7f, 0.85f, 1.f);      // accent: blue/white
	Glow = 5.f;
}

void ANagaraAstra_VajraStorm::BeginAstra()
{
	const float R = Spec.Radius * SizeScale;

	// flash dome
	FlashMID = MakeMID(ShapeMaterial, EnergyColor, Glow * 2.f);
	if (FlashMID)
	{
		Shape->SetMaterial(0, FlashMID);
	}
	Shape->SetRelativeScale3D(FVector(0.01f));
	Shape->SetVisibility(true);
	FlashAge = 0.f;

	// the biggest of everything: three rings, rock storm, emerald shards, gold fountain
	SpawnRing(Origin, 40.f, R * 1.15f, 0.55f, 16.f);
	SpawnRing(Origin, 30.f, R * 0.75f, 0.75f, 8.f, true);
	SpawnRing(Origin, 20.f, R * 0.45f, 0.95f, 22.f);
	SpawnChunks(NagaraAstraPool::Stone, Origin, 36, FVector::ZeroVector, 300.f, 900.f, 750.f, 0.1f, 0.26f, 1.6f);
	SpawnSparks(NagaraAstraPool::Energy, Origin + FVector(0, 0, 30.f), 40, 700.f, 1500.f, 0.15f, 0.7f, 0.1f);
	SpawnSparks(NagaraAstraPool::Gold, Origin + FVector(0, 0, 50.f), 30, 500.f, 1200.f, 1.5f, 0.9f);
	PulseLight(Origin, Spec.ImpactFeel.LightIntensity, 0.9f);
	SpawnGroundDecal(Origin, R * 0.7f, float(Aim.Rotation().Yaw));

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

void ANagaraAstra_VajraStorm::Strike(FStrike& S)
{
	S.bDone = true;
	const FVector L = S.Location;
	const float SR = Spec.SecondaryRadius * SizeScale;

	// pillar of light from the sky, gold core, impact ring, sparks, rubble
	SpawnParticle(NagaraAstraPool::Ring, L + FVector(0, 0, 900.f), FVector::ZeroVector, FVector(0.9f, 0.9f, 18.f), FVector(0.3f, 0.3f, 18.f), 0.32f,
		0.f, 0.f, 0.f, NagaraAstraParticleFlags::ThinOut | NagaraAstraParticleFlags::NoGrow);
	SpawnParticle(NagaraAstraPool::Gold, L + FVector(0, 0, 900.f), FVector::ZeroVector, FVector(0.22f, 0.22f, 18.f), FVector(0.1f, 0.1f, 18.f), 0.24f,
		0.f, 0.f, 0.f, NagaraAstraParticleFlags::ThinOut | NagaraAstraParticleFlags::NoGrow);
	SpawnRing(L, 20.f, SR * 1.2f, 0.4f, 10.f);
	SpawnSparks(NagaraAstraPool::Gold, L + FVector(0, 0, 20.f), 10, 400.f, 900.f, 0.8f, 0.5f);
	SpawnSparks(NagaraAstraPool::Energy, L + FVector(0, 0, 20.f), 8, 300.f, 800.f, 0.4f, 0.45f, 0.08f);
	SpawnChunks(NagaraAstraPool::Stone, L, 6, FVector::ZeroVector, 150.f, 400.f, 550.f, 0.06f, 0.14f, 1.f);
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
	const float R = Spec.Radius * SizeScale;

	if (FlashAge >= 0.f)
	{
		FlashAge += Dt;
		const float K = FMath::Clamp(FlashAge / 0.45f, 0.f, 1.f);
		Shape->SetRelativeScale3D(FVector(FMath::Max(R * 1.2f * 2.f / 100.f * FMath::InterpEaseOut(0.f, 1.f, K, 3.f), 0.01f)));
		if (FlashMID)
		{
			FlashMID->SetScalarParameterValue(TEXT("Glow"), Glow * 2.f * FMath::Square(1.f - K));
		}
		if (K >= 1.f)
		{
			Shape->SetVisibility(false);
			FlashAge = -1.f;
		}
	}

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
			SpawnRing(S.Location, SR * 0.25f, SR, TelegraphTime + 0.1f, 4.f, true);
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
	return FlashAge < 0.f && (!C || C->GetEmpoweredRemaining() <= 0.f);
}
