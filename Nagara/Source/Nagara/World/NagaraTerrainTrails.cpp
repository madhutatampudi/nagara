// NAGARA - the branching trail network of the open worlds: one trunk winding from the start to the goal, branches
// leaving it and smaller trails leaving those, each ending at a site or a PLACEHOLDER side-quest or dungeon clearing.
// Design: Docs/Design/2026-11-28-branching-trails-design.md (owner's sketch beside it).
// Pure rules: no actors. Generate calls PlanTrailNetwork once the sites and scenic landmarks are placed.

#include "NagaraTerrain.h"
#include "Algo/Reverse.h"

namespace
{
	/** Cells of reach (of the trail grid) for a landmark's fallback search for walkable ground beside its Approach */
	constexpr int32 LandmarkApproachReachCells = 8;
	/** Planned worlds: the steepest a graded bank may stand above the water beside it (degrees; the walk limit is 35) */
	constexpr float BankEaseDeg = 25.f;
	/** Most passes of the bank easing (each carries the easing one sample further from the water) */
	constexpr int32 BankEasePasses = 24;
}

namespace
{
	/** The planning grid: where a trail may run and what each cell costs to walk */
	struct FTrailGrid
	{
		int32 NX = 0, NY = 0;
		float Cell = 400.f;
		float SizeY = 0.f;
		TArray<uint8> Open;
		TArray<float> Cost;

		int32 Num() const { return NX * NY; }
		int32 Index(int32 X, int32 Y) const { return Y * NX + X; }
		bool Inside(int32 X, int32 Y) const { return X >= 0 && Y >= 0 && X < NX && Y < NY; }
		FVector2D Local(int32 I) const { return FVector2D((I % NX) * Cell, -SizeY * 0.5f + (I / NX) * Cell); }
		int32 CellOf(const FVector2D& P) const
		{
			return Index(FMath::Clamp(FMath::RoundToInt(P.X / Cell), 0, NX - 1), FMath::Clamp(FMath::RoundToInt((P.Y + SizeY * 0.5f) / Cell), 0, NY - 1));
		}
	};

	const FIntPoint GSteps[8] = { {1, 0}, {-1, 0}, {0, 1}, {0, -1}, {1, 1}, {1, -1}, {-1, 1}, {-1, -1} };

	float TrailSmooth01(float X)
	{
		X = FMath::Clamp(X, 0.f, 1.f);
		return X * X * (3.f - 2.f * X);
	}

	FTrailGrid BuildTrailGrid(const FNagaraTerrain& T, const FVector2D& NoiseOffset)
	{
		const FNagaraTrailSpec& S = T.Spec.Trails;
		const float Limit = T.Spec.MaxWalkSlopeDeg;
		const FVector2D StartP = T.Sites[T.StartSite].Local, GoalP = T.Sites[T.GoalSite].Local;
		const float EndPadSq = FMath::Square(T.Spec.PadRadius + S.Cell);
		FTrailGrid G;
		G.Cell = S.Cell;
		G.SizeY = T.SizeY;
		G.NX = FMath::FloorToInt(T.SizeX / G.Cell) + 1;
		G.NY = FMath::FloorToInt(T.SizeY / G.Cell) + 1;
		G.Open.SetNumZeroed(G.Num());
		G.Cost.Init(1.f, G.Num());
		for (int32 I = 0; I < G.Num(); ++I)
		{
			const FVector2D P = G.Local(I);
			const float Depth = NagaraTerrain::SampleWaterDepth(T, P);
			const float Slope = NagaraTerrain::SlopeDegAt(T, P);
			// the start and goal pads may sit nearer the outline than a trail is otherwise allowed
			const bool bAtEnds = FVector2D::DistSquared(P, StartP) < EndPadSq || FVector2D::DistSquared(P, GoalP) < EndPadSq;
			const bool bInside = bAtEnds ? T.IsPlayable(P) : NagaraTerrain::SampleEdgeDistance(T, P) >= S.EdgeClear;
			// inside the walking limits by a margin (the start and goal pads are flat and dry anyway)
			// and off the planned hill city: its terraces reshape that ground after the trails are graded
			G.Open[I] = Depth <= T.Spec.WadeDepth - S.WadeMargin && Slope < Limit - S.SlopeMarginDeg && bInside
				&& !NagaraTerrain::IsCityTrailKeepOut(T, P) ? 1 : 0;
			// smooth noise makes the cheapest way curve; slope and wading are avoided where there is another way
			const float Wander = 0.5f * (1.f + FMath::PerlinNoise2D(P / FMath::Max(S.WanderScale, 1.f) + NoiseOffset));
			G.Cost[I] = 1.f + S.WanderCost * Wander + S.SlopeCost * FMath::Square(Slope / Limit) + (Depth > 0.f ? S.WadeCost : 0.f);
		}
		return G;
	}

	/** Cells reachable from From over open cells (8 neighbours, no squeezing between two closed cells) */
	TArray<uint8> Reachable(const FTrailGrid& G, int32 From)
	{
		TArray<uint8> Seen;
		Seen.SetNumZeroed(G.Num());
		TArray<int32> Queue = { From };
		Seen[From] = 1;
		for (int32 q = 0; q < Queue.Num(); ++q)
		{
			const int32 X = Queue[q] % G.NX, Y = Queue[q] / G.NX;
			for (const FIntPoint& D : GSteps)
			{
				if (!G.Inside(X + D.X, Y + D.Y))
				{
					continue;
				}
				const int32 N = G.Index(X + D.X, Y + D.Y);
				if (Seen[N] || !G.Open[N] || (D.X && D.Y && (!G.Open[G.Index(X + D.X, Y)] || !G.Open[G.Index(X, Y + D.Y)])))
				{
					continue;
				}
				Seen[N] = 1;
				Queue.Add(N);
			}
		}
		return Seen;
	}

	/** Cheapest walk (Dijkstra, 8 neighbours) from From to a goal: GoalCost(C) is negative for a cell that is no goal, else
	 *  the extra cost of finishing there, so the cheapest walk plus finish wins. A goal cell is not walked through (a
	 *  branch never crosses the trail it joins). Returns the cells From..goal, empty when no goal is reached. Extra is
	 *  added on entering a cell (the cost of running beside an earlier trail). */
	template <typename FGoal>
	TArray<int32> CheapestPath(const FTrailGrid& G, int32 From, const TArray<float>& Extra, FGoal GoalCost)
	{
		struct FNode
		{
			float D;
			int32 I;
		};
		const auto Less = [](const FNode& A, const FNode& B) { return A.D < B.D; };
		TArray<float> Dist;
		Dist.Init(BIG_NUMBER, G.Num());
		TArray<int32> Prev;
		Prev.Init(INDEX_NONE, G.Num());
		TArray<FNode> Heap;
		Heap.Reserve(4096);
		Dist[From] = 0.f;
		Heap.HeapPush(FNode{ 0.f, From }, Less);
		int32 Found = INDEX_NONE;
		float BestTotal = BIG_NUMBER;
		while (Heap.Num() > 0)
		{
			FNode Cur;
			Heap.HeapPop(Cur, Less, EAllowShrinking::No);
			if (Cur.D > Dist[Cur.I])
			{
				continue;
			}
			if (Cur.D >= BestTotal)
			{
				break; // nothing still open can finish cheaper
			}
			const float Finish = GoalCost(Cur.I);
			if (Finish >= 0.f)
			{
				if (Cur.D + Finish < BestTotal)
				{
					BestTotal = Cur.D + Finish;
					Found = Cur.I;
				}
				continue;
			}
			const int32 X = Cur.I % G.NX, Y = Cur.I / G.NX;
			for (const FIntPoint& D : GSteps)
			{
				if (!G.Inside(X + D.X, Y + D.Y))
				{
					continue;
				}
				const int32 N = G.Index(X + D.X, Y + D.Y);
				const bool bDiagonal = D.X != 0 && D.Y != 0;
				if (!G.Open[N] || (bDiagonal && (!G.Open[G.Index(X + D.X, Y)] || !G.Open[G.Index(X, Y + D.Y)])))
				{
					continue;
				}
				const float Step = (bDiagonal ? UE_SQRT_2 : 1.f) * 0.5f * (G.Cost[Cur.I] + G.Cost[N]) + Extra[N];
				if (Cur.D + Step < Dist[N])
				{
					Dist[N] = Cur.D + Step;
					Prev[N] = Cur.I;
					Heap.HeapPush(FNode{ Dist[N], N }, Less);
				}
			}
		}
		TArray<int32> Path;
		for (int32 C = Found; C != INDEX_NONE; C = Prev[C])
		{
			Path.Add(C);
		}
		Algo::Reverse(Path);
		return Path;
	}

	/** Grid cells to a smooth line: every third cell (ends kept), then two rounds of corner cutting */
	TArray<FVector2D> SmoothCells(const FTrailGrid& G, const TArray<int32>& Cells)
	{
		TArray<FVector2D> P;
		for (int32 i = 0; i < Cells.Num(); i += 3)
		{
			P.Add(G.Local(Cells[i]));
		}
		if (Cells.Num() > 0 && (Cells.Num() - 1) % 3 != 0)
		{
			P.Add(G.Local(Cells.Last()));
		}
		for (int32 Round = 0; Round < 2 && P.Num() >= 3; ++Round)
		{
			TArray<FVector2D> Q;
			Q.Add(P[0]);
			for (int32 i = 0; i + 1 < P.Num(); ++i)
			{
				Q.Add(FMath::Lerp(P[i], P[i + 1], 0.25f));
				Q.Add(FMath::Lerp(P[i], P[i + 1], 0.75f));
			}
			Q.Add(P.Last());
			P = MoveTemp(Q);
		}
		return P;
	}

	/** Distance from P to the polyline, and (optionally) where along it: segment index and the share along that segment */
	float DistToLine(const FVector2D& P, const TArray<FVector2D>& Line, int32* OutSeg = nullptr, float* OutU = nullptr)
	{
		float Best = BIG_NUMBER;
		for (int32 i = 0; i + 1 < Line.Num(); ++i)
		{
			const FVector2D AB = Line[i + 1] - Line[i];
			const float Len2 = AB.SizeSquared();
			const float U = Len2 > KINDA_SMALL_NUMBER ? FMath::Clamp(FVector2D::DotProduct(P - Line[i], AB) / Len2, 0.f, 1.f) : 0.f;
			const float D = FVector2D::Distance(P, Line[i] + AB * U);
			if (D < Best)
			{
				Best = D;
				if (OutSeg) { *OutSeg = i; }
				if (OutU) { *OutU = U; }
			}
		}
		if (Line.Num() == 1)
		{
			Best = FVector2D::Distance(P, Line[0]);
			if (OutSeg) { *OutSeg = 0; }
			if (OutU) { *OutU = 0.f; }
		}
		return Best;
	}

	/** True when ground too steep to walk (a face a cave can be cut into later) lies within Reach of P */
	bool SteepFaceNear(const FNagaraTerrain& T, const FVector2D& P, float From, float Reach)
	{
		for (int32 k = 0; k < 16; ++k)
		{
			const FVector2D Dir(FMath::Cos(2.f * PI * k / 16), FMath::Sin(2.f * PI * k / 16));
			for (float R = From; R <= Reach; R += 400.f)
			{
				if (NagaraTerrain::SlopeDegAt(T, P + Dir * R) > T.Spec.MaxWalkSlopeDeg + 5.f)
				{
					return true;
				}
			}
		}
		return false;
	}

	/** A branch end being planned */
	struct FEnd
	{
		FVector2D P = FVector2D::ZeroVector;
		int32 Cell = INDEX_NONE;
		ENagaraTrailEnd Kind = ENagaraTrailEnd::None;
		int32 Site = INDEX_NONE;
		/** Index into Plan.Landmarks, for a Landmark end (P is its Spot; Cell is the Approach's) */
		int32 Landmark = INDEX_NONE;
		float FromTrunk = 0.f;
	};
}

bool NagaraTerrain::SteepFaceNearEnd(const FNagaraTerrain& T, const FVector2D& P)
{
	const FNagaraTrailSpec& S = T.Spec.Trails;
	return SteepFaceNear(T, P, S.EndClearingRadius + S.EndClearingBlend * 0.5f, S.DungeonFaceReach);
}

void NagaraTerrain::PlanTrailNetwork(FNagaraTerrain& T)
{
	T.Trails.Reset();
	T.TrailCentreDistance.Reset();
	T.TrailHalfWidth.Reset();
	const FNagaraTrailSpec& S = T.Spec.Trails;
	if (S.Seed == 0 || !T.Sites.IsValidIndex(T.StartSite) || !T.Sites.IsValidIndex(T.GoalSite) || T.NumX < 10 || T.NumY < 10)
	{
		return;
	}
	// its own stream: the land is drawn the same with or without trails, and each trail seed gives other trails
	FRandomStream Rng(int32(uint32(S.Seed) * 2246822519u + uint32(T.Level) * 13u + 7u));
	const FVector2D NoiseOffset(Rng.FRandRange(-500.f, 500.f), Rng.FRandRange(-500.f, 500.f));
	const FTrailGrid G = BuildTrailGrid(T, NoiseOffset);
	const FVector2D StartP = T.Sites[T.StartSite].Local, GoalP = T.Sites[T.GoalSite].Local;
	const int32 StartCell = G.CellOf(StartP), GoalCell = G.CellOf(GoalP);
	const TArray<uint8> Reach = Reachable(G, StartCell);
	if (!Reach[GoalCell])
	{
		return;
	}

	// the network so far: which trail owns each cell, and the cost of running beside it
	TArray<int32> Owner;
	Owner.Init(INDEX_NONE, G.Num());
	TArray<float> Extra;
	Extra.Init(0.f, G.Num());
	const int32 Beside = 3;
	auto Stamp = [&](const TArray<int32>& Cells, int32 TrailIdx)
	{
		for (const int32 C : Cells)
		{
			if (Owner[C] == INDEX_NONE)
			{
				Owner[C] = TrailIdx;
			}
			Extra[C] = 0.f;
		}
		for (const int32 C : Cells)
		{
			const int32 X = C % G.NX, Y = C / G.NX;
			for (int32 DY = -Beside; DY <= Beside; ++DY)
			{
				for (int32 DX = -Beside; DX <= Beside; ++DX)
				{
					if (G.Inside(X + DX, Y + DY) && DX * DX + DY * DY <= Beside * Beside && Owner[G.Index(X + DX, Y + DY)] == INDEX_NONE)
					{
						Extra[G.Index(X + DX, Y + DY)] = S.ParallelCost;
					}
				}
			}
		}
	};
	// nearest reachable open cell to P within a few cells
	auto ReachableNear = [&](const FVector2D& P, int32 Radius) -> int32
	{
		const int32 C = G.CellOf(P);
		const int32 CX = C % G.NX, CY = C / G.NX;
		for (int32 R = 0; R <= Radius; ++R)
		{
			for (int32 DY = -R; DY <= R; ++DY)
			{
				for (int32 DX = -R; DX <= R; ++DX)
				{
					if ((FMath::Abs(DX) == R || FMath::Abs(DY) == R) && G.Inside(CX + DX, CY + DY) && Reach[G.Index(CX + DX, CY + DY)])
					{
						return G.Index(CX + DX, CY + DY);
					}
				}
			}
		}
		return INDEX_NONE;
	};

	// 1. the trunk: start to goal through waypoints that swing from side to side
	TArray<int32> Stops = { StartCell };
	const float HalfY = T.SizeY * 0.5f - S.EdgeClear;
	const float Span = (GoalP.X - StartP.X) / float(S.TrunkWaypoints + 1);
	float Side = Rng.FRand() < 0.5f ? -1.f : 1.f;
	for (int32 i = 1; i <= S.TrunkWaypoints; ++i)
	{
		const float A = float(i) / float(S.TrunkWaypoints + 1);
		const float X = FMath::Lerp(StartP.X, GoalP.X, A) + Rng.FRandRange(-0.25f, 0.25f) * Span;
		const float Y = FMath::Clamp(FMath::Lerp(StartP.Y, GoalP.Y, A) + Side * Rng.FRandRange(0.35f, 1.f) * S.TrunkWander * T.SizeY * 0.5f, -HalfY, HalfY);
		const int32 C = ReachableNear(FVector2D(X, Y), 12);
		if (C != INDEX_NONE)
		{
			Stops.Add(C);
		}
		// mostly alternating, sometimes two bends the same way
		Side = Rng.FRand() < 0.8f ? -Side : Side;
	}
	Stops.Add(GoalCell);
	TArray<int32> TrunkCells = { StartCell };
	int32 From = StartCell;
	for (int32 i = 1; i < Stops.Num(); ++i)
	{
		const int32 To = Stops[i];
		TArray<int32> Leg = CheapestPath(G, From, Extra, [To](int32 C) { return C == To ? 0.f : -1.f; });
		if (Leg.Num() < 2)
		{
			continue; // a waypoint the search could not reach is left out
		}
		TrunkCells.Append(&Leg[1], Leg.Num() - 1);
		// only the cost of running beside it for now: which cells the trunk owns is settled once its spikes are cut
		for (const int32 C : Leg)
		{
			const int32 X = C % G.NX, Y = C / G.NX;
			for (int32 DY = -Beside; DY <= Beside; ++DY)
			{
				for (int32 DX = -Beside; DX <= Beside; ++DX)
				{
					if (G.Inside(X + DX, Y + DY) && DX * DX + DY * DY <= Beside * Beside)
					{
						Extra[G.Index(X + DX, Y + DY)] = S.ParallelCost;
					}
				}
			}
		}
		From = To;
	}
	if (TrunkCells.Last() != GoalCell)
	{
		return;
	}
	// a waypoint in a dead-end pocket makes the trunk run in and straight back out: where it returns within a few cells
	// of where it was after a long detour, and the ground between is open, the detour is cut
	auto LineOpen = [&](int32 A, int32 B)
	{
		const FVector2D PA = G.Local(A), PB = G.Local(B);
		const int32 Steps = FMath::Max(1, FMath::CeilToInt(FVector2D::Distance(PA, PB) / (G.Cell * 0.5f)));
		for (int32 k = 0; k <= Steps; ++k)
		{
			if (!G.Open[G.CellOf(FMath::Lerp(PA, PB, float(k) / Steps))])
			{
				return false;
			}
		}
		return true;
	};
	const int32 SpikeGap = 5;
	for (int32 i = 0; i < TrunkCells.Num(); ++i)
	{
		const int32 XI = TrunkCells[i] % G.NX, YI = TrunkCells[i] / G.NX;
		for (int32 j = TrunkCells.Num() - 1; j > i + 4 * SpikeGap; --j)
		{
			const int32 XJ = TrunkCells[j] % G.NX, YJ = TrunkCells[j] / G.NX;
			if (FMath::Max(FMath::Abs(XI - XJ), FMath::Abs(YI - YJ)) <= SpikeGap && LineOpen(TrunkCells[i], TrunkCells[j]))
			{
				TrunkCells.RemoveAt(i + 1, j - i - 1);
				break;
			}
		}
	}
	for (int32& O : Owner)
	{
		O = INDEX_NONE;
	}
	Stamp(TrunkCells, 0);
	FNagaraTrail& Trunk = T.Trails.AddDefaulted_GetRef();
	Trunk.Points = SmoothCells(G, TrunkCells);
	Trunk.Points[0] = StartP;
	Trunk.Points.Last() = GoalP;
	Trunk.Depth = 0;
	Trunk.HalfWidth = S.TrunkHalfWidth;
	Trunk.End = ENagaraTrailEnd::Goal;
	Trunk.EndSite = T.GoalSite;

	// 2. the ends: PLACEHOLDER clearings first (dungeons, which need a steep face, before side quests), then the sites
	TArray<FEnd> Ends;
	const float SizeX = T.SizeX;
	auto FarEnough = [&](const FVector2D& P)
	{
		for (const FEnd& E : Ends)
		{
			if (FVector2D::Distance(E.P, P) < S.MinEndSpacing)
			{
				return false;
			}
		}
		for (const FNagaraSite& Site : T.Sites)
		{
			if (FVector2D::Distance(Site.Local, P) < S.MinEndSpacing)
			{
				return false;
			}
		}
		// a planned landmark keeps the other ends as far off as it keeps the sites
		for (const FNagaraPlannedLandmark& M : T.Spec.Plan.Landmarks)
		{
			if (FVector2D::Distance(NagaraTerrain::PlanToLocal(T, M.Spot), P) < M.FootprintRadius + LandmarkKeepClearExtra)
			{
				return false;
			}
		}
		for (const FNagaraScenicLandmark& Lm : T.ScenicLandmarks)
		{
			if (FVector2D::Distance(Lm.Point, P) < S.MinEndSpacing * 0.5f)
			{
				return false;
			}
		}
		return true;
	};
	auto ClearingFits = [&](const FVector2D& P)
	{
		for (int32 k = 0; k < 12; ++k)
		{
			const FVector2D Dir(FMath::Cos(2.f * PI * k / 12), FMath::Sin(2.f * PI * k / 12));
			for (const float R : { 0.f, S.EndClearingRadius * 0.5f, S.EndClearingRadius })
			{
				const FVector2D Q = P + Dir * R;
				if (!G.Open[G.CellOf(Q)] || NagaraTerrain::SampleWaterDepth(T, Q) > 0.f || !T.IsPlayable(Q))
				{
					return false;
				}
			}
		}
		return true;
	};
	// a planned world's landmarks come first: each is a forced end, its path planned to the Approach and then straight on
	// to the Spot. They are not tried and dropped: if the Approach cannot be reached the validator says so.
	for (int32 L = 0; L < T.Spec.Plan.Landmarks.Num(); ++L)
	{
		const FNagaraPlannedLandmark& M = T.Spec.Plan.Landmarks[L];
		// the cell nearest the Approach; failing that, the nearest reachable one within a wider reach, so a landmark is never
		// left without its trail while any ground near it can be walked to
		int32 C = ReachableNear(NagaraTerrain::PlanToLocal(T, M.Approach), 1);
		if (C == INDEX_NONE)
		{
			C = ReachableNear(NagaraTerrain::PlanToLocal(T, M.Approach), LandmarkApproachReachCells);
			UE_LOG(LogTemp, Warning, TEXT("NAGARA_TRAILS seed %d: landmark %d has no reachable ground beside its Approach; %s"), S.Seed, L, C == INDEX_NONE ? TEXT("it gets no trail") : TEXT("its trail goes to the nearest reachable cell"));
		}
		if (C == INDEX_NONE)
		{
			continue;
		}
		FEnd& E = Ends.AddDefaulted_GetRef();
		E.P = NagaraTerrain::PlanToLocal(T, M.Spot);
		E.Cell = C;
		E.Kind = ENagaraTrailEnd::Landmark;
		E.Landmark = L;
	}
	for (const ENagaraTrailEnd Kind : { ENagaraTrailEnd::Dungeon, ENagaraTrailEnd::SideQuest })
	{
		const int32 Want = Kind == ENagaraTrailEnd::Dungeon ? S.DungeonEnds : S.SideQuestEnds;
		int32 Placed = 0;
		// a dungeon needs a steep face beside it, which flat worlds (the Wetlands) have few of: more tries
		const int32 Tries = Kind == ENagaraTrailEnd::Dungeon ? 4000 : 900;
		for (int32 Try = 0; Try < Tries && Placed < Want; ++Try)
		{
			const FVector2D P(Rng.FRandRange(S.EdgeClear, SizeX - S.EdgeClear), Rng.FRandRange(-HalfY, HalfY));
			const int32 C = G.CellOf(P);
			if (!Reach[C] || !FarEnough(P) || DistToLine(P, Trunk.Points) < S.MinBranchLength || !ClearingFits(P))
			{
				continue;
			}
			// the same test the validator makes, at the same distances
			if (Kind == ENagaraTrailEnd::Dungeon && !NagaraTerrain::SteepFaceNearEnd(T, P))
			{
				continue;
			}
			FEnd& E = Ends.AddDefaulted_GetRef();
			E.P = P;
			E.Cell = C;
			E.Kind = Kind;
			++Placed;
		}
	}
	// every other site joins the network, the farthest from the trunk first, up to the number of ends wanted
	TArray<FEnd> SiteEnds;
	for (int32 i = 0; i < T.Sites.Num(); ++i)
	{
		if (i == T.StartSite || i == T.GoalSite)
		{
			continue;
		}
		const float FromTrunk = DistToLine(T.Sites[i].Local, Trunk.Points);
		const int32 C = ReachableNear(T.Sites[i].Local, 4);
		if (FromTrunk < T.Spec.PadRadius + S.Cell || C == INDEX_NONE)
		{
			continue; // already on the trunk, or not reachable at all
		}
		FEnd& E = SiteEnds.AddDefaulted_GetRef();
		E.P = T.Sites[i].Local;
		E.Cell = C;
		E.Kind = ENagaraTrailEnd::Site;
		E.Site = i;
		E.FromTrunk = FromTrunk;
	}
	SiteEnds.Sort([](const FEnd& A, const FEnd& B) { return A.FromTrunk > B.FromTrunk; });
	for (const FEnd& E : SiteEnds)
	{
		if (Ends.Num() >= S.MaxEnds)
		{
			break;
		}
		Ends.Add(E);
	}
	for (FEnd& E : Ends)
	{
		E.FromTrunk = DistToLine(E.P, Trunk.Points);
	}
	// far ends first: their long branches are there for nearer ends to leave from, which makes the sub-branches
	Ends.Sort([](const FEnd& A, const FEnd& B) { return A.FromTrunk > B.FromTrunk; });

	// 3. each end walks to the cheapest point of the network that may still grow a branch; joining a branch rather than
	//    the trunk costs SubBranchCost per level, so a sub-branch is taken only where it saves a real walk
	for (const FEnd& E : Ends)
	{
		TArray<int32> Path = CheapestPath(G, E.Cell, Extra, [&](int32 C)
		{
			if (Owner[C] == INDEX_NONE || T.Trails[Owner[C]].Depth >= S.MaxDepth)
			{
				return -1.f;
			}
			return S.SubBranchCost * T.Trails[Owner[C]].Depth;
		});
		// A planned world's placeholder or landmark end can lie on a branch already planned (one cell, no walk): it still gets
		// its own short trail from that branch, so the end is never lost. Other worlds drop such an end, as they always did.
		bool bOnNetwork = false;
		if (Path.Num() == 1 && T.Spec.Plan.IsSet() && E.Kind != ENagaraTrailEnd::Site && Owner[E.Cell] != INDEX_NONE && T.Trails[Owner[E.Cell]].Depth < S.MaxDepth)
		{
			bOnNetwork = true;
		}
		if (Path.Num() < 2 && !bOnNetwork)
		{
			if (E.Kind == ENagaraTrailEnd::Landmark)
			{
				UE_LOG(LogTemp, Warning, TEXT("NAGARA_TRAILS seed %d: landmark %d could not be joined to the network; it gets no trail"), S.Seed, E.Landmark);
			}
			continue; // unreachable, or the end already lies on the network
		}
		Algo::Reverse(Path); // from the junction to the end
		const int32 Parent = Owner[Path[0]];
		const int32 Idx = T.Trails.Num();
		FNagaraTrail& Tr = T.Trails.AddDefaulted_GetRef();
		Tr.Parent = Parent;
		Tr.Depth = T.Trails[Parent].Depth + 1;
		Tr.HalfWidth = Tr.Depth == 1 ? S.BranchHalfWidth : S.TwigHalfWidth;
		Tr.End = E.Kind;
		Tr.EndSite = E.Site;
		Tr.Landmark = E.Landmark;
		if (bOnNetwork)
		{
			Tr.Points = { G.Local(Path[0]), G.Local(Path[0]) };
		}
		else
		{
			Tr.Points = SmoothCells(G, Path);
		}
		// the junction sits on the parent's own smoothed line; a placeholder end is exactly where it was picked
		int32 Seg = 0;
		float U = 0.f;
		DistToLine(Tr.Points[0], T.Trails[Parent].Points, &Seg, &U);
		const TArray<FVector2D>& PP = T.Trails[Parent].Points;
		Tr.Points[0] = PP.Num() >= 2 ? FMath::Lerp(PP[Seg], PP[Seg + 1], U) : PP[0];
		if (E.Kind == ENagaraTrailEnd::Landmark)
		{
			// to the Approach, then straight on to the Spot
			Tr.Points.Last() = NagaraTerrain::PlanToLocal(T, T.Spec.Plan.Landmarks[E.Landmark].Approach);
			Tr.Points.Add(E.P);
		}
		else if (E.Kind != ENagaraTrailEnd::Site)
		{
			Tr.Points.Last() = E.P;
		}
		Stamp(Path, Idx);
	}

	// 4. heights along every trail (parents first, so a branch starts level with its parent) and the clearings'
	struct FClearing
	{
		FVector2D P;
		float H;
	};
	TArray<FClearing> Clearings;
	TArray<TArray<float>> RouteH;
	RouteH.SetNum(T.Trails.Num());
	for (int32 t = 0; t < T.Trails.Num(); ++t)
	{
		const FNagaraTrail& Tr = T.Trails[t];
		TArray<float>& H = RouteH[t];
		H.SetNum(Tr.Points.Num());
		for (int32 i = 0; i < Tr.Points.Num(); ++i)
		{
			H[i] = SampleHeight(T, Tr.Points[i]);
		}
		if (Tr.Parent != INDEX_NONE)
		{
			int32 Seg = 0;
			float U = 0.f;
			DistToLine(Tr.Points[0], T.Trails[Tr.Parent].Points, &Seg, &U);
			const TArray<float>& PH = RouteH[Tr.Parent];
			H[0] = PH.Num() >= 2 ? FMath::Lerp(PH[Seg], PH[FMath::Min(Seg + 1, PH.Num() - 1)], U) : PH[0];
		}
		if (Tr.End == ENagaraTrailEnd::SideQuest || Tr.End == ENagaraTrailEnd::Dungeon)
		{
			// the clearing is levelled at the mean of its ground, so it cuts and fills about evenly
			float Sum = 0.f;
			int32 N = 0;
			for (int32 k = 0; k < 12; ++k)
			{
				const FVector2D Dir(FMath::Cos(2.f * PI * k / 12), FMath::Sin(2.f * PI * k / 12));
				for (const float R : { 0.f, S.EndClearingRadius * 0.5f, S.EndClearingRadius })
				{
					Sum += SampleHeight(T, Tr.Points.Last() + Dir * R);
					++N;
				}
			}
			H.Last() = Sum / N;
			Clearings.Add({ Tr.Points.Last(), H.Last() });
		}
		// points held where they are: the two ends, and the stretch inside a clearing (level with it, so the trail climbs
		// to the clearing before its edge rather than on it)
		TArray<uint8> Fixed;
		Fixed.SetNumZeroed(H.Num());
		Fixed[0] = Fixed.Last() = 1;
		if (Tr.End == ENagaraTrailEnd::SideQuest || Tr.End == ENagaraTrailEnd::Dungeon)
		{
			for (int32 i = 1; i + 1 < H.Num(); ++i)
			{
				if (FVector2D::Distance(Tr.Points[i], Tr.Points.Last()) <= S.EndClearingRadius + 100.f)
				{
					H[i] = H.Last();
					Fixed[i] = 1;
				}
			}
		}
		// an even grade
		for (int32 Pass = 0; Pass < 8; ++Pass)
		{
			for (int32 i = 1; i + 1 < H.Num(); ++i)
			{
				if (!Fixed[i])
				{
					H[i] = 0.25f * H[i - 1] + 0.5f * H[i] + 0.25f * H[i + 1];
				}
			}
		}
		// then no stretch steeper than MaxGradeDeg, forward and back, so a trail meeting a levelled clearing or its
		// parent climbs to it gradually instead of in one ramp (only where the fixed points' heights allow it)
		const float Rise = FMath::Tan(FMath::DegreesToRadians(S.MaxGradeDeg));
		for (int32 i = 1; i + 1 < H.Num(); ++i)
		{
			if (!Fixed[i])
			{
				const float Step = Rise * FVector2D::Distance(Tr.Points[i - 1], Tr.Points[i]);
				H[i] = FMath::Clamp(H[i], H[i - 1] - Step, H[i - 1] + Step);
			}
		}
		for (int32 i = H.Num() - 2; i >= 1; --i)
		{
			if (!Fixed[i])
			{
				const float Step = Rise * FVector2D::Distance(Tr.Points[i + 1], Tr.Points[i]);
				H[i] = FMath::Clamp(H[i], H[i + 1] - Step, H[i + 1] + Step);
			}
		}
	}
	// the steep faces beside dungeon ends are kept as they are (a cave will be cut into them): only the tread is graded
	// there, never the shoulders
	TArray<uint8> KeepFace;
	KeepFace.SetNumZeroed(T.NumX * T.NumY);
	for (const FNagaraTrail& Tr : T.Trails)
	{
		if (Tr.End != ENagaraTrailEnd::Dungeon)
		{
			continue;
		}
		const FVector2D C = Tr.Points.Last();
		const float R = S.DungeonFaceReach + 400.f;
		const int32 X0 = FMath::Clamp(FMath::FloorToInt((C.X - R) / T.Spec.CellSize), 0, T.NumX - 1);
		const int32 X1 = FMath::Clamp(FMath::CeilToInt((C.X + R) / T.Spec.CellSize), 0, T.NumX - 1);
		const int32 Y0 = FMath::Clamp(FMath::FloorToInt((C.Y - R + T.SizeY * 0.5f) / T.Spec.CellSize), 0, T.NumY - 1);
		const int32 Y1 = FMath::Clamp(FMath::CeilToInt((C.Y + R + T.SizeY * 0.5f) / T.Spec.CellSize), 0, T.NumY - 1);
		for (int32 Y = Y0; Y <= Y1; ++Y)
		{
			for (int32 X = X0; X <= X1; ++X)
			{
				const FVector2D P = T.SampleLocal(X, Y);
				if (FVector2D::DistSquared(P, C) <= R * R && SlopeDegAt(T, P) > T.Spec.MaxWalkSlopeDeg)
				{
					// the face and two samples round it: a slope is read from its neighbours, so grading the foot or
					// the top of a cliff would soften the cliff itself
					for (int32 DY = -2; DY <= 2; ++DY)
					{
						for (int32 DX = -2; DX <= 2; ++DX)
						{
							if (X + DX >= 0 && Y + DY >= 0 && X + DX < T.NumX && Y + DY < T.NumY)
							{
								KeepFace[T.Index(X + DX, Y + DY)] = 1;
							}
						}
					}
				}
			}
		}
	}

	// 5. one map of the nearest trail per height sample (edge distance decides at junctions), then one grading sweep
	const int32 Num = T.NumX * T.NumY;
	const float Cap = S.DistanceCap;
	TArray<float> EdgeBest, Target, Blend;
	EdgeBest.Init(Cap, Num);
	Target.SetNumZeroed(Num);
	Blend.SetNumZeroed(Num);
	T.TrailCentreDistance.Init(Cap, Num);
	T.TrailHalfWidth.SetNumZeroed(Num);
	auto Box = [&](const FVector2D& Lo, const FVector2D& Hi, int32& X0, int32& X1, int32& Y0, int32& Y1)
	{
		const float C = T.Spec.CellSize;
		X0 = FMath::Clamp(FMath::FloorToInt((Lo.X - Cap) / C), 0, T.NumX - 1);
		X1 = FMath::Clamp(FMath::CeilToInt((Hi.X + Cap) / C), 0, T.NumX - 1);
		Y0 = FMath::Clamp(FMath::FloorToInt((Lo.Y - Cap + T.SizeY * 0.5f) / C), 0, T.NumY - 1);
		Y1 = FMath::Clamp(FMath::CeilToInt((Hi.Y + Cap + T.SizeY * 0.5f) / C), 0, T.NumY - 1);
	};
	for (int32 t = 0; t < T.Trails.Num(); ++t)
	{
		const FNagaraTrail& Tr = T.Trails[t];
		for (int32 i = 0; i + 1 < Tr.Points.Num(); ++i)
		{
			const FVector2D A = Tr.Points[i], B = Tr.Points[i + 1];
			const FVector2D AB = B - A;
			const float Len2 = AB.SizeSquared();
			int32 X0, X1, Y0, Y1;
			Box(FVector2D(FMath::Min(A.X, B.X), FMath::Min(A.Y, B.Y)), FVector2D(FMath::Max(A.X, B.X), FMath::Max(A.Y, B.Y)), X0, X1, Y0, Y1);
			for (int32 Y = Y0; Y <= Y1; ++Y)
			{
				for (int32 X = X0; X <= X1; ++X)
				{
					const FVector2D P = T.SampleLocal(X, Y);
					const float U = Len2 > KINDA_SMALL_NUMBER ? FMath::Clamp(FVector2D::DotProduct(P - A, AB) / Len2, 0.f, 1.f) : 0.f;
					const float D = FVector2D::Distance(P, A + AB * U);
					const int32 I = T.Index(X, Y);
					if (D - Tr.HalfWidth < EdgeBest[I])
					{
						EdgeBest[I] = D - Tr.HalfWidth;
						T.TrailCentreDistance[I] = FMath::Min(D, Cap);
						T.TrailHalfWidth[I] = Tr.HalfWidth;
						Target[I] = FMath::Lerp(RouteH[t][i], RouteH[t][i + 1], U);
						Blend[I] = S.CarveBlend;
					}
				}
			}
		}
	}
	for (const FClearing& Cl : Clearings)
	{
		int32 X0, X1, Y0, Y1;
		Box(Cl.P, Cl.P, X0, X1, Y0, Y1);
		for (int32 Y = Y0; Y <= Y1; ++Y)
		{
			for (int32 X = X0; X <= X1; ++X)
			{
				const float D = FVector2D::Distance(T.SampleLocal(X, Y), Cl.P);
				const int32 I = T.Index(X, Y);
				if (D - S.EndClearingRadius < EdgeBest[I])
				{
					EdgeBest[I] = D - S.EndClearingRadius;
					T.TrailCentreDistance[I] = FMath::Min(D, Cap);
					T.TrailHalfWidth[I] = S.EndClearingRadius;
					Target[I] = Cl.H;
					Blend[I] = S.EndClearingBlend;
				}
			}
		}
	}
	const float PadKeepSq = FMath::Square(T.Spec.PadRadius + 250.f);
	// planned worlds: which dry cells the grading changed, so a bank it left standing above the water can be eased down
	TArray<uint8> Graded;
	if (T.Spec.Plan.IsSet())
	{
		Graded.SetNumZeroed(Num);
	}
	for (int32 I = 0; I < Num; ++I)
	{
		const float Surface = T.WaterSurface[I];
		const bool bHasWater = Surface > -BIG_NUMBER * 0.5f;
		if (EdgeBest[I] >= Blend[I] || (bHasWater && T.Height[I] < Surface) || (KeepFace[I] && EdgeBest[I] > 0.f))
		{
			continue; // beyond the shoulder, under water (fords stay as they are), or a dungeon's face
		}
		const FVector2D P = T.SampleLocal(I % T.NumX, I / T.NumX);
		bool bOnPad = false;
		for (const FNagaraSite& Site : T.Sites)
		{
			if (FVector2D::DistSquared(P, Site.Local) < PadKeepSq)
			{
				bOnPad = true; // site pads stay flat at their own height
				break;
			}
		}
		if (bOnPad)
		{
			continue;
		}
		const float W = EdgeBest[I] <= 0.f ? 1.f : 1.f - TrailSmooth01(EdgeBest[I] / FMath::Max(Blend[I], 1.f));
		T.Height[I] = FMath::Lerp(T.Height[I], Target[I], W);
		if (bHasWater)
		{
			T.Height[I] = FMath::Max(T.Height[I], Surface + 5.f); // a dry bank is graded but stays dry
		}
		if (Graded.Num() > 0)
		{
			Graded[I] = 1;
		}
	}
	// Planned worlds: a tread graded beside the planned river stands above the water cells the grading leaves alone (fords
	// stay as they are), a step over 35 degrees at the water's edge. Each graded dry cell is eased down to no more than
	// BankEaseDeg above any neighbour, like a ford's ramp; only lowered, and only cells the grading changed. A cell that
	// carries a WaterSurface is never eased below it (the Floor clamp). A dry cell beside deeper water is limited only by
	// that neighbour's bed plus Ease, so it can end below the neighbour's surface where the water is deeper than Ease. The unplanned worlds never reach this.
	if (Graded.Num() > 0 && S.bBankEase)
	{
		const float Ease = FMath::Tan(FMath::DegreesToRadians(BankEaseDeg)) * T.Spec.CellSize;
		const float EaseDiag = Ease * 1.4142f;
		for (int32 Pass = 0; Pass < BankEasePasses; ++Pass)
		{
			bool bChanged = false;
			for (int32 Y = 0; Y < T.NumY; ++Y)
			{
				for (int32 X = 0; X < T.NumX; ++X)
				{
					const int32 I = T.Index(X, Y);
					if (!Graded[I] || KeepFace[I])
					{
						continue;
					}
					const float Surface = T.WaterSurface[I];
					const float Floor = Surface > -BIG_NUMBER * 0.5f ? Surface + 5.f : -BIG_NUMBER;
					float Limit = T.Height[I];
					for (int32 DY = -1; DY <= 1; ++DY)
					{
						for (int32 DX = -1; DX <= 1; ++DX)
						{
							if ((DX || DY) && X + DX >= 0 && Y + DY >= 0 && X + DX < T.NumX && Y + DY < T.NumY)
							{
								const int32 N = T.Index(X + DX, Y + DY);
								// only toward water: a wet neighbour, or a dry one this pass already eased
								if ((T.WaterSurface[N] > -BIG_NUMBER * 0.5f && T.Height[N] < T.WaterSurface[N]) || Graded[N] == 2)
								{
									Limit = FMath::Min(Limit, T.Height[N] + (DX && DY ? EaseDiag : Ease));
								}
							}
						}
					}
					Limit = FMath::Max(Limit, Floor);
					if (Limit < T.Height[I] - 0.5f)
					{
						T.Height[I] = Limit;
						Graded[I] = 2;
						bChanged = true;
					}
				}
			}
			if (!bChanged)
			{
				break;
			}
		}
	}
}

float NagaraTerrain::SampleTrailEdgeDistance(const FNagaraTerrain& T, const FVector2D& Local)
{
	if (T.TrailCentreDistance.Num() != T.NumX * T.NumY || T.NumX < 2 || T.NumY < 2)
	{
		return BIG_NUMBER;
	}
	const float FX = FMath::Clamp(Local.X / T.Spec.CellSize, 0.f, float(T.NumX - 1));
	const float FY = FMath::Clamp((Local.Y + T.SizeY * 0.5f) / T.Spec.CellSize, 0.f, float(T.NumY - 1));
	const int32 X0 = FMath::Min(FMath::FloorToInt(FX), T.NumX - 2), Y0 = FMath::Min(FMath::FloorToInt(FY), T.NumY - 2);
	const float AX = FX - X0, AY = FY - Y0;
	auto Edge = [&](int32 X, int32 Y) { const int32 I = T.Index(X, Y); return T.TrailCentreDistance[I] - T.TrailHalfWidth[I]; };
	return FMath::Lerp(FMath::Lerp(Edge(X0, Y0), Edge(X0 + 1, Y0), AX), FMath::Lerp(Edge(X0, Y0 + 1), Edge(X0 + 1, Y0 + 1), AX), AY);
}

FString NagaraTerrain::DescribeTrails(const FNagaraTerrain& T)
{
	if (T.Trails.Num() == 0)
	{
		return TEXT("no trails");
	}
	int32 ByDepth[4] = { 0, 0, 0, 0 };
	int32 Sites = 0, Quests = 0, Dungeons = 0, Landmarks = 0;
	float Length = 0.f;
	for (const FNagaraTrail& Tr : T.Trails)
	{
		++ByDepth[FMath::Clamp(Tr.Depth, 0, 3)];
		Sites += Tr.End == ENagaraTrailEnd::Site ? 1 : 0;
		Quests += Tr.End == ENagaraTrailEnd::SideQuest ? 1 : 0;
		Dungeons += Tr.End == ENagaraTrailEnd::Dungeon ? 1 : 0;
		Landmarks += Tr.End == ENagaraTrailEnd::Landmark ? 1 : 0;
		for (int32 i = 0; i + 1 < Tr.Points.Num(); ++i)
		{
			Length += FVector2D::Distance(Tr.Points[i], Tr.Points[i + 1]);
		}
	}
	return FString::Printf(TEXT("trails seed %d: trunk %d, branches %d, sub-branches %d, deeper %d; ends: %d sites, %d side-quest and %d dungeon PLACEHOLDERS, %d landmarks; %.0f m"),
		T.Spec.Trails.Seed, ByDepth[0], ByDepth[1], ByDepth[2], ByDepth[3], Sites, Quests, Dungeons, Landmarks, Length / 100.f);
}

// ------------------------------------------------------------------ rock clusters at bends and forks (trails step 2)

namespace
{
	/** Running length along Line at each point */
	TArray<float> TrailRockLengths(const TArray<FVector2D>& Line)
	{
		TArray<float> Cum;
		Cum.SetNumUninitialized(Line.Num());
		float Sum = 0.f;
		for (int32 i = 0; i < Line.Num(); ++i)
		{
			Sum += i > 0 ? FVector2D::Distance(Line[i - 1], Line[i]) : 0.f;
			Cum[i] = Sum;
		}
		return Cum;
	}

	/** The point at length S along Line (Cum from TrailRockLengths), clamped to its ends */
	FVector2D TrailRockPointAt(const TArray<FVector2D>& Line, const TArray<float>& Cum, float S)
	{
		if (Line.Num() < 2)
		{
			return Line.Num() == 1 ? Line[0] : FVector2D::ZeroVector;
		}
		S = FMath::Clamp(S, 0.f, Cum.Last());
		int32 Lo = 0, Hi = Line.Num() - 1;
		while (Hi - Lo > 1)
		{
			const int32 Mid = (Lo + Hi) / 2;
			(Cum[Mid] <= S ? Lo : Hi) = Mid;
		}
		const float Seg = Cum[Hi] - Cum[Lo];
		return Seg > KINDA_SMALL_NUMBER ? FMath::Lerp(Line[Lo], Line[Hi], (S - Cum[Lo]) / Seg) : Line[Lo];
	}

	struct FTrailRockCandidate
	{
		FNagaraRockClusterSpot Spot;
		/** Bends: heading change in degrees, sharpest kept first */
		float Sharpness = 0.f;
		/** Forks: the branch it marks (one cluster per branch) */
		int32 Branch = INDEX_NONE;
	};
}

TArray<FNagaraRockClusterSpot> NagaraTerrain::TrailRockClusterSpots(const FNagaraTerrain& T, int32 MaxSpots)
{
	TArray<FNagaraRockClusterSpot> Out;
	if (T.Trails.Num() == 0 || MaxSpots <= 0)
	{
		return Out;
	}
	const FNagaraTrailSpec& S = T.Spec.Trails;
	FRandomStream Rng(S.Seed * 977 + 13);
	const float BendReach = 1200.f;     // cm: the chords before and after a point that measure its heading change
	const float BendMinDeg = 35.f;      // a turn sharper than this over those chords is a bend worth marking
	const float ForkAlong[] = { 800.f, 1200.f };   // cm along a branch from where it leaves its parent; the further one
	                                               // when the nearer lies in an end's clearing (a branch leaving by a parent's end)
	const float ForkGap = 250.f;        // cm beyond the branch's tread
	const float MinSpacing = 1500.f;    // cm between any two clusters
	const float MinOutline = 1500.f;    // cm inside the world's outline
	const float MaxSlope = 35.f;        // degrees
	const float MinOffTread = 100.f;    // cm off every trail's tread
	const float EndClear = S.EndClearingRadius + S.EndClearingBlend;

	TArray<FTrailRockCandidate> Forks, Bends;
	for (const FNagaraTrail& Tr : T.Trails)
	{
		if (Tr.Points.Num() < 2)
		{
			continue;
		}
		const TArray<float> Cum = TrailRockLengths(Tr.Points);
		const float Total = Cum.Last();

		// a fork: one cluster beside the branch where it leaves its parent, on whichever side has room (the two sides
		// are closer together than the spacing allows, so at most one of them can stand)
		const float First = Rng.FRand() < 0.5f ? 1.f : -1.f;
		for (const float Along : ForkAlong)
		{
			if (Tr.Parent == INDEX_NONE || Total <= Along + 200.f)
			{
				break;
			}
			const FVector2D P = TrailRockPointAt(Tr.Points, Cum, Along);
			const FVector2D Dir = (TrailRockPointAt(Tr.Points, Cum, Along + 200.f) - TrailRockPointAt(Tr.Points, Cum, Along - 200.f)).GetSafeNormal();
			const FVector2D Side(-Dir.Y, Dir.X);
			for (const float Sign : { First, -First })
			{
				FTrailRockCandidate C;
				C.Branch = int32(&Tr - T.Trails.GetData());
				C.Spot.Kind = ENagaraRockSpotKind::Fork;
				C.Spot.Outward = Side * Sign;
				C.Spot.Local = P + C.Spot.Outward * (Tr.HalfWidth + ForkGap);
				C.Spot.Radius = Rng.FRandRange(150.f, 300.f);
				Forks.Add(C);
			}
		}

		// bends: the sharpest point of each run of points that turn more than BendMinDeg; the cluster on the outside
		FTrailRockCandidate Best;
		bool bInRun = false;
		auto CloseRun = [&]()
		{
			if (bInRun)
			{
				Bends.Add(Best);
			}
			bInRun = false;
		};
		for (int32 i = 1; i + 1 < Tr.Points.Num(); ++i)
		{
			if (Cum[i] < BendReach || Cum[i] > Total - BendReach)
			{
				CloseRun();
				continue;
			}
			const FVector2D In = (Tr.Points[i] - TrailRockPointAt(Tr.Points, Cum, Cum[i] - BendReach)).GetSafeNormal();
			const FVector2D Away = (TrailRockPointAt(Tr.Points, Cum, Cum[i] + BendReach) - Tr.Points[i]).GetSafeNormal();
			const float Deg = FMath::RadiansToDegrees(FMath::Acos(FMath::Clamp(FVector2D::DotProduct(In, Away), -1.f, 1.f)));
			if (Deg <= BendMinDeg)
			{
				CloseRun();
				continue;
			}
			if (!bInRun || Deg > Best.Sharpness)
			{
				Best.Sharpness = Deg;
				Best.Spot.Kind = ENagaraRockSpotKind::Bend;
				Best.Spot.Outward = (In - Away).GetSafeNormal();   // away from the centre of the turn
				Best.Spot.Local = Tr.Points[i] + Best.Spot.Outward * (Tr.HalfWidth + Rng.FRandRange(150.f, 350.f));
				Best.Spot.Radius = Rng.FRandRange(150.f, 300.f);
				bInRun = true;
			}
		}
		CloseRun();
	}
	Bends.StableSort([](const FTrailRockCandidate& A, const FTrailRockCandidate& B) { return A.Sharpness > B.Sharpness; });

	auto Fits = [&](const FNagaraRockClusterSpot& Spot)
	{
		if (!OnMap(T, Spot.Local) || SampleEdgeDistance(T, Spot.Local) < MinOutline || SampleTrailEdgeDistance(T, Spot.Local) < MinOffTread
			|| SampleWaterDepth(T, Spot.Local) > 0.f || SlopeDegAt(T, Spot.Local) > MaxSlope)
		{
			return false;
		}
		for (const FNagaraTrail& Tr : T.Trails)
		{
			if (Tr.Points.Num() > 0 && FVector2D::Distance(Spot.Local, Tr.Points.Last()) < EndClear)
			{
				return false;
			}
		}
		// a site's pad holds its content (a camp, a trap, a ruin)
		for (const FNagaraSite& Site : T.Sites)
		{
			if (FVector2D::Distance(Spot.Local, Site.Local) < T.Spec.PadRadius)
			{
				return false;
			}
		}
		for (const FNagaraRockClusterSpot& O : Out)
		{
			if (FVector2D::Distance(Spot.Local, O.Local) < MinSpacing)
			{
				return false;
			}
		}
		return true;
	};
	// forks first (each branch's candidates in turn until one stands), then bends from the sharpest
	int32 Marked = INDEX_NONE;
	for (int32 i = 0; i < Forks.Num() && Out.Num() < MaxSpots; ++i)
	{
		if (Forks[i].Branch != Marked && Fits(Forks[i].Spot))
		{
			Out.Add(Forks[i].Spot);
			Marked = Forks[i].Branch;
		}
	}
	for (int32 i = 0; i < Bends.Num() && Out.Num() < MaxSpots; ++i)
	{
		if (Fits(Bends[i].Spot))
		{
			Out.Add(Bends[i].Spot);
		}
	}
	return Out;
}
