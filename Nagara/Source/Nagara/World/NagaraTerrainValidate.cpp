// NAGARA - map generation v2: the checks a world must pass before it joins the pool of 100 maps, and its score.
// Design: Docs/Design/2026-11-14-map-generation-v2-design.md ("The 100 maps")

#include "NagaraTerrain.h"
#include "Algo/Reverse.h"

namespace
{
	/** The walking grid: a coarse copy of the land marking where the hero can stand and walk */
	struct FWalkGrid
	{
		int32 NX = 0, NY = 0;
		float Cell = 400.f;
		float SizeY = 0.f;
		TArray<uint8> Walk;
		TArray<uint8> Land;

		int32 Index(int32 X, int32 Y) const { return Y * NX + X; }
		bool Inside(int32 X, int32 Y) const { return X >= 0 && Y >= 0 && X < NX && Y < NY; }
		FVector2D Local(int32 X, int32 Y) const { return FVector2D(X * Cell, -SizeY * 0.5f + Y * Cell); }
		FIntPoint Cell2(const FVector2D& P) const
		{
			return FIntPoint(FMath::Clamp(FMath::RoundToInt(P.X / Cell), 0, NX - 1), FMath::Clamp(FMath::RoundToInt((P.Y + SizeY * 0.5f) / Cell), 0, NY - 1));
		}
	};

	FWalkGrid BuildWalkGrid(const FNagaraTerrain& T)
	{
		FWalkGrid G;
		G.Cell = T.Spec.WalkCell;
		G.SizeY = T.SizeY;
		G.NX = FMath::FloorToInt(T.SizeX / G.Cell) + 1;
		G.NY = FMath::FloorToInt(T.SizeY / G.Cell) + 1;
		G.Walk.SetNumZeroed(G.NX * G.NY);
		G.Land.SetNumZeroed(G.NX * G.NY);
		for (int32 Y = 0; Y < G.NY; ++Y)
		{
			for (int32 X = 0; X < G.NX; ++X)
			{
				const FVector2D P = G.Local(X, Y);
				const float Depth = NagaraTerrain::SampleWaterDepth(T, P);
				G.Land[G.Index(X, Y)] = Depth <= 0.f ? 1 : 0;
				G.Walk[G.Index(X, Y)] = Depth <= T.Spec.WadeDepth && NagaraTerrain::SlopeDegAt(T, P) < T.Spec.MaxWalkSlopeDeg ? 1 : 0;
			}
		}
		return G;
	}

	/** Breadth-first steps from From over walkable cells not in Blocked; -1 where unreached */
	TArray<int32> Flood(const FWalkGrid& G, const FIntPoint& From, const TArray<uint8>* Blocked = nullptr)
	{
		TArray<int32> Steps;
		Steps.Init(-1, G.NX * G.NY);
		if (!G.Walk[G.Index(From.X, From.Y)])
		{
			return Steps;
		}
		TArray<FIntPoint> Queue = { From };
		Steps[G.Index(From.X, From.Y)] = 0;
		for (int32 q = 0; q < Queue.Num(); ++q)
		{
			const FIntPoint C = Queue[q];
			for (const FIntPoint& D : { FIntPoint(1, 0), FIntPoint(-1, 0), FIntPoint(0, 1), FIntPoint(0, -1) })
			{
				const FIntPoint N = C + D;
				if (!G.Inside(N.X, N.Y))
				{
					continue;
				}
				const int32 I = G.Index(N.X, N.Y);
				if (Steps[I] < 0 && G.Walk[I] && !(Blocked && (*Blocked)[I]))
				{
					Steps[I] = Steps[G.Index(C.X, C.Y)] + 1;
					Queue.Add(N);
				}
			}
		}
		return Steps;
	}

	/** Nearest walkable cell to P within a few cells (a site centre can sit on a pedestal later; the pad around it counts) */
	FIntPoint WalkableNear(const FWalkGrid& G, const FVector2D& P)
	{
		const FIntPoint C = G.Cell2(P);
		for (int32 R = 0; R <= 3; ++R)
		{
			for (int32 DY = -R; DY <= R; ++DY)
			{
				for (int32 DX = -R; DX <= R; ++DX)
				{
					if (G.Inside(C.X + DX, C.Y + DY) && G.Walk[G.Index(C.X + DX, C.Y + DY)])
					{
						return C + FIntPoint(DX, DY);
					}
				}
			}
		}
		return C;
	}

	/** Walks back down the step counts from To to the start: one shortest route */
	TArray<FIntPoint> Trace(const FWalkGrid& G, const TArray<int32>& Steps, FIntPoint To)
	{
		TArray<FIntPoint> Path;
		if (Steps[G.Index(To.X, To.Y)] < 0)
		{
			return Path;
		}
		Path.Add(To);
		while (Steps[G.Index(To.X, To.Y)] > 0)
		{
			for (const FIntPoint& D : { FIntPoint(1, 0), FIntPoint(-1, 0), FIntPoint(0, 1), FIntPoint(0, -1) })
			{
				const FIntPoint N = To + D;
				if (G.Inside(N.X, N.Y) && Steps[G.Index(N.X, N.Y)] == Steps[G.Index(To.X, To.Y)] - 1)
				{
					To = N;
					break;
				}
			}
			Path.Add(To);
		}
		return Path;
	}

	int32 SeparateRoutes(const FNagaraTerrain& T, const FWalkGrid& G, int32 MaxRoutes, float* OutFirstLength = nullptr)
	{
		const FIntPoint From = WalkableNear(G, T.Sites[T.StartSite].Local);
		const FIntPoint To = WalkableNear(G, T.Sites[T.GoalSite].Local);
		const FVector2D A = G.Local(From.X, From.Y), B = G.Local(To.X, To.Y);
		TArray<uint8> Blocked;
		Blocked.SetNumZeroed(G.NX * G.NY);
		const int32 Gap = FMath::CeilToInt(T.Spec.SeparateRouteGap / G.Cell);
		// near the ends every route has to share the same ground
		const float EndClear = T.Spec.SeparateRouteGap * 2.f + T.Spec.PadRadius;
		int32 Routes = 0;
		while (Routes < MaxRoutes)
		{
			const TArray<int32> Steps = Flood(G, From, &Blocked);
			const TArray<FIntPoint> Path = Trace(G, Steps, To);
			if (Path.Num() == 0)
			{
				break;
			}
			if (Routes == 0 && OutFirstLength)
			{
				*OutFirstLength = Path.Num() * G.Cell;
			}
			++Routes;
			// the next route must keep clear of this one
			for (const FIntPoint& P : Path)
			{
				const FVector2D L = G.Local(P.X, P.Y);
				if (FVector2D::Distance(L, A) < EndClear || FVector2D::Distance(L, B) < EndClear)
				{
					continue;
				}
				for (int32 DY = -Gap; DY <= Gap; ++DY)
				{
					for (int32 DX = -Gap; DX <= Gap; ++DX)
					{
						if (G.Inside(P.X + DX, P.Y + DY) && DX * DX + DY * DY <= Gap * Gap)
						{
							Blocked[G.Index(P.X + DX, P.Y + DY)] = 1;
						}
					}
				}
			}
		}
		return Routes;
	}
}

int32 NagaraTerrain::CountSites(const FNagaraTerrain& T, ENagaraChunkType Type)
{
	int32 N = 0;
	for (const FNagaraSite& S : T.Sites)
	{
		N += S.Chunk.Type == Type ? 1 : 0;
	}
	return N;
}

TArray<FVector2D> NagaraTerrain::FindWalkPath(const FNagaraTerrain& T, const FVector2D& From, const FVector2D& To)
{
	TArray<FVector2D> Out;
	if (T.NumX < 2)
	{
		return Out;
	}
	const FWalkGrid G = BuildWalkGrid(T);
	const TArray<int32> Steps = Flood(G, WalkableNear(G, From));
	TArray<FIntPoint> Path = Trace(G, Steps, WalkableNear(G, To));
	Algo::Reverse(Path);
	for (const FIntPoint& P : Path)
	{
		Out.Add(G.Local(P.X, P.Y));
	}
	return Out;
}

int32 NagaraTerrain::CountSeparateRoutes(const FNagaraTerrain& T, int32 MaxRoutes)
{
	if (!T.Sites.IsValidIndex(T.StartSite) || !T.Sites.IsValidIndex(T.GoalSite))
	{
		return 0;
	}
	return SeparateRoutes(T, BuildWalkGrid(T), MaxRoutes);
}

FString NagaraTerrain::Validate(const FNagaraTerrain& T)
{
	const FNagaraTerrainSpec& S = T.Spec;
	if (!T.Sites.IsValidIndex(T.StartSite) || !T.Sites.IsValidIndex(T.GoalSite) || T.Sites.Num() < 3)
	{
		return TEXT("no sites");
	}
	// the sites themselves first: cheap, and the clearest message
	for (int32 i = 0; i < T.Sites.Num(); ++i)
	{
		for (int32 j = i + 1; j < T.Sites.Num(); ++j)
		{
			if (FVector2D::Distance(T.Sites[i].Local, T.Sites[j].Local) < 2.f * S.PadRadius)
			{
				return FString::Printf(TEXT("pads %d and %d overlap"), i, j);
			}
		}
	}
	for (int32 i = 0; i < T.Sites.Num(); ++i)
	{
		const FVector2D P = T.Sites[i].Local;
		bool bWet = SampleWaterDepth(T, P) > 0.f;
		float Lo = BIG_NUMBER, Hi = -BIG_NUMBER;
		for (int32 k = 0; k < 12 && !bWet; ++k)
		{
			const FVector2D Dir(FMath::Cos(2.f * PI * k / 12), FMath::Sin(2.f * PI * k / 12));
			for (float R = 0.f; R <= S.PadRadius; R += 400.f)
			{
				bWet |= SampleWaterDepth(T, P + Dir * R) > 0.f;
				const float H = SampleHeight(T, P + Dir * FMath::Min(R, S.PadRadius - 100.f));
				Lo = FMath::Min(Lo, H);
				Hi = FMath::Max(Hi, H);
			}
		}
		if (bWet)
		{
			return FString::Printf(TEXT("site %d under water"), i);
		}
		if (Hi - Lo > 30.f)
		{
			return FString::Printf(TEXT("site %d on a slope (%.0f cm across its pad)"), i, Hi - Lo);
		}
	}

	const FWalkGrid G = BuildWalkGrid(T);
	const TArray<int32> Steps = Flood(G, WalkableNear(G, T.Sites[T.StartSite].Local));
	for (int32 i = 0; i < T.Sites.Num(); ++i)
	{
		const FIntPoint C = WalkableNear(G, T.Sites[i].Local);
		if (Steps[G.Index(C.X, C.Y)] < 0)
		{
			return FString::Printf(TEXT("site %d unreachable"), i);
		}
	}
	if (SeparateRoutes(T, G, 2) < 2)
	{
		return TEXT("fewer than two routes");
	}
	int32 Land = 0, Lost = 0;
	for (int32 i = 0; i < G.Walk.Num(); ++i)
	{
		if (G.Land[i])
		{
			++Land;
			Lost += Steps[i] < 0 ? 1 : 0;
		}
	}
	const float Share = Land > 0 ? float(Lost) / Land : 1.f;
	if (Share > S.MaxUnwalkableShare)
	{
		return FString::Printf(TEXT("unwalkable land %.1f%%"), Share * 100.f);
	}
	return FString();
}

float NagaraTerrain::Score(const FNagaraTerrain& T)
{
	if (!T.Sites.IsValidIndex(T.StartSite) || !T.Sites.IsValidIndex(T.GoalSite))
	{
		return 0.f;
	}
	const FWalkGrid G = BuildWalkGrid(T);
	// route: best when the walk is 1.2 to 1.6 times the straight line (it winds, but is not a maze)
	float Length = 0.f;
	SeparateRoutes(T, G, 1, &Length);
	const float Straight = FMath::Max(FVector2D::Distance(T.Sites[T.StartSite].Local, T.Sites[T.GoalSite].Local), 1.f);
	const float Ratio = Length / Straight;
	const float Route = Length <= 0.f ? 0.f : FMath::Clamp(1.f - FMath::Max(0.f, FMath::Abs(Ratio - 1.4f) - 0.2f) * 2.f, 0.f, 1.f);
	// variety: how many kinds of region
	TSet<int32> Kinds;
	for (const FNagaraRegion& R : T.Regions)
	{
		Kinds.Add(int32(R.Type));
	}
	const float Variety = FMath::Clamp(Kinds.Num() / 7.f, 0.f, 1.f);
	// fights not crowded: the closest two fights, against 100 m
	TArray<FVector2D> Fights;
	for (const FNagaraSite& S : T.Sites)
	{
		if (S.Chunk.Type == ENagaraChunkType::Camp || S.Chunk.Type == ENagaraChunkType::Elite)
		{
			Fights.Add(S.Local);
		}
	}
	float Closest = 10000.f;
	for (int32 i = 0; i < Fights.Num(); ++i)
	{
		for (int32 j = i + 1; j < Fights.Num(); ++j)
		{
			Closest = FMath::Min(Closest, FVector2D::Distance(Fights[i], Fights[j]));
		}
	}
	const float Spacing = FMath::Clamp(Closest / 10000.f, 0.f, 1.f);
	// open: share of the land that can be walked
	int32 Land = 0, Walk = 0;
	for (int32 i = 0; i < G.Walk.Num(); ++i)
	{
		Land += G.Land[i];
		Walk += G.Land[i] && G.Walk[i] ? 1 : 0;
	}
	const float Open = Land > 0 ? float(Walk) / Land : 0.f;
	return (Route + Variety + Spacing + Open) / 4.f;
}
