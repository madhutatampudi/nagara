// NAGARA - map generation v2: the checks a world must pass before it joins the pool of 100 maps, and its score.
// Design: Docs/Design/2026-11-14-map-generation-v2-design.md ("The 100 maps")

#include "NagaraTerrain.h"
#include "Algo/Reverse.h"

namespace
{
	/** cm: the planned river's gorge islets are looked for this near the river and the pool */
	constexpr float GorgeIsletReach = 9000.f;
	/** Most walking cells (400 cm) of an islet that is filled */
	constexpr int32 GorgeIsletMaxCells = 64;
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

	FWalkGrid BuildWalkGrid(const FNagaraTerrain& T, float MaxSlopeDeg = -1.f)
	{
		const float Limit = MaxSlopeDeg > 0.f ? MaxSlopeDeg : T.Spec.MaxWalkSlopeDeg;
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
				const bool bGentle = NagaraTerrain::SlopeDegAt(T, P) < Limit;
				// walls (mountain faces, gorge walls, lake lips) are neither walkable nor counted as land that is lost, and
				// neither is the scenery beyond the world's outline
				G.Land[G.Index(X, Y)] = Depth <= 0.f && bGentle && T.IsPlayable(P) ? 1 : 0;
				G.Walk[G.Index(X, Y)] = Depth <= T.Spec.WadeDepth && bGentle ? 1 : 0;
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

NagaraTerrain::EGround NagaraTerrain::ClassifyGround(const FNagaraTerrain& T, const FVector2D& Local)
{
	if (SampleWaterDepth(T, Local) > T.Spec.WadeDepth)
	{
		return EGround::Water;
	}
	return SlopeDegAt(T, Local) < T.Spec.MaxWalkSlopeDeg ? EGround::Walk : EGround::Wall;
}

namespace
{
	/** Walkable pockets small enough to be a trap that the player could drop into (some reached cell within three
	 *  cells stands higher than the pocket) but not climb out of. G and Steps use the hero's real climbing limit
	 *  (ClimbSlopeDeg), so a hollow ringed by 35-44 degree slopes, which the hero can walk out of, is no trap. */
	struct FPocket
	{
		TArray<int32> Cells;
		float Rim = 0.f; // lowest ground just outside it
	};

	int32 CountTraps(const FNagaraTerrain& T, const FWalkGrid& G, const TArray<int32>& Steps, TArray<FPocket>* OutPockets = nullptr)
	{
		const float MaxCells = 9000000.f / (G.Cell * G.Cell); // 900 m² (30 x 30 m) in cells
		TArray<int32> Comp;
		Comp.Init(-1, G.NX * G.NY);
		int32 Traps = 0;
		for (int32 Start = 0; Start < G.Walk.Num(); ++Start)
		{
			if (!G.Walk[Start] || Steps[Start] >= 0 || Comp[Start] >= 0)
			{
				continue;
			}
			// flood this unreached pocket
			TArray<int32> Cells = { Start };
			Comp[Start] = Start;
			float Low = BIG_NUMBER;
			for (int32 q = 0; q < Cells.Num(); ++q)
			{
				const int32 I = Cells[q];
				const int32 X = I % G.NX, Y = I / G.NX;
				Low = FMath::Min(Low, NagaraTerrain::SampleHeight(T, G.Local(X, Y)));
				for (const FIntPoint& D : { FIntPoint(1, 0), FIntPoint(-1, 0), FIntPoint(0, 1), FIntPoint(0, -1) })
				{
					if (G.Inside(X + D.X, Y + D.Y))
					{
						const int32 N = G.Index(X + D.X, Y + D.Y);
						if (G.Walk[N] && Steps[N] < 0 && Comp[N] < 0) { Comp[N] = Start; Cells.Add(N); }
					}
				}
			}
			if (Cells.Num() > MaxCells)
			{
				continue; // a big cut-off area counts toward the unwalkable share instead
			}
			// A trap is a pit: something reached stands above it (the hero can drop in), and nothing around it lies
			// lower (no dropping out). A ledge on a mountainside always has its low side to fall from, so it is none.
			bool bEnterable = false, bDropOut = false;
			for (const int32 I : Cells)
			{
				const int32 X = I % G.NX, Y = I / G.NX;
				for (int32 DY = -3; DY <= 3; ++DY)
				{
					for (int32 DX = -3; DX <= 3; ++DX)
					{
						if (!G.Inside(X + DX, Y + DY) || Comp[G.Index(X + DX, Y + DY)] == Start)
						{
							continue;
						}
						const float H = NagaraTerrain::SampleHeight(T, G.Local(X + DX, Y + DY));
						bEnterable |= Steps[G.Index(X + DX, Y + DY)] >= 0 && H > Low + 150.f;
						bDropOut |= H < Low - 100.f;
					}
				}
				if (bDropOut) { break; }
			}
			if (bEnterable && !bDropOut)
			{
				++Traps;
				if (OutPockets)
				{
					FPocket& Pocket = OutPockets->AddDefaulted_GetRef();
					Pocket.Cells = Cells;
					Pocket.Rim = BIG_NUMBER;
					for (const int32 I : Cells)
					{
						const int32 X = I % G.NX, Y = I / G.NX;
						for (const FIntPoint& D : { FIntPoint(1, 0), FIntPoint(-1, 0), FIntPoint(0, 1), FIntPoint(0, -1) })
						{
							if (G.Inside(X + D.X, Y + D.Y) && Comp[G.Index(X + D.X, Y + D.Y)] != Start)
							{
								Pocket.Rim = FMath::Min(Pocket.Rim, NagaraTerrain::SampleHeight(T, G.Local(X + D.X, Y + D.Y)));
							}
						}
					}
				}
			}
		}
		return Traps;
	}
}

int32 NagaraTerrain::FindTrapPockets(const FNagaraTerrain& T)
{
	if (!T.Sites.IsValidIndex(T.StartSite))
	{
		return 0;
	}
	const FWalkGrid Climb = BuildWalkGrid(T, T.Spec.ClimbSlopeDeg);
	return CountTraps(T, Climb, Flood(Climb, WalkableNear(Climb, T.Sites[T.StartSite].Local)));
}

void NagaraTerrain::FillGorgeIslets(FNagaraTerrain& T)
{
	if (!T.Spec.Plan.IsSet() || !T.Regions.IsValidIndex(T.StartRegion))
	{
		return;
	}
	// the planned river from the waterfall pool: the polyline of its control points, and where the pool is
	TArray<FVector2D> River;
	for (const FVector2D& F : T.Spec.Plan.River)
	{
		River.Add(PlanToLocal(T, F));
	}
	const FVector2D Pool = PlanToLocal(T, T.Spec.Plan.Waterfall.Pool);
	const auto InArea = [&](const FVector2D& P)
	{
		if (FVector2D::Distance(P, Pool) > GorgeIsletReach)
		{
			return false;
		}
		float Best = BIG_NUMBER;
		for (int32 i = 0; i + 1 < River.Num(); ++i)
		{
			Best = FMath::Min(Best, FMath::Sqrt(FMath::PointDistToSegmentSquared(FVector(P, 0.f), FVector(River[i], 0.f), FVector(River[i + 1], 0.f))));
		}
		return Best <= GorgeIsletReach;
	};
	for (int32 Pass = 0; Pass < 3; ++Pass)
	{
		const FWalkGrid Climb = BuildWalkGrid(T, T.Spec.ClimbSlopeDeg);
		const TArray<int32> Steps = Flood(Climb, WalkableNear(Climb, T.Regions[T.StartRegion].Seed));
		TArray<uint8> Done;
		Done.SetNumZeroed(Climb.NX * Climb.NY);
		bool bFilled = false;
		for (int32 Start = 0; Start < Climb.Walk.Num(); ++Start)
		{
			if (!Climb.Walk[Start] || Steps[Start] >= 0 || Done[Start] || !InArea(Climb.Local(Start % Climb.NX, Start / Climb.NX)))
			{
				continue;
			}
			TArray<int32> Cells = { Start };
			Done[Start] = 1;
			for (int32 q = 0; q < Cells.Num(); ++q)
			{
				const int32 X = Cells[q] % Climb.NX, Y = Cells[q] / Climb.NX;
				for (const FIntPoint& D : { FIntPoint(1, 0), FIntPoint(-1, 0), FIntPoint(0, 1), FIntPoint(0, -1) })
				{
					if (Climb.Inside(X + D.X, Y + D.Y))
					{
						const int32 N = Climb.Index(X + D.X, Y + D.Y);
						if (Climb.Walk[N] && Steps[N] < 0 && !Done[N]) { Done[N] = 1; Cells.Add(N); }
					}
				}
			}
			if (Cells.Num() > GorgeIsletMaxCells)
			{
				continue; // a big area is a matter for the unwalkable-land share, not an islet
			}
			// the islet is built into the wall round it: raised to the highest ground within two cells
			float Top = -BIG_NUMBER;
			for (const int32 I : Cells)
			{
				const int32 X = I % Climb.NX, Y = I / Climb.NX;
				for (int32 DY = -2; DY <= 2; ++DY)
				{
					for (int32 DX = -2; DX <= 2; ++DX)
					{
						if (Climb.Inside(X + DX, Y + DY))
						{
							Top = FMath::Max(Top, SampleHeight(T, Climb.Local(X + DX, Y + DY)));
						}
					}
				}
			}
			for (const int32 I : Cells)
			{
				const FVector2D C = Climb.Local(I % Climb.NX, I / Climb.NX);
				const int32 X0 = FMath::Max(0, FMath::FloorToInt((C.X - Climb.Cell * 0.5f) / T.Spec.CellSize));
				const int32 X1 = FMath::Min(T.NumX - 1, FMath::CeilToInt((C.X + Climb.Cell * 0.5f) / T.Spec.CellSize));
				const int32 Y0 = FMath::Max(0, FMath::FloorToInt((C.Y + T.SizeY * 0.5f - Climb.Cell * 0.5f) / T.Spec.CellSize));
				const int32 Y1 = FMath::Min(T.NumY - 1, FMath::CeilToInt((C.Y + T.SizeY * 0.5f + Climb.Cell * 0.5f) / T.Spec.CellSize));
				for (int32 Y = Y0; Y <= Y1; ++Y)
				{
					for (int32 X = X0; X <= X1; ++X)
					{
						T.Height[T.Index(X, Y)] = FMath::Max(T.Height[T.Index(X, Y)], Top);
					}
				}
			}
			bFilled = true;
		}
		if (!bFilled)
		{
			break;
		}
	}
}

void NagaraTerrain::FillTrapPockets(FNagaraTerrain& T)
{
	// once the sites exist, flood from the start pad, as the validator does (FindTrapPockets); before that, from the
	// start region's seed
	const bool bFromSite = T.Sites.IsValidIndex(T.StartSite);
	if (!bFromSite && !T.Regions.IsValidIndex(T.StartRegion))
	{
		return;
	}
	const FVector2D From = bFromSite ? T.Sites[T.StartSite].Local : T.Regions[T.StartRegion].Seed;
	const FWalkGrid Climb = BuildWalkGrid(T, T.Spec.ClimbSlopeDeg);
	TArray<FPocket> Pockets;
	CountTraps(T, Climb, Flood(Climb, WalkableNear(Climb, From)), &Pockets);
	for (const FPocket& Pocket : Pockets)
	{
		// Raising a pit level with its rim frees it. A pit whose rim lies below its floor cannot be raised out: it hangs
		// over deeper water (a wading spot where a river leaves the world into its gorge, ringed by the gorge's walls). Its
		// water is deepened past wading instead, so it becomes water the hero does not walk into, as the gorge beyond is.
		float Floor = BIG_NUMBER;
		for (const int32 I : Pocket.Cells)
		{
			Floor = FMath::Min(Floor, SampleHeight(T, Climb.Local(I % Climb.NX, I / Climb.NX)));
		}
		const bool bRaise = Pocket.Rim + 30.f > Floor;
		for (const int32 I : Pocket.Cells)
		{
			const FVector2D C = Climb.Local(I % Climb.NX, I / Climb.NX);
			// every height sample this walking cell covers, raised level with the rim
			const int32 X0 = FMath::Max(0, FMath::FloorToInt((C.X - Climb.Cell * 0.5f) / T.Spec.CellSize));
			const int32 X1 = FMath::Min(T.NumX - 1, FMath::CeilToInt((C.X + Climb.Cell * 0.5f) / T.Spec.CellSize));
			const int32 Y0 = FMath::Max(0, FMath::FloorToInt((C.Y + T.SizeY * 0.5f - Climb.Cell * 0.5f) / T.Spec.CellSize));
			const int32 Y1 = FMath::Min(T.NumY - 1, FMath::CeilToInt((C.Y + T.SizeY * 0.5f + Climb.Cell * 0.5f) / T.Spec.CellSize));
			for (int32 Y = Y0; Y <= Y1; ++Y)
			{
				for (int32 X = X0; X <= X1; ++X)
				{
					// shallow water in a pit is filled too: a cut-off puddle becomes dry ground level with its rim
					const int32 S = T.Index(X, Y);
					if (bRaise)
					{
						T.Height[S] = FMath::Max(T.Height[S], Pocket.Rim + 30.f);
					}
					else if (T.WaterSurface[S] > -BIG_NUMBER * 0.5f)
					{
						T.Height[S] = FMath::Min(T.Height[S], T.WaterSurface[S] - T.Spec.WadeDepth - 20.f);
					}
				}
			}
		}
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

TArray<bool> NagaraTerrain::ReachableFromStart(const FNagaraTerrain& T, const TArray<FVector2D>& Points)
{
	TArray<bool> Out;
	Out.Init(false, Points.Num());
	if (T.NumX < 2 || !T.Sites.IsValidIndex(T.StartSite) || Points.Num() == 0)
	{
		return Out;
	}
	const FWalkGrid G = BuildWalkGrid(T);
	const TArray<int32> Steps = Flood(G, WalkableNear(G, T.Sites[T.StartSite].Local));
	for (int32 i = 0; i < Points.Num(); ++i)
	{
		// the point's own cell, not the nearest walkable one: a spot on a ledge beside a walkable cell is not reached
		const FIntPoint C = G.Cell2(Points[i]);
		Out[i] = OnMap(T, Points[i]) && Steps[G.Index(C.X, C.Y)] >= 0;
	}
	return Out;
}

namespace
{
	/** cm: a landmark's trail passes this close to its Approach */
	constexpr float LandmarkApproachReach = 1000.f;
}

FString NagaraTerrain::ValidateTrails(const FNagaraTerrain& T)
{
	const FNagaraTrailSpec& S = T.Spec.Trails;
	if (S.Seed == 0)
	{
		return T.Trails.Num() == 0 ? FString() : TEXT("trails while the network is off");
	}
	if (!T.Sites.IsValidIndex(T.StartSite) || !T.Sites.IsValidIndex(T.GoalSite))
	{
		return TEXT("no sites");
	}
	if (T.Trails.Num() == 0)
	{
		return TEXT("no trails");
	}
	auto DistToLine = [](const FVector2D& P, const TArray<FVector2D>& Line)
	{
		float Best = Line.Num() == 1 ? FVector2D::Distance(P, Line[0]) : BIG_NUMBER;
		for (int32 i = 0; i + 1 < Line.Num(); ++i)
		{
			const FVector2D AB = Line[i + 1] - Line[i];
			const float Len2 = AB.SizeSquared();
			const float U = Len2 > KINDA_SMALL_NUMBER ? FMath::Clamp(FVector2D::DotProduct(P - Line[i], AB) / Len2, 0.f, 1.f) : 0.f;
			Best = FMath::Min(Best, FVector2D::Distance(P, Line[i] + AB * U));
		}
		return Best;
	};
	// a tree rooted at the start: the trunk first, every other trail leaving an earlier one
	const FNagaraTrail& Trunk = T.Trails[0];
	if (Trunk.Parent != INDEX_NONE || Trunk.Depth != 0 || Trunk.End != ENagaraTrailEnd::Goal || Trunk.Points.Num() < 2)
	{
		return TEXT("trail 0 is not the trunk");
	}
	if (FVector2D::Distance(Trunk.Points[0], T.Sites[T.StartSite].Local) > T.Spec.PadRadius)
	{
		return TEXT("the trunk does not leave the start");
	}
	if (FVector2D::Distance(Trunk.Points.Last(), T.Sites[T.GoalSite].Local) > T.Spec.PadRadius)
	{
		return TEXT("the trunk does not reach the goal");
	}
	for (int32 i = 1; i < T.Trails.Num(); ++i)
	{
		const FNagaraTrail& Tr = T.Trails[i];
		if (Tr.Parent < 0 || Tr.Parent >= i)
		{
			return FString::Printf(TEXT("trail %d does not leave an earlier trail"), i);
		}
		if (Tr.Depth != T.Trails[Tr.Parent].Depth + 1 || Tr.Depth > S.MaxDepth)
		{
			return FString::Printf(TEXT("trail %d is at depth %d (parent %d at %d, deepest allowed %d)"), i, Tr.Depth, Tr.Parent, T.Trails[Tr.Parent].Depth, S.MaxDepth);
		}
		if (Tr.Points.Num() < 2)
		{
			return FString::Printf(TEXT("trail %d has under two points"), i);
		}
		if (DistToLine(Tr.Points[0], T.Trails[Tr.Parent].Points) > S.Cell)
		{
			return FString::Printf(TEXT("trail %d does not start on its parent %d"), i, Tr.Parent);
		}
	}
	// the PLACEHOLDER ends: as many as asked for, spaced from each other and from every site
	TArray<FVector2D> Placeholders;
	int32 Quests = 0, Dungeons = 0;
	for (int32 i = 0; i < T.Trails.Num(); ++i)
	{
		const FNagaraTrail& Tr = T.Trails[i];
		if (Tr.End != ENagaraTrailEnd::SideQuest && Tr.End != ENagaraTrailEnd::Dungeon)
		{
			continue;
		}
		const FVector2D P = Tr.Points.Last();
		for (const FVector2D& Q : Placeholders)
		{
			if (FVector2D::Distance(P, Q) < S.MinEndSpacing)
			{
				return FString::Printf(TEXT("the end of trail %d is %.0f m from another end (want %.0f m)"), i, FVector2D::Distance(P, Q) / 100.f, S.MinEndSpacing / 100.f);
			}
		}
		for (int32 s = 0; s < T.Sites.Num(); ++s)
		{
			if (FVector2D::Distance(P, T.Sites[s].Local) < S.MinEndSpacing)
			{
				return FString::Printf(TEXT("the end of trail %d is %.0f m from site %d (want %.0f m)"), i, FVector2D::Distance(P, T.Sites[s].Local) / 100.f, s, S.MinEndSpacing / 100.f);
			}
		}
		if (Tr.End == ENagaraTrailEnd::Dungeon && !SteepFaceNearEnd(T, P))
		{
			return FString::Printf(TEXT("the dungeon end of trail %d has no steep face within %.0f m"), i, S.DungeonFaceReach / 100.f);
		}
		Placeholders.Add(P);
		Quests += Tr.End == ENagaraTrailEnd::SideQuest ? 1 : 0;
		Dungeons += Tr.End == ENagaraTrailEnd::Dungeon ? 1 : 0;
	}
	if (Quests < S.SideQuestEnds || Dungeons < S.DungeonEnds)
	{
		return FString::Printf(TEXT("%d of %d side-quest ends and %d of %d dungeon ends"), Quests, S.SideQuestEnds, Dungeons, S.DungeonEnds);
	}
	// a planned world: each landmark is the end of exactly one trail, which ends at its Spot and passes its Approach; and
	// no other world has a Landmark end
	{
		const TArray<FNagaraPlannedLandmark>& Landmarks = T.Spec.Plan.Landmarks;
		TArray<int32> EndsAt;
		EndsAt.Init(0, Landmarks.Num());
		for (int32 i = 0; i < T.Trails.Num(); ++i)
		{
			const FNagaraTrail& Tr = T.Trails[i];
			if (Tr.End != ENagaraTrailEnd::Landmark)
			{
				continue;
			}
			if (!Landmarks.IsValidIndex(Tr.Landmark))
			{
				return FString::Printf(TEXT("trail %d ends at a landmark the plan does not have"), i);
			}
			++EndsAt[Tr.Landmark];
			const FNagaraPlannedLandmark& M = Landmarks[Tr.Landmark];
			if (FVector2D::Distance(Tr.Points.Last(), PlanToLocal(T, M.Spot)) > 100.f)
			{
				return FString::Printf(TEXT("trail %d does not end at landmark %d's spot"), i, Tr.Landmark);
			}
			const float Near = DistToLine(PlanToLocal(T, M.Approach), Tr.Points);
			if (Near > LandmarkApproachReach)
			{
				return FString::Printf(TEXT("trail %d passes %.0f m from landmark %d's approach (want within %.0f m)"), i, Near / 100.f, Tr.Landmark, LandmarkApproachReach / 100.f);
			}
		}
		for (int32 L = 0; L < Landmarks.Num(); ++L)
		{
			if (EndsAt[L] != 1)
			{
				return FString::Printf(TEXT("landmark %d is the end of %d trails (want 1)"), L, EndsAt[L]);
			}
		}
	}
	// every point on walkable ground (fords included) and every end reachable from the start
	int32 Steep = 0, Points = 0;
	FString FirstSteep;
	for (int32 t = 0; t < T.Trails.Num(); ++t)
	{
		const FNagaraTrail& Tr = T.Trails[t];
		for (int32 k = 0; k < Tr.Points.Num(); ++k)
		{
			const FVector2D& P = Tr.Points[k];
			++Points;
			const float Slope = SlopeDegAt(T, P), Depth = SampleWaterDepth(T, P);
			if (Slope >= T.Spec.MaxWalkSlopeDeg || Depth > T.Spec.WadeDepth)
			{
				float NearSite = BIG_NUMBER;
				for (const FNagaraSite& Site : T.Sites)
				{
					NearSite = FMath::Min(NearSite, FVector2D::Distance(Site.Local, P));
				}
				if (Steep == 0)
				{
					const int32 SX = FMath::Clamp(FMath::RoundToInt(P.X / T.Spec.CellSize), 0, T.NumX - 1);
					const int32 SY = FMath::Clamp(FMath::RoundToInt((P.Y + T.SizeY * 0.5f) / T.Spec.CellSize), 0, T.NumY - 1);
					const int32 SI = T.Index(SX, SY);
					const float C = T.Spec.CellSize;
					FirstSteep = FString::Printf(TEXT("first: trail %d (depth %d, end %d) point %d of %d at %.0f, %.0f: %.0f deg, water %.0f cm, %.0f m from a site; ")
						TEXT("map: centre %.0f half %.0f; height %.0f, +x %.0f -x %.0f +y %.0f -y %.0f; to end %.0f m"),
						t, Tr.Depth, int32(Tr.End), k, Tr.Points.Num(), P.X, P.Y, Slope, Depth, NearSite / 100.f,
						T.TrailCentreDistance.IsValidIndex(SI) ? T.TrailCentreDistance[SI] : -1.f, T.TrailHalfWidth.IsValidIndex(SI) ? T.TrailHalfWidth[SI] : -1.f,
						SampleHeight(T, P), SampleHeight(T, P + FVector2D(C, 0)), SampleHeight(T, P - FVector2D(C, 0)),
						SampleHeight(T, P + FVector2D(0, C)), SampleHeight(T, P - FVector2D(0, C)), FVector2D::Distance(P, Tr.Points.Last()) / 100.f);
				}
				++Steep;
			}
		}
	}
	if (Steep > 0)
	{
		return FString::Printf(TEXT("%d of %d trail points on ground too steep or deep to walk (%s)"), Steep, Points, *FirstSteep);
	}
	const FWalkGrid G = BuildWalkGrid(T);
	const TArray<int32> Steps = Flood(G, WalkableNear(G, T.Sites[T.StartSite].Local));
	for (int32 i = 0; i < T.Trails.Num(); ++i)
	{
		const FIntPoint C = WalkableNear(G, T.Trails[i].Points.Last());
		if (Steps[G.Index(C.X, C.Y)] < 0)
		{
			return FString::Printf(TEXT("the end of trail %d (end kind %d, landmark %d) at %.0f, %.0f cannot be walked to from the start"), i, int32(T.Trails[i].End), T.Trails[i].Landmark, T.Trails[i].Points.Last().X, T.Trails[i].Points.Last().Y);
		}
	}
	// every site on the network, unless there were more sites than ends wanted
	int32 OtherSites = 0;
	FString Stranded;
	for (int32 s = 0; s < T.Sites.Num(); ++s)
	{
		if (s == T.StartSite)
		{
			continue;
		}
		++OtherSites;
		float Best = BIG_NUMBER;
		for (const FNagaraTrail& Tr : T.Trails)
		{
			Best = FMath::Min(Best, DistToLine(T.Sites[s].Local, Tr.Points));
		}
		if (Best > T.Spec.PadRadius + 2.f * S.Cell && Stranded.IsEmpty())
		{
			Stranded = FString::Printf(TEXT("site %d is %.0f m from the nearest trail"), s, Best / 100.f);
		}
	}
	if (!Stranded.IsEmpty() && OtherSites - 1 + S.SideQuestEnds + S.DungeonEnds <= S.MaxEnds)
	{
		return Stranded;
	}
	return FString();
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
		// no drop-off beside a site: a wall within 15 m whose foot is lower than the pad
		for (int32 k = 0; k < 16; ++k)
		{
			const FVector2D Dir(FMath::Cos(2.f * PI * k / 16), FMath::Sin(2.f * PI * k / 16));
			for (float R = S.PadRadius; R <= S.PadRadius + 1500.f; R += 300.f)
			{
				const FVector2D Q = P + Dir * R;
				if (ClassifyGround(T, Q) == EGround::Wall && SampleHeight(T, Q + Dir * 400.f) < T.Sites[i].Height - 300.f)
				{
					return FString::Printf(TEXT("site %d by a wall"), i);
				}
			}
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
	if (const int32 Traps = FindTrapPockets(T))
	{
		return FString::Printf(TEXT("%d trap pocket%s"), Traps, Traps == 1 ? TEXT("") : TEXT("s"));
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

float NagaraTerrain::LongestOpenRay(const FNagaraTerrain& T, const FVector2D& From, const FVector2D& Dir, float MaxCm, float EyeCm)
{
	constexpr float Step = 200.f;
	const float EyeZ = SampleHeight(T, From) + EyeCm;
	for (float D = Step; D <= MaxCm; D += Step)
	{
		const FVector2D P = From + Dir * D;
		if (!OnMap(T, P) || SampleHeight(T, P) >= EyeZ)
		{
			return D - Step;
		}
	}
	return MaxCm;
}

NagaraTerrain::FNagaraSightlines NagaraTerrain::SurveySightlines(const FNagaraTerrain& T, int32 Points, int32 Directions, float VistaReach)
{
	FNagaraSightlines Out;
	if (T.Trails.Num() == 0 || T.Trails[0].Points.Num() < 2 || Points < 1 || Directions < 1)
	{
		return Out;
	}
	TArray<FVector2D> Vistas;
	if (T.Sites.IsValidIndex(T.StartSite))
	{
		Vistas.Add(T.Sites[T.StartSite].Local);
	}
	if (T.Spec.Plan.City.bSet)
	{
		Vistas.Add(PlanToLocal(T, T.Spec.Plan.City.Market));
		Vistas.Add(PlanToLocal(T, T.Spec.Plan.City.Summit));
	}
	for (const FNagaraPlannedLandmark& M : T.Spec.Plan.Landmarks)
	{
		if (M.Id == ENagaraLandmarkId::Waterfall)
		{
			Vistas.Add(PlanToLocal(T, M.Spot));
		}
	}
	const TArray<FVector2D>& Trunk = T.Trails[0].Points;
	TArray<float> Along;
	float Length = 0.f;
	Along.Add(0.f);
	for (int32 i = 1; i < Trunk.Num(); ++i)
	{
		Length += float(FVector2D::Distance(Trunk[i - 1], Trunk[i]));
		Along.Add(Length);
	}
	int32 Seg = 0;
	for (int32 n = 0; n < Points; ++n)
	{
		const float At = Length * (n + 0.5f) / Points;
		while (Seg + 2 < Trunk.Num() && Along[Seg + 1] < At)
		{
			++Seg;
		}
		const float Span = FMath::Max(Along[Seg + 1] - Along[Seg], 1.f);
		const FVector2D P = FMath::Lerp(Trunk[Seg], Trunk[Seg + 1], FMath::Clamp((At - Along[Seg]) / Span, 0.f, 1.f));
		bool bVista = false;
		for (const FVector2D& V : Vistas)
		{
			bVista = bVista || FVector2D::Distance(P, V) < VistaReach;
		}
		if (bVista)
		{
			++Out.PointsSkipped;
			continue;
		}
		for (int32 k = 0; k < Directions; ++k)
		{
			const float Angle = 360.f * k / Directions;
			const FVector2D Dir(FMath::Cos(FMath::DegreesToRadians(Angle)), FMath::Sin(FMath::DegreesToRadians(Angle)));
			FNagaraSightRay R;
			R.From = P;
			R.AngleDeg = Angle;
			R.LengthCm = LongestOpenRay(T, P, Dir, 60000.f);
			++Out.Rays;
			Out.Over100m += R.LengthCm > 10000.f ? 1 : 0;
			Out.LongestCm = FMath::Max(Out.LongestCm, R.LengthCm);
			Out.Worst.Add(R);
		}
	}
	Out.Worst.Sort([](const FNagaraSightRay& A, const FNagaraSightRay& B) { return A.LengthCm > B.LengthCm; });
	if (Out.Worst.Num() > 5)
	{
		Out.Worst.SetNum(5);
	}
	return Out;
}
