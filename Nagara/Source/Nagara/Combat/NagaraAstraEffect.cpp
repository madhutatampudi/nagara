// NAGARA - Astra effect base: CPU particles on instanced meshes, light pulse, decal, hit helpers.

#include "NagaraAstraEffect.h"
#include "NagaraCombatComponent.h"
#include "NagaraCombatTarget.h"
#include "NagaraPhysicsInterfaces.h"
#include "CombatDamageable.h"
#include "Components/DecalComponent.h"
#include "Components/InstancedStaticMeshComponent.h"
#include "Components/PointLightComponent.h"
#include "Components/PrimitiveComponent.h"
#include "Components/SceneComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/OverlapResult.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"
#include "GameFramework/Character.h"
#include "HAL/IConsoleManager.h"
#include "Kismet/GameplayStatics.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Materials/MaterialInterface.h"
#include "UObject/ConstructorHelpers.h"

static TAutoConsoleVariable<float> CVarAstraParticleScale(
	TEXT("nagara.Astra.ParticleScale"), 1.f,
	TEXT("Astra particle budget multiplier (1 = PC, 0.5 = mobile, 0 = minimum). Applies to the next cast."));

static TAutoConsoleVariable<int32> CVarAstraMaxProps(
	TEXT("nagara.Astra.MaxPropsPerCast"), 24,
	TEXT("Most loose physics props a single Astra cast may push (physics budget)."));

namespace
{
	const FName ColorParam(TEXT("Color"));
	const FName GlowParam(TEXT("Glow"));

	/** Basic shapes are 100 cm across; cylinders are 100 cm tall */
	constexpr float ShapeSize = 100.f;
}

ANagaraAstraEffect::ANagaraAstraEffect()
{
	PrimaryActorTick.bCanEverTick = true;
	SetCanBeDamaged(false);
	InitialLifeSpan = 25.f; // safety net; the effect destroys itself when finished

	static ConstructorHelpers::FObjectFinder<UStaticMesh> CubeMesh(TEXT("/Engine/BasicShapes/Cube.Cube"));
	static ConstructorHelpers::FObjectFinder<UStaticMesh> PlaneMesh(TEXT("/Engine/BasicShapes/Plane.Plane"));
	static ConstructorHelpers::FObjectFinder<UStaticMesh> SphereMesh(TEXT("/Engine/BasicShapes/Sphere.Sphere"));
	static ConstructorHelpers::FObjectFinder<UMaterialInterface> BasicMat(TEXT("/Engine/BasicShapes/BasicShapeMaterial.BasicShapeMaterial"));

	Root = CreateDefaultSubobject<USceneComponent>(TEXT("Root"));
	RootComponent = Root;
	Root->SetMobility(EComponentMobility::Movable);

	auto MakePool = [this](const TCHAR* Name, UStaticMesh* Mesh)
	{
		UInstancedStaticMeshComponent* ISM = CreateDefaultSubobject<UInstancedStaticMeshComponent>(Name);
		ISM->SetupAttachment(Root);
		ISM->SetStaticMesh(Mesh);
		ISM->SetCollisionEnabled(ECollisionEnabled::NoCollision);
		ISM->SetGenerateOverlapEvents(false);
		ISM->SetCastShadow(false);
		ISM->SetReceivesDecals(false);
		ISM->SetCanEverAffectNavigation(false);
		ISM->SetMobility(EComponentMobility::Movable);
		return ISM;
	};
	EnergyPool = MakePool(TEXT("EnergyPool"), CubeMesh.Object);
	GoldPool = MakePool(TEXT("GoldPool"), CubeMesh.Object);
	StonePool = MakePool(TEXT("StonePool"), CubeMesh.Object);
	RingPool = MakePool(TEXT("RingPool"), PlaneMesh.Object);
	GoldRingPool = MakePool(TEXT("GoldRingPool"), PlaneMesh.Object);

	Shape = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("Shape"));
	Shape->SetupAttachment(Root);
	Shape->SetStaticMesh(SphereMesh.Object);
	Shape->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	Shape->SetGenerateOverlapEvents(false);
	Shape->SetCastShadow(false);
	Shape->SetReceivesDecals(false);
	Shape->SetCanEverAffectNavigation(false);
	Shape->SetVisibility(false);
	Shape->SetMobility(EComponentMobility::Movable);

	CrackDisc = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("CrackDisc"));
	CrackDisc->SetupAttachment(Root);
	CrackDisc->SetStaticMesh(PlaneMesh.Object);
	CrackDisc->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	CrackDisc->SetGenerateOverlapEvents(false);
	CrackDisc->SetCastShadow(false);
	CrackDisc->SetReceivesDecals(false);
	CrackDisc->SetCanEverAffectNavigation(false);
	CrackDisc->SetVisibility(false);
	CrackDisc->SetMobility(EComponentMobility::Movable);

	Light = CreateDefaultSubobject<UPointLightComponent>(TEXT("Light"));
	Light->SetupAttachment(Root);
	Light->SetCastShadows(false);
	Light->SetIntensity(0.f);
	Light->SetLightColor(EnergyColor);
	Light->SetMobility(EComponentMobility::Movable);

	EnergyMaterial = BasicMat.Object;
	GoldMaterial = BasicMat.Object;
	StoneMaterial = BasicMat.Object;
	ShapeMaterial = BasicMat.Object;
	static ConstructorHelpers::FObjectFinderOptional<UMaterialInterface> DefaultCrackMat(TEXT("/Game/Combat/Materials/M_AstraCrackDecal"));
	if (DefaultCrackMat.Succeeded())
	{
		DecalMaterial = DefaultCrackMat.Get();
	}
}

UMaterialInstanceDynamic* ANagaraAstraEffect::MakeMID(UMaterialInterface* Base, const FLinearColor& Color, float InGlow)
{
	if (!Base)
	{
		return nullptr;
	}
	UMaterialInstanceDynamic* MID = UMaterialInstanceDynamic::Create(Base, this);
	MID->SetVectorParameterValue(ColorParam, Color);
	MID->SetScalarParameterValue(GlowParam, InGlow);
	return MID;
}

void ANagaraAstraEffect::InitPool(uint8 Index, UInstancedStaticMeshComponent* ISM, int32 Capacity, UMaterialInterface* Material, const FLinearColor& Color, float InGlow)
{
	FPool& Pool = Pools[Index];
	Pool.ISM = ISM;
	Pool.Particles.SetNum(Capacity);
	Pool.Transforms.Init(FTransform(FQuat::Identity, GetActorLocation(), FVector::ZeroVector), Capacity);
	Pool.Cursor = 0;
	Pool.Live = 0;
	if (!ISM)
	{
		return;
	}
	if (UMaterialInstanceDynamic* MID = MakeMID(Material, Color, InGlow))
	{
		ISM->SetMaterial(0, MID);
	}
	// one custom float per instance = fade (the phase6 material multiplies its glow by it; others ignore it)
	ISM->SetNumCustomDataFloats(1);
	ISM->ClearInstances();
	for (int32 i = 0; i < Capacity; ++i)
	{
		ISM->AddInstance(Pool.Transforms[i], /*bWorldSpace*/ true);
	}
}

void ANagaraAstraEffect::StartAstra(UNagaraCombatComponent* InCombat, const FNagaraAstraSpec& InSpec, const FVector& InAim)
{
	Combat = InCombat;
	Spec = InSpec;
	Aim = InAim.GetSafeNormal2D().IsNearlyZero() ? GetActorForwardVector().GetSafeNormal2D() : InAim.GetSafeNormal2D();
	Origin = GetActorLocation();
	SizeScale = NagaraAstra::LevelSizeScale(Spec.Level);
	Rng.Initialize(int32(GetUniqueID()) ^ 0x5A57A);
	Age = 0.f;

	const float Scale = FMath::Clamp(CVarAstraParticleScale.GetValueOnGameThread(), 0.f, 2.f);
	auto Cap = [Scale](int32 N) { return N <= 0 ? 0 : FMath::Clamp(FMath::RoundToInt(N * Scale), 4, 512); };
	InitPool(NagaraAstraPool::Energy, EnergyPool, Cap(EnergyCapacity), EnergyMaterial, EnergyColor, Glow);
	InitPool(NagaraAstraPool::Gold, GoldPool, Cap(GoldCapacity), GoldMaterial, GoldColor, Glow * 0.8f);
	InitPool(NagaraAstraPool::Stone, StonePool, Cap(StoneCapacity), StoneMaterial, StoneColor, 0.f);
	UMaterialInterface* RingMat = RingMaterial ? RingMaterial.Get() : EnergyMaterial.Get();
	InitPool(NagaraAstraPool::Ring, RingPool, FMath::Max(RingCapacity, 1), RingMat, EnergyColor, Glow * 0.4f);
	InitPool(NagaraAstraPool::GoldRing, GoldRingPool, FMath::Max(RingCapacity, 1), RingMat, GoldColor, Glow * 0.4f);

	Light->SetLightColor(EnergyColor);
	Light->SetAttenuationRadius(LightRadius * SizeScale);

	bStarted = true;
	BeginAstra();
}

int32 ANagaraAstraEffect::Budget(int32 Num, int32 Min) const
{
	const float Scale = FMath::Clamp(CVarAstraParticleScale.GetValueOnGameThread(), 0.f, 2.f);
	return FMath::Max(Min, FMath::RoundToInt(Num * Scale));
}

bool ANagaraAstraEffect::SpawnParticle(uint8 PoolIndex, const FVector& Pos, const FVector& Vel, const FVector& Scale0, const FVector& Scale1,
	float Life, float Gravity, float Drag, float SpinDegPerSec, uint8 Flags, const FQuat& Rot)
{
	if (PoolIndex >= NagaraAstraPool::Count || Life <= 0.f)
	{
		return false;
	}
	FPool& Pool = Pools[PoolIndex];
	const int32 N = Pool.Particles.Num();
	for (int32 Tries = 0; Tries < N; ++Tries)
	{
		const int32 i = (Pool.Cursor + Tries) % N;
		FNagaraAstraParticle& P = Pool.Particles[i];
		if (P.Life > 0.f)
		{
			continue;
		}
		P.Pos = Pos;
		P.Vel = Vel;
		P.Rot = Rot;
		P.SpinAxis = Rng.VRand();
		P.SpinRad = FMath::DegreesToRadians(SpinDegPerSec);
		P.Scale0 = Scale0;
		P.Scale1 = Scale1;
		P.Age = 0.f;
		P.Life = Life;
		P.Gravity = Gravity;
		P.Drag = Drag;
		P.Flags = Flags;
		Pool.Cursor = (i + 1) % N;
		++Pool.Live;
		Pool.bDirty = true;
		return true;
	}
	return false;
}

void ANagaraAstraEffect::SpawnRing(const FVector& Center, float RadiusFrom, float RadiusTo, float Life, float Thickness, bool bGold)
{
	// cylinders are 100 cm across and tall: scale = diameter / 100
	const float H = Thickness / ShapeSize;
	const FVector S0(RadiusFrom * 2.f / ShapeSize, RadiusFrom * 2.f / ShapeSize, H);
	const FVector S1(RadiusTo * 2.f / ShapeSize, RadiusTo * 2.f / ShapeSize, H * 0.3f);
	SpawnParticle(bGold ? NagaraAstraPool::GoldRing : NagaraAstraPool::Ring, Center + FVector(0, 0, 4.f), FVector::ZeroVector, S0, S1, Life,
		0.f, 0.f, 0.f, NagaraAstraParticleFlags::FlattenOut | NagaraAstraParticleFlags::NoGrow);
}

void ANagaraAstraEffect::SpawnSparks(uint8 PoolIndex, const FVector& Center, int32 Num, float SpeedMin, float SpeedMax, float UpBias, float Life, float Size)
{
	Num = Budget(Num);
	for (int32 i = 0; i < Num; ++i)
	{
		FVector Dir = Rng.VRand();
		Dir.Z = FMath::Abs(Dir.Z) + UpBias;
		const FVector Vel = Dir.GetSafeNormal() * Rng.FRandRange(SpeedMin, SpeedMax);
		const FVector S(Size, Size * 0.5f, Size * 0.5f);
		SpawnParticle(PoolIndex, Center, Vel, S, S * 0.6f, Life * Rng.FRandRange(0.7f, 1.2f), -900.f, 2.5f, 0.f,
			NagaraAstraParticleFlags::Stretch);
	}
}

void ANagaraAstraEffect::SpawnChunks(uint8 PoolIndex, const FVector& Center, int32 Num, const FVector& Dir, float SpeedMin, float SpeedMax,
	float Lift, float SizeMin, float SizeMax, float Life)
{
	Num = Budget(Num);
	const FVector Flat = Dir.GetSafeNormal2D();
	for (int32 i = 0; i < Num; ++i)
	{
		FVector Out = Flat.IsNearlyZero() ? Rng.VRand().GetSafeNormal2D() : (Flat + Rng.VRand() * 0.45f).GetSafeNormal2D();
		if (Out.IsNearlyZero())
		{
			Out = FVector::ForwardVector;
		}
		const FVector Vel = Out * Rng.FRandRange(SpeedMin, SpeedMax) + FVector::UpVector * Lift * Rng.FRandRange(0.7f, 1.3f);
		const float Sz = Rng.FRandRange(SizeMin, SizeMax);
		const FVector S(Sz, Sz * Rng.FRandRange(0.6f, 1.f), Sz * Rng.FRandRange(0.5f, 0.9f));
		SpawnParticle(PoolIndex, Center + Out * Rng.FRandRange(0.f, 30.f), Vel, S, S * 0.8f, Life * Rng.FRandRange(0.8f, 1.2f),
			-1500.f, 0.6f, Rng.FRandRange(300.f, 900.f), NagaraAstraParticleFlags::None, FQuat(Rng.VRand(), Rng.FRandRange(0.f, PI)));
	}
}

void ANagaraAstraEffect::PulseLight(const FVector& Location, float Intensity, float Duration)
{
	Light->SetWorldLocation(Location + FVector(0, 0, 120.f));
	LightPeak = Intensity;
	LightAge = 0.f;
	LightDuration = FMath::Max(Duration, 0.05f);
}

void ANagaraAstraEffect::SpawnGroundDecal(const FVector& Location, float Radius, float Yaw)
{
	if (!DecalMaterial)
	{
		return;
	}
	if (DecalMaterial->GetMaterial() && DecalMaterial->GetMaterial()->MaterialDomain != MD_DeferredDecal && CrackDisc)
	{
		const FVector GroundPos(Location.X, Location.Y, GroundZ(Location) + 2.5f);
		CrackDisc->SetWorldLocationAndRotation(GroundPos, FRotator(0.f, Yaw, 0.f));
		CrackDisc->SetWorldScale3D(FVector((Radius * 2.f) / ShapeSize, (Radius * 2.f) / ShapeSize, 1.f));
		CrackDiscMID = MakeMID(DecalMaterial, EnergyColor, FMath::Max(Glow * 3.f, 3.2f));
		if (CrackDiscMID)
		{
			static const FName AlphaFadeParam(TEXT("AlphaFade"));
			CrackDiscMID->SetScalarParameterValue(AlphaFadeParam, 1.f);
			CrackDisc->SetMaterial(0, CrackDiscMID);
		}
		CrackDisc->SetVisibility(true);
		CrackAge = 0.f;
		CrackDuration = FMath::Max(DecalLife, 0.1f);
		return;
	}
	// decals project along their X axis: point it down with generous depth and no screen-size cull
	if (UDecalComponent* Decal = UGameplayStatics::SpawnDecalAtLocation(this, DecalMaterial, FVector(180.f, Radius, Radius),
		Location, FRotator(-90.f, Yaw, 0.f), DecalLife + 1.f))
	{
		Decal->SetFadeScreenSize(0.f);
		Decal->SetSortOrder(10);
		// tint the crack ring with this Astra's palette (crisp emerald fissures over floor)
		if (UMaterialInstanceDynamic* DMID = Decal->CreateDynamicMaterialInstance())
		{
			DMID->SetVectorParameterValue(ColorParam, EnergyColor);
			DMID->SetScalarParameterValue(GlowParam, FMath::Max(Glow * 3.f, 5.f));
		}
		Decal->SetFadeIn(0.f, 0.06f);
		Decal->SetFadeOut(DecalLife * 0.65f, DecalLife * 0.35f, false);
	}
}

float ANagaraAstraEffect::GroundZ(const FVector& Location) const
{
	FHitResult Hit;
	FCollisionQueryParams Params(SCENE_QUERY_STAT(NagaraAstraGround), false, this);
	if (const UNagaraCombatComponent* C = Combat.Get())
	{
		Params.AddIgnoredActor(C->GetOwner());
	}
	const FVector Start = Location + FVector(0, 0, 300.f);
	const FVector End = Location - FVector(0, 0, 800.f);
	if (GetWorld()->LineTraceSingleByObjectType(Hit, Start, End, FCollisionObjectQueryParams(ECC_WorldStatic), Params))
	{
		return float(Hit.ImpactPoint.Z);
	}
	return float(Location.Z);
}

void ANagaraAstraEffect::GatherCandidates(const FVector& Center, float Radius, TArray<FNagaraAstraCandidate>& Out) const
{
	Out.Reset();
	const AActor* Caster = Combat.IsValid() ? Combat->GetOwner() : nullptr;
	FCollisionObjectQueryParams Objects;
	Objects.AddObjectTypesToQuery(ECC_Pawn);
	Objects.AddObjectTypesToQuery(ECC_PhysicsBody);
	Objects.AddObjectTypesToQuery(ECC_WorldDynamic);
	Objects.AddObjectTypesToQuery(ECC_WorldStatic);
	FCollisionQueryParams Params(SCENE_QUERY_STAT(NagaraAstraGather), false, this);
	if (Caster)
	{
		Params.AddIgnoredActor(Caster);
	}
	TArray<FOverlapResult> Overlaps;
	GetWorld()->OverlapMultiByObjectType(Overlaps, Center, FQuat::Identity, Objects, FCollisionShape::MakeSphere(Radius), Params);

	TSet<const AActor*> SeenActors;
	for (const FOverlapResult& O : Overlaps)
	{
		AActor* A = O.GetActor();
		UPrimitiveComponent* Comp = O.GetComponent();
		if (!A || A == Caster || A->IsA<ANagaraAstraEffect>())
		{
			continue;
		}
		const bool bFighter = Cast<INagaraCombatTarget>(A) || Cast<ICombatDamageable>(A) || A->Implements<UNagaraImpactReceiver>();
		const bool bProp = Comp && Comp->IsSimulatingPhysics();
		if (!bFighter && !bProp)
		{
			continue; // static world
		}
		// fighters once per actor; loose props once per simulating component
		if (bFighter)
		{
			if (SeenActors.Contains(A))
			{
				continue;
			}
			SeenActors.Add(A);
		}
		FNagaraAstraCandidate C;
		C.Actor = A;
		C.Comp = Comp;
		C.Location = bProp && !bFighter ? Comp->GetComponentLocation() : A->GetActorLocation();
		Out.Add(C);
	}
}

bool ANagaraAstraEffect::ApplyHit(AActor* Target, UPrimitiveComponent* Comp, float BaseDamage, float ForceScale, const FVector& PushDir,
	const FVector& ImpactPoint, bool bPlayHitFeel)
{
	UNagaraCombatComponent* C = Combat.Get();
	if (!C || !Target)
	{
		return false;
	}
	const bool bPropOnly = Comp && Comp->IsSimulatingPhysics() && !Cast<INagaraCombatTarget>(Target) && !Cast<ICombatDamageable>(Target);
	if (bPropOnly)
	{
		if (PropsPushed >= CVarAstraMaxProps.GetValueOnGameThread())
		{
			return false;
		}
		++PropsPushed;
	}
	const bool bFighter = C->ApplyAstraHit(Target, Comp, Spec, BaseDamage, ForceScale, PushDir, ImpactPoint);
	if (bFighter && bPlayHitFeel)
	{
		C->PlayAstraFeel(Spec.HitFeel, ImpactPoint, 1.f, Target);
	}
	return bFighter;
}

void ANagaraAstraEffect::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);
	if (!bStarted)
	{
		return;
	}
	Age += DeltaSeconds;
	TickAstra(DeltaSeconds);
	UpdatePools(DeltaSeconds);
	UpdateLight(DeltaSeconds);
	UpdateCrackDisc(DeltaSeconds);

	if (IsAstraDone() && GetLiveParticleCount() == 0 && LightAge >= LightDuration)
	{
		Destroy();
	}
}

void ANagaraAstraEffect::UpdateCrackDisc(float DeltaSeconds)
{
	if (CrackDuration <= 0.f || !CrackDisc || !CrackDisc->IsVisible())
	{
		return;
	}
	CrackAge += DeltaSeconds;
	if (CrackAge >= CrackDuration)
	{
		CrackDisc->SetVisibility(false);
		CrackDuration = 0.f;
		return;
	}
	if (CrackDiscMID)
	{
		static const FName AlphaFadeParam(TEXT("AlphaFade"));
		const float Fade = 1.f - FMath::Clamp((CrackAge - CrackDuration * 0.55f) / FMath::Max(CrackDuration * 0.45f, 0.01f), 0.f, 1.f);
		CrackDiscMID->SetScalarParameterValue(AlphaFadeParam, Fade);
	}
}

void ANagaraAstraEffect::UpdateLight(float DeltaSeconds)
{
	if (LightAge >= LightDuration)
	{
		if (LightPeak > 0.f)
		{
			Light->SetIntensity(0.f);
			LightPeak = 0.f;
		}
		return;
	}
	LightAge += DeltaSeconds;
	constexpr float Attack = 0.04f;
	const float U = FMath::Clamp(LightAge / LightDuration, 0.f, 1.f);
	const float Env = LightAge < Attack ? FMath::InterpEaseOut(0.f, 1.f, LightAge / Attack, 2.f) : FMath::Square(1.f - U);
	Light->SetIntensity(LightPeak * Env);
}

void ANagaraAstraEffect::UpdatePools(float Dt)
{
	using namespace NagaraAstraParticleFlags;
	for (FPool& Pool : Pools)
	{
		if (!Pool.ISM || (!Pool.bDirty && Pool.Live == 0))
		{
			continue;
		}
		int32 Live = 0;
		for (int32 i = 0; i < Pool.Particles.Num(); ++i)
		{
			FNagaraAstraParticle& P = Pool.Particles[i];
			FTransform& X = Pool.Transforms[i];
			if (P.Life <= 0.f)
			{
				X.SetScale3D(FVector::ZeroVector);
				continue;
			}
			P.Age += Dt;
			if (P.Age >= P.Life)
			{
				P.Life = 0.f;
				X.SetScale3D(FVector::ZeroVector);
				Pool.ISM->SetCustomDataValue(i, 0, 0.f, false);
				continue;
			}
			++Live;

			// integrate (exponential drag is frame-rate independent)
			P.Vel.Z += P.Gravity * Dt;
			if (P.Drag > 0.f)
			{
				P.Vel *= FMath::Exp(-P.Drag * Dt);
			}
			P.Pos += P.Vel * Dt;
			if (P.SpinRad != 0.f)
			{
				P.Rot = FQuat(P.SpinAxis, P.SpinRad * Dt) * P.Rot;
			}

			const float U = P.Age / P.Life;
			FVector S = FMath::Lerp(P.Scale0, P.Scale1, FMath::InterpEaseOut(0.f, 1.f, U, 2.f));
			const float Env = NagaraAstra::SizeEnvelope(U, (P.Flags & NoGrow) ? 0.f : 0.12f, 0.4f);
			if (P.Flags & FlattenOut)
			{
				S.Z *= Env;
			}
			else if (P.Flags & ThinOut)
			{
				S.X *= Env;
				S.Y *= Env;
			}
			else
			{
				S *= Env;
			}

			FQuat Rot = P.Rot;
			if ((P.Flags & Stretch) && !P.Vel.IsNearlyZero())
			{
				Rot = FRotationMatrix::MakeFromX(P.Vel).ToQuat();
				S.X *= 1.f + FMath::Min(float(P.Vel.Size()) * 0.002f, 4.f);
			}
			X.SetLocation(P.Pos);
			X.SetRotation(Rot);
			X.SetScale3D(S);
			// fade: bright at birth, eased out (the material multiplies glow by this)
			Pool.ISM->SetCustomDataValue(i, 0, FMath::InterpEaseIn(1.f, 0.f, U, 1.6f), false);
		}
		Pool.Live = Live;
		Pool.ISM->BatchUpdateInstancesTransforms(0, Pool.Transforms, /*bWorldSpace*/ true, /*bMarkRenderStateDirty*/ true, /*bTeleport*/ true);
		Pool.bDirty = Live > 0;
	}
}

int32 ANagaraAstraEffect::GetLiveParticleCount() const
{
	int32 N = 0;
	for (const FPool& Pool : Pools)
	{
		N += Pool.Live;
	}
	return N;
}

void ANagaraAstraEffect::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	Super::EndPlay(EndPlayReason);
	for (FPool& Pool : Pools)
	{
		Pool.ISM = nullptr;
		Pool.Particles.Reset();
		Pool.Transforms.Reset();
	}
}
