// NAGARA - world 1's hand-placed places at the ends of the planned trails: the Raiders' Keep, the Watchtower, the Stone
// Circle and the Moss Cave (approved design: Docs/Design/2026-11-29-world1-dungeon-places-design.md). Names are PLACEHOLDERS, not lore.
// Part of ANagaraMapGenerator (its batches, spawner and terrain), in its own file because the generator is long enough.

#include "NagaraMapGenerator.h"
#include "NagaraAudioSubsystem.h"
#include "NagaraCharacter.h"
#include "NagaraEnemy.h"
#include "NagaraPickup.h"
#include "NagaraRouteSubsystem.h"
#include "NagaraTerrainActor.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "GameFramework/PlayerController.h"
#include "HAL/IConsoleManager.h"
#include "NavigationPath.h"
#include "NavigationSystem.h"
#include "UnrealClient.h"

void ANagaraMapGenerator::BuildWorldPlaces()
{
	Places.Reset();
	const FNagaraTerrain& T = Terrain->GetTerrain();
	if (CurrentWorld != 1 || !T.Spec.Plan.IsSet())
	{
		return;
	}
	auto Find = [&](ENagaraLandmarkId Id) { return T.Spec.Plan.Landmarks.FindByPredicate([Id](const FNagaraPlannedLandmark& M) { return M.Id == Id; }); };
	auto At = [&](const FVector2D& Fraction)
	{
		FVector W = Terrain->ToWorld(NagaraTerrain::PlanToLocal(T, Fraction), 0.f);
		W.Z = Terrain->GroundZAt(W);
		return W;
	};
	auto Mesh = [](const TCHAR* Dir, const TCHAR* Name) { return LoadObject<UStaticMesh>(nullptr, *FString::Printf(TEXT("/Game/World/%s/%s/%s.%s"), Dir, Name, Name, Name)); };
	// open ground for a place: no trees within Trees cm, no plants or stones within Plants cm
	auto Clear = [&](const FVector& C, float Trees, float Plants)
	{
		for (FBatch& B : Batches)
		{
			const bool bTree = B.Mesh == CylinderMesh || TreeMeshes.Contains(B.Mesh);
			if (!bTree && !UndergrowthMeshes.Contains(B.Mesh) && !RockMeshes.Contains(B.Mesh)) { continue; }
			const float R = FMath::Square(bTree ? Trees : Plants);
			NumInstances -= B.Instances.RemoveAll([&](const FTransform& X) { return FVector::DistSquared2D(X.GetLocation(), C) < R; });
		}
	};
	struct FFrame
	{
		FTransform W;
		const ANagaraTerrain* Land;
		/** A spot in the place's frame (cm; the model's own axes), on the ground there */
		FVector Ground(float X, float Y, float Up = 0.f) const
		{
			FVector P = W.TransformPosition(FVector(X, Y, 0.f));
			P.Z = Land->GroundZAt(P) + Up;
			return P;
		}
	};
	auto Put = [&](const FFrame& F, UStaticMesh* M, float X, float Y, float Yaw, float Scale = 1.f, float Up = 0.f, bool bCollide = true)
	{
		AddShape(M, nullptr, FTransform(F.W.GetRotation() * FRotator(0.f, Yaw, 0.f).Quaternion(), F.Ground(X, Y, Up), FVector(Scale)), bCollide);
	};
	UStaticMesh* Flame = Mesh(TEXT("City/BossHall"), TEXT("SM_Boss_FlameCard"));
	auto Fire = [&](const FVector& P, float Scale, float Intensity, float Radius)
	{
		for (float Yaw : { 0.f, 90.f }) { AddShape(Flame, nullptr, FTransform(FRotator(0.f, Yaw, 0.f), P, FVector(Scale)), false, true, false); }
		NagaraAudio::AddFire(this, P);
		// at the flame's tip: lower down it bleached the bowl and the banners
		AddLight(P + FVector(0.f, 0.f, 95.f * Scale), Intensity, FLinearColor(1.f, 0.46f, 0.14f), Radius);
	};
	FRandomStream Rng(T.Spec.Trails.Seed * 53 + 11); // the same dressing every run: a place is a place

	if (const FNagaraPlannedLandmark* M = Find(ENagaraLandmarkId::RaidersKeep))
	{
		const FVector Spot = At(M->Spot), Out = (At(M->Approach) - Spot).GetSafeNormal2D();
		// the model's entrance looks along its -X; the trail ends 7 m before the threshold
		FFrame F{ FTransform((-Out).Rotation(), Spot - Out * 700.f), Terrain };
		float Low = BIG_NUMBER;
		for (float X : { -100.f, 1100.f }) { for (float Y : { -2000.f, -900.f, 0.f, 900.f, 2000.f }) { Low = FMath::Min(Low, float(F.Ground(X, Y).Z)); } }
		Clear(F.W.TransformPosition(FVector(300.f, 0.f, 0.f)), 2900.f, 2300.f);
		Clear(Spot + Out * 900.f, 1700.f, 1300.f);
		FVector Base = F.W.GetLocation();
		Base.Z = Low + 12.f;
		AddShape(Mesh(TEXT("POI"), TEXT("SM_POI_RaidersKeep")), nullptr, FTransform(F.W.GetRotation(), Base), true);
		UStaticMesh* Banner = Mesh(TEXT("POI"), TEXT("SM_POI_Raider_Banner"));
		UStaticMesh* Barricade = Mesh(TEXT("POI"), TEXT("SM_POI_Raider_Barricade"));
		UStaticMesh* Brazier = Mesh(TEXT("POI"), TEXT("SM_POI_Raider_Brazier"));
		for (float Side : { -1.f, 1.f })
		{
			Put(F, Banner, -170.f, 390.f * Side, 180.f, 1.15f);
			Put(F, Brazier, -420.f, 330.f * Side, 0.f);
			Fire(F.Ground(-420.f, 330.f * Side, 96.f), 1.7f, 2600.f, 1300.f);
		}
		Put(F, Barricade, -330.f, 150.f, 8.f);                    // half the gate
		Put(F, Barricade, -980.f, -560.f, -24.f);
		Put(F, Barricade, -1150.f, 520.f, 31.f);
		Put(F, Banner, -1500.f, -760.f, 200.f);
		Put(F, Mesh(TEXT("POI"), TEXT("SM_POI_Raider_Rack")), -330.f, 900.f, 160.f);
		Put(F, Mesh(TEXT("City"), TEXT("SM_City_Cart_Broken")), -860.f, 1180.f, 40.f);
		Put(F, Mesh(TEXT("City"), TEXT("SM_City_PotSet_A")), -300.f, -980.f, 110.f);
		AddLight(Base + F.W.GetRotation().RotateVector(FVector(620.f, 0.f, 260.f)), 3000.f, FLinearColor(1.f, 0.42f, 0.14f), 900.f); // a fire-lit passage
		FPlace& P = Places.AddDefaulted_GetRef();
		P.Name = NSLOCTEXT("NagaraPlaces", "Keep", "RAIDERS' KEEP");
		P.Spot = Spot; P.Look = Base + FVector(0.f, 0.f, 500.f); P.Out = Out;
		P.Guards = { F.Ground(-620.f, 60.f), F.Ground(-1050.f, 180.f), F.Ground(-900.f, -330.f), F.Ground(-1350.f, -120.f) };
		P.Reward = Base + F.W.GetRotation().RotateVector(FVector(700.f, 0.f, 102.f)); // at the sealed door, behind them
	}

	if (const FNagaraPlannedLandmark* M = Find(ENagaraLandmarkId::Watchtower))
	{
		const FVector Spot = At(M->Spot), Top = At(FVector2D(0.44, -0.20)); // the knoll's level top (NagaraWorldPlans)
		const FVector Out = (Spot - Top).GetSafeNormal2D();
		FFrame F{ FTransform((-Out).Rotation(), Top), Terrain };
		Clear(Top, 2000.f, 1000.f);
		UStaticMesh* Tower = LoadObject<UStaticMesh>(nullptr, TEXT("/Game/World/Places/SM_Place_Watchtower.SM_Place_Watchtower")); // place_materials.py
		AddShape(Tower, nullptr, FTransform(F.W.GetRotation(), Top - FVector(0.f, 0.f, 20.f), FVector(1.2f)), true);
		Put(F, Mesh(TEXT("POI"), TEXT("SM_POI_Raider_Barricade")), -980.f, 260.f, 18.f);
		Put(F, Mesh(TEXT("POI"), TEXT("SM_POI_Raider_Banner")), -860.f, -420.f, 180.f);
		Fire(Top + FVector(0.f, 0.f, 1451.f * 1.2f - 30.f), 5.5f, 60000.f, 5000.f); // the beacon: seen across the valley
		FPlace& P = Places.AddDefaulted_GetRef();
		P.Name = NSLOCTEXT("NagaraPlaces", "Tower", "THE WATCHTOWER");
		P.Spot = Spot; P.Look = Top + FVector(0.f, 0.f, 800.f); P.Out = Out;
		P.Guards = { F.Ground(-900.f, -150.f), F.Ground(-1000.f, 560.f) };
		P.Reward = F.Ground(-760.f, 0.f, 102.f);
	}

	if (const FNagaraPlannedLandmark* M = Find(ENagaraLandmarkId::StoneCircle))
	{
		const FVector Spot = At(M->Spot), Top = At(FVector2D(0.27, 0.20)), Out = (Spot - Top).GetSafeNormal2D(); // the hilltop's middle
		FFrame F{ FTransform((-Out).Rotation(), Top), Terrain };
		Clear(Top, 2300.f, 1500.f);
		UMaterialInterface* Flagstones = LoadObject<UMaterialInterface>(nullptr, TEXT("/Game/World/Places/MI_Place_Flagstones.MI_Place_Flagstones"));
		constexpr int32 Stones = 11;
		for (int32 k = 0; k < Stones; ++k)
		{
			// the gap at the front is the way in; two stones have fallen
			const float A = 180.f + (k + 0.5f) * 360.f / Stones;
			const FVector P = F.Ground(1250.f * FMath::Cos(FMath::DegreesToRadians(A)), 1250.f * FMath::Sin(FMath::DegreesToRadians(A)));
			if (k == 3 || k == 8)
			{
				if (UStaticMesh* Rock = PickMesh(RockMeshes, Rng))
				{
					AddModelScaled(Rock, P - FVector(0.f, 0.f, 30.f), FRotator(0.f, A + 50.f, 0.f), 420.f / FMath::Max(float(Rock->GetBoundingBox().GetSize().GetMax()), 1.f), true, 0.f, true);
				}
				continue;
			}
			if (UStaticMesh* Rock = PickMesh(RockMeshes, Rng))
			{
				// a long rock stood on end and drawn out into a slender, leaning menhir
				const FVector Size = Rock->GetBoundingBox().GetSize();
				const bool bLongX = Size.X >= Size.Y;
				const float Tall = Rng.FRandRange(520.f, 780.f), Wide = Rng.FRandRange(150.f, 210.f);
				const FVector Scale(bLongX ? Tall / Size.X : Wide / Size.X, bLongX ? Wide / Size.Y : Tall / Size.Y, 0.75f * Wide / FMath::Max(float(Size.Z), 1.f));
				const float Lean = Rng.FRandRange(-7.f, 7.f);
				AddShape(Rock, nullptr, FTransform(FRotator(bLongX ? 90.f + Lean : Lean, A, bLongX ? Lean : 90.f + Lean).Quaternion(),
					P + FVector(0.f, 0.f, Tall * 0.5f - 60.f) - FRotator(bLongX ? 90.f + Lean : Lean, A, bLongX ? Lean : 90.f + Lean).RotateVector(Rock->GetBoundingBox().GetCenter() * Scale), Scale), false);
				AddShape(CylinderMesh, nullptr, FTransform(FQuat::Identity, P + FVector(0.f, 0.f, Tall * 0.45f), FVector(Wide / 115.f, Wide / 115.f, Tall / 100.f)), true, false, false);
				AddRubble(P, Rng, 4, 150.f);
			}
		}
		for (int32 k = 0; k < 6; ++k)
		{
			AddShape(Mesh(TEXT("City"), k % 2 ? TEXT("SM_City_Paving_A") : TEXT("SM_City_Paving_B")), Flagstones, FTransform(F.W.GetRotation() * FRotator(0.f, k * 60.f + 12.f, 0.f).Quaternion(),
				F.Ground(520.f * FMath::Cos(k * PI / 3.f), 520.f * FMath::Sin(k * PI / 3.f), 2.f)), true);
		}
		Put(F, Mesh(TEXT("City"), TEXT("SM_City_Shrine_C")), 0.f, 0.f, 0.f);
		AddLight(F.Ground(-260.f, 0.f, 150.f), 5000.f, FLinearColor(0.35f, 0.95f, 0.72f), 1500.f);
		FPlace& P = Places.AddDefaulted_GetRef();
		P.Name = NSLOCTEXT("NagaraPlaces", "Circle", "THE STONE CIRCLE");
		P.Spot = Spot; P.Look = Top + FVector(0.f, 0.f, 300.f); P.Out = Out;
		P.Reward = F.Ground(-420.f, 0.f, 102.f); // a quiet place: no guards
	}
	// The Moss Cave stands on the clearing the trail planner keeps for a cave entrance (ENagaraMissionKind::Cave): flat, at a
	// trail's end, with a steep face beside it. No landform or landmark of its own, so the land and the trails stay as they are.
	if (const FNagaraMissionSite* M = MissionSites.FindByPredicate([&](const FNagaraMissionSite& S) { return S.Kind == ENagaraMissionKind::Cave && T.Trails.IsValidIndex(S.TrailIndex); }))
	{
		auto Ground = [&](const FVector2D& L) { FVector P = Terrain->ToWorld(L, 0.f); P.Z = Terrain->GroundZAt(P); return P; };
		const FVector Centre = Ground(M->Local);
		const TArray<FVector2D>& Trail = T.Trails[M->TrailIndex].Points;
		FVector In = Centre;
		for (int32 i = Trail.Num() - 1; i >= 0 && FVector::Dist2D(In, Centre) < 1500.f; --i) { In = Ground(Trail[i]); }
		In = (In - Centre).GetSafeNormal2D();
		// its back goes where the ground climbs most, never across the trail
		FVector Back = -In;
		float Best = -BIG_NUMBER;
		for (int32 k = 0; k < 36; ++k)
		{
			const FVector D = FRotator(0.f, k * 10.f, 0.f).Vector();
			if (FVector::DotProduct(D, In) > -0.25f) { continue; }
			float Rise = 0.f;
			for (float R : { 900.f, 1300.f, 1700.f }) { Rise += Terrain->GroundZAt(Centre + D * R) - Centre.Z; }
			if (Rise > Best) { Best = Rise; Back = D; }
		}
		FFrame F{ FTransform(Back.Rotation(), Centre - Back * 150.f), Terrain }; // the alcove is 7.5 m deep, the clearing 6 m in radius
		float High = Centre.Z;
		for (float X : { 100.f, 400.f, 700.f }) { for (float Y : { -420.f, 0.f, 420.f }) { High = FMath::Max(High, float(F.Ground(X, Y).Z)); } }
		const FVector Base(F.W.GetLocation().X, F.W.GetLocation().Y, FMath::Min(High, Centre.Z + 45.f) + 12.f);
		Clear(F.W.TransformPosition(FVector(700.f, 0.f, 0.f)), 1700.f, 1350.f);
		Clear(Centre - Back * 900.f, 900.f, 500.f);
		AddShape(Mesh(TEXT("POI"), TEXT("SM_POI_MossCave")), nullptr, FTransform(F.W.GetRotation(), Base), true);
		auto Inside = [&](float X, float Y, float Z) { return Base + F.W.GetRotation().RotateVector(FVector(X, Y, Z)); };
		AddLight(Inside(560.f, 0.f, 170.f), 5200.f, FLinearColor(0.12f, 0.85f, 0.80f), 950.f);
		AddLight(Inside(-120.f, 0.f, 130.f), 1100.f, FLinearColor(0.16f, 0.80f, 0.74f), 700.f);
		FPlace& P = Places.AddDefaulted_GetRef();
		P.Name = NSLOCTEXT("NagaraPlaces", "Cave", "THE MOSS CAVE");
		P.Spot = F.Ground(-300.f, 0.f); P.Look = Inside(200.f, 0.f, 380.f); P.Out = -Back;
		P.Guards = { Inside(420.f, 0.f, 10.f) }; // one warden, alone in the dark
		P.Reward = Inside(600.f, -260.f, 102.f);
		UE_LOG(LogTemp, Display, TEXT("NAGARA_PLACES cave at (%.0f, %.0f) m, back rises %.1f m over 9-17 m, alcove ground %.0f cm above the clearing"),
			M->Local.X / 100.f, M->Local.Y / 100.f, Best / 300.f, High - Centre.Z);
	}
	UE_LOG(LogTemp, Display, TEXT("NAGARA_PLACES built %d places"), Places.Num());
}

void ANagaraMapGenerator::UpdateWorldPlaces(const FVector& PlayerLocation)
{
	for (FPlace& P : Places)
	{
		const float D = FVector::Dist2D(P.Spot, PlayerLocation);
		if (!P.bAwake && D < 9000.f)
		{
			P.bAwake = true;
			for (int32 k = 0; k < P.Guards.Num(); ++k)
			{
				FSpawnSpec Spec;
				Spec.Kind = ESpawn::Enemy;
				Spec.Location = P.Guards[k];
				Spec.Yaw = P.Out.Rotation().Yaw;
				Spec.Param = FMath::Max(Layout.Level, 1);
				Spec.bFlag = k == 0 && (P.Guards.Num() > 3 || P.Guards.Num() == 1); // a full garrison has a warden, and so does a lone post
				SpawnSpec(0, Spec);
			}
			FSpawnSpec Reward;
			Reward.Kind = ESpawn::Pickup;
			Reward.Location = P.Reward;
			FRandomStream Rng(Layout.Seed + int32(P.Spot.X));
			Reward.Param = int32(ANagaraPickup::RollType(Rng, P.Guards.Num() > 3));
			SpawnSpec(0, Reward);
		}
		if (!P.bNamed && D < 3500.f)
		{
			P.bNamed = true;
			if (UNagaraRouteSubsystem* Route = GetWorld()->GetSubsystem<UNagaraRouteSubsystem>()) { Route->ShowBanner(P.Name, FText::GetEmpty(), 3.5f); }
		}
	}

	// -NagaraShotPlaces: stand before each place, let it stream in, take a picture, quit
	static const bool bPlaceShots = FParse::Param(FCommandLine::Get(), TEXT("NagaraShotPlaces"));
	static double Next = 0.0;
	static int32 Step = -1;
	const double Now = GetWorld()->GetTimeSeconds();
	if (!bPlaceShots || Now < 12.0 || Now < Next) { return; }
	if (Step >= 0)
	{
		FString Dir = FPaths::ProjectSavedDir() / TEXT("Review");
		FParse::Value(FCommandLine::Get(), TEXT("NagaraShotDir="), Dir);
		if (Step % 2 == 0)
		{
			FScreenshotRequest::RequestScreenshot(Dir / FString::Printf(TEXT("Place_%d.png"), Step / 2), true, false);
			// can it be played: a whole walking path from the hero to the reward, and its guards standing there
			const FPlace& P = Places[Step / 2];
			if (ACharacter* Hero = Player.Get())
			{
				const UNavigationPath* Path = UNavigationSystemV1::FindPathToLocationSynchronously(GetWorld(), Hero->GetActorLocation(), P.Reward, Hero);
				const bool bWalk = Path && Path->IsValid() && !Path->IsPartial();
				int32 Guards = 0;
				for (TActorIterator<ANagaraEnemy> It(GetWorld()); It; ++It) { Guards += FVector::Dist(It->GetActorLocation(), P.Look) < 4000.f ? 1 : 0; }
				UE_LOG(LogTemp, Display, TEXT("NAGARA_PLACE_CHECK %d %s path to the reward %s (%.0f m), guards %d of %d"), Step / 2 + 1,
					bWalk && Guards >= P.Guards.Num() ? TEXT("PASS") : TEXT("FAIL"), bWalk ? TEXT("whole") : TEXT("broken"), bWalk ? Path->GetPathLength() / 100.f : 0.f, Guards, P.Guards.Num());
			}
			++Step; Next = Now + 1.0;
			return;
		}
		++Step;
	}
	else { Step = 0; }
	if (Step / 2 >= Places.Num()) { FPlatformMisc::RequestExit(false, TEXT("NagaraShotPlaces")); Next = Now + 100.0; return; }
	GoToPlace(Step / 2 + 1);
	Next = Now + 9.0;
}

void ANagaraMapGenerator::GoToPlace(int32 Number)
{
	ANagaraCharacter* Hero = Player.Get();
	if (!Hero || !Places.IsValidIndex(Number - 1)) { return; }
	const FPlace& P = Places[Number - 1];
	float Near = 1600.f;   // -NagaraShotNear=<cm>: close-ups for the photo run
	FParse::Value(FCommandLine::Get(), TEXT("NagaraShotNear="), Near);
	FVector Stand = P.Spot + P.Out * Near;
	Stand.Z = Terrain->GroundZAt(Stand) + Hero->GetSimpleCollisionHalfHeight() + 10.f;
	Hero->SetActorLocationAndRotation(Stand, (-P.Out).Rotation(), false, nullptr, ETeleportType::TeleportPhysics);
	if (AController* C = Hero->GetController()) { C->SetControlRotation(FRotator(4.f, (P.Look - Stand).Rotation().Yaw, 0.f)); }
}

static FAutoConsoleCommandWithWorldAndArgs GNagaraGoPlaceCmd(
	TEXT("nagara.GoPlace"), TEXT("Visit a world 1 place: 1 = the Keep, 2 = the Watchtower, 3 = the Stone Circle, 4 = the Moss Cave."),
	FConsoleCommandWithWorldAndArgsDelegate::CreateLambda([](const TArray<FString>& Args, UWorld* World)
	{
		for (TActorIterator<ANagaraMapGenerator> It(World); It; ++It) { It->GoToPlace(Args.Num() ? FCString::Atoi(*Args[0]) : 1); }
	}));
