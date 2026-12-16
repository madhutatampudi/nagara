// NAGARA - Astra effect base: CPU particles on instanced meshes, light pulse, decal, hit helpers.

#include "NagaraAstraEffect.h"
#include "NagaraAstraEffects.h"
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
#include "Engine/Texture2D.h"
#include "Engine/World.h"
#include "GameFramework/Character.h"
#include "GameFramework/PlayerController.h"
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

	const FName TexParam(TEXT("Tex"));
	const FName LifeParam(TEXT("Life"));
}

UStaticMesh* ANagaraAstraEffect::FXMesh(const TCHAR* Name)
{
	return ConstructorHelpers::FObjectFinder<UStaticMesh>(*FString::Printf(TEXT("/Game/Combat/FX/%s.%s"), Name, Name)).Object;
}

ANagaraAstraEffect::ANagaraAstraEffect()
{
	PrimaryActorTick.bCanEverTick = true;
	SetCanBeDamaged(false);
	InitialLifeSpan = 25.f; // safety net; the effect destroys itself when finished

	static ConstructorHelpers::FObjectFinder<UStaticMesh> PlaneMesh(TEXT("/Engine/BasicShapes/Plane.Plane"));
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
	EnergyPool = MakePool(TEXT("EnergyPool"), FXMesh(TEXT("SM_FX_Spark")));
	GoldPool = MakePool(TEXT("GoldPool"), FXMesh(TEXT("SM_FX_Spark")));
	StonePool = MakePool(TEXT("StonePool"), FXMesh(TEXT("SM_FX_Rock")));
	RingPool = MakePool(TEXT("RingPool"), FXMesh(TEXT("SM_FX_Wall")));
	GoldRingPool = MakePool(TEXT("GoldRingPool"), FXMesh(TEXT("SM_FX_Wall")));
	CrystalPool = MakePool(TEXT("CrystalPool"), FXMesh(TEXT("SM_FX_Spike")));
	SmokePool = MakePool(TEXT("SmokePool"), PlaneMesh.Object);
	BoltPool = MakePool(TEXT("BoltPool"), FXMesh(TEXT("SM_FX_Bolt")));

	Shape = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("Shape"));
	Shape->SetupAttachment(Root);
	Shape->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	Shape->SetGenerateOverlapEvents(false);
	Shape->SetCastShadow(false);
	Shape->SetReceivesDecals(false);
	Shape->SetCanEverAffectNavigation(false);
	Shape->SetVisibility(false);
	Shape->SetMobility(EComponentMobility::Movable);

	Light = CreateDefaultSubobject<UPointLightComponent>(TEXT("Light"));
	Light->SetupAttachment(Root);
	Light->SetCastShadows(false);
	Light->SetIntensity(0.f);
	Light->SetLightColor(EnergyColor);
	Light->SetMobility(EComponentMobility::Movable);

	EnergyMaterial = BasicMat.Object;
	GoldMaterial = BasicMat.Object;
	StoneMaterial = BasicMat.Object;
	auto Mat = [](const TCHAR* Name) { return ConstructorHelpers::FObjectFinder<UMaterialInterface>(*FString::Printf(TEXT("/Game/Combat/FX/%s.%s"), Name, Name)).Object; };
	auto Tex = [](const TCHAR* Name) { return ConstructorHelpers::FObjectFinder<UTexture2D>(*FString::Printf(TEXT("/Game/Combat/FX/%s.%s"), Name, Name)).Object; };
	InkMaterial = Mat(TEXT("M_FX_Ink"));
	GroundMaterial = Mat(TEXT("M_FX_InkDecal"));
	ObsidianMaterial = Mat(TEXT("M_FX_Obsidian"));
	PaintMaterial = Mat(TEXT("M_FX_Paint"));
	PaintMesh = PlaneMesh.Object;
	MorphMaterial = Mat(TEXT("M_FX_PaintMorph"));
	SplashArt = MorphArt(TEXT("Splash"), TEXT("Splash"), TEXT("Splash"));
	StreakTex = Tex(TEXT("T_FX_Streak"));
	CrackTex = Tex(TEXT("T_FX_Crack"));
	SealTex = Tex(TEXT("T_FX_Seal"));
	PuffTex = Tex(TEXT("T_FX_Puff"));
	PetalTex = Tex(TEXT("T_FX_Petal"));
	BoltTex = Tex(TEXT("T_FX_Bolt"));
	SplashTex = Tex(TEXT("T_FX_Splash"));
	RippleTex = Tex(TEXT("T_FX_Ripple"));
}

UMaterialInstanceDynamic* ANagaraAstraEffect::MakeMID(UMaterialInterface* Base, const FLinearColor& Color, float InGlow, UTexture2D* Tex)
{
	if (!Base)
	{
		return nullptr;
	}
	UMaterialInstanceDynamic* MID = UMaterialInstanceDynamic::Create(Base, this);
	MID->SetVectorParameterValue(ColorParam, Color);
	MID->SetScalarParameterValue(GlowParam, InGlow);
	if (Tex)
	{
		MID->SetTextureParameterValue(TexParam, Tex);
	}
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
	// custom floats per instance: 0 = life left (the glow materials fade by it, the ink burns away by it), 1 = a random seed
	ISM->SetNumCustomDataFloats(2);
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
	InitPool(NagaraAstraPool::Ring, RingPool, RingCapacity, InkMaterial, EnergyColor, InkGlow);
	InitPool(NagaraAstraPool::GoldRing, GoldRingPool, RingCapacity, InkMaterial, CrownColor.A > 0.f ? CrownColor : GoldColor, InkGlow);
	InitPool(NagaraAstraPool::Crystal, CrystalPool, Cap(CrystalCapacity), ObsidianMaterial, EnergyColor, InkGlow);
	InitPool(NagaraAstraPool::Smoke, SmokePool, Cap(SmokeCapacity), InkMaterial, SmokeColor, 1.f);
	InitPool(NagaraAstraPool::Bolt, BoltPool, BoltCapacity, InkMaterial, FMath::Lerp(EnergyColor, FLinearColor::White, 0.25f), InkGlow * 4.f);
	auto Ink = [](UInstancedStaticMeshComponent* ISM, UTexture2D* Tex, float Pan, float Core, float Dark)
	{
		if (UMaterialInstanceDynamic* MID = Cast<UMaterialInstanceDynamic>(ISM->GetMaterial(0)))
		{
			MID->SetTextureParameterValue(TexParam, Tex);
			MID->SetScalarParameterValue(TEXT("PanU"), Pan);
			MID->SetScalarParameterValue(TEXT("Core"), Core);
			MID->SetScalarParameterValue(TEXT("Ink"), Dark);
		}
	};
	Ink(RingPool, StreakTex, 0.35f, 0.8f, 0.04f);
	if (CrownColor.A > 0.f)
	{
		Ink(GoldRingPool, SplashTex, 0.03f, CrownColor.A, 0.5f);
		if (UMaterialInstanceDynamic* MID = Cast<UMaterialInstanceDynamic>(GoldRingPool->GetMaterial(0)))
		{
			MID->SetScalarParameterValue(TEXT("TileU"), 2.f);   // finer jets, and no two crowns alike
		}
	}
	else
	{
		Ink(GoldRingPool, StreakTex, -0.5f, 0.8f, 0.04f);
	}
	Ink(SmokePool, PuffTex, 0.f, 0.035f, 0.35f);
	if (UMaterialInstanceDynamic* MID = Cast<UMaterialInstanceDynamic>(SmokePool->GetMaterial(0)))
	{
		MID->SetScalarParameterValue(TEXT("Opacity"), 0.62f);
	}
	Ink(BoltPool, BoltTex, 3.f, 1.f, 0.2f);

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
		P.Seed = Rng.FRand();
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

void ANagaraAstraEffect::SpawnRing(const FVector& Center, float RadiusFrom, float RadiusTo, float Life, float Height, bool bGold)
{
	// the wall mesh is 1 m in radius and 1 m tall; it starts a little under the ground so slopes do not show its foot
	SpawnParticle(bGold ? NagaraAstraPool::GoldRing : NagaraAstraPool::Ring, Center - FVector(0, 0, 12.f), FVector::ZeroVector,
		FVector(RadiusFrom, RadiusFrom, Height) / 100.f, FVector(RadiusTo, RadiusTo, Height * 0.7f) / 100.f, Life, 0.f, 0.f, 0.f,
		NagaraAstraParticleFlags::NoGrow | NagaraAstraParticleFlags::KeepSize, FRotator(0.f, Rng.FRandRange(0.f, 360.f), 0.f).Quaternion());
}

void ANagaraAstraEffect::SpawnCrystal(const FVector& Pos, const FVector& Lean, float LeanDegrees, float Height, float Life)
{
	const FVector Axis = FVector::CrossProduct(FVector::UpVector, Lean.GetSafeNormal2D());
	const FQuat Tilt = Axis.IsNearlyZero() ? FQuat::Identity : FQuat(Axis.GetSafeNormal(), FMath::DegreesToRadians(LeanDegrees));
	const float H = Height / 100.f, W = H * Rng.FRandRange(0.38f, 0.55f);
	SpawnParticle(NagaraAstraPool::Crystal, FVector(Pos.X, Pos.Y, GroundZ(Pos) - 6.f), FVector::ZeroVector, FVector(W * 0.6f, W * 0.6f, H * 0.2f), FVector(W, W, H), Life,
		0.f, 0.f, 0.f, NagaraAstraParticleFlags::NoGrow | NagaraAstraParticleFlags::KeepSize, Tilt * FRotator(0.f, Rng.FRandRange(0.f, 360.f), 0.f).Quaternion());
}

void ANagaraAstraEffect::SpawnSmoke(const FVector& Center, int32 Num, const FVector& Dir, float Speed, float SizeFrom, float SizeTo, float Life, float Spread)
{
	Num = Budget(Num);
	const FVector Flat = Dir.GetSafeNormal2D();
	for (int32 i = 0; i < Num; ++i)
	{
		const float A = 2.f * PI * (i + Rng.FRand()) / Num;
		const FVector Around(FMath::Cos(A), FMath::Sin(A), 0.f);
		const FVector Out = Flat.IsNearlyZero() ? Around : (Flat + Around * 0.5f).GetSafeNormal2D();
		const float S0 = SizeFrom * Rng.FRandRange(0.8f, 1.2f) / 100.f, S1 = SizeTo * Rng.FRandRange(0.8f, 1.25f) / 100.f;
		SpawnParticle(NagaraAstraPool::Smoke, Center + Around * Spread + FVector(0, 0, SizeFrom * 0.25f), Out * Speed * Rng.FRandRange(0.6f, 1.2f) + FVector(0, 0, Rng.FRandRange(30.f, 90.f)),
			FVector(S0), FVector(S1), Life * Rng.FRandRange(0.75f, 1.2f), 0.f, 3.2f, Rng.FRandRange(-25.f, 25.f),
			NagaraAstraParticleFlags::FaceCamera | NagaraAstraParticleFlags::KeepSize);
	}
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

void ANagaraAstraEffect::SpawnMark(UTexture2D* Tex, const FVector& Location, float Radius, float Yaw, float Life, float In, float Out,
	const FLinearColor& Color, float Brightness, float SpinDegPerSec, USceneComponent* Follow)
{
	if (!GroundMaterial || !Tex)
	{
		return;
	}
	// decals project along their X axis: point it down
	const FVector Size(160.f, Radius, Radius);
	const FRotator Down(-90.f, Yaw, 0.f);
	UDecalComponent* Decal = Follow
		? UGameplayStatics::SpawnDecalAttached(GroundMaterial, Size, Follow, NAME_None, Location, Down, EAttachLocation::KeepWorldPosition, 0.f)
		: UGameplayStatics::SpawnDecalAtLocation(this, GroundMaterial, Size, Location, Down, 0.f);
	if (!Decal)
	{
		return;
	}
	Decal->SetFadeScreenSize(0.f);
	Decal->SetSortOrder(10);
	FMark& M = Marks.AddDefaulted_GetRef();
	M.Decal = Decal;
	M.Life = Life; M.In = FMath::Max(In, 0.01f); M.Out = FMath::Max(Out, 0.01f); M.Spin = SpinDegPerSec;
	UMaterialInstanceDynamic* MID = MakeMID(GroundMaterial, Color, Brightness, Tex);
	MID->SetScalarParameterValue(LifeParam, 0.f);
	Decal->SetDecalMaterial(MID);
	M.MID = MID;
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
	UpdateMarks(DeltaSeconds);
	UpdatePaints(DeltaSeconds);

	if (IsAstraDone() && GetLiveParticleCount() == 0 && Marks.Num() == 0 && Paints.Num() == 0 && LightAge >= LightDuration)
	{
		Destroy();
	}
}

void ANagaraAstraEffect::UpdateMarks(float DeltaSeconds)
{
	for (int32 i = Marks.Num() - 1; i >= 0; --i)
	{
		FMark& M = Marks[i];
		UDecalComponent* Decal = M.Decal.Get();
		M.Age += DeltaSeconds;
		if (!Decal || M.Age >= M.Life)
		{
			if (Decal)
			{
				Decal->DestroyComponent();
			}
			Marks.RemoveAtSwap(i);
			continue;
		}
		if (M.Spin != 0.f)
		{
			Decal->AddWorldRotation(FQuat(FVector::UpVector, FMath::DegreesToRadians(M.Spin * DeltaSeconds)));
		}
		if (UMaterialInstanceDynamic* MID = M.MID.Get())
		{
			MID->SetScalarParameterValue(LifeParam, FMath::Min3(1.f, M.Age / M.In, (M.Life - M.Age) / M.Out));
		}
	}
}

void ANagaraAstraEffect::WarmUp(AActor* Hero)
{
	const FVector Feet = Hero->GetActorLocation() - FVector(0, 0, Hero->GetSimpleCollisionHalfHeight());
	if (ANagaraAstraEffect* FX = Hero->GetWorld()->SpawnActor<ANagaraAstraEffect>(ANagaraAstra_Gather::StaticClass(), FTransform(Feet)))
	{
		FX->bStarted = true; // nothing to cast: it goes away with its two specks
		FX->SpawnMark(FX->RippleTex, Feet, 2.f, 0.f, 4.f, 400.f, 400.f, FLinearColor::Black, 0.f);
		FX->SpawnPaint(FX->RippleTex, Feet, 2.f, 4.f, 400.f, 400.f, 0.f);
		FX->SpawnMorph(FX->SplashArt, Feet, 2.f, 4.f, 400.f, 400.f, 0.f);
	}
}

UTexture2D* ANagaraAstraEffect::PaintTex(const TCHAR* Name)
{
	return ConstructorHelpers::FObjectFinder<UTexture2D>(*FString::Printf(TEXT("/Game/Combat/FX/T_FX_P_%s.T_FX_P_%s"), Name, Name)).Object;
}

ANagaraAstraEffect::FPaint* ANagaraAstraEffect::SpawnPaint(UTexture2D* Tex, const FVector& Foot, float Height, float Life, float In, float Out, float InGlow, float Reveal, float Wobble)
{
	if (!Tex || !PaintMaterial || !PaintMesh)
	{
		return nullptr;
	}
	UStaticMeshComponent* Comp = NewObject<UStaticMeshComponent>(this);
	Comp->SetStaticMesh(PaintMesh);
	Comp->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	Comp->SetGenerateOverlapEvents(false);
	Comp->SetCanEverAffectNavigation(false);
	Comp->SetCastShadow(false);
	Comp->SetReceivesDecals(false);
	Comp->SetUsingAbsoluteLocation(true);
	Comp->SetUsingAbsoluteRotation(true);
	Comp->SetUsingAbsoluteScale(true);
	UMaterialInstanceDynamic* MID = MakeMID(PaintMaterial, EnergyColor, InGlow, Tex);
	MID->SetScalarParameterValue(TEXT("Reveal"), Reveal);
	MID->SetScalarParameterValue(TEXT("Wobble"), Wobble);
	MID->SetScalarParameterValue(TEXT("Seed"), Rng.FRandRange(0.f, 20.f));
	MID->SetScalarParameterValue(LifeParam, 0.f);
	Comp->SetMaterial(0, MID);
	Comp->SetupAttachment(Root);
	Comp->RegisterComponent();
	FPaint& P = Paints.AddDefaulted_GetRef();
	P.Comp = Comp;
	P.MID = MID;
	P.Foot = Foot;
	P.Height = Height;
	P.Aspect = float(Tex->GetSizeX()) / FMath::Max(Tex->GetSizeY(), 1);
	P.Life = Life; P.In = FMath::Max(In, 0.01f); P.Out = FMath::Max(Out, 0.01f);
	P.Id = ++NextPaint;
	return &P;
}

FNagaraPaintMorph ANagaraAstraEffect::MorphArt(const TCHAR* Name, const TCHAR* From, const TCHAR* To)
{
	FNagaraPaintMorph Art;
	Art.Mesh = FXMesh(*FString::Printf(TEXT("SM_FX_M_%s"), Name));
	Art.From = PaintTex(From);
	Art.To = PaintTex(To);
	Art.Flow = ConstructorHelpers::FObjectFinder<UTexture2D>(*FString::Printf(TEXT("/Game/Combat/FX/T_FX_F_%s.T_FX_F_%s"), Name, Name)).Object;
	return Art;
}

ANagaraAstraEffect::FPaint* ANagaraAstraEffect::SpawnMorph(const FNagaraPaintMorph& Art, const FVector& Foot, float Height, float Life, float In, float Out, float InGlow, float Rise, float Fall, float Reveal)
{
	if (!Art.Mesh || !Art.From || !Art.Flow || !MorphMaterial)
	{
		return nullptr;
	}
	FPaint* P = SpawnPaint(Art.To, Foot, Height, Life, In, Out);
	if (!P)
	{
		return nullptr;
	}
	UMaterialInstanceDynamic* MID = MakeMID(MorphMaterial, EnergyColor, InGlow, Art.To);
	MID->SetTextureParameterValue(TEXT("TexA"), Art.From);
	MID->SetTextureParameterValue(TEXT("Flow"), Art.Flow);
	MID->SetScalarParameterValue(TEXT("Reveal"), Reveal);
	MID->SetScalarParameterValue(LifeParam, 0.f);
	UStaticMeshComponent* Comp = P->Comp.Get();
	Comp->SetStaticMesh(Art.Mesh);
	Comp->SetMaterial(0, MID);
	Comp->SetBoundsScale(3.f);   // the sheet bends outside its resting shape
	P->MID = MID;
	P->bMorph = true;
	P->Grow = 1.f;
	P->Rise = Rise;
	P->Fall = Fall;
	P->Morph = Rise > 0.f ? 0.f : 1.f;
	return P;
}

FVector ANagaraAstraEffect::PaintPoint(const FPaint& P, float U, float V)
{
	const UStaticMeshComponent* Comp = P.Comp.Get();
	return Comp ? Comp->GetComponentTransform().TransformPosition(FVector((U - 0.5f) * 100.f, (V - 0.5f) * 100.f, 0.f)) : P.Foot;
}

void ANagaraAstraEffect::SpawnSpray(const FPaint& P, const FVector2f& From, const FVector2f& To, int32 Num, float Back, float Up)
{
	const FVector Along = (PaintPoint(P, 1.f, 0.5f) - PaintPoint(P, 0.f, 0.5f)).GetSafeNormal();
	for (int32 i = 0; i < Num; ++i)
	{
		const FVector2f At = FMath::Lerp(From, To, Rng.FRand());
		const float S = Rng.FRandRange(0.018f, 0.045f);   // round drops, a few of them long
		SpawnParticle(NagaraAstraPool::Gold, PaintPoint(P, At.X, At.Y) + Rng.VRand() * 14.f, -Along * (Back * Rng.FRandRange(0.4f, 1.2f)) + FVector(0, 0, Up * Rng.FRandRange(0.3f, 1.2f)) + Rng.VRand() * 70.f,
			FVector(S * (Rng.FRand() < 0.3f ? 4.f : 1.3f), S, S), FVector(S, S * 0.7f, S * 0.7f), Rng.FRandRange(0.4f, 0.8f), -900.f, 0.6f, 0.f, NagaraAstraParticleFlags::Stretch | NagaraAstraParticleFlags::NoGrow);
	}
}

void ANagaraAstraEffect::UpdatePaints(float Dt)
{
	if (Paints.Num() == 0)
	{
		return;
	}
	FVector Eye = GetActorLocation() + FVector(-500.f, 0.f, 200.f);
	FRotator EyeRot = FRotator::ZeroRotator;
	if (const APlayerController* Viewer = GetWorld()->GetFirstPlayerController())
	{
		Viewer->GetPlayerViewPoint(Eye, EyeRot);
	}
	const FVector EyeRight = FRotationMatrix(FRotator(0.f, EyeRot.Yaw, 0.f)).GetUnitAxis(EAxis::Y);
	for (int32 i = Paints.Num() - 1; i >= 0; --i)
	{
		FPaint& P = Paints[i];
		UStaticMeshComponent* Comp = P.Comp.Get();
		P.Age += Dt;
		if (!Comp || P.Age >= P.Life)
		{
			if (Comp)
			{
				Comp->DestroyComponent();
			}
			Paints.RemoveAtSwap(i);
			continue;
		}
		P.Foot += P.Vel * Dt;
		P.Side += P.Drift * Dt;
		if (const ACharacter* Who = Cast<ACharacter>(P.Follow.Get()))
		{
			P.Foot = Who->GetActorLocation() - FVector(0, 0, Who->GetSimpleCollisionHalfHeight());
		}
		FVector ToEye = (Eye - P.Foot).GetSafeNormal2D();
		if (ToEye.IsNearlyZero())
		{
			ToEye = -FRotator(0.f, EyeRot.Yaw, 0.f).Vector();
		}
		const float H = P.Height * FMath::Lerp(P.Grow, 1.f, FMath::InterpEaseOut(0.f, 1.f, FMath::Min(P.Age / (P.In * 1.5f), 1.f), 2.f));
		// As the camera crosses a wave edge, turn it through a narrow profile
		// instead of flipping its painted face across the full width in one frame.
		const float Facing = P.Toward.IsNearlyZero() ? 1.f : float(P.Toward | EyeRight);
		const float Profile = FMath::SmoothStep(-0.22f, 0.22f, Facing) * 2.f - 1.f;
		const float W = H * P.Aspect * Profile;
		// the plane's +X is the picture's right, +Y its foot, +Z faces the viewer
		Comp->SetWorldTransform(FTransform(FRotationMatrix::MakeFromZY(ToEye, -FVector::UpVector).ToQuat(),
			P.Foot + EyeRight * P.Side - ToEye * P.Push + FVector(0, 0, H * 0.5f), FVector(W, H, 100.f) / 100.f));
		if (UMaterialInstanceDynamic* MID = P.MID.Get())
		{
			const float Life = FMath::Min3(1.f, P.Age / P.In, (P.Life - P.Age) / P.Out);
			// Only fade sheets near the actual lens. The Storm beast is pushed
			// behind the hero and must survive the cinematic's camera cuts.
			const float Clearance = float(FVector::Dist2D(Eye, Comp->GetComponentLocation()));
			const float Lens = FMath::SmoothStep(45.f, 165.f, Clearance);
			MID->SetScalarParameterValue(LifeParam, FMath::SmoothStep(0.f, 1.f, Life) * Lens);
			if (P.bMorph)
			{
				if (P.Rise > 0.f) { P.Morph = NagaraAstra::EaseOutBack(FMath::Min(P.Age / P.Rise, 1.f), 0.9f); }
				if (P.Fall > 0.f) { P.End = FMath::SmoothStep(0.f, 1.f, 1.f - FMath::Min((P.Life - P.Age) / P.Fall, 1.f)); }
				MID->SetScalarParameterValue(TEXT("Morph"), P.Morph);
				MID->SetScalarParameterValue(TEXT("SwingC"), P.SwingC);
				MID->SetScalarParameterValue(TEXT("SwingD"), P.SwingD);
				MID->SetScalarParameterValue(TEXT("End"), P.End);
			}
		}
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
	Light->SetIntensity(LightPeak * Env * LightGain);
}

void ANagaraAstraEffect::UpdatePools(float Dt)
{
	using namespace NagaraAstraParticleFlags;
	const APlayerController* Viewer = GetWorld()->GetFirstPlayerController();
	FVector Eye = FVector::ZeroVector;
	FRotator EyeRot = FRotator::ZeroRotator;
	if (Viewer)
	{
		Viewer->GetPlayerViewPoint(Eye, EyeRot);
	}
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

			// Solve constant gravity and linear drag over this step. Semi-implicit
			// Euler shortened fast trails and dropped debris too far on slow frames.
			const FVector Gravity(0., 0., P.Gravity);
			if (P.Drag > 0.f)
			{
				const double Decay = FMath::Exp(-double(P.Drag) * Dt);
				const double Travel = (1. - Decay) / P.Drag;
				P.Pos += P.Vel * Travel + Gravity * ((Dt - Travel) / P.Drag);
				P.Vel = P.Vel * Decay + Gravity * Travel;
			}
			else
			{
				P.Pos += P.Vel * Dt + Gravity * (0.5 * Dt * Dt);
				P.Vel += Gravity * Dt;
			}
			if (P.SpinRad != 0.f)
			{
				P.Rot = FQuat(P.SpinAxis, P.SpinRad * Dt) * P.Rot;
			}

			const float U = P.Age / P.Life;
			FVector S = FMath::Lerp(P.Scale0, P.Scale1, FMath::InterpEaseOut(0.f, 1.f, U, 2.f));
			const float Env = NagaraAstra::SizeEnvelope(U, (P.Flags & NoGrow) ? 0.f : 0.12f, (P.Flags & KeepSize) ? 0.f : 0.4f);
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
			if (P.Flags & FaceCamera)
			{
				const float Roll = P.Seed * 2.f * PI + P.SpinRad * P.Age;
				Rot = FQuat((Eye - P.Pos).GetSafeNormal(), Roll) * FRotationMatrix::MakeFromZX(Eye - P.Pos, FVector::UpVector).ToQuat();
			}
			X.SetLocation(P.Pos);
			X.SetRotation(Rot);
			X.SetScale3D(S);
			// fade: bright at birth, eased out (the material multiplies glow by this)
			Pool.ISM->SetCustomDataValue(i, 0, FMath::InterpEaseIn(1.f, 0.f, U, 1.6f), false);
			Pool.ISM->SetCustomDataValue(i, 1, P.Seed, false);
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
	for (const FMark& M : Marks)
	{
		if (UDecalComponent* Decal = M.Decal.Get())
		{
			Decal->DestroyComponent();
		}
	}
	Marks.Reset();
	for (FPool& Pool : Pools)
	{
		Pool.ISM = nullptr;
		Pool.Particles.Reset();
		Pool.Transforms.Reset();
	}
}
