// NAGARA - the four Astra effect actors. Each owns its own gameplay shape, physics behaviour and particle look.
// All energy is emerald with gold accents; rune tiles stand in for the Sanskrit-inspired motifs until art exists.

#pragma once

#include "CoreMinimal.h"
#include "NagaraAstraEffect.h"
#include "NagaraAstraEffects.generated.h"

class UInstancedStaticMeshComponent;

/**
 *  1. Vajra Breaker - an energy-charged ground strike. A wave front runs forward through a cone: emerald cracks race
 *  along the ground, vajra spikes burst up at the front, rock chunks and gold sparks fly, and everything in the cone is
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

	/** Number of crack lines fanned through the cone */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Astra|Look", meta=(ClampMin=1, ClampMax=9))
	int32 CrackLines = 5;

	/** Distance between emissions along the wave (cm). Larger = fewer particles. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Astra|Budget", meta=(ClampMin=20, Units="cm"))
	float EmitSpacing = 70.f;

private:
	TArray<FNagaraAstraCandidate> Candidates;
	TArray<float> CrackYaw;
	TArray<float> CrackDone;
	float Front = 0.f;
	float WaveTime = 0.5f;
	float LastEmit = 0.f;
	float Range = 900.f;
	bool bFirstFighter = true;
};

/**
 *  2. Serpent's Reach - an emerald crescent that slithers forward at medium range, piercing everything on its path and
 *  throwing targets sideways off the line. Leaves a fading trail of motes and gold glints.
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

	/** Crescent segments */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Astra")
	TObjectPtr<UInstancedStaticMeshComponent> Crescent;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Astra|Look", meta=(ClampMin=3, ClampMax=31))
	int32 Segments = 13;

	/** Sideways sway of the serpent path (cm) and its frequency (Hz) */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Astra|Look", meta=(ClampMin=0, Units="cm"))
	float SwayAmplitude = 55.f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Astra|Look", meta=(ClampMin=0))
	float SwayFrequency = 1.6f;

	/** Height of the crescent above the ground (cm) */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Astra|Look", meta=(Units="cm"))
	float Height = 95.f;

private:
	FVector HeadAt(float T, FVector* OutHeading = nullptr) const;
	void DrawCrescent(const FVector& Head, const FVector& Heading, float Scale);

	TSet<TWeakObjectPtr<AActor>> HitActors;
	TSet<TWeakObjectPtr<UPrimitiveComponent>> HitComps;
	TArray<FTransform> SegmentXf;
	FVector PrevHead = FVector::ZeroVector;
	float TravelTime = 0.6f;
	float TrailCarry = 0.f;
	float DissolveAge = -1.f;
	bool bFinished = false;
	bool bFirstFighter = true;
};

/**
 *  3. Divine Bastion - a dome of emerald light around the warrior with orbiting gold rune tiles. While it stands it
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
	virtual bool IsAstraDone() const override { return bShattered && Age - ShatterAge > 0.2f; }
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Astra")
	TObjectPtr<UInstancedStaticMeshComponent> Runes;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Astra|Look", meta=(ClampMin=0, ClampMax=32))
	int32 RuneCount = 12;

	/** Rune orbit speed (deg/s) */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Astra|Look")
	float RuneSpin = 70.f;

	/** Outward acceleration on props and push speed on fighters inside the dome */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Astra|Physics", meta=(ClampMin=0, Units="cm/s"))
	float RepelSpeed = 450.f;

	/** How often the dome looks for things to push (Hz) - keeps queries cheap on mobile */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Astra|Budget", meta=(ClampMin=1, ClampMax=60))
	float RepelRate = 10.f;

	/** the dome's surface: the owner's Stylized Barrier Shader preset, tinted (nagara.FabVFX 0 keeps the built-in dome) */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Astra|Look")
	TSoftObjectPtr<UMaterialInterface> BarrierShader;

	/** Seconds for the dome to grow / collapse */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Astra|Look", meta=(ClampMin=0.05, Units="s"))
	float GrowTime = 0.28f;

private:
	void Repel(bool bInitialBlast);
	void Shatter();
	float DomeRadius() const;

	TArray<FTransform> RuneXf;
	float Radius = 260.f;
	float RepelCarry = 0.f;
	float MoteCarry = 0.f;
	float Flash = 0.f;
	float ShatterAge = 0.f;
	float CollapseFrom = 1.f;
	bool bShattered = false;

	UPROPERTY(Transient)
	TObjectPtr<UMaterialInstanceDynamic> DomeMID;

	UPROPERTY(Transient)
	TObjectPtr<UMaterialInstanceDynamic> RuneMID;
};

/**
 *  4. Vajra Storm (ultimate, activation pass) - the warrior rises and slams down: a massive emerald shockwave and flash
 *  dome, then divine strikes rain around him for a few seconds (gold telegraph circle, pillar of light, impact ring),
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

	TArray<FStrike> Strikes;
	TSet<TWeakObjectPtr<AActor>> RecentTargets;
	float FlashAge = -1.f;
	float AuraCarry = 0.f;

	UPROPERTY(Transient)
	TObjectPtr<UMaterialInstanceDynamic> FlashMID;
};
