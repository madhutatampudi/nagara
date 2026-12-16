// NAGARA - melee hit sparks: one persistent, pooled effect actor per world, reused for every landed blow.
// It is the Astra effect base with no cast behind it, so it shares the budgeted instanced-mesh pools.

#pragma once

#include "CoreMinimal.h"
#include "NagaraAstraEffect.h"
#include "NagaraHitSparks.generated.h"

UCLASS()
class ANagaraHitSparks : public ANagaraAstraEffect
{
	GENERATED_BODY()

public:

	ANagaraHitSparks();

	/** Sparks where a melee blow lands. A guarded blow throws an emerald ring instead of the gold burst. */
	void PlayHit(const FVector& Location, const FVector& Normal, bool bBlocked);
	/** Intense Sekiro steel-on-steel deflect burst: bright golden clash ring and high-velocity directional sparks. */
	void PlayDeflect(const FVector& Location, const FVector& Normal);
	void ShedEdge(const FVector& Grip, const FVector& Tip, const FVector& Travel, int32 Tier);
	void ContactFan(const FVector& Center, const FVector& Direction, bool bHeavy);

protected:

	/** Never ends: the actor is kept and reused for every hit in the world */
	virtual bool IsAstraDone() const override { return false; }

	/** Gold sparks per landed blow, before the particle budget (nagara.Astra.ParticleScale) */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Hit|Sparks", meta=(ClampMin=0, ClampMax=64))
	int32 SparkCount = 8;

	/** Spark launch speed range (cm/s) */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Hit|Sparks", meta=(ClampMin=0, Units="cm/s"))
	float SparkSpeedMin = 250.f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Hit|Sparks", meta=(ClampMin=0, Units="cm/s"))
	float SparkSpeedMax = 700.f;

	/** Life of one spark (s) */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Hit|Sparks", meta=(ClampMin=0.01, Units="s"))
	float SparkLife = 0.25f;

	/** Sparks in a guarded blow's emerald burst */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Hit|Block", meta=(ClampMin=0, ClampMax=32))
	int32 BlockSparkCount = 4;

	/** Radius (cm) the emerald guard ring grows to */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Hit|Block", meta=(ClampMin=0, Units="cm"))
	float BlockRingRadius = 45.f;

	/** Life of the guard ring (s) */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Hit|Block", meta=(ClampMin=0.01, Units="s"))
	float BlockRingLife = 0.22f;
};
