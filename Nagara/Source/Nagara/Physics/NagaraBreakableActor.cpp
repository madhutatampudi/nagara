// NAGARA - breakable wall/barrier using mesh-swap destruction.

#include "NagaraBreakableActor.h"
#include "NagaraPhysicsBudget.h"
#include "NagaraPhysicsProp.h"
#include "NagaraPhysicsSubsystem.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"

ANagaraBreakableActor::ANagaraBreakableActor()
{
	PrimaryActorTick.bCanEverTick = false;

	Intact = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("Intact"));
	RootComponent = Intact;
	Intact->SetMobility(EComponentMobility::Movable);
	Intact->SetCollisionProfileName(UCollisionProfile::BlockAll_ProfileName);
}

void ANagaraBreakableActor::ReceiveImpact_Implementation(const FVector& Impulse, const FVector& Location, AActor* Source)
{
	UE_LOG(LogTemp, Verbose, TEXT("NAGARA_IMPACT %s hit by %s: impulse %.0f (threshold %.0f)"),
		*GetName(), *GetNameSafe(Source), Impulse.Size(), BreakImpulseThreshold);
	if (Impulse.Size() >= BreakImpulseThreshold)
	{
		Break(Location, Impulse);
	}
}

void ANagaraBreakableActor::Break(FVector Origin, FVector Impulse)
{
	UStaticMesh* StaticMesh = Intact->GetStaticMesh();
	if (bBroken || !StaticMesh)
	{
		return;
	}
	bBroken = true;

	const FTransform CompTransform = Intact->GetComponentTransform();
	const FBox LocalBox = StaticMesh->GetBoundingBox();
	const FVector LocalSize = LocalBox.GetSize();
	const FVector WorldSize = LocalSize * CompTransform.GetScale3D().GetAbs();
	const FIntVector Grid = NagaraPhysics::ComputeBreakGrid(WorldSize, MaxPieces, TargetPieceSize);

	const FVector PieceScale = CompTransform.GetScale3D() / FVector(Grid);
	const FVector CellLocal = LocalSize / FVector(Grid);
	const FVector PushDir = Impulse.GetSafeNormal();
	UMaterialInterface* Material = Intact->GetMaterial(0);
	UNagaraPhysicsSubsystem* Physics = GetWorld()->GetSubsystem<UNagaraPhysicsSubsystem>();

	// hide the intact mesh first so pieces don't spawn inside its collision
	Intact->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	Intact->SetVisibility(false);

	for (int32 X = 0; X < Grid.X; ++X)
	for (int32 Y = 0; Y < Grid.Y; ++Y)
	for (int32 Z = 0; Z < Grid.Z; ++Z)
	{
		const FVector LocalCenter = LocalBox.Min + CellLocal * (FVector(X, Y, Z) + 0.5f);
		const FVector WorldCenter = CompTransform.TransformPosition(LocalCenter);
		// offset by the mesh pivot so pieces of off-centre meshes still land in their cell
		const FVector MeshPivotOffset = CompTransform.GetRotation().RotateVector(LocalBox.GetCenter() * PieceScale);
		const FTransform PieceTransform(CompTransform.GetRotation(), WorldCenter - MeshPivotOffset, PieceScale);

		ANagaraDebrisPiece* Piece = GetWorld()->SpawnActorDeferred<ANagaraDebrisPiece>(ANagaraDebrisPiece::StaticClass(), PieceTransform,
			nullptr, nullptr, ESpawnActorCollisionHandlingMethod::AlwaysSpawn);
		if (!Piece)
		{
			continue;
		}
		Piece->GetMesh()->SetStaticMesh(StaticMesh);
		Piece->GetMesh()->SetMaterial(0, Material);
		Piece->FinishSpawning(PieceTransform);

		// burst away from the impact point, biased along the hit direction
		const FVector Away = (WorldCenter - Origin).GetSafeNormal();
		const FVector Dir = (Away + PushDir).GetSafeNormal();
		Piece->GetMesh()->AddImpulse(Dir * PieceBurstSpeed * FMath::FRandRange(0.6f, 1.2f), NAME_None, true);

		if (Physics)
		{
			Physics->RegisterDebris(Piece);
		}
	}

	OnBroken.Broadcast();
}

void ANagaraBreakableActor::Restore()
{
	if (!bBroken)
	{
		return;
	}
	bBroken = false;
	Intact->SetVisibility(true);
	Intact->SetCollisionEnabled(ECollisionEnabled::QueryAndPhysics);
}
