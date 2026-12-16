// NAGARA - the four Astra effect actors. Each owns its own gameplay shape, physics behaviour and particle look.
// Emerald light and obsidian thorns, drawn with our own meshes and ink material.

#pragma once

#include "CoreMinimal.h"
#include "NagaraAstraEffect.h"
#include "NagaraAstraEffects.generated.h"

class UInstancedStaticMeshComponent;

/**
 *  1. Vajra Breaker - an energy-charged ground strike. A dart of brass and emerald is thrown off the blade, dragging the air
 *  and a fan of dust and broken stone with it, and bursts in two torn rings of dust; everything in the cone is
 *  hit as the dart passes it (launched forward and up; breakables shatter).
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
	UPROPERTY() FNagaraPaintMorph DustArt;
	float Front = 0.f;
	float WaveTime = 0.5f;
	float LastEmit = 0.f;
	float Range = 900.f;
	bool bFirstFighter = true;
};

/**
 *  2. Serpent's Reach - a river breaks out of the blade: two waves run forward either side of a winding line, piercing
 *  everything on it and throwing targets sideways, and close over its end into one thin white seam of water.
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
	FVector FloorAt(float T) const;
	void DrawWaves();
	UPROPERTY() TObjectPtr<UStaticMesh> BillowMesh;
	UPROPERTY() TArray<TObjectPtr<UStaticMeshComponent>> Billows;

	TSet<TWeakObjectPtr<AActor>> HitActors;
	TSet<TWeakObjectPtr<UPrimitiveComponent>> HitComps;
	TArray<float> Ground;   // heights along the path
	FVector PrevHead = FVector::ZeroVector;
	float TravelTime = 0.6f;
	float TrailCarry = 0.f;
	UPROPERTY() FNagaraPaintMorph WaveArt;   // the low curl that grows into the tall breaker
	UPROPERTY() FNagaraPaintMorph SeamArt;   // the column where the two meet
	int32 Waves[2] = { 0, 0 };
	float SprayCarry = 0.f;
	bool bClosed = false;
	bool bFinished = false;
};

/**
 *  3. Divine Bastion - an empty coat of clear green cloth, sewn in gold thread, stands up round the warrior. While it stands it
 *  soaks most incoming damage (the combat component routes hits through it), reflects projectiles, and pushes enemies
 *  and props outward. When its time or strength runs out the seams give: threads fly loose and everything is shoved back.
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

	/** How loosely the coat sits on the body (1 = as modelled) */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Astra|Look", meta=(ClampMin=0.5, ClampMax=2))
	float CoatFit = 1.f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Astra|Look", meta=(ClampMin=0))
	float ThreadGlow = 1.1f;

	/** Outward acceleration on props and push speed on fighters inside the dome */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Astra|Physics", meta=(ClampMin=0, Units="cm/s"))
	float RepelSpeed = 450.f;

	/** How often the dome looks for things to push (Hz) - keeps queries cheap on mobile */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Astra|Budget", meta=(ClampMin=1, ClampMax=60))
	float RepelRate = 10.f;

	/** Seconds for the coat to be sewn around the body, collar to hem */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Astra|Look", meta=(ClampMin=0.05, Units="s"))
	float GrowTime = 0.34f;

private:
	void Repel(bool bInitialBlast);
	void Shatter();

	void LooseThreads(const FVector& At, int32 Num, const FVector& Dir, float Speed, float Length, float Life);

	float Radius = 260.f;
	float RepelCarry = 0.f;
	float MoteCarry = 0.f;
	float Flash = 0.f;
	float ShatterAge = 0.f;
	bool bShattered = false;

	/** The coat is worn: every piece follows the warrior's own bones */
	void MakeCoat();
	void UpdateCoat(float Dt);
	UPROPERTY() TObjectPtr<UStaticMesh> ArmorMesh;
	UPROPERTY() TObjectPtr<UStaticMesh> HaloMesh;
	UPROPERTY() TObjectPtr<UStaticMeshComponent> Armor;
	UPROPERTY() TObjectPtr<UStaticMeshComponent> Halo;
	UPROPERTY() FNagaraPaintMorph ThreadsArt;   // the gold threads that stream from the coat's front
	UPROPERTY() FNagaraPaintMorph ButtonArt;    // all that is left of it
	int32 ThreadsId = 0;

	UPROPERTY() TObjectPtr<UStaticMesh> ChestMesh;
	UPROPERTY() TObjectPtr<UStaticMesh> SkirtMesh;
	UPROPERTY() TObjectPtr<UStaticMesh> SleeveUpperMesh;
	UPROPERTY() TObjectPtr<UStaticMesh> SleeveLowerMesh;
	UPROPERTY() TObjectPtr<UTexture2D> ClothPaint;
	UPROPERTY() TObjectPtr<UTexture2D> SleevePaint;

	/** Chest, skirt, upper sleeve L/R, lower sleeve L/R */
	UPROPERTY() TArray<TObjectPtr<UStaticMeshComponent>> CoatParts;
	FVector Sway = FVector::ZeroVector;
};

/**
 *  4. Vajra Storm (ultimate, activation pass) - rain hangs in the air while the warrior rises and takes the shape of an
 *  elephant; it charges as he slams down and breaks in heavy white water, then strikes rain around for a few seconds (a seal on the ground warns, then the bolt),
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
	float RainCarry = 0.f;
	UPROPERTY() FNagaraPaintMorph BeastArt;
	int32 BeastId = 0;
	int32 Strides = 0;
	float SprayCarry = 0.f;
	void DriveBeast(float Dt);
};

/**
 *  The wind-up every Astra shares: a seal draws itself under the hero while needles of light are pulled into the chest.
 *  Three add their own sign: brass hoops run down the raised blade (Breaker), dry leaves turn (Serpent), rain hangs (Storm).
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

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Astra")
	TObjectPtr<UInstancedStaticMeshComponent> Hoops;

private:
	void DrawHoops();

	UPROPERTY()
	TObjectPtr<UStaticMesh> LeafMesh;
	UPROPERTY() FNagaraPaintMorph BeastArt;   // the same picture the Storm carries on with
	int32 FormId = 0;
	bool bFormed = false;
	TArray<FTransform> HoopXf;
	float Carry = 0.f;
};
