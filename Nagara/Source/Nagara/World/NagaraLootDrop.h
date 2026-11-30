// NAGARA - a piece of gear lying where it dropped (loot core task 3, 2026-11-30): a column of light in its tier colour that
// rises out of the ground, a glowing core, a point light, and its name above it. Walking over it puts it in the bag (the
// profile save) with a banner; a full bag leaves it lying there. Plan: Docs/Plans/2026-11-30-loot-core-plan.md

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "NagaraLoot.h"
#include "NagaraLootDrop.generated.h"

class USphereComponent;
class UStaticMeshComponent;
class UPointLightComponent;
class UTextRenderComponent;
class UMaterialInstanceDynamic;
class USoundBase;

UCLASS()
class NAGARA_API ANagaraLootDrop : public AActor
{
	GENERATED_BODY()

public:
	ANagaraLootDrop();

	/** Sets the item and dresses the drop in its tier colour. bAnnounce: a legendary or set piece shows a banner as it falls. */
	void InitItem(const FNagaraGearItem& InItem, bool bAnnounce = true);
	const FNagaraGearItem& GetItem() const { return Item; }
	/** The beam's colour, as set on its material (for the loot check) */
	FLinearColor GetBeamColour() const { return BeamColour; }
	/** "RARE HELM", "LEGENDARY WEAPON - EXECUTIONER'S OATH" */
	static FString DisplayName(const FNagaraGearItem& Item);
	/** The item's main stat and affix count, for the pickup banner */
	static FString Summary(const FNagaraGearItem& Item);

	virtual void Tick(float DeltaSeconds) override;

	/** Beam height (cm) and how long it takes to rise (s) */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Loot") float BeamHeight = 900.f;
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Loot") float RiseTime = 0.5f;

	/** PLACEHOLDER synthesised sounds (Tools/Audio/gen_loot_sounds.py): a glint on every drop, a swell on top for announced
	 *  legendary and set drops, a blip on pickup */
	UPROPERTY(EditAnywhere, Category="Loot|Sound") TSoftObjectPtr<USoundBase> DropSound;
	UPROPERTY(EditAnywhere, Category="Loot|Sound") TSoftObjectPtr<USoundBase> LegendarySound;
	UPROPERTY(EditAnywhere, Category="Loot|Sound") TSoftObjectPtr<USoundBase> PickupSound;
	/** The drop glint's pitch and volume per tier (Common, Magic, Rare, Legendary, Set): rarer rings higher and louder */
	UPROPERTY(EditAnywhere, Category="Loot|Sound") TArray<float> TierPitch;
	UPROPERTY(EditAnywhere, Category="Loot|Sound") TArray<float> TierVolume;
	/** True when the three default loot sounds load (for the loot check) */
	static bool AreSoundsReady();

protected:
	virtual void BeginPlay() override;

	UFUNCTION()
	void OnTriggerOverlap(UPrimitiveComponent* OverlappedComp, AActor* OtherActor, UPrimitiveComponent* OtherComp, int32 OtherBodyIndex,
		bool bFromSweep, const FHitResult& SweepResult);

	UPROPERTY(VisibleAnywhere, Category="Components") TObjectPtr<USphereComponent> Trigger;
	UPROPERTY(VisibleAnywhere, Category="Components") TObjectPtr<UStaticMeshComponent> Beam;
	UPROPERTY(VisibleAnywhere, Category="Components") TObjectPtr<UStaticMeshComponent> Core;
	UPROPERTY(VisibleAnywhere, Category="Components") TObjectPtr<UPointLightComponent> Glow;
	UPROPERTY(VisibleAnywhere, Category="Components") TObjectPtr<UTextRenderComponent> Label;
	UPROPERTY(Transient) TObjectPtr<UMaterialInstanceDynamic> BeamMat;
	UPROPERTY(Transient) TObjectPtr<UMaterialInstanceDynamic> CoreMat;

private:
	FNagaraGearItem Item;
	FLinearColor BeamColour = FLinearColor::White;
	float Age = 0.f;
	bool bTaken = false;
	/** Legendary and set drops pulse their light round BaseGlow */
	bool bPulse = false;
	float BaseGlow = 0.f;
};
