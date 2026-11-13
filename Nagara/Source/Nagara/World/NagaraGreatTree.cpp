// NAGARA - Asset 001, the Great Tree (blockout from scanned models).

#include "NagaraGreatTree.h"
#include "Camera/CameraActor.h"
#include "Camera/CameraComponent.h"
#include "Components/HierarchicalInstancedStaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"
#include "GameFramework/PlayerController.h"
#include "Kismet/GameplayStatics.h"
#include "Materials/MaterialInterface.h"
#include "Math/RandomStream.h"
#include "Misc/CommandLine.h"
#include "Misc/Paths.h"
#include "UObject/ConstructorHelpers.h"
#include "UnrealClient.h"

DEFINE_LOG_CATEGORY_STATIC(LogNagaraTree, Log, All);

namespace
{
	FVector Radial(float AngleDeg)
	{
		return FVector(FMath::Cos(FMath::DegreesToRadians(AngleDeg)), FMath::Sin(FMath::DegreesToRadians(AngleDeg)), 0.f);
	}

	/** Upright, turned by Yaw, then leaned by LeanDeg toward the horizontal direction Toward */
	FQuat Leaning(const FVector& Toward, float LeanDeg, float YawDeg)
	{
		const FVector Axis = FVector::CrossProduct(FVector::UpVector, Toward).GetSafeNormal();
		const FQuat Lean = Axis.IsNearlyZero() ? FQuat::Identity : FQuat(Axis, FMath::DegreesToRadians(LeanDeg));
		return Lean * FQuat(FVector::UpVector, FMath::DegreesToRadians(YawDeg));
	}
}

void NagaraGreatTree::Plan(const FNagaraGreatTreeSpec& Spec, int32 Seed, TArray<FNagaraTreePiece>& Out)
{
	Out.Reset();
	FRandomStream Rng(Seed * 7907 + 17);
	auto Add = [&](ENagaraTreePart Part, const FVector& Anchor, const FQuat& Rotation, float Size) -> FNagaraTreePiece&
	{
		FNagaraTreePiece& P = Out.AddDefaulted_GetRef();
		P.Part = Part;
		P.Anchor = Anchor;
		P.Rotation = Rotation;
		P.Size = Size;
		P.Variant = Rng.RandRange(0, 1023);
		return P;
	};

	// ---- trunk: a solid core, one stem through its middle to the full height, and a ring of stems pressed
	// against it. A stem's own trunk is several metres across at this size, so the ring closes around the core.
	Add(ENagaraTreePart::Core, FVector(0.f, 0.f, -300.f), FQuat(FVector::UpVector, Rng.FRandRange(0.f, 2.f * PI)), Spec.TrunkDiameter * 0.62f);
	Add(ENagaraTreePart::Stem, FVector(0.f, 0.f, -150.f), FQuat(FVector::UpVector, Rng.FRandRange(0.f, 2.f * PI)), Spec.Height);
	const int32 Outer = FMath::Max(Spec.Stems - 1, 0);
	const float StemRing = Spec.TrunkDiameter * 0.36f;
	const float Turn = Rng.FRandRange(0.f, 360.f);
	for (int32 k = 0; k < Outer; ++k)
	{
		const float Angle = Turn + k * (360.f / Outer) + Rng.FRandRange(-6.f, 6.f);
		const FVector Dir = Radial(Angle);
		Add(ENagaraTreePart::Stem, Dir * StemRing * Rng.FRandRange(0.92f, 1.06f) - FVector(0.f, 0.f, 150.f),
			Leaning(Dir, Rng.FRandRange(3.f, 8.f), Rng.FRandRange(0.f, 360.f)), Spec.Height * Rng.FRandRange(0.62f, 0.80f));
	}
	// ---- boughs: arms leaving the trunk below the crown and leaning far out, to carry the canopy to its rim
	const float BoughTurn = Rng.FRandRange(0.f, 360.f);
	for (int32 k = 0; k < Spec.Boughs; ++k)
	{
		const float Angle = BoughTurn + k * (360.f / Spec.Boughs) + Rng.FRandRange(-9.f, 9.f);
		const FVector Dir = Radial(Angle);
		const float Lean = Rng.FRandRange(62.f, 72.f);
		const float LeanRad = FMath::DegreesToRadians(Lean);
		const float FootZ = Spec.Height * Spec.CrownStart * Rng.FRandRange(0.62f, 0.8f);
		// a bough is a whole tree lying outward: its crown spreads about half its length to every side, so its
		// length is held to what keeps that crown below the top of the Great Tree
		const float Length = FMath::Min(Spec.CanopyDiameter * 0.4f, (Spec.Height * 0.84f - FootZ) / (FMath::Cos(LeanRad) + 0.48f * FMath::Sin(LeanRad)));
		Add(ENagaraTreePart::Bough, Dir * Spec.TrunkDiameter * 0.3f + FVector(0.f, 0.f, FootZ),
			Leaning(Dir, Lean, Rng.FRandRange(0.f, 360.f)), Length);
	}

	// ---- primary roots: the largest, spreading from the foot of the trunk
	const float RootTurn = Rng.FRandRange(0.f, 360.f);
	for (int32 k = 0; k < Spec.PrimaryRoots; ++k)
	{
		const float Angle = RootTurn + k * (360.f / Spec.PrimaryRoots) + Rng.FRandRange(-10.f, 10.f);
		const float Width = Rng.FRandRange(Spec.PrimaryRootWidthMin, Spec.PrimaryRootWidthMax);
		// a root model is about one and a half times as long as it is wide; its inner end is buried in the trunk
		Add(ENagaraTreePart::PrimaryRoot, Radial(Angle) * (Spec.TrunkDiameter * 0.42f + Width * 0.6f) - FVector(0.f, 0.f, Width * 0.06f),
			FQuat(FVector::UpVector, FMath::DegreesToRadians(Angle)), Width);
	}
	// ---- secondary roots: smaller, further out, wandering
	for (int32 k = 0; k < Spec.SecondaryRoots; ++k)
	{
		const float Angle = Rng.FRandRange(0.f, 360.f);
		const float Width = Rng.FRandRange(Spec.SecondaryRootWidthMin, Spec.SecondaryRootWidthMax);
		const float Dist = Spec.TrunkDiameter * 0.5f + Spec.PrimaryRootWidthMax * Rng.FRandRange(0.9f, 2.4f);
		Add(ENagaraTreePart::SecondaryRoot, Radial(Angle) * Dist - FVector(0.f, 0.f, Width * 0.08f),
			FQuat(FVector::UpVector, FMath::DegreesToRadians(Angle + Rng.FRandRange(-35.f, 35.f))), Width);
	}

	// ---- limbs: the main visible branches, leaving the lower trunk and rising
	for (int32 k = 0; k < Spec.Limbs; ++k)
	{
		const float Angle = Rng.FRandRange(0.f, 360.f);
		const FVector Dir = Radial(Angle);
		const float Z = Spec.Height * Rng.FRandRange(0.16f, 0.32f);
		const float Rise = Rng.FRandRange(18.f, 42.f);
		// the limb model lies along its X axis: point X outward and upward
		const FQuat Rot = FQuat(FVector::UpVector, FMath::DegreesToRadians(Angle)) * FQuat(FVector::RightVector, FMath::DegreesToRadians(-Rise));
		Add(ENagaraTreePart::Limb, Dir * Spec.TrunkDiameter * 0.44f + FVector(0.f, 0.f, Z), Rot, Rng.FRandRange(Spec.LimbLengthMin, Spec.LimbLengthMax));
	}

	// ---- canopy: clusters in three layers (rim, middle, heart) of a dome that begins at CrownStart, so the
	// crown is full all the way through. Each cluster is a small tree whose crown faces outward: a lobed outline.
	const float DomeZ = Spec.Height * Spec.CrownStart + Spec.ClusterSizeMax * 0.3f;
	for (int32 k = 0; k < Spec.CanopyClusters; ++k)
	{
		const int32 Layer = k % 5 < 3 ? 0 : (k % 5 == 3 ? 1 : 2);
		const float Size = Rng.FRandRange(Spec.ClusterSizeMin, Spec.ClusterSizeMax);
		const float Azimuth = Rng.FRandRange(0.f, 360.f);
		// spread evenly over the dome's surface, which puts more clusters low and wide than at the top
		const float Elevation = FMath::RadiansToDegrees(FMath::Asin(Rng.FRandRange(0.02f, 1.f)));
		const float Shell = Layer == 0 ? Rng.FRandRange(0.9f, 1.0f) : (Layer == 1 ? Rng.FRandRange(0.6f, 0.8f) : Rng.FRandRange(0.3f, 0.5f));
		const float A = (Spec.CanopyDiameter * 0.5f - Size * 0.35f) * Shell;
		const float B = (Spec.Height - DomeZ - Size * 0.30f) * Shell;
		const float CosE = FMath::Cos(FMath::DegreesToRadians(Elevation));
		const float SinE = FMath::Sin(FMath::DegreesToRadians(Elevation));
		const FVector Crown = FVector(0.f, 0.f, DomeZ) + Radial(Azimuth) * (A * CosE) + FVector(0.f, 0.f, B * SinE);
		// lean the cluster outward, more near the rim than at the top
		const float Lean = FMath::Lerp(55.f, 6.f, FMath::Clamp(SinE, 0.f, 1.f)) * Rng.FRandRange(0.8f, 1.1f);
		const FQuat Rot = Leaning(Radial(Azimuth), Lean, Rng.FRandRange(0.f, 360.f));
		// anchored at its foot: the crown of a small tree sits about three quarters of the way up it
		Add(ENagaraTreePart::Canopy, Crown - Rot.RotateVector(FVector(0.f, 0.f, Size * 0.72f)), Rot, Size);
	}
}

void NagaraGreatTree::PlannedExtent(const FNagaraGreatTreeSpec& Spec, const TArray<FNagaraTreePiece>& Pieces, float& OutHeight, float& OutCanopyDiameter)
{
	OutHeight = 0.f;
	float Reach = 0.f;
	for (const FNagaraTreePiece& P : Pieces)
	{
		if (P.Part == ENagaraTreePart::Stem)
		{
			OutHeight = FMath::Max(OutHeight, float((P.Anchor + P.Rotation.RotateVector(FVector(0.f, 0.f, P.Size))).Z));
		}
		else if (P.Part == ENagaraTreePart::Canopy)
		{
			// a cluster's crown is about as wide as 0.7 of its height, centred three quarters of the way up
			const FVector Crown = P.Anchor + P.Rotation.RotateVector(FVector(0.f, 0.f, P.Size * 0.72f));
			OutHeight = FMath::Max(OutHeight, float(Crown.Z) + P.Size * 0.30f);
			Reach = FMath::Max(Reach, float(Crown.Size2D()) + P.Size * 0.35f);
		}
	}
	OutCanopyDiameter = Reach * 2.f;
}

// ------------------------------------------------------------------ actor

ANagaraGreatTree::ANagaraGreatTree()
{
	PrimaryActorTick.bCanEverTick = true;
	RootComponent = CreateDefaultSubobject<USceneComponent>(TEXT("Root"));
	RootComponent->SetMobility(EComponentMobility::Static);
	static ConstructorHelpers::FObjectFinder<UStaticMesh> Cylinder(TEXT("/Engine/BasicShapes/Cylinder"));
	static ConstructorHelpers::FObjectFinder<UStaticMesh> Cube(TEXT("/Engine/BasicShapes/Cube"));
	CylinderMesh = Cylinder.Object;
	CubeMesh = Cube.Object;
}

void ANagaraGreatTree::BeginPlay()
{
	Super::BeginPlay();
	Build();
	MeasureAndLog();
	bShots = FParse::Param(FCommandLine::Get(), TEXT("NagaraTreeShot"));
	ShotTime = GetWorld()->GetTimeSeconds();
}

UHierarchicalInstancedStaticMeshComponent* ANagaraGreatTree::PartComponent(ENagaraTreePart Part, UStaticMesh* Mesh)
{
	// one component per part and model, so each part of the tree can be shown, hidden or re-dressed on its own
	const uint64 Key = (uint64(Part) << 56) ^ uint64(GetTypeHash(Mesh));
	if (UHierarchicalInstancedStaticMeshComponent** Found = PartLookup.Find(Key))
	{
		return *Found;
	}
	UHierarchicalInstancedStaticMeshComponent* Comp = NewObject<UHierarchicalInstancedStaticMeshComponent>(this);
	Comp->SetMobility(EComponentMobility::Static);
	Comp->SetStaticMesh(Mesh);
	Comp->SetCollisionProfileName(TEXT("NoCollision"));
	Comp->SetCanEverAffectNavigation(false);
	if (Part != ENagaraTreePart::Canopy)
	{
		const TArray<FStaticMaterial>& Slots = Mesh->GetStaticMaterials();
		for (int32 i = 0; i < Slots.Num(); ++i)
		{
			UMaterialInterface* Own = Slots[i].MaterialInterface;
			if ((Part == ENagaraTreePart::Stem || Part == ENagaraTreePart::Bough) && HiddenLeafMaterial && Slots[i].MaterialSlotName.ToString().Contains(TEXT("leaves")))
			{
				Comp->SetMaterial(i, HiddenLeafMaterial);
			}
			else if (const TObjectPtr<UMaterialInterface>* Large = LargeScaleMaterials.Find(Own))
			{
				Comp->SetMaterial(i, Large->Get());
			}
		}
	}
	Comp->SetupAttachment(RootComponent);
	Comp->RegisterComponent();
	Parts.Add(Comp);
	PartLookup.Add(Key, Comp);
	return Comp;
}

void ANagaraGreatTree::Build()
{
	TArray<FNagaraTreePiece> Pieces;
	NagaraGreatTree::Plan(Spec, Seed, Pieces);
	const FVector Origin = GetActorLocation();
	int32 Counts[7] = { 0, 0, 0, 0, 0, 0, 0 };
	for (const FNagaraTreePiece& P : Pieces)
	{
		const bool bRoot = P.Part == ENagaraTreePart::PrimaryRoot || P.Part == ENagaraTreePart::SecondaryRoot;
		const bool bCore = P.Part == ENagaraTreePart::Core;
		const TArray<TObjectPtr<UStaticMesh>>& List = bRoot ? RootMeshes : (P.Part == ENagaraTreePart::Limb || bCore ? LimbMeshes : TreeMeshes);
		if (List.Num() == 0)
		{
			continue;
		}
		UStaticMesh* Mesh = List[P.Variant % List.Num()];
		const FBox Box = Mesh->GetBoundingBox();
		const FVector Size = Box.GetSize().ComponentMax(FVector(1.f));
		float Scale = 1.f;
		FVector Pivot = FVector::ZeroVector; // the point of the model that sits on the anchor
		if (bRoot)
		{
			// Size is the root's width: the shorter of its two horizontal sides; it rests on its underside
			Scale = P.Size / float(FMath::Min(Size.X, Size.Y));
			Pivot = FVector(Box.GetCenter().X, Box.GetCenter().Y, Box.Min.Z);
		}
		else if (P.Part == ENagaraTreePart::Limb)
		{
			// Size is the limb's length along X; it is held by its inner end
			Scale = P.Size / float(Size.X);
			Pivot = FVector(Box.Min.X, Box.GetCenter().Y, Box.GetCenter().Z);
		}
		else
		{
			// Size is the height; it stands on its foot
			Scale = P.Size / float(Size.Z);
			Pivot = FVector(Box.GetCenter().X, Box.GetCenter().Y, Box.Min.Z);
		}
		FQuat Rotation = P.Rotation;
		FVector Scale3(Scale);
		if (bCore)
		{
			// the trunk model lies along its X axis: stood on end, Size across, CoreHeight of the tree tall
			Rotation = P.Rotation * FQuat(FVector::RightVector, FMath::DegreesToRadians(-90.f));
			const float Across = P.Size / float(FMath::Max(Size.Y, Size.Z));
			Scale3 = FVector(Spec.Height * Spec.CoreHeight / float(Size.X), Across, Across);
			Pivot = FVector(Box.Min.X, Box.GetCenter().Y, Box.GetCenter().Z);
		}
		const FVector Location = Origin + P.Anchor - Rotation.RotateVector(Pivot * Scale3);
		PartComponent(P.Part, Mesh)->AddInstance(FTransform(Rotation, Location, Scale3), true);
		++Counts[int32(P.Part)];
	}

	// simplified collision: a post for the trunk and a low block along each primary root
	UHierarchicalInstancedStaticMeshComponent* Posts = NewObject<UHierarchicalInstancedStaticMeshComponent>(this);
	UHierarchicalInstancedStaticMeshComponent* Blocks = NewObject<UHierarchicalInstancedStaticMeshComponent>(this);
	for (UHierarchicalInstancedStaticMeshComponent* Comp : { Posts, Blocks })
	{
		Comp->SetMobility(EComponentMobility::Static);
		Comp->SetStaticMesh(Comp == Posts ? CylinderMesh : CubeMesh);
		Comp->SetCollisionProfileName(TEXT("BlockAll"));
		Comp->SetCollisionResponseToChannel(ECC_Camera, ECR_Ignore);
		Comp->SetCollisionResponseToChannel(ECC_Visibility, ECR_Ignore);
		Comp->SetVisibility(false);
		Comp->SetCastShadow(false);
		Comp->SetupAttachment(RootComponent);
		Comp->RegisterComponent();
		Parts.Add(Comp);
	}
	Posts->AddInstance(FTransform(FQuat::Identity, Origin + FVector(0.f, 0.f, 1500.f), FVector(Spec.TrunkDiameter * 0.9f / 100.f, Spec.TrunkDiameter * 0.9f / 100.f, 30.f)), true);
	for (const FNagaraTreePiece& P : Pieces)
	{
		if (P.Part == ENagaraTreePart::PrimaryRoot)
		{
			// lower than the root itself, so the hero can climb onto its outer end
			Blocks->AddInstance(FTransform(P.Rotation, Origin + FVector(P.Anchor.X, P.Anchor.Y, P.Size * 0.12f), FVector(P.Size * 1.0f, P.Size * 0.55f, P.Size * 0.24f) / 100.f), true);
		}
	}
	UE_LOG(LogNagaraTree, Display, TEXT("NAGARA_TREE built: %d stems, %d core, %d boughs, %d primary roots, %d secondary roots, %d limbs, %d canopy clusters, in %d separate components"),
		Counts[0], Counts[1], Counts[2], Counts[3], Counts[4], Counts[5], Counts[6], Parts.Num());
}

void ANagaraGreatTree::MeasureAndLog()
{
	// what was actually built, measured from the placed models (not from the plan)
	FBox All(ForceInit), Canopy(ForceInit);
	for (UHierarchicalInstancedStaticMeshComponent* Comp : Parts)
	{
		if (!Comp->IsVisible() || Comp->GetInstanceCount() == 0)
		{
			continue;
		}
		const FBox Bounds = Comp->CalcBounds(Comp->GetComponentTransform()).GetBox();
		All += Bounds;
	}
	float PlanHeight = 0.f, PlanCanopy = 0.f;
	TArray<FNagaraTreePiece> Pieces;
	NagaraGreatTree::Plan(Spec, Seed, Pieces);
	NagaraGreatTree::PlannedExtent(Spec, Pieces, PlanHeight, PlanCanopy);
	const FVector Origin = GetActorLocation();
	UE_LOG(LogNagaraTree, Display, TEXT("NAGARA_TREE measured: top %.1f m above its foot (target %.0f m); widest spread %.1f x %.1f m including bare branch tips (canopy target %.0f m, planned leaf spread %.1f m); trunk target %.0f m across"),
		(All.Max.Z - Origin.Z) / 100.f, Spec.Height / 100.f, All.GetSize().X / 100.f, All.GetSize().Y / 100.f, Spec.CanopyDiameter / 100.f, PlanCanopy / 100.f, Spec.TrunkDiameter / 100.f);
}

void ANagaraGreatTree::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);
	if (!bShots)
	{
		return;
	}
	APlayerController* PC = UGameplayStatics::GetPlayerController(this, 0);
	if (!PC)
	{
		return;
	}
	if (!ShotCamera)
	{
		ShotCamera = GetWorld()->SpawnActor<ACameraActor>(FVector::ZeroVector, FRotator::ZeroRotator);
		ShotCamera->GetCameraComponent()->SetConstraintAspectRatio(false);
		ShotCamera->GetCameraComponent()->SetFieldOfView(60.f);
		PC->SetViewTarget(ShotCamera);
		PC->ConsoleCommand(TEXT("nagara.HUD.Show 0"));
	}
	struct FView { const TCHAR* Name; FVector From; FVector At; };
	const float H = Spec.Height, W = Spec.CanopyDiameter, T = Spec.TrunkDiameter;
	const FView Views[] = {
		{ TEXT("GreatTree_1_Front.png"), FVector(-W * 1.25f, 0.f, H * 0.42f), FVector(0.f, 0.f, H * 0.46f) },
		{ TEXT("GreatTree_2_Side.png"), FVector(0.f, -W * 1.25f, H * 0.42f), FVector(0.f, 0.f, H * 0.46f) },
		{ TEXT("GreatTree_3_Back.png"), FVector(W * 1.25f, 0.f, H * 0.42f), FVector(0.f, 0.f, H * 0.46f) },
		{ TEXT("GreatTree_4_Top.png"), FVector(-10.f, 0.f, H * 2.6f), FVector(0.f, 0.f, 0.f) },
		{ TEXT("GreatTree_5_Perspective.png"), FVector(-W * 0.85f, -W * 0.65f, H * 0.16f), FVector(0.f, 0.f, H * 0.5f) },
		{ TEXT("GreatTree_6_HeroScale.png"), FVector(-T * 2.6f, -T * 0.35f, 200.f), FVector(-T * 1.2f, 0.f, H * 0.11f) },
		{ TEXT("GreatTree_7_Roots.png"), FVector(-T * 1.5f, T * 0.9f, 500.f), FVector(0.f, 0.f, 600.f) },
		{ TEXT("GreatTree_8_Bark.png"), FVector(-T * 0.95f, T * 0.15f, 320.f), FVector(0.f, 0.f, 900.f) },
		{ TEXT("GreatTree_9_UnderCanopy.png"), FVector(-T * 1.2f, -T * 1.0f, 300.f), FVector(T * 0.6f, T * 0.6f, H * 0.75f) },
	};
	const int32 NumViews = UE_ARRAY_COUNT(Views);
	const double Now = GetWorld()->GetTimeSeconds() - ShotTime;
	const int32 Index = ShotStage / 2;
	const double Base = 6.0 + Index * 3.5;
	if (Index >= NumViews)
	{
		if (Now > Base + 1.0)
		{
			bShots = false;
			FPlatformMisc::RequestExit(false, TEXT("NagaraTreeShot"));
		}
		return;
	}
	const FVector Origin = GetActorLocation();
	if (ShotStage % 2 == 0 && Now > Base)
	{
		const FVector From = Origin + Views[Index].From;
		ShotCamera->SetActorLocationAndRotation(From, (Origin + Views[Index].At - From).Rotation());
		// the hero stands in front of the trunk as a scale reference
		if (APawn* Pawn = PC->GetPawn())
		{
			Pawn->SetActorLocation(Origin + FVector(-T * 1.9f, 0.f, 120.f), false, nullptr, ETeleportType::TeleportPhysics);
		}
		++ShotStage;
	}
	else if (ShotStage % 2 == 1 && Now > Base + 3.0)
	{
		FScreenshotRequest::RequestScreenshot(FPaths::ProjectSavedDir() / TEXT("Screenshots") / Views[Index].Name, false, false);
		++ShotStage;
	}
}
