// NAGARA - articulated water elephant for Vajra Storm.
#include "NagaraMonsoonBeast.h"

#include "Components/SceneComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Misc/PackageName.h"
#include "UObject/ConstructorHelpers.h"

namespace NagaraMonsoon
{
	enum EPart : int32
	{
		Body, Head, EarL, EarR, Trunk0, Trunk1, Trunk2,
		UpperFL, UpperFR, UpperHL, UpperHR, LowerFL, LowerFR, LowerHL, LowerHR, Count
	};

	constexpr float Duration = 2.05f;
	constexpr float Stride = 310.f;
	constexpr float Period = 0.625f;
	constexpr float Stance = 0.51f;
	// Lateral sequence. Each hind foot touches down just before its forefoot.
	constexpr float Phase[4] = { 0.50f, 0.f, 0.66f, 0.16f };

	static FVector Hip(int32 Leg)
	{
		return FVector(Leg < 2 ? 106.f : -106.f, (Leg % 2) ? 55.f : -55.f, -42.f);
	}

	static FTransform Path(float Distance)
	{
		// Cross the far side of the slam camera, then curve into the gameplay camera's view.
		const float U = FMath::Clamp(Distance / 1100.f, 0.f, 1.f);
		const float Side = -330.f + 290.f * U * U * (3.f - 2.f * U);
		const float Slope = (290.f / 1100.f) * 6.f * U * (1.f - U);
		return FTransform(FQuat(FVector::UpVector, FMath::Atan(Slope)), FVector(Distance - 210.f, Side, 0.f));
	}

	static void Segment(UStaticMeshComponent* Part, const FVector& A, const FVector& B, const FVector& Forward, float Length)
	{
		const FVector Up = A - B; // all leg pieces extend from the top pivot along local -Z
		const FQuat Rotation = FRotationMatrix::MakeFromZX(Up.GetSafeNormal(), Forward).ToQuat();
		Part->SetRelativeTransform(FTransform(Rotation, A, FVector(1.f, 1.f, Up.Size() / Length)));
	}
}

ANagaraMonsoonBeast::ANagaraMonsoonBeast()
{
	using namespace NagaraMonsoon;
	PrimaryActorTick.bCanEverTick = true;
	PrimaryActorTick.bStartWithTickEnabled = false;
	InitialLifeSpan = Duration + 0.5f;
	SetCanBeDamaged(false);
	SetRootComponent(CreateDefaultSubobject<USceneComponent>(TEXT("Impact")));
	RootComponent->SetMobility(EComponentMobility::Movable);

	// Hard references on the component templates keep mesh loading out of the first slam.
	// The initial import commandlet can also run before these packages exist.
	auto ReadMesh = [](const TCHAR* Suffix) -> UStaticMesh*
	{
		const FString Name = FString::Printf(TEXT("SM_W1_%s"), Suffix);
		const FString Package = TEXT("/Game/World1/Monsoon/") + Name;
		if (!FPackageName::DoesPackageExist(Package)) { return nullptr; }
		return ConstructorHelpers::FObjectFinder<UStaticMesh>(*(Package + TEXT(".") + Name)).Object;
	};
	static UStaticMesh* const Meshes[] = {
		ReadMesh(TEXT("Body")), ReadMesh(TEXT("Head")), ReadMesh(TEXT("EarL")), ReadMesh(TEXT("EarR")),
		ReadMesh(TEXT("Trunk0")), ReadMesh(TEXT("Trunk1")), ReadMesh(TEXT("Trunk2")),
		ReadMesh(TEXT("LegUpper")), ReadMesh(TEXT("LegLower"))
	};
	Parts.Reserve(Count);
	for (int32 Index = 0; Index < Count; ++Index)
	{
		const int32 MeshIndex = Index < UpperFL ? Index : (Index < LowerFL ? 7 : 8);
		const FName PartName(*FString::Printf(TEXT("MonsoonPart%d"), Index));
		UStaticMeshComponent* Part = CreateDefaultSubobject<UStaticMeshComponent>(PartName);
		Part->SetupAttachment(RootComponent);
		Part->SetMobility(EComponentMobility::Movable);
		Part->SetStaticMesh(Meshes[MeshIndex]);
		Part->SetCollisionEnabled(ECollisionEnabled::NoCollision);
		Part->SetGenerateOverlapEvents(false);
		Part->SetCanEverAffectNavigation(false);
		Part->SetCastShadow(false);
		Part->SetReceivesDecals(false);
		Part->SetVisibility(false);
		Part->SetRenderCustomDepth(true); // M_W1_Tide draws only the nearest surface, so the joints inside never show
		Parts.Add(Part);
	}
}

bool ANagaraMonsoonBeast::Setup(FVector Origin, FVector Aim)
{
	using namespace NagaraMonsoon;
	if (Water || Parts.Num() != Count || GetNetMode() == NM_DedicatedServer) { return false; }
	for (UStaticMeshComponent* Part : Parts)
	{
		if (!Part || !Part->GetStaticMesh() || !Part->GetMaterial(0))
		{
			UE_LOG(LogTemp, Warning, TEXT("NAGARA_MONSOON missing mesh or water material on %s"), *GetNameSafe(Part));
			return false;
		}
	}
	Water = UMaterialInstanceDynamic::Create(Parts[Body]->GetMaterial(0), this);
	if (!Water) { return false; }
	for (UStaticMeshComponent* Part : Parts)
	{
		Part->SetMaterial(0, Water);
		if (Part->GetNumMaterials() > 1 && Part->GetMaterial(1))
		{
			if (!Ivory) { Ivory = UMaterialInstanceDynamic::Create(Part->GetMaterial(1), this); }
			if (Ivory) { Part->SetMaterial(1, Ivory); }
		}
	}
	SetActorLocationAndRotation(Origin, Aim.GetSafeNormal2D().Rotation());
	Pose();
	for (UStaticMeshComponent* Part : Parts) { Part->SetVisibility(true); }
	SetActorTickEnabled(true);
	UE_LOG(LogTemp, Display, TEXT("NAGARA_MONSOON START parts=%d ivory=%d ground=%d"), Parts.Num(), Ivory != nullptr, GroundHits);
	return true;
}

void ANagaraMonsoonBeast::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);
	Age += DeltaSeconds;
	if (!Water || Age >= NagaraMonsoon::Duration)
	{
		UE_LOG(LogTemp, Display, TEXT("NAGARA_MONSOON END age=%.2f contacts=%d ground=%d splashes=%d"), Age, Contacts, GroundHits, Splashes);
		Destroy();
		return;
	}
	Pose();
}

FVector ANagaraMonsoonBeast::GroundedStep(int32 Leg, float Distance, bool& bGrounded)
{
	using namespace NagaraMonsoon;
	bGrounded = false;
	FVector Spot = Path(Distance).TransformPosition(Hip(Leg));
	Spot.Z = 0.f;
	const FVector WorldSpot = GetActorTransform().TransformPosition(Spot);
	FCollisionQueryParams Params(SCENE_QUERY_STAT(NagaraMonsoonGround), false, this);
	if (GetOwner()) { Params.AddIgnoredActor(GetOwner()); }
	FHitResult Hit;
	if (GetWorld()->LineTraceSingleByObjectType(Hit, WorldSpot + FVector(0, 0, 220.f), WorldSpot - FVector(0, 0, 340.f),
		FCollisionObjectQueryParams(ECC_WorldStatic), Params) && Hit.ImpactNormal.Z > 0.55f && !Hit.bStartPenetrating)
	{
		Spot.Z = GetActorTransform().InverseTransformPosition(Hit.ImpactPoint).Z;
		bGrounded = true;
		++GroundHits;
	}
	return Spot;
}

void ANagaraMonsoonBeast::Pose()
{
	using namespace NagaraMonsoon;
	static const FName Life(TEXT("Life"));
	const float Reveal = FMath::SmoothStep(0.f, 0.13f, Age);
	const float Dissolve = FMath::SmoothStep(Duration - 0.48f, Duration, Age);
	const float Opacity = Reveal * (1.f - Dissolve);
	Water->SetScalarParameterValue(Life, Opacity);
	if (Ivory) { Ivory->SetScalarParameterValue(Life, Opacity); }

	const float Cycles = Age / Period;
	const float Beat = Cycles * 2.f * PI;
	const FTransform Frame = Path(Cycles * Stride);
	const FVector Along = Frame.GetUnitAxis(EAxis::X);
	FVector Sole[4];
	float FloorZ[4];
	int32 SplashBudget = 2;
	for (int32 Leg = 0; Leg < 4; ++Leg)
	{
		FFoot& Foot = Feet[Leg];
		const float Step = Cycles + Phase[Leg];
		const int32 Cycle = FMath::FloorToInt(Step);
		const float U = Step - Cycle;
		if (Foot.Cycle != Cycle)
		{
			// Sample once per new contact. Carry the previous landing target through
			// the transition to stance, even on a turn or a long frame.
			const float Distance = (Cycle - Phase[Leg] + 0.5f * Stance) * Stride;
			const bool bTouchDown = Foot.Cycle != INDEX_NONE || Phase[Leg] == 0.f;
			bool bGrounded = Foot.bNextGrounded;
			Foot.Plant = Foot.Cycle != INDEX_NONE && Cycle == Foot.Cycle + 1
				? Foot.Next : GroundedStep(Leg, Distance, bGrounded);
			Foot.Next = GroundedStep(Leg, Distance + Stride, Foot.bNextGrounded);
			Foot.Cycle = Cycle;
			if (bTouchDown && bGrounded)
			{
				++Contacts;
				if (OnPlant && SplashBudget > 0 && Dissolve < 0.75f && U < Stance)
				{
					OnPlant(GetActorTransform().TransformPosition(Foot.Plant));
					--SplashBudget;
					++Splashes;
				}
			}
		}
		const float Swing = FMath::Clamp((U - Stance) / (1.f - Stance), 0.f, 1.f);
		const float Lift = FMath::Square(FMath::Sin(PI * Swing));
		Sole[Leg] = FMath::Lerp(Foot.Plant, Foot.Next, FMath::SmoothStep(0.f, 1.f, Swing));
		// Weight stays over the current patch until lift-off. Interpolating over the
		// entire cycle would raise the body about 80 cm ahead of its feet on a climb.
		FloorZ[Leg] = float(Sole[Leg].Z);
		Sole[Leg].Z += Lift * (Leg < 2 ? 37.f : 27.f);
		Sole[Leg] += Frame.GetUnitAxis(EAxis::Y) * (Lift * ((Leg % 2) ? 7.f : -7.f));
	}

	// The chest settles a fraction of a beat after each forefoot strikes. Terrain
	// pitch follows the two axles while lateral weight transfer alternates sides.
	const float FrontZ = (FloorZ[0] + FloorZ[1]) * 0.5f;
	const float RearZ = (FloorZ[2] + FloorZ[3]) * 0.5f;
	const float AcrossZ = (FloorZ[1] + FloorZ[3] - FloorZ[0] - FloorZ[2]) * 0.5f;
	const float Settle = FMath::Cos(2.f * Beat - 0.75f);
	const float Sway = FMath::Cos(Beat - 0.9f);
	const float Rise = FMath::SmoothStep(0.f, 0.26f, Age);
	FVector Center = Frame.GetTranslation() + Frame.GetUnitAxis(EAxis::Y) * (Sway * 4.f);
	Center.Z = 216.f + (FrontZ + RearZ) * 0.5f - 4.5f * Settle - 12.f * (1.f - Rise);
	const float Pitch = FMath::Clamp(FMath::RadiansToDegrees(FMath::Atan2(FrontZ - RearZ, 212.f)), -21.f, 21.f);
	const float Roll = FMath::Clamp(FMath::RadiansToDegrees(FMath::Atan2(-AcrossZ, 110.f)), -13.f, 13.f);
	const FQuat ChestRotation = Frame.GetRotation() * FRotator(Pitch - 1.7f * Settle, 1.4f * Sway, Roll + 2.2f * Sway).Quaternion();
	const FTransform Chest(ChestRotation, Center);
	Parts[Body]->SetRelativeTransform(Chest);

	for (int32 Leg = 0; Leg < 4; ++Leg)
	{
		const FVector Socket = Chest.TransformPosition(Hip(Leg));
		const FVector Delta = Sole[Leg] - Socket;
		const float Distance = FMath::Max(float(Delta.Size()), 1.f);
		const FVector Axis = Delta / Distance;
		// The forelegs fold back at the elbow, the hind legs forward at the knee.
		// On uneven ground let the water stretch rather than lifting a planted sole.
		const FVector Pole = FVector::VectorPlaneProject(Along, Axis).GetSafeNormal() * (Leg < 2 ? -1.f : 1.f);
		const float Stretch = FMath::Max(1.f, Distance / 189.f);
		const float A = 100.f * Stretch, B = 90.f * Stretch;
		const float Projection = (A * A - B * B + Distance * Distance) / (2.f * Distance);
		const float Bend = FMath::Sqrt(FMath::Max(0.f, A * A - Projection * Projection));
		const FVector Joint = Socket + Axis * Projection + Pole * Bend;
		Segment(Parts[UpperFL + Leg], Socket, Joint, Along, 100.f);
		Segment(Parts[LowerFL + Leg], Joint, Sole[Leg], Along, 90.f);
	}

	// Start tucked under the impact, then lift the head and roll a trumpet through
	// the three trunk joints. The ears trail the head, with a slight left/right lag.
	const float Call = FMath::SmoothStep(0.08f, 0.48f, Age) * (1.f - FMath::SmoothStep(0.69f, 1.39f, Age));
	const float Nod = -8.f * (1.f - Rise) + 10.f * Call - 3.f * FMath::Cos(2.f * Beat - 1.6f);
	const FTransform Skull = FTransform(FRotator(Nod, 3.f * FMath::Sin(Beat - 0.4f), -2.f * Sway),
		FVector(130.f, 0.f, 32.f)) * Chest;
	Parts[Head]->SetRelativeTransform(Skull);
	for (int32 Side = 0; Side < 2; ++Side)
	{
		const float Sign = Side ? 1.f : -1.f;
		const float Flap = 8.f * FMath::Sin(Beat - 1.7f + Sign * 0.27f) + 14.f * Call;
		const FRotator Tilt(3.f * Settle, -Sign * Flap, -Sign * (5.f + 4.f * Sway));
		Parts[EarL + Side]->SetRelativeTransform(FTransform(Tilt, FVector(30.f, Sign * 55.f, 40.f)) * Skull);
	}
	FTransform Parent = Skull;
	for (int32 Link = 0; Link < 3; ++Link)
	{
		const FVector Pivot = Link == 0 ? FVector(125.f, 0.f, -10.f) : FVector(0.f, 0.f, -60.f);
		const float T = Age - 0.065f * Link;
		const float Curl = FMath::SmoothStep(0.04f, 0.45f, T) * (1.f - FMath::SmoothStep(0.64f, 1.36f, T));
		const float Wave = Beat - 0.8f * Link;
		const float Angle = (Link == 0 ? 20.f : -7.f) + (Link == 0 ? 27.f : 43.f) * Curl + 6.f * FMath::Sin(Wave);
		Parent = FTransform(FRotator(Angle, 2.f * Sway, 5.f * FMath::Cos(Wave)), Pivot) * Parent;
		Parts[Trunk0 + Link]->SetRelativeTransform(Parent);
	}
}
