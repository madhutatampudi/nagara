// NAGARA - base actor for the four Astra effects: a budgeted, mobile-friendly CPU particle system drawn with
// instanced cube / cylinder meshes (no Niagara or authored assets needed), a light pulse, an optional ground decal,
// and helpers that send hits back to the caster's combat component. Subclasses own the gameplay shape.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "NagaraAstraTypes.h"
#include "NagaraAstraEffect.generated.h"

class UInstancedStaticMeshComponent;
class UMaterialInstanceDynamic;
class UMaterialInterface;
class UPointLightComponent;
class UPrimitiveComponent;
class USceneComponent;
class UStaticMeshComponent;
class UNagaraCombatComponent;

/** Which instanced mesh a particle is drawn with */
namespace NagaraAstraPool
{
	enum Type : uint8 { Energy, Gold, Stone, Ring, GoldRing, Count };
}

/** Particle behaviour flags */
namespace NagaraAstraParticleFlags
{
	enum : uint8
	{
		None = 0,
		Stretch = 1,     // long axis follows the velocity (sparks, streaks)
		FlattenOut = 2,  // fades out by flattening Z only (rings, ground cracks)
		ThinOut = 4,     // fades out by thinning X/Y only (light pillars)
		NoGrow = 8       // starts at full size (the grow-in is part of Scale0 -> Scale1)
	};
}

struct FNagaraAstraParticle
{
	FVector Pos = FVector::ZeroVector;
	FVector Vel = FVector::ZeroVector;
	FQuat Rot = FQuat::Identity;
	FVector SpinAxis = FVector::UpVector;
	FVector Scale0 = FVector::OneVector;
	FVector Scale1 = FVector::OneVector;
	float SpinRad = 0.f;   // rad/s
	float Age = 0.f;
	float Life = 0.f;      // 0 = dead slot
	float Gravity = 0.f;   // cm/s^2 (negative = falls)
	float Drag = 0.f;      // 1/s, exponential
	uint8 Flags = 0;
};

/** A thing an Astra may hit */
struct FNagaraAstraCandidate
{
	TWeakObjectPtr<AActor> Actor;
	TWeakObjectPtr<UPrimitiveComponent> Comp;
	FVector Location = FVector::ZeroVector;
	bool bDone = false;
};

UCLASS(Abstract)
class ANagaraAstraEffect : public AActor
{
	GENERATED_BODY()

public:

	ANagaraAstraEffect();

	/** Starts the effect at the actor's location. Aim is the horizontal cast direction. */
	void StartAstra(UNagaraCombatComponent* InCombat, const FNagaraAstraSpec& InSpec, const FVector& InAim);

	virtual void Tick(float DeltaSeconds) override;

	/** Divine Bastion hooks (base: nothing) */
	virtual void OnBarrierAbsorb(const FVector& From) {}
	virtual void BreakBarrier() {}

	/** Live particles over all pools (budget checks and tests) */
	int32 GetLiveParticleCount() const;

	const FNagaraAstraSpec& GetSpec() const { return Spec; }

protected:

	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;

	/** Called once from StartAstra after pools are ready */
	virtual void BeginAstra() {}

	/** Gameplay / emission per frame (DeltaSeconds already includes time dilation) */
	virtual void TickAstra(float DeltaSeconds) {}

	/** True once the gameplay part is over; the actor then lingers only until its particles and light are gone */
	virtual bool IsAstraDone() const { return true; }

	// ---------------- components ----------------

	UPROPERTY(VisibleAnywhere, Category="Astra")
	TObjectPtr<USceneComponent> Root;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Astra")
	TObjectPtr<UPointLightComponent> Light;

	/** Emerald shards, motes, crescent segments */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Astra")
	TObjectPtr<UInstancedStaticMeshComponent> EnergyPool;

	/** Gold sparks and rune tiles (the gold accents) */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Astra")
	TObjectPtr<UInstancedStaticMeshComponent> GoldPool;

	/** Rock chunks thrown out of the ground */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Astra")
	TObjectPtr<UInstancedStaticMeshComponent> StonePool;

	/** Cylinders: shockwave rings, telegraph circles, light pillars */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Astra")
	TObjectPtr<UInstancedStaticMeshComponent> RingPool;

	/** Cylinders: gold/accent shockwave rings and telegraph circles */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Astra")
	TObjectPtr<UInstancedStaticMeshComponent> GoldRingPool;

	/** One sphere: the Bastion dome, the Storm's flash dome */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Astra")
	TObjectPtr<UStaticMeshComponent> Shape;

	/** Flat floor fissure disc driven by M_AstraCrackDecal (Surface Unlit Translucent) */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Astra")
	TObjectPtr<UStaticMeshComponent> CrackDisc;

	// ---------------- look (phase6_astras.py assigns the emissive materials) ----------------

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Astra|Look")
	TObjectPtr<UMaterialInterface> EnergyMaterial;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Astra|Look")
	TObjectPtr<UMaterialInterface> GoldMaterial;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Astra|Look")
	TObjectPtr<UMaterialInterface> StoneMaterial;

	/** Dome / flash sphere material (translucent fresnel in phase6_astras.py) */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Astra|Look")
	TObjectPtr<UMaterialInterface> ShapeMaterial;

	/** Hollow ground shockwave ring material (radial ring mask; falls back to EnergyMaterial if unset) */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Astra|Look")
	TObjectPtr<UMaterialInterface> RingMaterial;

	/** Optional deferred decal left on the ground (crack / scorch). None = skipped. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Astra|Look")
	TObjectPtr<UMaterialInterface> DecalMaterial;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Astra|Look", meta=(ClampMin=0, Units="s"))
	float DecalLife = 4.f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Astra|Look")
	FLinearColor EnergyColor = FLinearColor(0.04f, 1.f, 0.38f);

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Astra|Look")
	FLinearColor GoldColor = FLinearColor(1.f, 0.7f, 0.18f);

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Astra|Look")
	FLinearColor StoneColor = FLinearColor(0.16f, 0.14f, 0.12f);

	/** Emissive multiplier sent to the materials' "Glow" parameter */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Astra|Look", meta=(ClampMin=0))
	float Glow = 10.f;

	/** Pool sizes before the nagara.Astra.ParticleScale budget is applied */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Astra|Budget", meta=(ClampMin=0, ClampMax=512))
	int32 EnergyCapacity = 96;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Astra|Budget", meta=(ClampMin=0, ClampMax=512))
	int32 GoldCapacity = 48;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Astra|Budget", meta=(ClampMin=0, ClampMax=512))
	int32 StoneCapacity = 40;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Astra|Budget", meta=(ClampMin=0, ClampMax=128))
	int32 RingCapacity = 8;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Astra|Look", meta=(ClampMin=0, Units="cm"))
	float LightRadius = 1600.f;

	// ---------------- particle helpers ----------------

	/** Returns false when the pool is full (the spawn is skipped rather than popping an older particle) */
	bool SpawnParticle(uint8 Pool, const FVector& Pos, const FVector& Vel, const FVector& Scale0, const FVector& Scale1,
		float Life, float Gravity = 0.f, float Drag = 0.f, float SpinDegPerSec = 0.f, uint8 Flags = 0, const FQuat& Rot = FQuat::Identity);

	/** Flat expanding ring (cylinder) on the ground */
	void SpawnRing(const FVector& Center, float RadiusFrom, float RadiusTo, float Life, float Thickness = 6.f, bool bGold = false);

	/** Radial burst of stretched sparks */
	void SpawnSparks(uint8 Pool, const FVector& Center, int32 Num, float SpeedMin, float SpeedMax, float UpBias, float Life, float Size = 0.06f);

	/** Tumbling chunks thrown along Dir (zero Dir = all around) */
	void SpawnChunks(uint8 Pool, const FVector& Center, int32 Num, const FVector& Dir, float SpeedMin, float SpeedMax, float Lift, float SizeMin, float SizeMax, float Life);

	/** Eased light flash at Location */
	void PulseLight(const FVector& Location, float Intensity, float Duration);

	/** Fading ground decal (only if DecalMaterial is set) */
	void SpawnGroundDecal(const FVector& Location, float Radius, float Yaw = 0.f);

	/** Number of particles to emit after the budget scale (at least Min) */
	int32 Budget(int32 Num, int32 Min = 1) const;

	/** Material instance helper ("Color" and "Glow" parameters) */
	UMaterialInstanceDynamic* MakeMID(UMaterialInterface* Base, const FLinearColor& Color, float InGlow);

	// ---------------- gameplay helpers ----------------

	/** Overlap query for everything an Astra can affect, owner excluded */
	void GatherCandidates(const FVector& Center, float Radius, TArray<FNagaraAstraCandidate>& Out) const;

	/** Sends one hit to the combat component; respects the per-cast prop budget. Returns true if a fighter was hit. */
	bool ApplyHit(AActor* Target, UPrimitiveComponent* Comp, float BaseDamage, float ForceScale, const FVector& PushDir, const FVector& ImpactPoint, bool bPlayHitFeel);

	/** Ground height below Location (falls back to Location.Z) */
	float GroundZ(const FVector& Location) const;

	TWeakObjectPtr<UNagaraCombatComponent> Combat;
	FNagaraAstraSpec Spec;
	FVector Aim = FVector::ForwardVector;
	FVector Origin = FVector::ZeroVector;
	float Age = 0.f;
	float SizeScale = 1.f;
	FRandomStream Rng;

private:

	struct FPool
	{
		UInstancedStaticMeshComponent* ISM = nullptr;
		TArray<FNagaraAstraParticle> Particles;
		TArray<FTransform> Transforms;
		int32 Cursor = 0;
		int32 Live = 0;
		bool bDirty = false;
	};

	void InitPool(uint8 Index, UInstancedStaticMeshComponent* ISM, int32 Capacity, UMaterialInterface* Material, const FLinearColor& Color, float InGlow);
	void UpdatePools(float DeltaSeconds);
	void UpdateLight(float DeltaSeconds);
	void UpdateCrackDisc(float DeltaSeconds);

	FPool Pools[NagaraAstraPool::Count];
	UPROPERTY() TObjectPtr<UMaterialInstanceDynamic> CrackDiscMID;
	int32 PropsPushed = 0;
	float LightPeak = 0.f;
	float LightAge = 0.f;
	float LightDuration = 0.f;
	float CrackAge = 0.f;
	float CrackDuration = 0.f;
	bool bStarted = false;
};
