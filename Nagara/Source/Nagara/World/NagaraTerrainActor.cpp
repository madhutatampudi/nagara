// NAGARA - map generation v2: streamed mesh tiles of the generated world. See NagaraTerrainActor.h.

#include "NagaraTerrainActor.h"
#include "NagaraCharacter.h"
#include "NagaraPerfGoal.h"
#include "Components/DynamicMeshComponent.h"
#include "DynamicMesh/DynamicMesh3.h"
#include "DynamicMesh/DynamicMeshAttributeSet.h"
#include "Engine/CollisionProfile.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GameFramework/PlayerController.h"
#include "Kismet/GameplayStatics.h"
#include "Misc/CommandLine.h"
#include "Misc/Paths.h"
#include "NavigationPath.h"
#include "NavigationSystem.h"
#include "NavMesh/NavMeshBoundsVolume.h"
#include "TimerManager.h"
#include "UnrealClient.h"
#include "RenderTimer.h"
#include "DynamicRHI.h"
#include "Algo/Reverse.h"

DEFINE_LOG_CATEGORY_STATIC(LogNagaraTerrain, Log, All);

using UE::Geometry::FDynamicMesh3;
using UE::Geometry::FIndex3i;

namespace
{
	float TileSmooth01(float X)
	{
		X = FMath::Clamp(X, 0.f, 1.f);
		return X * X * (3.f - 2.f * X);
	}

	constexpr float NoWater = -BIG_NUMBER * 0.5f;

	/** Appends a triangle and points every attribute overlay at the vertex of the same id */
	void AddTri(FDynamicMesh3& Mesh, int32 A, int32 B, int32 C)
	{
		const int32 T = Mesh.AppendTriangle(A, B, C);
		if (T < 0)
		{
			return;
		}
		UE::Geometry::FDynamicMeshAttributeSet* Attr = Mesh.Attributes();
		Attr->PrimaryNormals()->SetTriangle(T, FIndex3i(A, B, C));
		Attr->PrimaryUV()->SetTriangle(T, FIndex3i(A, B, C));
		Attr->PrimaryColors()->SetTriangle(T, FIndex3i(A, B, C));
	}

	/** Appends a vertex with one element in every overlay, so element ids match vertex ids */
	int32 AddVert(FDynamicMesh3& Mesh, const FVector3d& P, const FVector3f& N, const FVector4f& Color)
	{
		const int32 V = Mesh.AppendVertex(P);
		UE::Geometry::FDynamicMeshAttributeSet* Attr = Mesh.Attributes();
		Attr->PrimaryNormals()->AppendElement(N);
		Attr->PrimaryUV()->AppendElement(FVector2f(float(P.X) / 100.f, float(P.Y) / 100.f));
		Attr->PrimaryColors()->AppendElement(Color);
		return V;
	}

	FDynamicMesh3 NewMesh()
	{
		FDynamicMesh3 Mesh;
		Mesh.EnableAttributes();
		Mesh.Attributes()->EnablePrimaryColors();
		return Mesh;
	}
}

ANagaraTerrain::ANagaraTerrain()
{
	PrimaryActorTick.bCanEverTick = true;
	USceneComponent* Root = CreateDefaultSubobject<USceneComponent>(TEXT("Root"));
	Root->SetMobility(EComponentMobility::Static);
	RootComponent = Root;
}

FVector2D ANagaraTerrain::ToLocal(const FVector& World) const
{
	const FVector A = GetActorLocation();
	return FVector2D(World.X - A.X, World.Y - A.Y);
}

FVector ANagaraTerrain::ToWorld(const FVector2D& Local, float Z) const
{
	const FVector A = GetActorLocation();
	return FVector(A.X + Local.X, A.Y + Local.Y, A.Z + Z);
}

float ANagaraTerrain::GroundZAt(const FVector& World) const
{
	return GetActorLocation().Z + NagaraTerrain::SampleHeight(Terrain, ToLocal(World));
}

float ANagaraTerrain::WaterDepthAt(const FVector& World) const
{
	return NagaraTerrain::SampleWaterDepth(Terrain, ToLocal(World));
}

void ANagaraTerrain::SampleSurfaceMasks(const FVector& World, float& OutRock, float& OutDirt, float& OutWet) const
{
	OutRock = 0.f;
	OutDirt = 0.f;
	OutWet = 0.f;
	if (!bBuilt || Terrain.NumX <= 0 || Terrain.NumY <= 0)
	{
		return;
	}
	const int32 Expected = Terrain.NumX * Terrain.NumY;
	if (RockMask.Num() != Expected || DirtMask.Num() != Expected || WetMask.Num() != Expected)
	{
		return;
	}
	const FVector2D Local = ToLocal(World);
	const float C = Terrain.Spec.CellSize;
	const float FX = FMath::Clamp(Local.X / C, 0.f, float(Terrain.NumX - 1));
	const float FY = FMath::Clamp((Local.Y + Terrain.SizeY * 0.5f) / C, 0.f, float(Terrain.NumY - 1));
	const int32 X0 = FMath::Clamp(FMath::FloorToInt(FX), 0, Terrain.NumX - 1);
	const int32 Y0 = FMath::Clamp(FMath::FloorToInt(FY), 0, Terrain.NumY - 1);
	const int32 X1 = FMath::Min(X0 + 1, Terrain.NumX - 1);
	const int32 Y1 = FMath::Min(Y0 + 1, Terrain.NumY - 1);
	const float TX = FX - X0;
	const float TY = FY - Y0;
	auto SampleArr = [&](const TArray<uint8>& Arr) -> float
	{
		const float A = FMath::Lerp(float(Arr[Terrain.Index(X0, Y0)]), float(Arr[Terrain.Index(X1, Y0)]), TX);
		const float B = FMath::Lerp(float(Arr[Terrain.Index(X0, Y1)]), float(Arr[Terrain.Index(X1, Y1)]), TX);
		return FMath::Lerp(A, B, TY) / 255.f;
	};
	OutRock = SampleArr(RockMask);
	OutDirt = SampleArr(DirtMask);
	OutWet = SampleArr(WetMask);
}

FVector ANagaraTerrain::SiteLocation(int32 Site) const
{
	return Terrain.Sites.IsValidIndex(Site) ? ToWorld(Terrain.Sites[Site].Local, Terrain.Sites[Site].Height) : GetActorLocation();
}

// ------------------------------------------------------------------ building

UDynamicMeshComponent* ANagaraTerrain::MakeComponent(const FString& Name, UMaterialInterface* Material, bool bVisible)
{
	UDynamicMeshComponent* Comp = NewObject<UDynamicMeshComponent>(this, *Name);
	Comp->SetMobility(EComponentMobility::Movable);
	Comp->SetupAttachment(RootComponent);
	Comp->bEnableRaytracing = false;
	Comp->bUseAsOccluder = bVisible && Name.StartsWith(TEXT("Ground_"));
	Comp->SetCollisionProfileName(UCollisionProfile::BlockAll_ProfileName);
	Comp->CollisionType = ECollisionTraceFlag::CTF_UseComplexAsSimple;
	Comp->bEnableComplexCollision = true;
	Comp->bUseAsyncCooking = false;  // the first tiles cook at once, so the hero never stands on nothing
	Comp->SetDeferredCollisionUpdatesEnabled(true, false);
	Comp->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	Comp->SetVisibility(bVisible);
	Comp->SetHiddenInGame(!bVisible);
	Comp->SetCastShadow(bVisible);
	if (Material)
	{
		Comp->SetMaterial(0, Material);
	}
	Comp->RegisterComponent();
	return Comp;
}

void ANagaraTerrain::PaintRouteDirtMask(const TArray<FVector2D>& Route, float HalfW, float BlendW, uint8 Peak)
{
	const FNagaraTerrain& T = Terrain;
	if (Route.Num() < 2 || HalfW <= 0.f)
	{
		return;
	}
	const float PathReach = HalfW + FMath::Max(BlendW, 200.f);
	FVector2D Lo(BIG_NUMBER, BIG_NUMBER), Hi(-BIG_NUMBER, -BIG_NUMBER);
	for (const FVector2D& Pt : Route)
	{
		Lo.X = FMath::Min(Lo.X, Pt.X); Lo.Y = FMath::Min(Lo.Y, Pt.Y);
		Hi.X = FMath::Max(Hi.X, Pt.X); Hi.Y = FMath::Max(Hi.Y, Pt.Y);
	}
	const int32 X0 = FMath::Clamp(FMath::FloorToInt((Lo.X - PathReach) / T.Spec.CellSize), 0, T.NumX - 1);
	const int32 X1 = FMath::Clamp(FMath::CeilToInt((Hi.X + PathReach) / T.Spec.CellSize), 0, T.NumX - 1);
	const int32 Y0 = FMath::Clamp(FMath::FloorToInt((Lo.Y - PathReach + T.SizeY * 0.5f) / T.Spec.CellSize), 0, T.NumY - 1);
	const int32 Y1 = FMath::Clamp(FMath::CeilToInt((Hi.Y + PathReach + T.SizeY * 0.5f) / T.Spec.CellSize), 0, T.NumY - 1);
	for (int32 Y = Y0; Y <= Y1; ++Y)
	{
		for (int32 X = X0; X <= X1; ++X)
		{
			const FVector2D P = T.SampleLocal(X, Y);
			float Best = BIG_NUMBER;
			for (int32 i = 0; i + 1 < Route.Num(); ++i)
			{
				const FVector2D A = Route[i], B = Route[i + 1];
				const FVector2D AB = B - A;
				const float Len2 = FVector2D::DotProduct(AB, AB);
				const float U = Len2 > KINDA_SMALL_NUMBER ? FMath::Clamp(FVector2D::DotProduct(P - A, AB) / Len2, 0.f, 1.f) : 0.f;
				Best = FMath::Min(Best, FVector2D::Distance(P, A + AB * U));
			}
			if (Best <= PathReach)
			{
				const uint8 W = Best <= HalfW
					? Peak
					: uint8(Peak * (1.f - TileSmooth01((Best - HalfW) / FMath::Max(BlendW, 1.f))));
				DirtMask[T.Index(X, Y)] = FMath::Max(DirtMask[T.Index(X, Y)], W);
			}
		}
	}
}

void ANagaraTerrain::SetCanopy(const TArray<FVector>& TreeWorldPositions, float Radius)
{
	if (!bBuilt || Radius <= 0.f)
	{
		return;
	}
	const FNagaraTerrain& T = Terrain;
	TArray<float> Density;
	Density.SetNumZeroed(T.NumX * T.NumY);
	const float C = T.Spec.CellSize;
	const int32 Reach = FMath::CeilToInt(Radius / C);
	for (const FVector& World : TreeWorldPositions)
	{
		const FVector2D L = ToLocal(World);
		const int32 CX = FMath::RoundToInt(L.X / C), CY = FMath::RoundToInt((L.Y + T.SizeY * 0.5f) / C);
		for (int32 Y = FMath::Max(CY - Reach, 0); Y <= FMath::Min(CY + Reach, T.NumY - 1); ++Y)
		{
			for (int32 X = FMath::Max(CX - Reach, 0); X <= FMath::Min(CX + Reach, T.NumX - 1); ++X)
			{
				const float D = FVector2D::Distance(T.SampleLocal(X, Y), L) / Radius;
				if (D < 1.f)
				{
					Density[T.Index(X, Y)] += 1.3f * FMath::Pow(1.f - D, 1.2f);   // round 1 (0.45, power 1.5) was too thin for world 1's sparse trees: no forest floor showed
				}
			}
		}
	}
	CanopyMask.SetNumUninitialized(Density.Num());
	for (int32 I = 0; I < Density.Num(); ++I)
	{
		CanopyMask[I] = uint8(255.f * FMath::Clamp(Density[I], 0.f, 1.f));
	}
	for (FTile& Tile : Tiles)
	{
		if (Tile.Step > 0) { Tile.Step = -1; }   // UpdateAround redraws it (nearest first, a couple per update) with the new vertex alpha
	}
}

float ANagaraTerrain::CanopyAt(const FVector2D& Local) const
{
	const FNagaraTerrain& T = Terrain;
	if (CanopyMask.Num() != T.NumX * T.NumY)
	{
		return 0.f;
	}
	const int32 X = FMath::Clamp(FMath::RoundToInt(Local.X / T.Spec.CellSize), 0, T.NumX - 1);
	const int32 Y = FMath::Clamp(FMath::RoundToInt((Local.Y + T.SizeY * 0.5f) / T.Spec.CellSize), 0, T.NumY - 1);
	return CanopyMask[T.Index(X, Y)] / 255.f;
}

void ANagaraTerrain::PaintDirtAfterBuild(const TArray<FVector2D>& Route, float HalfW, float BlendW, uint8 Peak)
{
	if (!bBuilt || Route.Num() < 2)
	{
		return;
	}
	PaintRouteDirtMask(Route, HalfW, BlendW, Peak);
	// tiles already drawn pick the new mask up (their collision is untouched; the shape is the same)
	FVector2D Lo(BIG_NUMBER, BIG_NUMBER), Hi(-BIG_NUMBER, -BIG_NUMBER);
	for (const FVector2D& Pt : Route)
	{
		Lo.X = FMath::Min(Lo.X, Pt.X); Lo.Y = FMath::Min(Lo.Y, Pt.Y);
		Hi.X = FMath::Max(Hi.X, Pt.X); Hi.Y = FMath::Max(Hi.Y, Pt.Y);
	}
	const float Reach = HalfW + FMath::Max(BlendW, 200.f);
	const float Span = CellsPerTile * Terrain.Spec.CellSize;
	const int32 TX0 = FMath::Clamp(FMath::FloorToInt((Lo.X - Reach) / Span), 0, TilesX - 1);
	const int32 TX1 = FMath::Clamp(FMath::FloorToInt((Hi.X + Reach) / Span), 0, TilesX - 1);
	const int32 TY0 = FMath::Clamp(FMath::FloorToInt((Lo.Y - Reach + Terrain.SizeY * 0.5f) / Span), 0, TilesY - 1);
	const int32 TY1 = FMath::Clamp(FMath::FloorToInt((Hi.Y + Reach + Terrain.SizeY * 0.5f) / Span), 0, TilesY - 1);
	for (int32 TY = TY0; TY <= TY1; ++TY)
	{
		for (int32 TX = TX0; TX <= TX1; ++TX)
		{
			const int32 Step = Tiles[TY * TilesX + TX].Step;
			if (Step > 0)
			{
				BuildTileGround(TX, TY, Step);
				if (Tiles[TY * TilesX + TX].bCollision)
				{
					SetTileCollision(TX, TY, true);
				}
			}
		}
	}
}

void ANagaraTerrain::PrepareMasks()
{
	const FNagaraTerrain& T = Terrain;
	const int32 Num = T.NumX * T.NumY;
	CanopyMask.Reset();
	RockMask.SetNumZeroed(Num);
	DirtMask.SetNumZeroed(Num);
	WetMask.SetNumZeroed(Num);
	WaterLevel = T.WaterSurface;
	MinHeight = BIG_NUMBER;
	MaxHeight = -BIG_NUMBER;
	const float C = T.Spec.CellSize;
	for (int32 Y = 0; Y < T.NumY; ++Y)
	{
		for (int32 X = 0; X < T.NumX; ++X)
		{
			const int32 I = T.Index(X, Y);
			const float H = T.Height[I];
			MinHeight = FMath::Min(MinHeight, H);
			MaxHeight = FMath::Max(MaxHeight, H);
			const float DX = (T.Height[T.Index(FMath::Min(X + 1, T.NumX - 1), Y)] - T.Height[T.Index(FMath::Max(X - 1, 0), Y)]) / (2.f * C);
			const float DY = (T.Height[T.Index(X, FMath::Min(Y + 1, T.NumY - 1))] - T.Height[T.Index(X, FMath::Max(Y - 1, 0))]) / (2.f * C);
			const float Slope = FMath::RadiansToDegrees(FMath::Atan(FMath::Sqrt(DX * DX + DY * DY)));
			// bare rock shows on slopes too steep to hold soil
			RockMask[I] = uint8(255.f * TileSmooth01((Slope - 26.f) / 14.f));
			WetMask[I] = T.WaterSurface[I] > NoWater ? 255 : 0;
		}
	}
	// wet ground fades out a few metres from the water
	for (int32 Pass = 0; Pass < 4; ++Pass)
	{
		const TArray<uint8> Before = WetMask;
		for (int32 Y = 1; Y + 1 < T.NumY; ++Y)
		{
			for (int32 X = 1; X + 1 < T.NumX; ++X)
			{
				const int32 I = T.Index(X, Y);
				const uint8 Near = FMath::Max(FMath::Max(Before[I - 1], Before[I + 1]), FMath::Max(Before[I - T.NumX], Before[I + T.NumX]));
				WetMask[I] = FMath::Max(Before[I], uint8(Near * 0.8f));
			}
		}
	}
	// the water surface carried two samples past the shore, so the water mesh tucks under the banks
	for (int32 Pass = 0; Pass < 2; ++Pass)
	{
		const TArray<float> Before = WaterLevel;
		for (int32 Y = 1; Y + 1 < T.NumY; ++Y)
		{
			for (int32 X = 1; X + 1 < T.NumX; ++X)
			{
				const int32 I = T.Index(X, Y);
				if (Before[I] > NoWater)
				{
					continue;
				}
				for (const int32 N : { I - 1, I + 1, I - T.NumX, I + T.NumX })
				{
					if (Before[N] > NoWater)
					{
						WaterLevel[I] = Before[N];
						break;
					}
				}
			}
		}
	}
	// trodden earth ONLY on built hubs/camps/ruins with organic noise-feathered rims (never polka dots on wild meadows/forests)
	for (const FNagaraSite& S : T.Sites)
	{
		const ENagaraChunkType SType = S.Chunk.Type;
		if (SType != ENagaraChunkType::Start && SType != ENagaraChunkType::Goal && SType != ENagaraChunkType::Camp
			&& SType != ENagaraChunkType::Ruin && SType != ENagaraChunkType::Elite)
		{
			continue;
		}
		const float HubRadius = (SType == ENagaraChunkType::Camp || SType == ENagaraChunkType::Start || SType == ENagaraChunkType::Goal) ? 95.f : 75.f;
		const float Reach = HubRadius + 110.f;
		const int32 X0 = FMath::Max(0, FMath::FloorToInt((S.Local.X - Reach) / C));
		const int32 X1 = FMath::Min(T.NumX - 1, FMath::CeilToInt((S.Local.X + Reach) / C));
		const int32 Y0 = FMath::Max(0, FMath::FloorToInt((S.Local.Y + T.SizeY * 0.5f - Reach) / C));
		const int32 Y1 = FMath::Min(T.NumY - 1, FMath::CeilToInt((S.Local.Y + T.SizeY * 0.5f + Reach) / C));
		for (int32 Y = Y0; Y <= Y1; ++Y)
		{
			for (int32 X = X0; X <= X1; ++X)
			{
				const FVector2D Pt = T.SampleLocal(X, Y);
				const float EdgeNoise = 75.f * FMath::PerlinNoise2D(Pt * 0.006f);
				const float D = FVector2D::Distance(Pt, S.Local) + EdgeNoise;
				const uint8 W = uint8(190.f * (1.f - TileSmooth01((D - HubRadius) / 145.f)));
				DirtMask[T.Index(X, Y)] = FMath::Max(DirtMask[T.Index(X, Y)], W);
			}
		}
	}
	auto PaintRouteDirt = [&](const TArray<FVector2D>& Route, float HalfW, float BlendW) { PaintRouteDirtMask(Route, HalfW, BlendW, 255); };

	// keep trodden dirt narrow so emerald grass & wildflowers surround the trail & clearings naturally
	PaintRouteDirt(T.CarvedRoute, T.CarvedHalfWidth * 0.34f, 130.f);
	// the open worlds' branching trails (one sweep over their distance map): a trodden strip about half the graded
	// width, its edge wobbled by noise; PLACEHOLDER clearings get a softer, patchy floor
	if (T.TrailCentreDistance.Num() == Num)
	{
		for (int32 I = 0; I < Num; ++I)
		{
			const float HalfW = T.TrailHalfWidth[I];
			if (HalfW <= 0.f || T.TrailCentreDistance[I] > HalfW + 200.f)
			{
				continue;
			}
			const FVector2D Pt = T.SampleLocal(I % T.NumX, I / T.NumX);
			const bool bClearing = HalfW >= T.Spec.Trails.EndClearingRadius;
			const float Tread = bClearing ? HalfW * 0.8f : HalfW * 0.45f;
			const float D = T.TrailCentreDistance[I] + (bClearing ? 90.f : 35.f) * FMath::PerlinNoise2D(Pt * 0.008f);
			const float Peak = bClearing ? 200.f : 235.f;
			const uint8 W = uint8(Peak * (1.f - TileSmooth01((D - Tread) / 120.f)));
			DirtMask[I] = FMath::Max(DirtMask[I], W);
		}
	}
	if (T.Sites.IsValidIndex(T.StartSite) && T.CarvedRoute.Num() >= 2)
	{
		// Keep Start archway courtyard lush mossy grass rather than a flat brown carved trail circle
		const FVector2D StartLoc = T.Sites[T.StartSite].Local;
		for (int32 Y = 0; Y < T.NumY; ++Y)
		{
			for (int32 X = 0; X < T.NumX; ++X)
			{
				const float D = FVector2D::Distance(T.SampleLocal(X, Y), StartLoc);
				if (D < 520.f)
				{
					const float Keep = FMath::Clamp((D - 180.f) / 340.f, 0.f, 1.f);
					DirtMask[T.Index(X, Y)] = uint8(float(DirtMask[T.Index(X, Y)]) * Keep);
				}
			}
		}
	}
	for (const FNagaraScenicLandmark& Lm : T.ScenicLandmarks)
	{
		PaintRouteDirt(Lm.Trail, 115.f, 140.f);
		if (Lm.Kind == ENagaraLandmarkKind::Waterfall)
		{
			const float SprayR = Lm.PoolRadius + 500.f;
			const int32 X0 = FMath::Clamp(FMath::FloorToInt((Lm.Point.X - SprayR) / T.Spec.CellSize), 0, T.NumX - 1);
			const int32 X1 = FMath::Clamp(FMath::CeilToInt((Lm.Point.X + SprayR) / T.Spec.CellSize), 0, T.NumX - 1);
			const int32 Y0 = FMath::Clamp(FMath::FloorToInt((Lm.Point.Y - SprayR + T.SizeY * 0.5f) / T.Spec.CellSize), 0, T.NumY - 1);
			const int32 Y1 = FMath::Clamp(FMath::CeilToInt((Lm.Point.Y + SprayR + T.SizeY * 0.5f) / T.Spec.CellSize), 0, T.NumY - 1);
			for (int32 Y = Y0; Y <= Y1; ++Y)
			{
				for (int32 X = X0; X <= X1; ++X)
				{
					const float D = FVector2D::Distance(T.SampleLocal(X, Y), Lm.Point);
					if (D <= SprayR)
					{
						const uint8 Wet = D <= Lm.PoolRadius ? 255 : uint8(255.f * (1.f - TileSmooth01((D - Lm.PoolRadius) / 500.f)));
						const int32 Idx = T.Index(X, Y);
						WetMask[Idx] = FMath::Max(WetMask[Idx], Wet);
					}
				}
			}
		}
		else
		{
			// scenic cliff & ridge landing terrace in dirt/gravel
			const float TerraceR = 520.f;
			const int32 X0 = FMath::Clamp(FMath::FloorToInt((Lm.Point.X - TerraceR) / T.Spec.CellSize), 0, T.NumX - 1);
			const int32 X1 = FMath::Clamp(FMath::CeilToInt((Lm.Point.X + TerraceR) / T.Spec.CellSize), 0, T.NumX - 1);
			const int32 Y0 = FMath::Clamp(FMath::FloorToInt((Lm.Point.Y - TerraceR + T.SizeY * 0.5f) / T.Spec.CellSize), 0, T.NumY - 1);
			const int32 Y1 = FMath::Clamp(FMath::CeilToInt((Lm.Point.Y + TerraceR + T.SizeY * 0.5f) / T.Spec.CellSize), 0, T.NumY - 1);
			for (int32 Y = Y0; Y <= Y1; ++Y)
			{
				for (int32 X = X0; X <= X1; ++X)
				{
					const float D = FVector2D::Distance(T.SampleLocal(X, Y), Lm.Point);
					if (D <= TerraceR)
					{
						const uint8 Dirt = D <= 320.f ? 245 : uint8(245.f * (1.f - TileSmooth01((D - 320.f) / 200.f)));
						DirtMask[T.Index(X, Y)] = FMath::Max(DirtMask[T.Index(X, Y)], Dirt);
					}
				}
			}
		}
	}
	MaxHeight = FMath::Max(MaxHeight, MinHeight + 1.f);
}

void ANagaraTerrain::BuildTileGround(int32 TX, int32 TY, int32 Step)
{
	FTile& Tile = Tiles[TY * TilesX + TX];
	const FNagaraTerrain& T = Terrain;
	const int32 X0 = TX * CellsPerTile, Y0 = TY * CellsPerTile;
	const int32 X1 = FMath::Min(X0 + CellsPerTile, T.NumX - 1), Y1 = FMath::Min(Y0 + CellsPerTile, T.NumY - 1);
	TArray<int32> Xs, Ys;
	for (int32 X = X0; X < X1; X += Step) { Xs.Add(X); }
	Xs.Add(X1);
	for (int32 Y = Y0; Y < Y1; Y += Step) { Ys.Add(Y); }
	Ys.Add(Y1);

	FDynamicMesh3 Mesh = NewMesh();
	const float C = T.Spec.CellSize;
	auto VertexAt = [&](int32 X, int32 Y, float Drop)
	{
		const int32 I = T.Index(X, Y);
		const FVector2D L = T.SampleLocal(X, Y);
		// normals from the height field itself, so lighting matches across tiles and detail levels
		const float DX = (T.Height[T.Index(FMath::Min(X + 1, T.NumX - 1), Y)] - T.Height[T.Index(FMath::Max(X - 1, 0), Y)]) / (2.f * C);
		const float DY = (T.Height[T.Index(X, FMath::Min(Y + 1, T.NumY - 1))] - T.Height[T.Index(X, FMath::Max(Y - 1, 0))]) / (2.f * C);
		const FVector3f N = FVector3f(-DX, -DY, 1.f).GetSafeNormal();
		const float AlphaVal = CanopyMask.Num() == RockMask.Num() ? CanopyMask[I] / 255.f : (T.Height[I] - MinHeight) / (MaxHeight - MinHeight);
		const FVector4f Color(RockMask[I] / 255.f, DirtMask[I] / 255.f, WetMask[I] / 255.f, AlphaVal);
		return AddVert(Mesh, FVector3d(L.X, L.Y, T.Height[I] - Drop), N, Color);
	};
	const int32 NX = Xs.Num(), NY = Ys.Num();
	TArray<int32> Ids;
	Ids.SetNum(NX * NY);
	for (int32 j = 0; j < NY; ++j)
	{
		for (int32 i = 0; i < NX; ++i)
		{
			Ids[j * NX + i] = VertexAt(Xs[i], Ys[j], 0.f);
		}
	}
	for (int32 j = 0; j + 1 < NY; ++j)
	{
		for (int32 i = 0; i + 1 < NX; ++i)
		{
			// wound so the faces point up in Unreal's left-handed space (the other order draws, and collides, only from below)
			const int32 A = Ids[j * NX + i], B = Ids[j * NX + i + 1], Cc = Ids[(j + 1) * NX + i], D = Ids[(j + 1) * NX + i + 1];
			AddTri(Mesh, A, Cc, B);
			AddTri(Mesh, B, Cc, D);
		}
	}
	// a skirt hanging 3 m down from every edge hides cracks against a neighbour drawn at other detail
	TArray<FIntPoint> Ring;
	for (int32 i = 0; i < NX; ++i) { Ring.Add(FIntPoint(i, 0)); }
	for (int32 j = 1; j < NY; ++j) { Ring.Add(FIntPoint(NX - 1, j)); }
	for (int32 i = NX - 2; i >= 0; --i) { Ring.Add(FIntPoint(i, NY - 1)); }
	for (int32 j = NY - 2; j >= 1; --j) { Ring.Add(FIntPoint(0, j)); }
	TArray<int32> Low;
	for (const FIntPoint& R : Ring)
	{
		Low.Add(VertexAt(Xs[R.X], Ys[R.Y], 300.f));
	}
	for (int32 k = 0; k < Ring.Num(); ++k)
	{
		const int32 N = (k + 1) % Ring.Num();
		const int32 A = Ids[Ring[k].Y * NX + Ring[k].X], B = Ids[Ring[N].Y * NX + Ring[N].X];
		// both windings: the skirt is seen from either side
		AddTri(Mesh, A, Low[k], B);
		AddTri(Mesh, B, Low[k], Low[N]);
		AddTri(Mesh, A, B, Low[k]);
		AddTri(Mesh, B, Low[N], Low[k]);
	}

	if (!Tile.Ground)
	{
		Tile.Ground = MakeComponent(FString::Printf(TEXT("Ground_%d_%d"), TX, TY), GroundMat, true);
	}
	Tile.Ground->SetMesh(MoveTemp(Mesh));
	Tile.Step = Step;
	++TilesRebuilt;
}

void ANagaraTerrain::BuildTileWater(int32 TX, int32 TY)
{
	FTile& Tile = Tiles[TY * TilesX + TX];
	const FNagaraTerrain& T = Terrain;
	const int32 X0 = TX * CellsPerTile, Y0 = TY * CellsPerTile;
	const int32 X1 = FMath::Min(X0 + CellsPerTile, T.NumX - 1), Y1 = FMath::Min(Y0 + CellsPerTile, T.NumY - 1);
	FDynamicMesh3 Mesh = NewMesh();
	TMap<int32, int32> Ids;
	auto Vert = [&](int32 X, int32 Y)
	{
		const int32 I = T.Index(X, Y);
		if (const int32* Found = Ids.Find(I))
		{
			return *Found;
		}
		const FVector2D L = T.SampleLocal(X, Y);
		const int32 V = AddVert(Mesh, FVector3d(L.X, L.Y, WaterLevel[I]), FVector3f(0.f, 0.f, 1.f), FVector4f(0.f, 0.f, 1.f, 1.f));
		Ids.Add(I, V);
		return V;
	};
	for (int32 Y = Y0; Y < Y1; ++Y)
	{
		for (int32 X = X0; X < X1; ++X)
		{
			const int32 I00 = T.Index(X, Y), I10 = T.Index(X + 1, Y), I01 = T.Index(X, Y + 1), I11 = T.Index(X + 1, Y + 1);
			const bool bAllLevel = WaterLevel[I00] > NoWater && WaterLevel[I10] > NoWater && WaterLevel[I01] > NoWater && WaterLevel[I11] > NoWater;
			const bool bAnyWet = T.WaterSurface[I00] > NoWater || T.WaterSurface[I10] > NoWater || T.WaterSurface[I01] > NoWater || T.WaterSurface[I11] > NoWater;
			if (bAllLevel && bAnyWet)
			{
				const int32 A = Vert(X, Y), B = Vert(X + 1, Y), Cc = Vert(X, Y + 1), D = Vert(X + 1, Y + 1);
				AddTri(Mesh, A, Cc, B);
				AddTri(Mesh, B, Cc, D);
			}
		}
	}
	if (Mesh.TriangleCount() == 0)
	{
		return;
	}
	Tile.Water = MakeComponent(FString::Printf(TEXT("Water_%d_%d"), TX, TY), WaterMat, true);
	Tile.Water->SetCastShadow(false);
	Tile.Water->SetCollisionProfileName(UCollisionProfile::NoCollision_ProfileName);
	Tile.Water->SetCanEverAffectNavigation(false);
	Tile.Water->SetMesh(MoveTemp(Mesh));
}

void ANagaraTerrain::BuildTileBlocker(int32 TX, int32 TY)
{
	// Until swimming lands, water deeper than wading depth is closed by an unseen wall: a lid 4 m above the
	// surface over every deep cell, with sides wherever a deep cell meets a shallower one.
	FTile& Tile = Tiles[TY * TilesX + TX];
	const FNagaraTerrain& T = Terrain;
	const int32 X0 = TX * CellsPerTile, Y0 = TY * CellsPerTile;
	const int32 X1 = FMath::Min(X0 + CellsPerTile, T.NumX - 1), Y1 = FMath::Min(Y0 + CellsPerTile, T.NumY - 1);
	auto Deep = [&](int32 X, int32 Y, float& OutSurface)
	{
		if (X < 0 || Y < 0 || X + 1 >= T.NumX || Y + 1 >= T.NumY)
		{
			return false;
		}
		float Depth = 0.f, Surface = 0.f;
		for (const int32 I : { T.Index(X, Y), T.Index(X + 1, Y), T.Index(X, Y + 1), T.Index(X + 1, Y + 1) })
		{
			if (T.WaterSurface[I] <= NoWater)
			{
				return false;
			}
			Depth += T.WaterSurface[I] - T.Height[I];
			Surface += T.WaterSurface[I];
		}
		OutSurface = Surface / 4.f;
		return Depth / 4.f > T.Spec.WadeDepth;
	};
	FDynamicMesh3 Mesh = NewMesh();
	const FVector3f Up(0.f, 0.f, 1.f);
	const FVector4f Black(0.f, 0.f, 0.f, 1.f);
	auto Quad = [&](const FVector3d& A, const FVector3d& B, const FVector3d& Cc, const FVector3d& D)
	{
		const int32 VA = AddVert(Mesh, A, Up, Black), VB = AddVert(Mesh, B, Up, Black), VC = AddVert(Mesh, Cc, Up, Black), VD = AddVert(Mesh, D, Up, Black);
		AddTri(Mesh, VA, VB, VC);
		AddTri(Mesh, VB, VD, VC);
		AddTri(Mesh, VA, VC, VB);
		AddTri(Mesh, VB, VC, VD);
	};
	const float C = T.Spec.CellSize;
	for (int32 Y = Y0; Y < Y1; ++Y)
	{
		for (int32 X = X0; X < X1; ++X)
		{
			float S = 0.f;
			if (!Deep(X, Y, S))
			{
				continue;
			}
			const FVector2D L = T.SampleLocal(X, Y);
			const float Top = S + 400.f, Bottom = S - 300.f;
			Quad(FVector3d(L.X, L.Y, Top), FVector3d(L.X + C, L.Y, Top), FVector3d(L.X, L.Y + C, Top), FVector3d(L.X + C, L.Y + C, Top));
			float Other = 0.f;
			if (!Deep(X - 1, Y, Other)) { Quad(FVector3d(L.X, L.Y, Bottom), FVector3d(L.X, L.Y + C, Bottom), FVector3d(L.X, L.Y, Top), FVector3d(L.X, L.Y + C, Top)); }
			if (!Deep(X + 1, Y, Other)) { Quad(FVector3d(L.X + C, L.Y, Bottom), FVector3d(L.X + C, L.Y + C, Bottom), FVector3d(L.X + C, L.Y, Top), FVector3d(L.X + C, L.Y + C, Top)); }
			if (!Deep(X, Y - 1, Other)) { Quad(FVector3d(L.X, L.Y, Bottom), FVector3d(L.X + C, L.Y, Bottom), FVector3d(L.X, L.Y, Top), FVector3d(L.X + C, L.Y, Top)); }
			if (!Deep(X, Y + 1, Other)) { Quad(FVector3d(L.X, L.Y + C, Bottom), FVector3d(L.X + C, L.Y + C, Bottom), FVector3d(L.X, L.Y + C, Top), FVector3d(L.X + C, L.Y + C, Top)); }
		}
	}
	if (Mesh.TriangleCount() == 0)
	{
		return;
	}
	Tile.Blocker = MakeComponent(FString::Printf(TEXT("DeepWater_%d_%d"), TX, TY), nullptr, false);
	Tile.Blocker->SetMesh(MoveTemp(Mesh));
}

void ANagaraTerrain::SetTileCollision(int32 TX, int32 TY, bool bOn)
{
	FTile& Tile = Tiles[TY * TilesX + TX];
	for (UDynamicMeshComponent* Comp : { Tile.Ground.Get(), Tile.Blocker.Get() })
	{
		if (!Comp)
		{
			continue;
		}
		Comp->SetCollisionEnabled(bOn ? ECollisionEnabled::QueryAndPhysics : ECollisionEnabled::NoCollision);
		if (bOn)
		{
			Comp->UpdateCollision(false);
		}
		FNavigationSystem::UpdateComponentData(*Comp);
	}
	Tile.bCollision = bOn;
}

void ANagaraTerrain::Build(const FNagaraTerrain& InTerrain)
{
	const double Start = FPlatformTime::Seconds();
	for (FTile& Tile : Tiles)
	{
		for (UDynamicMeshComponent* Comp : { Tile.Ground.Get(), Tile.Water.Get(), Tile.Blocker.Get() })
		{
			if (Comp) { Comp->DestroyComponent(); }
		}
	}
	Terrain = InTerrain;
	CellsPerTile = FMath::Max(2, FMath::RoundToInt(TileSize / Terrain.Spec.CellSize));
	TilesX = FMath::DivideAndRoundUp(Terrain.NumX - 1, CellsPerTile);
	TilesY = FMath::DivideAndRoundUp(Terrain.NumY - 1, CellsPerTile);
	Tiles.Reset();
	Tiles.SetNum(TilesX * TilesY);
	PrepareMasks();
	for (int32 TY = 0; TY < TilesY; ++TY)
	{
		for (int32 TX = 0; TX < TilesX; ++TX)
		{
			BuildTileGround(TX, TY, FarStep);
			BuildTileWater(TX, TY);
			BuildTileBlocker(TX, TY);
		}
	}
	bBuilt = true;
	// everything around the start at once, with collision cooked before the first frame
	LastHeroTile = FIntPoint(-1000, -1000);
	const FVector At = SiteLocation(Terrain.StartSite);
	const int32 Rebuilt = TilesRebuilt;
	UpdateAround(At);
	for (FTile& Tile : Tiles)
	{
		for (UDynamicMeshComponent* Comp : { Tile.Ground.Get(), Tile.Blocker.Get() })
		{
			if (Comp) { Comp->bUseAsyncCooking = true; }
		}
	}
	UE_LOG(LogNagaraTerrain, Display, TEXT("NAGARA_TERRAIN built %d x %d tiles in %.0f ms (%d near the start at full detail). %s"),
		TilesX, TilesY, (FPlatformTime::Seconds() - Start) * 1000.0, TilesRebuilt - Rebuilt, *NagaraTerrain::Describe(Terrain));
}

void ANagaraTerrain::UpdateAround(const FVector& HeroLocation)
{
	if (!bBuilt)
	{
		return;
	}
	// control for the stutter check: -NagaraTerrainNoStream builds every tile at full detail once and never streams
	static const bool bNoStream = FParse::Param(FCommandLine::Get(), TEXT("NagaraTerrainNoStream"));
	if (bNoStream && LastHeroTile.X > -100)
	{
		return;
	}
	const double UpdateStart = FPlatformTime::Seconds();
	const int32 RebuiltBefore = TilesRebuilt;
	LastUpdateCollisions = 0;
	bLastNavMoved = false;
	const FVector2D L = ToLocal(HeroLocation);
	const float Span = CellsPerTile * Terrain.Spec.CellSize;
	const FIntPoint HeroTile(FMath::FloorToInt(L.X / Span), FMath::FloorToInt((L.Y + Terrain.SizeY * 0.5f) / Span));
	const bool bFirst = LastHeroTile.X < -100;

	// the navigation box follows the hero
	if (NavBox && FVector::Dist2D(HeroLocation, NavBoxAt) > NavBoxStep)
	{
		NavBoxAt = FVector(HeroLocation.X, HeroLocation.Y, GroundZAt(HeroLocation));
		NavBox->SetActorLocation(NavBoxAt);
		if (UNavigationSystemV1* Nav = FNavigationSystem::GetCurrent<UNavigationSystemV1>(GetWorld()))
		{
			Nav->OnNavigationBoundsUpdated(NavBox);
		}
		bLastNavMoved = true;
	}

	// work out what every tile should be, nearest first; a few changes per call keep frames smooth
	struct FChange { int32 TX, TY; float DistSq; };
	TArray<FChange> Changes;
	const float HighDetailRadiusSq = FMath::Square(HighDetailRadius);
	const float CollisionRadiusSq = FMath::Square(CollisionRadius);
	for (int32 TY = 0; TY < TilesY; ++TY)
	{
		for (int32 TX = 0; TX < TilesX; ++TX)
		{
			const FVector2D Lo(TX * Span, -Terrain.SizeY * 0.5f + TY * Span);
			const FVector2D Near(FMath::Clamp(L.X, Lo.X, Lo.X + Span), FMath::Clamp(L.Y, Lo.Y, Lo.Y + Span));
			const float DistSq = FVector2D::DistSquared(L, Near);
			const FTile& Tile = Tiles[TY * TilesX + TX];
			const int32 WantStep = DistSq < HighDetailRadiusSq || bNoStream ? 1 : FarStep;
			const bool bWantCollision = DistSq < CollisionRadiusSq || bNoStream;
			if (Tile.Step != WantStep || Tile.bCollision != bWantCollision)
			{
				Changes.Add({ TX, TY, bNoStream ? 0.f : DistSq });
			}
		}
	}
	Changes.Sort([](const FChange& A, const FChange& B) { return A.DistSq < B.DistSq; });
	const int32 Budget = bFirst ? Changes.Num() : 2;
	for (int32 k = 0; k < Changes.Num() && k < Budget; ++k)
	{
		const FChange& Ch = Changes[k];
		FTile& Tile = Tiles[Ch.TY * TilesX + Ch.TX];
		const int32 WantStep = Ch.DistSq < HighDetailRadiusSq ? 1 : FarStep;
		const bool bWantCollision = Ch.DistSq < CollisionRadiusSq;
		if (Tile.Step != WantStep)
		{
			BuildTileGround(Ch.TX, Ch.TY, WantStep);
			if (Tile.bCollision)
			{
				SetTileCollision(Ch.TX, Ch.TY, true); // new shape, new collision
			}
		}
		if (Tile.bCollision != bWantCollision)
		{
			SetTileCollision(Ch.TX, Ch.TY, bWantCollision);
			++LastUpdateCollisions;
		}
	}
	LastHeroTile = HeroTile;
	LastUpdateMs = float((FPlatformTime::Seconds() - UpdateStart) * 1000.0);
	LastUpdateRebuilt = TilesRebuilt - RebuiltBefore;
}

// ------------------------------------------------------------------ lifecycle

void ANagaraTerrain::BeginPlay()
{
	Super::BeginPlay();
	bCheck = FParse::Param(FCommandLine::Get(), TEXT("NagaraTerrainCheck"));
	for (TActorIterator<ANavMeshBoundsVolume> It(GetWorld()); It; ++It)
	{
		if (It->ActorHasTag(TEXT("TerrainNav")))
		{
			NavBox = *It;
			break;
		}
	}
	if (StandaloneSeed != 0)
	{
		Build(NagaraTerrain::Generate(StandaloneSeed));
		// put the hero on the start pad once they exist
		GetWorldTimerManager().SetTimerForNextTick([this]()
		{
			Hero = Cast<ANagaraCharacter>(UGameplayStatics::GetPlayerCharacter(this, 0));
			if (ANagaraCharacter* P = Hero.Get())
			{
				P->SetActorLocation(SiteLocation(Terrain.StartSite) + FVector(0.f, 0.f, 120.f), false, nullptr, ETeleportType::TeleportPhysics);
				UpdateAround(P->GetActorLocation());
			}
		});
	}
	CheckStageTime = GetWorld()->GetTimeSeconds();
}

void ANagaraTerrain::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);
	WorstFrameMs = FMath::Max(WorstFrameMs, DeltaSeconds * 1000.f);
	if (bCheck && DeltaSeconds > 0.034f && CheckStage == 1)
	{
		// this frame's time mostly reflects what the previous frame did
		UE_LOG(LogNagaraTerrain, Display, TEXT("NAGARA_HITCH %.1f ms (game %.1f, render %.1f, gpu %.1f); previous terrain update took %.1f ms, rebuilt %d tiles, changed collision on %d, moved the navigation box %d"),
			DeltaSeconds * 1000.f, FPlatformTime::ToMilliseconds(GGameThreadTime), FPlatformTime::ToMilliseconds(GRenderThreadTime), FPlatformTime::ToMilliseconds(RHIGetGPUFrameCycles(0)),
			LastUpdateMs, LastUpdateRebuilt, LastUpdateCollisions, bLastNavMoved);
	}
	if (StandaloneSeed != 0)
	{
		if (ANagaraCharacter* P = Hero.Get())
		{
			UpdateAround(P->GetActorLocation());
		}
		if (bCheck)
		{
			TickCheck(DeltaSeconds);
		}
	}
}

// ------------------------------------------------------------------ -NagaraTerrainCheck

void ANagaraTerrain::CheckRecord(const FString& Name, bool bPass, const FString& Detail)
{
	(bPass ? CheckPassed : CheckFailed)++;
	UE_LOG(LogNagaraTerrain, Display, TEXT("NAGARA_CHECK %s %s (%s)"), bPass ? TEXT("PASS") : TEXT("FAIL"), *Name, *Detail);
}

void ANagaraTerrain::TickCheck(float DeltaSeconds)
{
	UWorld* World = GetWorld();
	const double Now = World->GetTimeSeconds();
	const double T = Now - CheckStageTime;
	ANagaraCharacter* P = Hero.Get();
	if (!P)
	{
		return;
	}
	UNavigationSystemV1* Nav = FNavigationSystem::GetCurrent<UNavigationSystemV1>(World);
	APlayerController* PC = Cast<APlayerController>(P->GetController());
	auto Next = [&](int32 Stage) { CheckStage = Stage; CheckStageTime = Now; };
	auto Shot = [](const TCHAR* Name) { FScreenshotRequest::RequestScreenshot(FPaths::ProjectSavedDir() / TEXT("Screenshots") / Name, true, false); };
	auto Feet = [&]() { return P->GetActorLocation().Z - P->GetSimpleCollisionHalfHeight(); };
	auto Place = [&](const FVector& At, float Yaw, float Pitch)
	{
		P->GetCharacterMovement()->StopMovementImmediately();
		P->SetActorLocationAndRotation(At + FVector(0.f, 0.f, P->GetSimpleCollisionHalfHeight() + 30.f), FRotator(0.f, Yaw, 0.f), false, nullptr, ETeleportType::TeleportPhysics);
		if (PC) { PC->SetControlRotation(FRotator(Pitch, Yaw, 0.f)); }
		UpdateAround(P->GetActorLocation());
	};

	switch (CheckStage)
	{
	case 0: // the hero is on the start pad and the navigation around them is built
	{
		if (T < 4.0 || (Nav && Nav->IsNavigationBuildInProgress() && T < 90.0))
		{
			return;
		}
		const float Gap = Feet() - GroundZAt(P->GetActorLocation());
		CheckRecord(TEXT("Spawn"), P->GetCharacterMovement()->IsMovingOnGround() && FMath::Abs(Gap) < 50.f,
			FString::Printf(TEXT("on ground %d, feet %.0f cm from the ground, navigation settled after %.1f s"), P->GetCharacterMovement()->IsMovingOnGround(), Gap, T));
		// a navmesh path inside the box: to a walkable point about 70 m away
		const FVector2D From = ToLocal(P->GetActorLocation());
		const TArray<FVector2D> Walk = NagaraTerrain::FindWalkPath(Terrain, From, From + FVector2D(6000.f, 3000.f));
		bool bPath = false;
		float Length = 0.f;
		if (Walk.Num() > 0 && Nav)
		{
			const FVector End = ToWorld(Walk.Last(), NagaraTerrain::SampleHeight(Terrain, Walk.Last()) + 50.f);
			FNavLocation A, B;
			if (Nav->ProjectPointToNavigation(P->GetActorLocation(), A, FVector(300.f, 300.f, 400.f)) && Nav->ProjectPointToNavigation(End, B, FVector(300.f, 300.f, 400.f)))
			{
				UNavigationPath* Path = UNavigationSystemV1::FindPathToLocationSynchronously(World, A.Location, B.Location, P);
				bPath = Path && Path->IsValid() && !Path->IsPartial();
				Length = Path ? float(Path->GetPathLength()) : 0.f;
			}
		}
		CheckRecord(TEXT("NavPath"), bPath, FString::Printf(TEXT("navmesh path over the generated ground to a point %.0f m away: %.0f m long"), Walk.Num() > 0 ? FVector2D::Distance(From, Walk.Last()) / 100.f : 0.f, Length / 100.f));

		// the walk: to the site nearest 300 m away, over hills and tile borders
		int32 Best = INDEX_NONE;
		for (int32 i = 0; i < Terrain.Sites.Num(); ++i)
		{
			const float D = FVector2D::Distance(Terrain.Sites[i].Local, From);
			if (Best == INDEX_NONE || FMath::Abs(D - 30000.f) < FMath::Abs(FVector2D::Distance(Terrain.Sites[Best].Local, From) - 30000.f)) { Best = i; }
		}
		CheckPath.Reset();
		const TArray<FVector2D> Route = NagaraTerrain::FindWalkPath(Terrain, From, Terrain.Sites[Best].Local);
		for (int32 i = 0; i < Route.Num(); i += 2)
		{
			CheckPath.Add(ToWorld(Route[i], 0.f));
		}
		CheckPathIndex = 0;
		CheckLowest = BIG_NUMBER;
		CheckFrameSum = 0.f;
		CheckFrames = 0;
		CheckBorders = 0;
		CheckSlowFrames = 0;
		ResetWorstFrame();
		Next(10);
		return;
	}
	case 10: // control: standing still, nothing streams; slow frames here are not the terrain's doing
	{
		CheckSlowFrames += DeltaSeconds > 0.034f ? 1 : 0;
		if (T < 15.0)
		{
			return;
		}
		UE_LOG(LogNagaraTerrain, Display, TEXT("NAGARA_CHECK INFO Still (standing 15 s: worst frame %.1f ms, %d frames over 34 ms)"), WorstFrameMs, CheckSlowFrames);
		CheckSlowFrames = 0;
		ResetWorstFrame();
		Next(1);
		return;
	}
	case 1: // walk the route, steering like a player would
	{
		const FVector Here = P->GetActorLocation();
		const float Span = CellsPerTile * Terrain.Spec.CellSize;
		const FVector2D L = ToLocal(Here);
		const FIntPoint Tile(FMath::FloorToInt(L.X / Span), FMath::FloorToInt((L.Y + Terrain.SizeY * 0.5f) / Span));
		static FIntPoint LastTile(-1, -1);
		if (CheckFrames > 0 && Tile != LastTile) { ++CheckBorders; }
		LastTile = Tile;
		CheckFrameSum += DeltaSeconds;
		++CheckFrames;
		CheckSlowFrames += DeltaSeconds > 0.034f ? 1 : 0;
		CheckLowest = FMath::Min(CheckLowest, Feet() - GroundZAt(Here));
		while (CheckPathIndex < CheckPath.Num() && FVector::Dist2D(Here, CheckPath[CheckPathIndex]) < 200.f)
		{
			++CheckPathIndex;
		}
		const bool bDone = CheckPathIndex >= CheckPath.Num();
		if (!bDone && T < 300.0)
		{
			P->AddMovementInput((CheckPath[CheckPathIndex] - Here).GetSafeNormal2D(), 1.f);
			return;
		}
		const float Fps = CheckFrameSum > 0.f ? CheckFrames / CheckFrameSum : 0.f;
		CheckRecord(TEXT("Walk"), bDone && CheckLowest > -50.f, FString::Printf(TEXT("%s %d of %d route points over %.0f s; lowest the feet went below the ground %.0f cm"),
			bDone ? TEXT("walked") : TEXT("stopped at"), CheckPathIndex, CheckPath.Num(), T, -CheckLowest));
		CheckRecord(TEXT("TileBorders"), CheckBorders >= 3 && WorstFrameMs < 50.f, FString::Printf(TEXT("%d tile borders crossed, %d tiles rebuilt so far; worst frame %.1f ms (limit 50), %d of %d frames over 34 ms"),
			CheckBorders, TilesRebuilt, WorstFrameMs, CheckSlowFrames, CheckFrames));
		const float FpsGoal = NagaraWorld::PerfGoalFps(60.f);
		CheckRecord(TEXT("Fps"), Fps >= FpsGoal, FString::Printf(TEXT("%.1f FPS average over the walk (limit %.0f)"), Fps, FpsGoal));
		Shot(TEXT("NagaraTerrain_Walk.png"));
		// then the same route back: everything on it has been seen once, so first-view costs are gone
		Algo::Reverse(CheckPath);
		CheckPathIndex = 0;
		CheckSlowFrames = 0;
		CheckFrames = 0;
		ResetWorstFrame();
		Next(11);
		return;
	}
	case 11:
	{
		const FVector Here = P->GetActorLocation();
		++CheckFrames;
		CheckSlowFrames += DeltaSeconds > 0.034f ? 1 : 0;
		while (CheckPathIndex < CheckPath.Num() && FVector::Dist2D(Here, CheckPath[CheckPathIndex]) < 200.f)
		{
			++CheckPathIndex;
		}
		if (CheckPathIndex < CheckPath.Num() && T < 300.0)
		{
			P->AddMovementInput((CheckPath[CheckPathIndex] - Here).GetSafeNormal2D(), 1.f);
			return;
		}
		UE_LOG(LogNagaraTerrain, Display, TEXT("NAGARA_CHECK INFO WalkBack (same route back: worst frame %.1f ms, %d of %d frames over 34 ms)"), WorstFrameMs, CheckSlowFrames, CheckFrames);
		Next(2);
		return;
	}
	case 2: // a high place, looking back over the land
	{
		if (T < 1.0) { return; }
		int32 High = Terrain.GoalSite;
		Place(SiteLocation(High) + FVector(-1200.f, 0.f, 0.f), 180.f, -6.f);
		Next(3);
		return;
	}
	case 3:
	{
		if (T < 5.0) { return; }
		Shot(TEXT("NagaraTerrain_Hill.png"));
		Next(4);
		return;
	}
	case 4: // a riverbank by a ford
	{
		if (T < 1.0) { return; }
		if (Terrain.Crossings.Num() > 0)
		{
			const FVector2D Ford = Terrain.Crossings[0];
			FVector2D Stand = Ford + FVector2D(2500.f, 0.f);
			for (int32 k = 0; k < 16; ++k)
			{
				const FVector2D Try = Ford + FVector2D(FMath::Cos(k * PI / 8.f), FMath::Sin(k * PI / 8.f)) * 2500.f;
				if (NagaraTerrain::SampleWaterDepth(Terrain, Try) <= 0.f && NagaraTerrain::SlopeDegAt(Terrain, Try) < 20.f) { Stand = Try; break; }
			}
			const FVector2D To = Ford - Stand;
			Place(ToWorld(Stand, NagaraTerrain::SampleHeight(Terrain, Stand)), FMath::RadiansToDegrees(FMath::Atan2(To.Y, To.X)), -10.f);
		}
		Next(5);
		return;
	}
	case 5:
	{
		if (T < 5.0) { return; }
		Shot(TEXT("NagaraTerrain_River.png"));
		Next(6);
		return;
	}
	case 6:
	{
		if (T < 1.5) { return; }
		UE_LOG(LogNagaraTerrain, Display, TEXT("NAGARA_CHECK SUMMARY %d/%d passed"), CheckPassed, CheckPassed + CheckFailed);
		Next(100);
		FPlatformMisc::RequestExit(false, TEXT("NagaraTerrainCheck"));
		return;
	}
	default:
		return;
	}
}
