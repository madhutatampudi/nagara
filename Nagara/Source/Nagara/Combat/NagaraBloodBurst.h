// NAGARA - procedural blood (combat-souls, 2026-11-30; owner priority "blood splashes", no download): one persistent, pooled
// effect actor per combat component, reused for every blow that lands on an enemy. Dark, wet droplets are thrown away from
// the attacker and fall; a splat decal fades in where they land and fades out a few seconds later.
// Off with nagara.Blood 0 (or UNagaraCombatComponent::bBloodOnHit). Materials: Tools/Python/blood_materials.py.

#pragma once

#include "CoreMinimal.h"
#include "NagaraAstraEffect.h"
#include "NagaraBloodBurst.generated.h"

UCLASS()
class ANagaraBloodBurst : public ANagaraAstraEffect
{
	GENERATED_BODY()

public:

	ANagaraBloodBurst();

	/** Blood where a blow lands: droplets thrown along Dir (away from the attacker), a splat where they land.
	 *  Strength scales the droplet count and splat size (a light blow 1, a heavy one about 1.6). */
	void PlayBlood(const FVector& Location, const FVector& Dir, float Strength);

	/** Splats laid so far, and droplets spawned by the last burst (for the combat check) */
	int32 GetSplatCount() const { return SplatsSpawned; }
	int32 GetLastDropCount() const { return LastDrops; }

protected:

	/** Never ends: the actor is kept and reused for every blow */
	virtual bool IsAstraDone() const override { return false; }

	/** Droplets per light blow, before the strength scale and the particle budget (nagara.Astra.ParticleScale) */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Blood|Drops", meta=(ClampMin=0, ClampMax=48))
	int32 DropCount = 12;

	/** Droplet launch speed range (cm/s) */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Blood|Drops", meta=(ClampMin=0, Units="cm/s"))
	float DropSpeedMin = 160.f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Blood|Drops", meta=(ClampMin=0, Units="cm/s"))
	float DropSpeedMax = 480.f;

	/** How much the droplets are thrown upward as well as away (0 = flat, 1 = as much up as out) */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Blood|Drops", meta=(ClampMin=0, ClampMax=2))
	float DropLift = 1.0f;   // round 3: thrown straight away from the camera, drops hid behind the enemy; arc them up over the shoulders

	/** Sideways scatter of the droplets around the blow's line (0 = a straight jet) */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Blood|Drops", meta=(ClampMin=0, ClampMax=2))
	float DropSpread = 0.85f;

	/** Droplet size range (cm) */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Blood|Drops", meta=(ClampMin=0.1, Units="cm"))
	float DropSizeMin = 3.5f;   // 2026-11-30 round 2: 2-5.5 cm read as black specks beside the sparks

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Blood|Drops", meta=(ClampMin=0.1, Units="cm"))
	float DropSizeMax = 8.f;

	/** Life of one droplet (s) and the pull of gravity on it (cm/s^2) */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Blood|Drops", meta=(ClampMin=0.05, Units="s"))
	float DropLife = 0.65f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Blood|Drops")
	float DropGravity = -1500.f;

	/** Splat radius range (cm) for a light blow; scaled by the strength */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Blood|Splat", meta=(ClampMin=1, Units="cm"))
	float SplatRadiusMin = 26.f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Blood|Splat", meta=(ClampMin=1, Units="cm"))
	float SplatRadiusMax = 48.f;

	/** How far along the blow the splat lands (cm), and how long it stays (s) */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Blood|Splat", meta=(ClampMin=0, Units="cm"))
	float SplatDistance = 70.f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Blood|Splat", meta=(ClampMin=0.5, Units="s"))
	float SplatLife = 8.f;

	/** The splat waits for the droplets to land before it shows (s) */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Blood|Splat", meta=(ClampMin=0, Units="s"))
	float SplatDelay = 0.28f;

	/** At most one splat per this many seconds (a fast string paints one pool, not a carpet) */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Blood|Splat", meta=(ClampMin=0, Units="s"))
	float SplatMinInterval = 0.12f;

	/** Splat colour: a dark, wet red (linear) */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Blood|Look")
	FLinearColor BloodColor = FLinearColor(0.09f, 0.004f, 0.004f);

	/** Droplet colour: brighter than the splat so drops in the air read against armour and shadow (linear) */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Blood|Look")
	FLinearColor DropColor = FLinearColor(0.30f, 0.012f, 0.010f);

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Blood|Look")
	TObjectPtr<UMaterialInterface> SplatMaterial;

private:

	int32 SplatsSpawned = 0;
	int32 LastDrops = 0;
	double LastSplatTime = -100.0;
};
