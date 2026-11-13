// NAGARA - Asset 001, the Great Tree: a landmark assembled from separate, independently editable parts
// (stems fused into one trunk, primary and secondary roots, limbs, canopy clusters, simple collision).
// The proportions come from the owner's asset blueprint (Docs/Assets/001_GreatTree.md). This is the blockout
// stage of that blueprint built from scanned models, not the final sculpt.
// Story note: what has become of the tree by the time of the game is open canon. This actor shows the tree as an
// art asset only; it is not placed in the playable level.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "NagaraGreatTree.generated.h"

class ACameraActor;
class UHierarchicalInstancedStaticMeshComponent;
class UMaterialInterface;
class UStaticMesh;

UENUM()
enum class ENagaraTreePart : uint8
{
	Stem,           // great stems grown against the core: the folds of the trunk
	Core,           // the solid heart of the trunk, so no daylight shows between the stems
	Bough,          // huge leaning arms that carry the canopy far out from the trunk
	PrimaryRoot,
	SecondaryRoot,
	Limb,           // main visible branches low on the trunk
	Canopy          // foliage clusters
};

/** Modelling targets from the asset blueprint. Initial targets, not locked world dimensions. */
USTRUCT(BlueprintType)
struct FNagaraGreatTreeSpec
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, meta=(Units="cm")) float Height = 12000.f;
	UPROPERTY(EditAnywhere, meta=(Units="cm")) float CanopyDiameter = 30000.f;
	UPROPERTY(EditAnywhere, meta=(Units="cm")) float TrunkDiameter = 3200.f;
	/** Width of the largest exposed roots */
	UPROPERTY(EditAnywhere, meta=(Units="cm")) float PrimaryRootWidthMin = 800.f;
	UPROPERTY(EditAnywhere, meta=(Units="cm")) float PrimaryRootWidthMax = 1200.f;
	UPROPERTY(EditAnywhere, meta=(Units="cm")) float SecondaryRootWidthMin = 250.f;
	UPROPERTY(EditAnywhere, meta=(Units="cm")) float SecondaryRootWidthMax = 500.f;
	/** Length of the main visible branches */
	UPROPERTY(EditAnywhere, meta=(Units="cm")) float LimbLengthMin = 1200.f;
	UPROPERTY(EditAnywhere, meta=(Units="cm")) float LimbLengthMax = 2000.f;
	/** Height of one foliage cluster (a whole small tree used as a bough) */
	UPROPERTY(EditAnywhere, meta=(Units="cm")) float ClusterSizeMin = 2800.f;
	UPROPERTY(EditAnywhere, meta=(Units="cm")) float ClusterSizeMax = 4400.f;

	/** Where the crown begins, as a share of the tree's height */
	UPROPERTY(EditAnywhere, meta=(ClampMin=0.2, ClampMax=0.8)) float CrownStart = 0.42f;
	/** How far up the trunk the solid core reaches, as a share of the tree's height */
	UPROPERTY(EditAnywhere, meta=(ClampMin=0.1, ClampMax=0.9)) float CoreHeight = 0.5f;

	/** Stems around the core, plus one in the middle that reaches full height */
	UPROPERTY(EditAnywhere, meta=(ClampMin=1, ClampMax=24)) int32 Stems = 13;
	UPROPERTY(EditAnywhere, meta=(ClampMin=0, ClampMax=30)) int32 Boughs = 14;
	UPROPERTY(EditAnywhere, meta=(ClampMin=0, ClampMax=24)) int32 PrimaryRoots = 9;
	UPROPERTY(EditAnywhere, meta=(ClampMin=0, ClampMax=60)) int32 SecondaryRoots = 20;
	UPROPERTY(EditAnywhere, meta=(ClampMin=0, ClampMax=40)) int32 Limbs = 10;
	UPROPERTY(EditAnywhere, meta=(ClampMin=0, ClampMax=800)) int32 CanopyClusters = 300;
};

/** One part to place. Size is the target for that part: height (stem, bough, canopy), width (roots, core) or length (limb). */
struct FNagaraTreePiece
{
	ENagaraTreePart Part = ENagaraTreePart::Stem;
	/** Where the part is anchored, relative to the foot of the tree */
	FVector Anchor = FVector::ZeroVector;
	FQuat Rotation = FQuat::Identity;
	float Size = 0.f;
	/** Which model of its list to use (wraps) */
	int32 Variant = 0;
};

/** Pure layout rules: no world access, so the proportions can be unit tested. */
namespace NagaraGreatTree
{
	void Plan(const FNagaraGreatTreeSpec& Spec, int32 Seed, TArray<FNagaraTreePiece>& OutPieces);
	/** Highest point and widest spread (diameter) the canopy pieces are planned to reach */
	void PlannedExtent(const FNagaraGreatTreeSpec& Spec, const TArray<FNagaraTreePiece>& Pieces, float& OutHeight, float& OutCanopyDiameter);
}

UCLASS()
class ANagaraGreatTree : public AActor
{
	GENERATED_BODY()

public:

	ANagaraGreatTree();

	UPROPERTY(EditAnywhere, Category="Great Tree") FNagaraGreatTreeSpec Spec;
	UPROPERTY(EditAnywhere, Category="Great Tree") int32 Seed = 1;

	/** Whole trees: used large as the trunk stems (leaves hidden) and small as canopy clusters */
	UPROPERTY(EditAnywhere, Category="Great Tree|Models") TArray<TObjectPtr<UStaticMesh>> TreeMeshes;
	UPROPERTY(EditAnywhere, Category="Great Tree|Models") TArray<TObjectPtr<UStaticMesh>> RootMeshes;
	UPROPERTY(EditAnywhere, Category="Great Tree|Models") TArray<TObjectPtr<UStaticMesh>> LimbMeshes;

	/** Bark materials for the enlarged parts (same maps, tiled again for close-up detail), keyed by the model's own material */
	UPROPERTY(EditAnywhere, Category="Great Tree|Materials") TMap<TObjectPtr<UMaterialInterface>, TObjectPtr<UMaterialInterface>> LargeScaleMaterials;
	/** Hides the leaves of the trunk stems: at that size each leaf would be two metres long */
	UPROPERTY(EditAnywhere, Category="Great Tree|Materials") TObjectPtr<UMaterialInterface> HiddenLeafMaterial;

	virtual void Tick(float DeltaSeconds) override;

protected:

	virtual void BeginPlay() override;

private:

	void Build();
	UHierarchicalInstancedStaticMeshComponent* PartComponent(ENagaraTreePart Part, UStaticMesh* Mesh);
	void MeasureAndLog();

	UPROPERTY() TObjectPtr<UStaticMesh> CylinderMesh;
	UPROPERTY() TObjectPtr<UStaticMesh> CubeMesh;
	UPROPERTY(Transient) TArray<TObjectPtr<UHierarchicalInstancedStaticMeshComponent>> Parts;
	TMap<uint64, UHierarchicalInstancedStaticMeshComponent*> PartLookup;

	// -NagaraTreeShot: the views the asset checklist asks for, then quit
	bool bShots = false;
	int32 ShotStage = 0;
	double ShotTime = 0.0;
	UPROPERTY(Transient) TObjectPtr<ACameraActor> ShotCamera;
};
