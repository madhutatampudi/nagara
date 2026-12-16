// NAGARA - the four Astra effect actors. Each owns its own gameplay shape, physics behaviour and particle look.
// Emerald light and obsidian thorns, drawn with our own meshes and ink material.

#pragma once

#include "CoreMinimal.h"
#include "NagaraAstraEffect.h"
#include "NagaraAstraEffects.generated.h"

class UInstancedStaticMeshComponent;

/**
 *  1. Vajra Breaker - an energy-charged ground strike. A curved front of force runs forward through a cone: the ground
 *  splits behind it, obsidian thorns grow out of the split, rock and ink smoke fly, and everything in the cone is
 *  hit as the front reaches it (launched forward and up; breakables shatter).
 */
UCLASS()
class ANagaraAstra_VajraBreaker : public ANagaraAstraEffect
{
	GENERATED_BODY()

public:
	ANagaraAstra_VajraBreaker();

protected:
	virtual void BeginAstra() override;
	virtual void TickAstra(float DeltaSeconds) override;
	virtual bool IsAstraDone() const override { return Age >= WaveTime; }

	/** Distance between emissions along the wave (cm). Larger = fewer particles. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Astra|Budget", meta=(ClampMin=20, Units="cm"))
	float EmitSpacing = 70.f;

private:
	TArray<FNagaraAstraCandidate> Candidates;
	UPROPERTY(Transient)
	TObjectPtr<UMaterialInstanceDynamic> FrontMID;
	int32 Splits = 0;
	float Front = 0.f;
	float WaveTime = 0.5f;
	float LastEmit = 0.f;
	float Range = 900.f;
	bool bFirstFighter = true;
};

/**
 *  2. Serpent's Reach - an obsidian serpent lunges out of the blade, slithers forward at medium range, piercing everything
 *  on its path and throwing targets sideways off the line, then leaps and dives into the ground.
 */
UCLASS()
class ANagaraAstra_SerpentsReach : public ANagaraAstraEffect
{
	GENERATED_BODY()

public:
	ANagaraAstra_SerpentsReach();

protected:
	virtual void BeginAstra() override;
	virtual void TickAstra(float DeltaSeconds) override;
	virtual bool IsAstraDone() const override { return bFinished; }

	/** Body links, drawn along the path the head took (the head is Shape) */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Astra")
	TObjectPtr<UInstancedStaticMeshComponent> Body;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Astra|Look", meta=(ClampMin=4, ClampMax=48))
	int32 Links = 24;

	/** How far each link trails the one before it */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Astra|Look", meta=(ClampMin=0.005, Units="s"))
	float LinkLag = 0.018f;

	/** Sideways sway of the serpent path (cm) and its frequency (Hz) */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Astra|Look", meta=(ClampMin=0, Units="cm"))
	float SwayAmplitude = 55.f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Astra|Look", meta=(ClampMin=0))
	float SwayFrequency = 1.6f;

	/** Height of the serpent above the ground (cm) */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Astra|Look", meta=(Units="cm"))
	float Height = 95.f;

private:
	FVector HeadAt(float T, FVector* OutHeading = nullptr) const;
	FVector SpineAt(float T) const;
	void DrawSerpent();

	TSet<TWeakObjectPtr<AActor>> HitActors;
	TSet<TWeakObjectPtr<UPrimitiveComponent>> HitComps;
	TArray<FTransform> LinkXf;
	TArray<float> Ground;   // heights along the path
	FVector PrevHead = FVector::ZeroVector;
	float TravelTime = 0.6f;
	float TrailCarry = 0.f;
	bool bDived = false;
	bool bBurst = false;
	bool bFinished = false;
};

/**
 *  3. Divine Bastion - a bud of thorn petals closes over the warrior above a turning seal. While it stands it
 *  soaks most incoming damage (the combat component routes hits through it), reflects projectiles, and pushes enemies
 *  and props outward. When its time or strength runs out it shatters in a burst that shoves everything back.
 */
UCLASS()
class ANagaraAstra_DivineBastion : public ANagaraAstraEffect
{
	GENERATED_BODY()

public:
	ANagaraAstra_DivineBastion();

	virtual void OnBarrierAbsorb(const FVector& From) override;
	virtual void BreakBarrier() override;

	bool IsBarrierUp() const { return !bShattered; }

protected:
	virtual void BeginAstra() override;
	virtual void TickAstra(float DeltaSeconds) override;
	virtual bool IsAstraDone() const override { return bShattered && Age - ShatterAge > 0.5f; }
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Astra")
	TObjectPtr<UInstancedStaticMeshComponent> Petals;

	/** Petals in each of the two rings */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Astra|Look", meta=(ClampMin=3, ClampMax=16))
	int32 PetalCount = 8;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Astra|Look", meta=(ClampMin=0))
	float PetalGlow = 0.8f;

	/** Outward acceleration on props and push speed on fighters inside the dome */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Astra|Physics", meta=(ClampMin=0, Units="cm/s"))
	float RepelSpeed = 450.f;

	/** How often the dome looks for things to push (Hz) - keeps queries cheap on mobile */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Astra|Budget", meta=(ClampMin=1, ClampMax=60))
	float RepelRate = 10.f;

	/** Seconds for the bud to close */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Astra|Look", meta=(ClampMin=0.05, Units="s"))
	float GrowTime = 0.34f;

private:
	void Repel(bool bInitialBlast);
	void Shatter();

	void DrawPetals(float Open, float Burst);

	TArray<FTransform> PetalXf;
	float Radius = 260.f;
	float RepelCarry = 0.f;
	float MoteCarry = 0.f;
	float Flash = 0.f;
	float ShatterAge = 0.f;
	bool bShattered = false;

	UPROPERTY(Transient)
	TObjectPtr<UMaterialInstanceDynamic> PetalMID;
};

/**
 *  4. Vajra Storm (ultimate, activation pass) - the warrior rises and slams down: bolts, walls of light and
 *  a crown of thorns, then strikes rain around for a few seconds (a seal on the ground warns, then the bolt),
 *  each favouring a nearby enemy. Leaves him empowered (aura motes) for EmpowerTime. The armour / helmet transformation
 *  is out of scope here; UNagaraCombatComponent::OnVajraStormChanged is the hook for it.
 */
UCLASS()
class ANagaraAstra_VajraStorm : public ANagaraAstraEffect
{
	GENERATED_BODY()

public:
	ANagaraAstra_VajraStorm();

protected:
	virtual void BeginAstra() override;
	virtual void TickAstra(float DeltaSeconds) override;
	virtual bool IsAstraDone() const override;

	/** Seconds between the telegraph circle and the strike (anticipation) */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Astra|Look", meta=(ClampMin=0, Units="s"))
	float TelegraphTime = 0.3f;

	/** Aura motes per second while empowered */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Astra|Look", meta=(ClampMin=0))
	float AuraRate = 8.f;

private:
	struct FStrike
	{
		float Time = 0.f;
		FVector Location = FVector::ZeroVector;
		bool bTelegraphed = false;
		bool bDone = false;
	};

	FVector PickStrikePoint(int32 Index);
	void Strike(FStrike& S);
	void Bolt(const FVector& At, float HeightMetres, float Life);

	TArray<FStrike> Strikes;
	TSet<TWeakObjectPtr<AActor>> RecentTargets;
	float AuraCarry = 0.f;
};

/**
 *  The wind-up every Astra shares: a seal draws itself under the hero while needles of light are pulled into the chest.
 *  Purely visual; the combat component spawns it when a cast starts.
 */
UCLASS()
class ANagaraAstra_Gather : public ANagaraAstraEffect
{
	GENERATED_BODY()

public:
	ANagaraAstra_Gather();

protected:
	virtual void BeginAstra() override;
	virtual void TickAstra(float DeltaSeconds) override;
	virtual bool IsAstraDone() const override { return Age >= Spec.ImpactDelay; }

private:
	float Carry = 0.f;
};
