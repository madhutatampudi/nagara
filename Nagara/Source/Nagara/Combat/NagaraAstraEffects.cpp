// NAGARA - the four Astra effect actors.

#include "NagaraAstraEffects.h"
#include "NagaraMonsoonBeast.h"
#include "NagaraSwordStyle.h"
#include "NagaraGameUserSettings.h"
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
#include "Camera/PlayerCameraManager.h"
#include "GameFramework/Character.h"
#include "GameFramework/PlayerController.h"
#include "GameFramework/ProjectileMovementComponent.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "UObject/ConstructorHelpers.h"

namespace
{
	// Shared transient, collision-free volume effects. All materials live on the
	// meshes and the constructor references keep asset loads off the cast frame.
	UStaticMeshComponent* MakeVolume(AActor* Owner, UStaticMesh* Mesh)
	{
		if (!Mesh) { return nullptr; }
		UStaticMeshComponent* Part = NewObject<UStaticMeshComponent>(Owner);
		Part->SetStaticMesh(Mesh);
		Part->SetCollisionEnabled(ECollisionEnabled::NoCollision);
		Part->SetGenerateOverlapEvents(false);
		Part->SetCanEverAffectNavigation(false);
		Part->SetCastShadow(false);
		Part->SetReceivesDecals(false);
		Part->SetupAttachment(Owner->GetRootComponent());
		Part->SetAbsolute(true, true, true);
		for (int32 I=0; I<Part->GetNumMaterials(); ++I)
		{
			if (auto* MID=Part->CreateDynamicMaterialInstance(I)) { MID->SetScalarParameterValue(TEXT("Life"),0.f); }
		}
		Part->RegisterComponent();
		return Part;
	}

	void VolumeLight(UStaticMeshComponent* Part, float Life, float Glow)
	{
		for (int32 I=0; I<Part->GetNumMaterials(); ++I)
		{
			if (auto* MID=Cast<UMaterialInstanceDynamic>(Part->GetMaterial(I)))
			{
				MID->SetScalarParameterValue(TEXT("Life"),Life);
				MID->SetScalarParameterValue(TEXT("Glow"),Glow);
			}
		}
	}

	// the painted water's light on screen: Codex's boards are bright against a dark ground, and the world is not dark
	constexpr float WaterLight = 2.f;
	// the Storm's beast stands in the same place at the end of the wind-up and at the blow, so one picture runs through both
	constexpr float BeastHeight = 600.f, BeastPush = 620.f, BeastSide = -330.f, BeastHandOver = 0.62f, StrideRate = 1.45f;

	// Codex's 3D water, armour and running beast (2026-12-17). The owner chose the painted look; 1 brings the volumes back in World 1.
	TAutoConsoleVariable<int32> CVarAstraVolumes(TEXT("nagara.AstraVolumes"), 0, TEXT("Astras in World 1: 0 = painted layers (default), 1 = 3D volumes"));
	bool UseVolumes(const AActor* Who)
	{
		return CVarAstraVolumes.GetValueOnGameThread() != 0 && NagaraSwordStyle::InWorldOne(Who);
	}

	bool FullMotion()
	{
		const auto* Settings = UNagaraGameUserSettings::Get();
		return !Settings || !Settings->bReduceMotion;
	}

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

	/** River water: deep viridian under white foam (the ink material lifts the pale core towards white) */
	const FLinearColor RiverGreen(0.008f, 0.22f, 0.115f, 1.f);
	const FLinearColor WetGround(0.045f, 0.085f, 0.07f, 1.f);
	const FLinearColor LeafBrown(0.62f, 0.20f, 0.035f);
}

// =====================================================================================================================
// 1. Vajra Breaker
// =====================================================================================================================

ANagaraAstra_VajraBreaker::ANagaraAstra_VajraBreaker()
{
	EnergyCapacity = 40;
	GoldCapacity = 110;
	StoneCapacity = 80;
	RingCapacity = 6;
	SmokeCapacity = 60;
	LightRadius = 1800.f;
	LightGain = 0.3f;
	EnergyColor = FLinearColor(0.03f, 0.78f, 0.32f);
	GoldColor = FLinearColor(0.86f, 0.9f, 0.88f);         // torn air
	CrownColor = FLinearColor(0.17f, 0.13f, 0.09f, 0.35f);  // dust, pale at its torn edge
	SmokeColor = FLinearColor(0.16f, 0.125f, 0.085f);      // and hanging
	Glow = 2.f;
	Shape->SetStaticMesh(FXMesh(TEXT("SM_FX_Dart")));
	DustArt = MorphArt(TEXT("Dust"), TEXT("DustRing"), TEXT("DustRing"));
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

	// the slam: the dart leaves the blade, the air and the dust thrown open behind it
	SpawnMark(CrackTex, Feet + Aim * 120.f, 260.f * SizeScale, AimYaw, 2.2f, 0.1f, 1.4f, FLinearColor(0.10f, 0.075f, 0.05f), 0.6f);
	SpawnRing(Feet + Aim * 120.f, 60.f, Spec.Radius * 1.3f * SizeScale, 0.55f, 120.f, true);
	SpawnRing(Feet + Aim * 120.f, 90.f, Spec.Radius * 2.2f * SizeScale, 0.7f, 75.f, true);
	SpawnChunks(NagaraAstraPool::Stone, Feet + Aim * 80.f, 16, Aim, 150.f, 520.f, 700.f, 0.08f, 0.26f, 1.4f);
	SpawnSmoke(Feet + Aim * 150.f, 10, Aim, 420.f, 45.f, 130.f, 1.f);
	PulseLight(Feet + Aim * 210.f, 5000.f, 0.4f);

	FrontMID = MakeMID(ObsidianMaterial, FLinearColor(1.f, 0.48f, 0.09f), InkGlow * 1.3f);
	Shape->SetMaterial(0, FrontMID);
	Shape->SetMaterial(1, MakeMID(ObsidianMaterial, EnergyColor, InkGlow * 2.f));
	Shape->SetVisibility(true);
}

void ANagaraAstra_VajraBreaker::TickAstra(float Dt)
{
	const float U = FMath::Clamp(Age / FMath::Max(WaveTime, 0.01f), 0.f, 1.f);
	Front = Range * FMath::InterpEaseOut(0.f, 1.f, U, 1.6f);
	const FVector Feet = Origin;

	const float HalfWidth = FMath::Max(Spec.Radius * 0.8f, Front * FMath::Tan(FMath::DegreesToRadians(Spec.ConeDegrees * 0.5f)));
	const FVector Side = RightOf(Aim);
	const FVector Head = Feet + Aim * Front;
	const FVector Nose = FVector(Head.X, Head.Y, GroundZ(Head) + FMath::Lerp(165.f, 105.f, U)) + Side * (85.f * (1.f - U));
	Shape->SetWorldTransform(FTransform(FRotator(0.f, float(Aim.Rotation().Yaw), Age * 900.f), Nose, FVector(3.2f, 4.5f, 4.5f) * SizeScale * FMath::Clamp(Age / 0.05f, 0.3f, 1.f)));
	if (U >= 1.f && Shape->IsVisible())
	{
		// it bursts: two broken rings of dust, one inside the other, and the stone between them
		Shape->SetVisibility(false);
		const FVector At(Head.X, Head.Y, Nose.Z - 105.f);
		if (UseVolumes(this))
		{
			// A ground-hugging radial spray instead of an upright blast card.
			const int32 Count = Budget(FullMotion() ? 26 : 10, 0);
			for (int32 I=0; I<Count; ++I)
			{
				const FVector D = YawDir(I * 137.508f);
				SpawnParticle(NagaraAstraPool::Gold,At + D*32.f + FVector(0,0,8), D*Rng.FRandRange(220.f,665.f)+FVector(0,0,Rng.FRandRange(110.f,410.f)),
					FVector(.10,.018,.018),FVector(.012),.6f,-960.f,1.25f,0.f,NagaraAstraParticleFlags::Stretch);
			}
		}
		else
		{
			SpawnMorph(DustArt, At - FVector(0, 0, 40.f), 620.f * SizeScale, 1.3f, 0.03f, 0.75f, 2.6f, 0.24f, 1.05f);
		}
		SpawnRing(At, 60.f, 330.f * SizeScale, 0.7f, 90.f, true);
		SpawnChunks(NagaraAstraPool::Stone, Nose, 16, -Aim, 150.f, 620.f, 420.f, 0.06f, 0.2f, 1.3f);
		SpawnSmoke(At, 8, FVector::ZeroVector, 380.f, 60.f, 190.f, 1.2f);
		PulseLight(Nose, 9000.f, 0.3f);
	}

	// behind it: long white threads of air, and along the cone dust and stone jump out of the ground
	while (LastEmit + EmitSpacing <= Front)
	{
		LastEmit += EmitSpacing;
		const float K = LastEmit / Range;
		const FVector Mid = Feet + Aim * LastEmit;
		const float Floor = GroundZ(Mid);
		const float Spread = FMath::Min(HalfWidth, 60.f + LastEmit * 0.4f);
		for (int32 k = 0; k < 4; ++k)
		{
			const float Ang = Rng.FRandRange(0.f, 2.f * PI), R = Rng.FRandRange(6.f, 34.f);
			SpawnParticle(NagaraAstraPool::Gold, FVector(Mid.X, Mid.Y, Floor + FMath::Lerp(165.f, 105.f, K)) + Side * (85.f * (1.f - K) + R * FMath::Cos(Ang)) + FVector(0, 0, R * FMath::Sin(Ang)), Aim * 190.f + Side * (30.f * FMath::Cos(Ang)),
				FVector(1.3f, 0.02f, 0.02f), FVector(2.2f, 0.006f, 0.006f), Rng.FRandRange(0.3f, 0.55f), 0.f, 1.5f, 0.f, NagaraAstraParticleFlags::Stretch | NagaraAstraParticleFlags::NoGrow);
		}
		for (int32 k = -1; k <= 1; ++k)
		{
			const FVector At = FVector(Mid.X, Mid.Y, Floor) + Side * (k * Spread * Rng.FRandRange(0.55f, 1.f));
			SpawnChunks(NagaraAstraPool::Stone, At, 1, Aim + Side * (k * 0.6f), 100.f, 380.f, 560.f, 0.06f, 0.17f, 1.f);
			SpawnSmoke(At, 1, Aim + Side * (k * 0.6f), 260.f, 40.f, 120.f * (0.7f + K), 0.9f, 20.f);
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
			if (bFirstFighter)
			{
				SpawnMorph(DustArt, C.Location - FVector(0, 0, 130.f), 260.f, 0.7f, 0.03f, 0.45f, 2.6f, 0.16f, 0.5f);
			}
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
	GoldCapacity = 70;
	StoneCapacity = 24;
	RingCapacity = 6;
	SmokeCapacity = 48;
	LightRadius = 1100.f;
	LightGain = 0.3f;
	EnergyColor = FLinearColor(0.04f, 1.f, 0.38f);   // emerald core (Madhu, 17 Nov)
	GoldColor = FLinearColor(0.85f, 1.f, 0.92f);     // accent: white water
	CrownColor = RiverGreen;
	SmokeColor = FLinearColor(0.05f, 0.11f, 0.09f);  // spray hanging in the air
	StoneColor = LeafBrown;
	Glow = 4.5f;
	StonePool->SetStaticMesh(FXMesh(TEXT("SM_FX_Leaf")));
	WaveArt = MorphArt(TEXT("Wave"), TEXT("Curl"), TEXT("Wave"));
	static ConstructorHelpers::FObjectFinder<UStaticMesh> Curl(TEXT("/Game/World1/Monsoon/SM_W1_Billow.SM_W1_Billow"));
	BillowMesh = Curl.Object;
	SeamArt = MorphArt(TEXT("Seam"), TEXT("Seam"), TEXT("Seam"));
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

FVector ANagaraAstra_SerpentsReach::FloorAt(float T) const
{
	// the hit path, laid on the ground it passes over
	FVector P = HeadAt(FMath::Clamp(T, 0.f, TravelTime));
	const float G = FMath::Clamp(T / FMath::Max(TravelTime, 0.01f), 0.f, 1.f) * (Ground.Num() - 1);
	const int32 i = FMath::Min(int32(G), Ground.Num() - 2);
	P.Z = FMath::Lerp(Ground[i], Ground[i + 1], G - i);
	return P;
}

void ANagaraAstra_SerpentsReach::DrawWaves()
{
	// the painted face of each wave rides at the front: one sheet, a low curl that swells into the tall breaker and is pulled up where the two meet
	const float Go = FMath::Clamp(Age / TravelTime, 0.f, 1.f);
	if (Billows.Num() == 2)
	{
		FVector Heading;
		HeadAt(FMath::Min(Age, TravelTime),&Heading);
		const float Rise = FMath::SmoothStep(0.f,.42f,Go);
		const float Fold = FMath::SmoothStep(.72f,1.f,Go);
		const float Life = FMath::SmoothStep(0.f,.09f,Go) * (1.f-FMath::SmoothStep(.92f,1.f,Go));
		for (int32 K=0; K<2; ++K)
		{
			const float Side = K == 0 ? -1.f : 1.f;
			const FVector RootAt = FloorAt(Age) + RightOf(Heading)*Side*(225.f*(1.f-Fold)+24.f)*SizeScale;
			const float Tall = (.34f+.78f*Rise)*(1.f-.25f*Fold);
			const FVector Scale(1.1f,-Side*.96f,Tall);
			const FRotator Turn(0.,Heading.Rotation().Yaw,Side*Fold*26.f);
			Billows[K]->SetWorldTransform(FTransform(Turn,RootAt,Scale*SizeScale));
			VolumeLight(Billows[K],Life,1.f+.3f*Fold);
		}
		return;
	}
	const FVector Side = RightOf(Aim);
	for (int32 k = 0; k < 2; ++k)
	{
		if (FPaint* Wave = FindPaint(Waves[k]))
		{
			const float S = k == 0 ? -1.f : 1.f;
			const float Gap = FMath::Lerp(170.f, 0.f, FMath::Square(Go)) * SizeScale;
			Wave->Foot = FloorAt(Age) + Side * S * (Gap + Wave->Height * Wave->Aspect * 0.42f) - FVector(0, 0, 12.f);
			Wave->Toward = Side * -S;
			Wave->Morph = FMath::SmoothStep(0.06f, 0.48f, Go);
			Wave->SwingD = FMath::SmoothStep(0.80f, 1.f, Go);
			Wave->SwingC = 0.8f * FMath::SmoothStep(0.45f, 0.75f, Go) * (1.f - Wave->SwingD);
		}
	}
}

void ANagaraAstra_SerpentsReach::BeginAstra()
{
	TravelTime = Spec.Range * SizeScale / FMath::Max(Spec.Speed, 1.f);
	Ground.SetNum(17);
	for (int32 i = 0; i < Ground.Num(); ++i)
	{
		Ground[i] = GroundZ(HeadAt(TravelTime * i / (Ground.Num() - 1)));
	}
	if (BillowMesh && UseVolumes(this))
	{
		for (int32 K=0; K<2; ++K) 
		{
			UStaticMeshComponent* Wave = MakeVolume(this,BillowMesh);
			Wave->SetRenderCustomDepth(true); // M_W1_Tide draws only the nearest surface
			Billows.Add(Wave);
		}
	}
	else for (int32& Id : Waves)
	{
		FPaint* Wave = SpawnMorph(WaveArt, Origin, 540.f * SizeScale, TravelTime + 0.2f, 0.05f, 0.2f, WaterLight);
		Id = Wave ? Wave->Id : 0;
		if (Wave) { Wave->Grow = 0.55f; Wave->Morph = 0.f; }
	}
	PrevHead = HeadAt(0.f);
	SpawnSparks(NagaraAstraPool::Gold, PrevHead + Aim * 60.f, 14, 350.f, 900.f, 0.2f, 0.4f, 0.05f);
	SpawnRing(Origin, 30.f, 170.f, 0.45f, 70.f, true);
	PulseLight(PrevHead, Spec.ImpactFeel.LightIntensity * 0.3f, TravelTime + 0.3f);
}

void ANagaraAstra_SerpentsReach::TickAstra(float Dt)
{
	DrawWaves();
	if (bFinished)
	{
		return;
	}
	// drops torn off the two crests the whole way
	for (SprayCarry += Dt * float(Budget(70, 16)); SprayCarry >= 1.f; SprayCarry -= 1.f)
	{
		if (const FPaint* Wave = FindPaint(Waves[Rng.RandRange(0, 1)]); Wave && Wave->Morph > 0.3f)
		{
			SpawnSpray(*Wave, FVector2f(0.35f, 0.18f), FVector2f(0.95f, 0.3f), 1, 260.f, 330.f);
		}
	}
	FVector Heading = Aim;
	if (!bClosed)
	{
		const float T = FMath::Min(Age, TravelTime);
		FVector Head = HeadAt(T, &Heading);
		Head.Z = FloorAt(T).Z + Height;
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
				SpawnSparks(NagaraAstraPool::Gold, At, 14, 300.f, 900.f, 0.5f, 0.45f, 0.05f);
				SpawnRing(At - FVector(0, 0, Height), 20.f, 110.f, 0.45f, 150.f, true);
			}
		}

		// spray thrown off both crests, and leaves the river picked up
		TrailCarry += float(FVector::Dist2D(PrevHead, Head));
		while (TrailCarry >= 130.f)
		{
			TrailCarry -= 130.f;
			const FVector Foot(Head.X, Head.Y, Head.Z - Height);
			for (int32 k = -1; k <= 1; k += 2)
			{
				if (Billows.Num())
				{
					const FVector Edge = Foot + RightOf(Heading)*(k*165.f);
					SpawnSparks(NagaraAstraPool::Gold, Edge + FVector(0,0,75), 4, 140.f, 470.f, 1.3f,.52f,.028f);
				}
				// white water left standing for a moment where each wave has passed
				if (FPaint* Wake = SpawnMorph(SplashArt, Foot + RightOf(Aim) * (k * Rng.FRandRange(200.f, 280.f)) - FVector(0, 0, 14.f), Rng.FRandRange(130.f, 190.f), 0.7f, 0.03f, 0.4f, WaterLight, 0.16f, 0.5f))
				{
					Wake->Toward = RightOf(Aim) * float(-k);
				}
				SpawnSparks(NagaraAstraPool::Gold, Foot + RightOf(Heading) * (k * Spec.Radius * 0.8f) + FVector(0, 0, 110.f), 2, 120.f, 420.f, 1.f, 0.55f, 0.035f);
			}
			const float S = Rng.FRandRange(0.14f, 0.22f);
			SpawnParticle(NagaraAstraPool::Stone, Head + Rng.VRand() * 60.f, Heading * 500.f + Rng.VRand() * 160.f + FVector(0, 0, 260.f), FVector(S), FVector(S), 1.5f,
				-420.f, 1.8f, Rng.FRandRange(200.f, 520.f));
		}
		PrevHead = Head;
		bClosed = Age >= TravelTime;
		if (bClosed)
		{
			// the two waves meet: everything goes up in one thin white seam, and the water falls away round it
			const FVector At = FloorAt(TravelTime);
			if (Billows.Num())
			{
				for (UStaticMeshComponent* Part : Billows) { Part->SetVisibility(false); }
				SpawnSparks(NagaraAstraPool::Gold,At + FVector(0,0,135),16,460.f,940.f,3.f,.85f,.05f);
			}
			else
			{
				SpawnMorph(SeamArt, At - FVector(0, 0, 20.f), 640.f * SizeScale, 1.35f, 0.03f, 0.6f, WaterLight, 0.26f, 0.85f);
			}
			SpawnRing(At, 45.f, 210.f * SizeScale, 0.8f, 130.f, true);
			SpawnRing(At, 60.f, 330.f * SizeScale, 0.85f, 70.f, true);
			SpawnMark(RippleTex, At, 360.f * SizeScale, Rng.FRandRange(0.f, 360.f), 2.2f, 0.15f, 1.5f, WetGround, 0.4f);
			SpawnSparks(NagaraAstraPool::Gold, At + FVector(0, 0, 60.f), 22, 350.f, 1000.f, 1.6f, 0.8f, 0.045f);
			for (int32 k = 0; k < 8; ++k)
			{
				const float S = Rng.FRandRange(0.15f, 0.24f);
				SpawnParticle(NagaraAstraPool::Stone, At + FVector(0, 0, 80.f), YawDir(Rng.FRandRange(0.f, 360.f)) * Rng.FRandRange(150.f, 420.f) + FVector(0, 0, Rng.FRandRange(350.f, 700.f)),
					FVector(S), FVector(S), 1.8f, -480.f, 1.6f, Rng.FRandRange(200.f, 520.f));
			}
			PulseLight(At, Spec.ImpactFeel.LightIntensity, 0.4f);
		}
		return;
	}
	bFinished = true;
}

// =====================================================================================================================
// 3. Divine Bastion
// =====================================================================================================================

ANagaraAstra_DivineBastion::ANagaraAstra_DivineBastion()
{
	EnergyCapacity = 50;
	GoldCapacity = 70;
	StoneCapacity = 0;
	RingCapacity = 4;
	SmokeCapacity = 24;
	BoltCapacity = 48;                               // loose threads
	LightRadius = 900.f;
	LightGain = 0.3f;
	EnergyColor = FLinearColor(0.04f, 1.f, 0.38f);   // emerald core (Madhu, 17 Nov)
	GoldColor = FLinearColor(1.f, 0.52f, 0.10f);     // gold thread
	Glow = 2.f;
	BoltPool->SetStaticMesh(FXMesh(TEXT("SM_FX_Strand")));
	static ConstructorHelpers::FObjectFinder<UStaticMesh> Plate(TEXT("/Game/World1/Monsoon/SM_W1_Cuirass.SM_W1_Cuirass"));
	static ConstructorHelpers::FObjectFinder<UStaticMesh> Crest(TEXT("/Game/World1/Monsoon/SM_W1_Aegis.SM_W1_Aegis"));
	ArmorMesh = Plate.Object;
	HaloMesh = Crest.Object;
	ChestMesh = FXMesh(TEXT("SM_FX_CoatChest"));
	SkirtMesh = FXMesh(TEXT("SM_FX_CoatSkirt"));
	SleeveUpperMesh = FXMesh(TEXT("SM_FX_SleeveUpper"));
	SleeveLowerMesh = FXMesh(TEXT("SM_FX_SleeveLower"));
	ThreadsArt = MorphArt(TEXT("Threads"), TEXT("Threads"), TEXT("Threads"));
	ButtonArt = MorphArt(TEXT("Button"), TEXT("Button"), TEXT("Button"));
	ClothPaint = PaintTex(TEXT("CoatCloth"));
	SleevePaint = PaintTex(TEXT("CoatSleeve"));
	PrimaryActorTick.TickGroup = TG_PostUpdateWork;   // after the pose: the coat sits on this frame's bones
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
	if (UseVolumes(this))
	{
		Armor = MakeVolume(this,ArmorMesh);
		Halo = MakeVolume(this,HaloMesh);
	}
	MakeCoat();
	if (FPaint* Threads = Armor ? nullptr : SpawnMorph(ThreadsArt, GetActorLocation(), 175.f, Spec.Duration + 0.5f, 0.12f, 0.45f, 2.4f, 0.5f))
	{
		ThreadsId = Threads->Id;
	}
	if (UMaterialInstanceDynamic* MID = Cast<UMaterialInstanceDynamic>(BoltPool->GetMaterial(0)))
	{
		MID->SetVectorParameterValue(TEXT("Color"), GoldColor);
		MID->SetScalarParameterValue(TEXT("Glow"), ThreadGlow);
		MID->SetScalarParameterValue(TEXT("PanU"), 0.f);
		MID->SetScalarParameterValue(TEXT("Core"), 0.3f);
	}
	SpawnMark(SealTex, GetActorLocation(), Radius * 1.1f, 0.f, Spec.Duration + 0.35f, 0.35f, 0.4f, GoldColor, InkGlow * 0.6f, 22.f, Root);
	SpawnSparks(NagaraAstraPool::Gold, GetActorLocation() + FVector(0, 0, 40.f), 16, 300.f, 700.f, 1.2f, 0.6f, 0.05f);
	PulseLight(GetActorLocation(), Spec.ImpactFeel.LightIntensity * 0.2f, 0.5f);
	Repel(true);
}

void ANagaraAstra_DivineBastion::MakeCoat()
{
	UStaticMesh* const Meshes[] = { ChestMesh, SkirtMesh, SleeveUpperMesh, SleeveUpperMesh, SleeveLowerMesh, SleeveLowerMesh };
	const ACharacter* Who = Cast<ACharacter>(Combat.IsValid() ? Combat->GetOwner() : nullptr);
	if (!Who || !Who->GetMesh() || !PaintMaterial)
	{
		return;
	}
	for (const TCHAR* Bone : { TEXT("pelvis"), TEXT("upperarm_l"), TEXT("upperarm_r"), TEXT("lowerarm_l"), TEXT("lowerarm_r"), TEXT("hand_l"), TEXT("hand_r") })
	{
		if (!Who->GetMesh()->DoesSocketExist(Bone))
		{
			return;   // not a body this coat can be worn by
		}
	}
	for (int32 i = 0; i < UE_ARRAY_COUNT(Meshes); ++i)
	{
		UStaticMeshComponent* Comp = NewObject<UStaticMeshComponent>(this);
		Comp->SetStaticMesh(Meshes[i]);
		Comp->SetCollisionEnabled(ECollisionEnabled::NoCollision);
		Comp->SetGenerateOverlapEvents(false);
		Comp->SetCanEverAffectNavigation(false);
		Comp->SetCastShadow(false);
		Comp->SetReceivesDecals(false);
		Comp->SetUsingAbsoluteLocation(true);
		Comp->SetUsingAbsoluteRotation(true);
		Comp->SetUsingAbsoluteScale(true);
		UMaterialInstanceDynamic* MID = MakeMID(PaintMaterial, EnergyColor, 1.f, i < 2 ? ClothPaint : SleevePaint);
		MID->SetScalarParameterValue(TEXT("Reveal"), 0.85f);   // sewn from the collar down
		MID->SetScalarParameterValue(TEXT("Life"), 0.f);
		Comp->SetMaterial(0, MID);
		Comp->SetupAttachment(Root);
		Comp->RegisterComponent();
		CoatParts.Add(Comp);
	}
	UpdateCoat(0.f);
}

void ANagaraAstra_DivineBastion::UpdateCoat(float Dt)
{
	const ACharacter* Who = Cast<ACharacter>(Combat.IsValid() ? Combat->GetOwner() : nullptr);
	if (!Who || CoatParts.Num() < 6)
	{
		return;
	}
	const USkeletalMeshComponent* Body = Who->GetMesh();
	const auto Bone = [Body](const TCHAR* Name) { return Body->GetSocketLocation(Name); };
	const FVector Hips = Bone(TEXT("pelvis"));
	const FVector Arm[2] = { Bone(TEXT("upperarm_l")), Bone(TEXT("upperarm_r")) };
	const FVector Elbow[2] = { Bone(TEXT("lowerarm_l")), Bone(TEXT("lowerarm_r")) };
	const FVector Hand[2] = { Bone(TEXT("hand_l")), Bone(TEXT("hand_r")) };
	const FVector Back = (Arm[0] + Arm[1]) * 0.5f - Hips;
	const FVector Up = Back.GetSafeNormal(UE_SMALL_NUMBER, FVector::UpVector);
	const FVector Front = ((Arm[1] - Arm[0]) ^ Up).GetSafeNormal(UE_SMALL_NUMBER, Who->GetActorForwardVector());

	// breaking, the pieces fly off the body as they burn away
	const float Gone = bShattered ? FMath::Clamp((Age - ShatterAge) / 0.4f, 0.f, 1.f) : 0.f;
	const float Loose = CoatFit * (1.f + 0.03f * Flash + 0.45f * Gone);

	// the skirt trails behind a run and never hangs quite still
	Sway = FMath::VInterpTo(Sway, Who->GetVelocity().GetClampedToMaxSize(700.f) * 0.0007f, Dt, 6.f);
	const FVector Hang = (FVector::UpVector + FVector(Sway.X, Sway.Y, 0.f) + Who->GetActorRightVector() * 0.025f * FMath::Sin(Age * 2.6f)).GetSafeNormal();
	const float Drop = FMath::Clamp((Hips.Z - (Who->GetActorLocation().Z - Who->GetSimpleCollisionHalfHeight()) - 6.f) / 100.f, 0.5f, 1.2f);

	CoatParts[0]->SetWorldTransform(FTransform(FRotationMatrix::MakeFromZX(Up, Front).ToQuat(), Hips, FVector(Loose, Loose, FMath::Clamp(Back.Size() / 50.f, 0.6f, 1.4f))));
	CoatParts[1]->SetWorldTransform(FTransform(FRotationMatrix::MakeFromZX(Hang, Front).ToQuat(), Hips, FVector(Loose, Loose, Drop)));
	for (int32 i = 0; i < 2; ++i)
	{
		const FVector Upper = Elbow[i] - Arm[i];
		const FVector Lower = Hand[i] - Elbow[i];
		CoatParts[2 + i]->SetWorldTransform(FTransform(FRotationMatrix::MakeFromXZ(Upper, Up).ToQuat(), Arm[i], FVector(Upper.Size() / 100.f, Loose, Loose)));
		CoatParts[4 + i]->SetWorldTransform(FTransform(FRotationMatrix::MakeFromXZ(Lower, Up).ToQuat(), Elbow[i], FVector(Lower.Size() / 100.f, Loose, Loose)));
	}

	// the threads are held at his chest and stream out past his side
	if (FPaint* Threads = FindPaint(ThreadsId))
	{
		const float Wave = FullMotion() ? 1.f : 0.3f;
		Threads->Foot = Hips + Back * 0.62f - FVector(0, 0, Threads->Height * 0.65f);
		Threads->Side = Threads->Height * Threads->Aspect * 0.5f;
		Threads->SwingC = Wave * FMath::Sin(Age * 4.3f) * (1.f + Flash);
		Threads->SwingD = Wave * FMath::Sin(Age * 2.9f + 1.f);
		Threads->End = Gone;
	}

	// the last 0.7 s flicker warns that the barrier is about to go
	const float Flicker = !bShattered && Spec.Duration - Age < 0.7f ? 0.65f + 0.35f * FMath::Sin(Age * 30.f) : 1.f;
	const float Sewn = FMath::Clamp(Age / FMath::Max(GrowTime * 1.8f, 0.05f), 0.f, 1.f);
	if (Armor && Halo)
	{
		const float Open = FMath::SmoothStep(0.f,1.f,Sewn);
		const FQuat Frame = FRotationMatrix::MakeFromZX(Up,Front).ToQuat();
		const float Width = Loose * (1.15f-.15f*Open);
		Armor->SetWorldTransform(FTransform(Frame,Hips,FVector(Width,Width,Back.Size()/49.)));
		VolumeLight(Armor, Open*(1.f-Gone), 1.1f + Flash*1.3f);
		const float Spin = FullMotion() ? 14.f*Age + 18.f*Gone : 0.f;
		const FQuat Motif = FRotationMatrix::MakeFromZX(-Front, Up).ToQuat() * FQuat(FVector::UpVector,FMath::DegreesToRadians(Spin));
		const float Breath = FullMotion() ? .022f*FMath::Sin(Age*3.8f) : 0.f;
		Halo->SetWorldTransform(FTransform(Motif,Hips+Back*.82-Front*(35.f+Gone*30.f),
			FVector(.48f+.38f*Open+.13f*Flash+Breath+.36f*Gone)));
		VolumeLight(Halo,.68f*Open*(1.f-Gone),.86f+Flash);
	}
	for (const TObjectPtr<UStaticMeshComponent>& PartPtr : CoatParts)
	{
		UStaticMeshComponent* Part = PartPtr.Get();
		if (UMaterialInstanceDynamic* MID = Cast<UMaterialInstanceDynamic>(Part->GetMaterial(0)))
		{
			const float Weight = (Armor && Part == CoatParts[0]) ? .42f : 1.f;
			MID->SetScalarParameterValue(TEXT("Life"), Weight * FMath::Min(Sewn, 1.f - Gone));
			MID->SetScalarParameterValue(TEXT("Glow"), (1.2f + 1.6f * Flash) * Flicker);
			MID->SetScalarParameterValue(TEXT("Wobble"), 0.004f + 0.015f * Flash);
		}
	}
}

void ANagaraAstra_DivineBastion::LooseThreads(const FVector& At, int32 Num, const FVector& Dir, float Speed, float Length, float Life)
{
	const APlayerController* Viewer = GetWorld()->GetFirstPlayerController();
	if (Viewer && Viewer->PlayerCameraManager && FVector::DistSquared(Viewer->PlayerCameraManager->GetCameraLocation(), At + Dir * 150.f) < FMath::Square(260.f))
	{
		return; // a thread across the lens hides the fight
	}
	Num = Budget(Num);
	for (int32 i = 0; i < Num; ++i)
	{
		const FVector Out = (Dir + Rng.VRand() * 0.6f + FVector(0, 0, 0.35f)).GetSafeNormal();
		const float L = Length * Rng.FRandRange(0.6f, 1.2f) / 100.f;
		SpawnParticle(NagaraAstraPool::Bolt, At + Rng.VRand() * 25.f, Out * Speed * Rng.FRandRange(0.6f, 1.2f), FVector(L * 0.5f, L * 0.5f, L), FVector(L * 1.1f, L * 1.1f, L * 0.8f),
			Life * Rng.FRandRange(0.7f, 1.2f), -90.f, 3.2f, Rng.FRandRange(40.f, 150.f), NagaraAstraParticleFlags::NoGrow, FRotationMatrix::MakeFromZ(Out).ToQuat());
	}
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
	UpdateCoat(Dt);
	if (!bShattered)
	{
		if (Age >= Spec.Duration)
		{
			Shatter();
			return;
		}
		Flash = FMath::Max(0.f, Flash - Dt * 4.f);

		// motes drift up inside the dome
		MoteCarry += Dt * float(Budget(10, 4));
		while (MoteCarry >= 1.f)
		{
			MoteCarry -= 1.f;
			const FVector P = Center + YawDir(Rng.FRandRange(0.f, 360.f)) * (Radius * Rng.FRandRange(0.5f, 0.95f)) + FVector(0, 0, Rng.FRandRange(5.f, 40.f));
			SpawnParticle(NagaraAstraPool::Gold, P, FVector(0, 0, Rng.FRandRange(60.f, 130.f)), FVector(0.03f), FVector(0.012f), 0.9f, 0.f, 0.5f, 200.f);
		}

		RepelCarry += Dt;
		const float Step = 1.f / FMath::Max(RepelRate, 1.f);
		if (RepelCarry >= Step)
		{
			RepelCarry = FMath::Fmod(RepelCarry, Step);
			Repel(false);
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
	LooseThreads(P, 3, (From - Center).GetSafeNormal(), 320.f, 90.f, 0.6f);   // the blow pulls a few threads out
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

	// the seams give: the cloth bursts off the body (UpdateCoat) and its threads fly
	for (int32 k = 0; k < 8; ++k)
	{
		const FVector Dir = YawDir(k * 45.f);
		LooseThreads(Center + Dir * 60.f + FVector(0, 0, Rng.FRandRange(60.f, 260.f)), 3, Dir, 560.f, 130.f, 1.2f);
	}
	SpawnSparks(NagaraAstraPool::Gold, Center + FVector(0, 0, 90.f), 34, 400.f, 1100.f, 0.4f, 0.7f, 0.04f);
	if (FPaint* Threads = FindPaint(ThreadsId))
	{
		Threads->Life = Threads->Age + 0.45f;
		Threads->Out = 0.4f;
	}
	if (FPaint* Button = Armor ? nullptr : SpawnMorph(ButtonArt, Center, 190.f, 1.7f, 0.1f, 0.7f, 2.4f, 0.4f))
	{
		// one button, hanging on the last thread
		Button->Side = 95.f;
		Button->SwingC = FullMotion() ? 1.f : 0.f;
	}
	PulseLight(Center, Spec.ImpactFeel.LightIntensity * 0.25f, 0.45f);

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
	GoldCapacity = 200;                              // white water and the rain
	StoneCapacity = 80;
	RingCapacity = 24;
	SmokeCapacity = 90;
	BoltCapacity = 24;
	LightRadius = 2600.f;
	LightGain = 0.3f;
	// palette: blue storm, white lightning
	EnergyColor = FLinearColor(0.04f, 1.f, 0.38f);   // emerald core (Madhu, 17 Nov)
	GoldColor = FLinearColor(0.7f, 0.85f, 1.f);      // accent: blue/white
	CrownColor = RiverGreen;
	SmokeColor = FLinearColor(0.10f, 0.15f, 0.13f);  // mist
	Glow = 5.f;
	BeastArt = MorphArt(TEXT("Beast"), TEXT("ElephantForm"), TEXT("Elephant"));
}

void ANagaraAstra_VajraStorm::BeginAstra()
{
	const float R = Spec.Radius * SizeScale;

	// the slam: one bolt down the blade, and the rain that took a shape charges past behind him, its foot landing with the blow
	Bolt(Origin, 26.f, 0.3f);
	bool bRunning = false;
	if (UseVolumes(this))
	{
		if (auto* Runner = GetWorld()->SpawnActor<ANagaraMonsoonBeast>(Origin,Aim.Rotation()))
		{
			Runner->OnPlant = [Weak = TWeakObjectPtr<ANagaraAstra_VajraStorm>(this)](const FVector& At)
			{
				if (auto* Storm = Weak.Get())
				{
					Storm->SpawnRing(At,20.f,105.f,.32f,12.f,true);
					Storm->SpawnSparks(NagaraAstraPool::Gold,At+FVector(0,0,14),FullMotion()?9:3,165.f,485.f,1.f,.36f,.036f);
				}
			};
			bRunning = Runner->Setup(Origin,Aim);
		}
	}
	if (!bRunning)
	if (FPaint* Beast = SpawnMorph(BeastArt, Origin - FVector(0, 0, 30.f), BeastHeight, 2.1f, 0.04f, 0.6f, WaterLight))
	{
		// carries on from where the wind-up's rain shape stands (ANagaraAstra_Gather)
		BeastId = Beast->Id;
		Beast->Push = BeastPush;
		Beast->Side = BeastSide;
		Beast->Drift = 380.f;
		Beast->Morph = BeastHandOver;
	}
	FVector Eye = Origin;
	if (const APlayerController* Viewer = GetWorld()->GetFirstPlayerController(); Viewer && Viewer->PlayerCameraManager)
	{
		Eye = Viewer->PlayerCameraManager->GetCameraLocation();
	}
	for (int32 k = 0; k < 7; ++k)
	{
		const FVector At = Origin + YawDir(k * 51.4f + 36.f) * R * Rng.FRandRange(0.28f, 0.6f);
		if (FVector::DistSquared2D(Eye, At) < FMath::Square(420.f))
		{
			continue; // not across the lens
		}
		if (bRunning) { SpawnSparks(NagaraAstraPool::Energy, At, 6, 180.f, 600.f, 1.3f,.65f,.04f); continue; }
		SpawnMorph(SplashArt, At - FVector(0, 0, 15.f), Rng.FRandRange(150.f, 240.f), Rng.FRandRange(0.8f, 1.1f), 0.03f, 0.5f, WaterLight, 0.2f, 0.7f);
	}
	SpawnRing(Origin, 90.f, R * 0.45f, 0.9f, 190.f, true);
	SpawnRing(Origin, 120.f, R * 0.95f, 1.1f, 130.f, true);
	SpawnChunks(NagaraAstraPool::Stone, Origin, 24, FVector::ZeroVector, 300.f, 950.f, 800.f, 0.1f, 0.3f, 1.4f);
	SpawnSparks(NagaraAstraPool::Gold, Origin + FVector(0, 0, 50.f), 54, 500.f, 1500.f, 1.4f, 1.f, 0.05f);
	SpawnSmoke(Origin, 22, FVector::ZeroVector, 1500.f, 70.f, 230.f, 1.2f, 160.f);
	PulseLight(Origin, Spec.ImpactFeel.LightIntensity * 0.2f, 0.8f);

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

	// a bolt with an afterimage, and the crown of water it throws up
	NagaraAudio::Play(this, ENagaraSound::AstraBolt, L);
	Bolt(L, 20.f, 0.24f);
	Bolt(L, 20.f, 0.42f);
	SpawnMark(RippleTex, L, SR * 1.1f, Rng.FRandRange(0.f, 360.f), 1.8f, 0.08f, 1.2f, WetGround, 0.4f);
	SpawnRing(L, 40.f, SR * 0.95f, 0.7f, 90.f, true);
	SpawnMorph(SplashArt, L - FVector(0, 0, 12.f), 330.f, 0.9f, 0.03f, 0.5f, WaterLight, 0.15f, 0.6f);
	SpawnSparks(NagaraAstraPool::Gold, L + FVector(0, 0, 20.f), 9, 500.f, 1200.f, 0.8f, 0.5f, 0.05f);
	SpawnChunks(NagaraAstraPool::Stone, L, 6, FVector::ZeroVector, 150.f, 400.f, 600.f, 0.07f, 0.18f, 1.f);
	SpawnSmoke(L, 5, FVector::ZeroVector, 380.f, 60.f, 170.f, 1.f);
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

void ANagaraAstra_VajraStorm::DriveBeast(float Dt)
{
	FPaint* Beast = FindPaint(BeastId);
	if (!Beast)
	{
		return;
	}
	// the body pours out of the rain as the blow lands, then it gallops: the leg lifts and plants, trunk and ear swing behind the beat, and at the end it falls back into water
	const float T = Beast->Age, Run = FMath::Max(T - 0.3f, 0.f) * StrideRate, Full = FullMotion() ? 1.f : 0.3f;
	Beast->Morph = FMath::Lerp(BeastHandOver, 1.f, FMath::InterpEaseOut(0.f, 1.f, FMath::Min(T / 0.10f, 1.f), 2.f));
	Beast->SwingC = Full * (0.5f - 0.5f * FMath::Cos(Run * 2.f * PI));
	Beast->SwingD = Full * (0.5f - 0.5f * FMath::Cos(FMath::Max(T - 0.15f, 0.f) * StrideRate * 0.7f * 2.f * PI));
	Beast->End = FMath::SmoothStep(Beast->Life - 0.6f, Beast->Life, T);
	if (Beast->Morph < 0.7f)
	{
		return;
	}
	if (const int32 Step = 1 + FMath::FloorToInt32(Run); Step > Strides && Beast->End < 0.3f)
	{
		Strides = Step;
		const FVector At = PaintPoint(*Beast, 0.82f, 0.9f), Foot = PaintPoint(*Beast, 0.82f, 0.97f);
		const float Height = Rng.FRandRange(170.f, 230.f), Push = Beast->Push;   // Beast is not valid after the next spawn
		const int32 Num = FullMotion() ? 18 : 6;
		SpawnSparks(NagaraAstraPool::Gold, At, Num, 250.f, 780.f, 1.3f, 0.6f, 0.04f);
		SpawnMorph(SplashArt, Foot, Height, 0.8f, 0.03f, 0.5f, WaterLight, 0.14f, 0.55f);
		Beast = FindPaint(BeastId);
	}
	for (SprayCarry += Dt * float(Budget(110, 24)); SprayCarry >= 1.f; SprayCarry -= 1.f)
	{
		// water blown off its back and its head, and thrown up along the ground it runs through
		const float Pick = Rng.FRand();
		if (Pick < 0.55f) { SpawnSpray(*Beast, FVector2f(0.1f, 0.3f), FVector2f(0.6f, 0.06f), 1, 520.f, 260.f); }
		else if (Pick < 0.7f) { SpawnSpray(*Beast, FVector2f(0.7f, 0.12f), FVector2f(0.95f, 0.3f), 1, 420.f, 200.f); }
		else { SpawnSpray(*Beast, FVector2f(0.05f, 0.92f), FVector2f(0.85f, 0.92f), 1, 360.f, 480.f); }
	}
}

void ANagaraAstra_VajraStorm::TickAstra(float Dt)
{
	DriveBeast(Dt);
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
			SpawnMark(RippleTex, S.Location, SR, Rng.FRandRange(0.f, 360.f), TelegraphTime + 0.25f, TelegraphTime * 0.8f, 0.2f, GoldColor, InkGlow * 1.4f, 120.f);
		}
		if (S.bTelegraphed && Age >= S.Time)
		{
			Strike(S);
		}
	}

	// the rain the wind-up held back comes down while the strikes last
	const AActor* Rained = Combat.IsValid() ? Combat->GetOwner() : nullptr;
	if (Rained && Age < Spec.Duration)
	{
		RainCarry += Dt * float(Budget(190, 40));
		while (RainCarry >= 1.f)
		{
			RainCarry -= 1.f;
			const FVector P = Rained->GetActorLocation() + YawDir(Rng.FRandRange(0.f, 360.f)) * (Spec.Radius * FMath::Sqrt(Rng.FRand())) + FVector(0, 0, Rng.FRandRange(420.f, 640.f));
			SpawnParticle(NagaraAstraPool::Gold, P, Aim * 260.f - FVector(0, 0, 2400.f), FVector(0.15f, 0.014f, 0.014f), FVector(0.15f, 0.014f, 0.014f), 0.24f, 0.f, 0.f, 0.f,
				NagaraAstraParticleFlags::Stretch | NagaraAstraParticleFlags::NoGrow | NagaraAstraParticleFlags::KeepSize);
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
	GoldCapacity = 120;
	StoneCapacity = 24;
	RingCapacity = 0;
	SmokeCapacity = 30;
	LightRadius = 900.f;
	LightGain = 0.3f;
	Glow = 4.f;
	Hoops = MakeExtraISM(this, Root, TEXT("Hoops"), FXMesh(TEXT("SM_FX_Hoop")));
	LeafMesh = FXMesh(TEXT("SM_FX_Leaf"));
	BeastArt = MorphArt(TEXT("Beast"), TEXT("ElephantForm"), TEXT("Elephant"));
	// the same light as the Astras themselves (made by phase6_astras.py)
	static ConstructorHelpers::FObjectFinder<UMaterialInterface> Emerald(TEXT("/Game/Combat/Materials/MI_Astra_Emerald.MI_Astra_Emerald"));
	static ConstructorHelpers::FObjectFinder<UMaterialInterface> Gold(TEXT("/Game/Combat/Materials/MI_Astra_Gold.MI_Astra_Gold"));
	EnergyMaterial = Emerald.Object;
	GoldMaterial = Gold.Object;
}

void ANagaraAstra_Gather::BeginAstra()
{
	if (Spec.Type == ENagaraAstraType::VajraBreaker)
	{
		Hoops->SetMaterial(0, MakeMID(ObsidianMaterial, FLinearColor(1.f, 0.48f, 0.09f), InkGlow * 1.2f));   // dark metal, lit gold along its edges and braid
		Hoops->SetMaterial(1, MakeMID(ObsidianMaterial, EnergyColor, InkGlow * 1.6f));
		InitExtraISM(Hoops, 3, Origin, HoopXf);
		DrawHoops();
	}
	else if (Spec.Type == ENagaraAstraType::SerpentsReach)
	{
		StonePool->SetStaticMesh(LeafMesh);
		if (UMaterialInstanceDynamic* MID = Cast<UMaterialInstanceDynamic>(StonePool->GetMaterial(0)))
		{
			MID->SetVectorParameterValue(TEXT("Color"), LeafBrown);
		}
		for (int32 k = 0; k < Budget(14, 5); ++k)
		{
			// lifted off the ground and turned round him, ahead of the water
			const FVector Dir = YawDir(k * 137.5f);
			const float S = Rng.FRandRange(0.13f, 0.22f);
			SpawnParticle(NagaraAstraPool::Stone, Origin + Dir * Rng.FRandRange(70.f, 170.f) + FVector(0, 0, 15.f), RightOf(Dir) * Rng.FRandRange(260.f, 420.f) + Aim * 160.f + FVector(0, 0, Rng.FRandRange(220.f, 460.f)),
				FVector(S), FVector(S), 1.3f, -380.f, 1.6f, Rng.FRandRange(200.f, 520.f));
		}
	}
	// water shivers under his feet before the two water Astras
	const bool bStorm = Spec.Type == ENagaraAstraType::VajraStorm;
	if (bStorm || Spec.Type == ENagaraAstraType::SerpentsReach)
	{
		SpawnMark(RippleTex, Origin, bStorm ? 430.f : 170.f, 0.f, Spec.ImpactDelay + 0.6f, Spec.ImpactDelay * 0.85f, 0.5f, WetGround, 0.3f);
	}
	PulseLight(Origin, bStorm ? 5000.f : 1500.f, Spec.ImpactDelay * 1.3f);
}

void ANagaraAstra_Gather::DrawHoops()
{
	// three brass hoops strung on the raised blade, widest at the tip, once it is up; each shrinks and runs down the steel into his hands
	FVector Grip, Tip;
	if (!Combat.IsValid() || !Combat->GetBladeSegment(Grip, Tip))
	{
		return;
	}
	const FVector Along = (Tip - Grip).GetSafeNormal();
	const float U = FMath::Clamp(Age / FMath::Max(Spec.ImpactDelay, 0.01f), 0.f, 1.f);
	for (int32 k = 0; k < HoopXf.Num(); ++k)
	{
		const float In = FMath::Clamp((U - 0.28f) * 7.f - k * 0.5f, 0.f, 1.f), Go = FMath::Clamp((U - 0.55f - 0.1f * k) / 0.25f, 0.f, 1.f);
		const float Wide = FMath::Lerp(0.2f, 0.4f, k / 2.f) * NagaraAstra::EaseOutBack(In, 1.4f) * (1.f - 0.82f * Go * Go);
		const FVector At = FMath::Lerp(Grip, Tip, FMath::Lerp(0.35f + 0.38f * k, 0.12f, Go * Go));
		HoopXf[k] = FTransform(FRotationMatrix::MakeFromZ(Along).ToQuat() * FRotator(0.f, Age * (k % 2 ? -420.f : 420.f), 0.f).Quaternion(), At, FVector(Go < 1.f ? FMath::Max(Wide, 0.01f) : 0.f));
	}
	Hoops->BatchUpdateInstancesTransforms(0, HoopXf, true, true, true);
}

void ANagaraAstra_Gather::TickAstra(float Dt)
{
	if (HoopXf.Num() > 0)
	{
		DrawHoops();
		Hoops->SetVisibility(Age < Spec.ImpactDelay);
	}
	const AActor* Caster = Combat.IsValid() ? Combat->GetOwner() : nullptr;
	if (!Caster || IsAstraDone())
	{
		return;
	}
	// needles of light pulled in from all round to the chest; for the Storm, broken ground lifts with the hero
	const bool bStorm = Spec.Type == ENagaraAstraType::VajraStorm;
	if (bStorm && !bFormed && Age > Spec.ImpactDelay * 0.15f)
	{
		// the hanging rain finds an ear and a trunk
		bFormed = true;
		if (UseVolumes(this))
		{
			SpawnRing(Origin + FVector(0,0,280), 250.f,55.f,Spec.ImpactDelay*.8f,28.f,true);
		}
		else if (FPaint* Form = SpawnMorph(BeastArt, Origin - FVector(0, 0, 30.f), BeastHeight, Spec.ImpactDelay - Age + 0.04f, Spec.ImpactDelay * 0.35f, 0.04f, WaterLight, 0.f, 0.f, -0.5f))
		{
			FormId = Form->Id;
			Form->Push = BeastPush;
			Form->Drift = 260.f;
			Form->Side = BeastSide - Form->Drift * (Spec.ImpactDelay - Age);
			Form->Morph = 0.f;
		}
	}
	if (FPaint* Form = FindPaint(FormId))
	{
		// it starts to find its body just before the blow; the Storm takes over from here
		const float U = Age / FMath::Max(Spec.ImpactDelay, 0.01f);
		Form->Morph = BeastHandOver * FMath::SmoothStep(0.35f, 1.f, U);
	}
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
		if (bStorm)
		{
			// rain that hangs in the air, hardly falling, until the blow lets it go
			SpawnParticle(NagaraAstraPool::Gold, Origin + YawDir(Rng.FRandRange(0.f, 360.f)) * Rng.FRandRange(120.f, 620.f) + FVector(0, 0, Rng.FRandRange(40.f, 620.f)), FVector(0, 0, -70.f),
				FVector(0.24f, 0.014f, 0.014f), FVector(0.34f, 0.014f, 0.014f), 0.8f, 0.f, 0.f, 0.f, NagaraAstraParticleFlags::Stretch);
		}
		if (bStorm && Rng.FRand() < 0.2f)
		{
			const float S = Rng.FRandRange(0.05f, 0.2f);
			SpawnParticle(NagaraAstraPool::Stone, Origin + YawDir(Rng.FRandRange(0.f, 360.f)) * Rng.FRandRange(90.f, 380.f), FVector(0, 0, Rng.FRandRange(120.f, 420.f)),
				FVector(S), FVector(S), 0.9f, -120.f, 0.5f, Rng.FRandRange(60.f, 200.f));
		}
	}
}
