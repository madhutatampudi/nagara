// NAGARA - seeded layout of one open level.

#include "NagaraMapLayout.h"
#include "Math/RandomStream.h"

namespace
{
	int32 Opposite(int32 Dir) { return (Dir + 2) % 4; }

	void SetEdge(FNagaraMapLayout& L, const FIntPoint& P, int32 Dir, ENagaraEdge Edge)
	{
		const FIntPoint Q = P + NagaraMap::DirOffset(Dir);
		if (!L.IsInside(Q))
		{
			return;
		}
		switch (Dir)
		{
		case 0: L.At(P).EdgeX = Edge; break;
		case 1: L.At(P).EdgeY = Edge; break;
		case 2: L.At(Q).EdgeX = Edge; break;
		default: L.At(Q).EdgeY = Edge; break;
		}
	}

	/** Both chunks walkable and at most one tier apart: an edge that may be opened */
	bool IsPossible(const FNagaraMapLayout& L, const FIntPoint& P, int32 Dir)
	{
		const FIntPoint Q = P + NagaraMap::DirOffset(Dir);
		if (!L.IsInside(Q))
		{
			return false;
		}
		const FNagaraChunk& A = L.At(P);
		const FNagaraChunk& B = L.At(Q);
		return NagaraMap::IsWalkable(A.Type) && NagaraMap::IsWalkable(B.Type) && FMath::Abs(A.Tier - B.Tier) <= 1;
	}

	/** A wandering route from start to goal that drifts toward TargetY in the middle of the map */
	TArray<FIntPoint> MakeCorridor(const FNagaraMapLayout& L, FRandomStream& Rng, int32 TargetY)
	{
		TArray<FIntPoint> Path;
		FIntPoint P = L.Start;
		Path.Add(P);
		while (P.X < L.Goal.X)
		{
			const float T = float(P.X) / float(FMath::Max(L.Goal.X, 1));
			// out toward the target in the first half, back toward the goal's row in the second
			const float Desired = T < 0.5f ? FMath::Lerp(float(L.Start.Y), float(TargetY), T * 2.f) : FMath::Lerp(float(TargetY), float(L.Goal.Y), (T - 0.5f) * 2.f);
			const int32 Want = FMath::Clamp(FMath::RoundToInt(Desired) + Rng.RandRange(-1, 1), 0, L.Width - 1);
			if (P.Y != Want && Rng.FRand() < 0.6f)
			{
				P.Y += P.Y < Want ? 1 : -1;
			}
			else
			{
				P.X += 1;
			}
			Path.Add(P);
		}
		while (P.Y != L.Goal.Y)
		{
			P.Y += P.Y < L.Goal.Y ? 1 : -1;
			Path.Add(P);
		}
		return Path;
	}

	/** Makes a corridor climbable: walkable chunks whose tiers change by at most one per step and end on high ground */
	void LevelCorridor(FNagaraMapLayout& L, const TArray<FIntPoint>& Path)
	{
		int32 Tier = 0;
		for (int32 i = 0; i < Path.Num(); ++i)
		{
			FNagaraChunk& C = L.At(Path[i]);
			if (C.Type == ENagaraChunkType::DeepWater)
			{
				C.Type = ENagaraChunkType::Ford;
			}
			const int32 Remaining = Path.Num() - 1 - i;
			int32 Want = FMath::Clamp(int32(C.Tier), Tier - 1, Tier + 1);
			Want = FMath::Max(Want, 2 - Remaining); // leave enough steps to reach high ground at the goal
			Want = i == 0 ? 0 : FMath::Clamp(Want, 0, 2);
			C.Tier = int8(Want);
			Tier = Want;
		}
	}

	bool TryGenerate(FNagaraMapLayout& L, int32 Seed, int32 Length, int32 Width, int32 Level)
	{
		L = FNagaraMapLayout();
		L.Seed = Seed;
		L.Level = Level;
		L.Length = Length;
		L.Width = Width;
		L.Chunks.SetNum(Length * Width);
		FRandomStream Rng(Seed);
		L.Start = FIntPoint(0, Width / 2);
		L.Goal = FIntPoint(Length - 1, FMath::Clamp(Width / 2 + Rng.RandRange(-Width / 4, Width / 4), 1, Width - 2));

		// ---- height tiers from coarse noise, rising a little toward the goal
		const int32 CoarseX = Length / 4 + 2;
		const int32 CoarseY = Width / 4 + 2;
		TArray<float> Coarse;
		Coarse.SetNum(CoarseX * CoarseY);
		for (float& V : Coarse)
		{
			V = Rng.FRand();
		}
		for (int32 Y = 0; Y < Width; ++Y)
		{
			for (int32 X = 0; X < Length; ++X)
			{
				const float FX = X / 4.f;
				const float FY = Y / 4.f;
				const int32 IX = int32(FX);
				const int32 IY = int32(FY);
				const float AX = FX - IX;
				const float AY = FY - IY;
				const float V00 = Coarse[IY * CoarseX + IX];
				const float V10 = Coarse[IY * CoarseX + IX + 1];
				const float V01 = Coarse[(IY + 1) * CoarseX + IX];
				const float V11 = Coarse[(IY + 1) * CoarseX + IX + 1];
				const float V = FMath::Lerp(FMath::Lerp(V00, V10, AX), FMath::Lerp(V01, V11, AX), AY) + 0.3f * (float(X) / float(Length - 1) - 0.5f);
				FNagaraChunk& C = L.At(X, Y);
				C.Tier = V < 0.45f ? 0 : (V < 0.68f ? 1 : 2);
				C.Variant = Rng.RandRange(0, 9999);
			}
		}

		// ---- rivers wander across the map from one long side to the other
		const int32 NumRivers = Length >= 24 ? 2 : (Length >= 12 ? 1 : 0);
		TArray<TArray<int32>> Rivers;
		for (int32 r = 0; r < NumRivers; ++r)
		{
			TArray<int32>& River = Rivers.AddDefaulted_GetRef();
			int32 X = FMath::Clamp(Length * (r + 1) / (NumRivers + 1) + Rng.RandRange(-2, 2), 3, Length - 4);
			for (int32 Y = 0; Y < Width; ++Y)
			{
				River.AddUnique(L.Index(X, Y));
				const int32 Roll = Rng.RandRange(0, 3);
				const int32 NextX = FMath::Clamp(X + (Roll == 0 ? -1 : (Roll == 3 ? 1 : 0)), 3, Length - 4);
				if (NextX != X)
				{
					River.AddUnique(L.Index(NextX, Y)); // keep the river joined edge to edge
					X = NextX;
				}
			}
			for (int32 Index : River)
			{
				L.Chunks[Index].Type = ENagaraChunkType::DeepWater;
			}
		}
		// water lies in the lowest ground around it
		for (const TArray<int32>& River : Rivers)
		{
			for (int32 Index : River)
			{
				int32 Lowest = 2;
				const FIntPoint P = L.Cell(Index);
				for (int32 Dir = 0; Dir < 4; ++Dir)
				{
					const FIntPoint Q = P + NagaraMap::DirOffset(Dir);
					if (L.IsInside(Q) && L.At(Q).Type != ENagaraChunkType::DeepWater)
					{
						Lowest = FMath::Min(Lowest, int32(L.At(Q).Tier));
					}
				}
				L.Chunks[Index].Tier = int8(Lowest);
			}
			// a couple of fords per river besides the ones the corridors make
			for (int32 k = 0; k < 2 && River.Num() > 0; ++k)
			{
				L.Chunks[River[Rng.RandRange(0, River.Num() - 1)]].Type = ENagaraChunkType::Ford;
			}
		}

		// ---- two wandering corridors that are always climbable, one to each side
		const TArray<FIntPoint> CorridorB = MakeCorridor(L, Rng, Width * 3 / 4);
		const TArray<FIntPoint> CorridorA = MakeCorridor(L, Rng, Width / 4);
		LevelCorridor(L, CorridorB);
		LevelCorridor(L, CorridorA); // applied last, so this one is guaranteed intact

		// ---- which walkable chunks can be reached at all
		TArray<bool> Reached;
		Reached.Init(false, L.Chunks.Num());
		TArray<int32> Queue;
		Queue.Add(L.Index(L.Start));
		Reached[Queue[0]] = true;
		for (int32 Head = 0; Head < Queue.Num(); ++Head)
		{
			const FIntPoint P = L.Cell(Queue[Head]);
			for (int32 Dir = 0; Dir < 4; ++Dir)
			{
				if (IsPossible(L, P, Dir))
				{
					const int32 Q = L.Index(P + NagaraMap::DirOffset(Dir));
					if (!Reached[Q])
					{
						Reached[Q] = true;
						Queue.Add(Q);
					}
				}
			}
		}
		if (!Reached[L.Index(L.Goal)])
		{
			return false;
		}
		for (int32 i = 0; i < L.Chunks.Num(); ++i)
		{
			if (!Reached[i] && NagaraMap::IsWalkable(L.Chunks[i].Type))
			{
				L.Chunks[i].Type = ENagaraChunkType::Blocked; // a pocket cut off by cliffs or water becomes a rock mass
			}
		}

		// ---- open edges: a random spanning tree reaches every chunk, then extra openings make loops
		TArray<bool> InTree;
		InTree.Init(false, L.Chunks.Num());
		TArray<int32> Stack;
		Stack.Add(L.Index(L.Start));
		InTree[Stack[0]] = true;
		auto OpenEdge = [&L](const FIntPoint& P, int32 Dir)
		{
			const FIntPoint Q = P + NagaraMap::DirOffset(Dir);
			SetEdge(L, P, Dir, L.At(P).Tier == L.At(Q).Tier ? ENagaraEdge::Open : ENagaraEdge::Ramp);
		};
		while (Stack.Num() > 0)
		{
			const FIntPoint P = L.Cell(Stack.Last());
			int32 Dirs[4] = { 0, 1, 2, 3 };
			for (int32 i = 3; i > 0; --i)
			{
				Swap(Dirs[i], Dirs[Rng.RandRange(0, i)]);
			}
			bool bMoved = false;
			for (int32 Dir : Dirs)
			{
				if (IsPossible(L, P, Dir))
				{
					const int32 Q = L.Index(P + NagaraMap::DirOffset(Dir));
					if (!InTree[Q])
					{
						InTree[Q] = true;
						OpenEdge(P, Dir);
						Stack.Add(Q);
						bMoved = true;
						break;
					}
				}
			}
			if (!bMoved)
			{
				Stack.Pop();
			}
		}
		TArray<TPair<int32, int32>> Closed; // edges that could still be opened
		for (int32 i = 0; i < L.Chunks.Num(); ++i)
		{
			const FIntPoint P = L.Cell(i);
			for (int32 Dir = 0; Dir < 2; ++Dir)
			{
				const FIntPoint Q = P + NagaraMap::DirOffset(Dir);
				if (!L.IsInside(Q))
				{
					continue;
				}
				if (L.CanWalk(P, Dir))
				{
					continue; // tree edge
				}
				const FNagaraChunk& A = L.At(P);
				const FNagaraChunk& B = L.At(Q);
				if (!IsPossible(L, P, Dir))
				{
					const bool bBothWalk = NagaraMap::IsWalkable(A.Type) && NagaraMap::IsWalkable(B.Type);
					SetEdge(L, P, Dir, bBothWalk ? ENagaraEdge::Cliff : ENagaraEdge::Blocked);
					continue;
				}
				const bool bSameTier = A.Tier == B.Tier;
				if (Rng.FRand() < (bSameTier ? 0.55f : 0.3f))
				{
					OpenEdge(P, Dir);
				}
				else
				{
					SetEdge(L, P, Dir, bSameTier ? ENagaraEdge::Ridge : ENagaraEdge::Cliff);
					Closed.Emplace(i, Dir);
				}
			}
		}

		// ---- at least two routes to the goal that share no edge
		for (int32 Try = 0; Try < 200 && Closed.Num() > 0 && NagaraMap::CountSeparateRoutes(L, 2) < 2; ++Try)
		{
			const int32 Pick = Rng.RandRange(0, Closed.Num() - 1);
			OpenEdge(L.Cell(Closed[Pick].Key), Closed[Pick].Value);
			Closed.RemoveAtSwap(Pick);
		}
		if (NagaraMap::CountSeparateRoutes(L, 2) < 2)
		{
			return false;
		}

		// ---- distance from the start, and the hinted route
		Queue.Reset();
		Queue.Add(L.Index(L.Start));
		L.At(L.Start).Distance = 0;
		int32 MaxDistance = 1;
		for (int32 Head = 0; Head < Queue.Num(); ++Head)
		{
			const FIntPoint P = L.Cell(Queue[Head]);
			for (int32 Dir = 0; Dir < 4; ++Dir)
			{
				if (L.CanWalk(P, Dir))
				{
					FNagaraChunk& Next = L.At(P + NagaraMap::DirOffset(Dir));
					if (Next.Distance == INDEX_NONE)
					{
						Next.Distance = L.At(P).Distance + 1;
						MaxDistance = FMath::Max(MaxDistance, Next.Distance);
						Queue.Add(L.Index(P + NagaraMap::DirOffset(Dir)));
					}
				}
			}
		}
		FIntPoint BeforeGoal = L.Goal;
		for (FIntPoint P = L.Goal; L.At(P).Distance > 0;)
		{
			L.At(P).bOnPath = true;
			bool bStepped = false;
			for (int32 Dir = 0; Dir < 4 && !bStepped; ++Dir)
			{
				const FIntPoint Q = P + NagaraMap::DirOffset(Dir);
				if (L.CanWalk(P, Dir) && L.At(Q).Distance == L.At(P).Distance - 1)
				{
					if (P == L.Goal) { BeforeGoal = Q; }
					P = Q;
					bStepped = true;
				}
			}
			if (!bStepped)
			{
				return false;
			}
		}
		L.At(L.Start).bOnPath = true;

		// ---- what each chunk holds
		L.At(L.Start).Type = ENagaraChunkType::Start;
		L.At(L.Goal).Type = ENagaraChunkType::Goal;
		TArray<int32> Free;
		int32 Walkable = 0;
		for (int32 i = 0; i < L.Chunks.Num(); ++i)
		{
			FNagaraChunk& C = L.Chunks[i];
			if (!NagaraMap::IsWalkable(C.Type))
			{
				continue;
			}
			++Walkable;
			C.Difficulty = uint8(FMath::Clamp(1 + FMath::RoundToInt(4.f * C.Distance / MaxDistance) + (Level - 1), 1, 8));
			if (C.Type == ENagaraChunkType::Forest && C.Distance >= 2)
			{
				Free.Add(i);
			}
		}
		for (int32 i = Free.Num() - 1; i > 0; --i)
		{
			Free.Swap(i, Rng.RandRange(0, i));
		}
		auto Take = [&](ENagaraChunkType Type, int32 Count, int32 MinDistance, float MinFrac = 0.f, float MaxFrac = 1.f)
		{
			for (int32 i = Free.Num() - 1; i >= 0 && Count > 0; --i)
			{
				FNagaraChunk& C = L.Chunks[Free[i]];
				const float Frac = float(C.Distance) / float(MaxDistance);
				if (C.Distance >= MinDistance && Frac >= MinFrac && Frac <= MaxFrac)
				{
					C.Type = Type;
					Free.RemoveAtSwap(i);
					--Count;
				}
			}
		};
		const int32 Few = FMath::Max(1, FMath::RoundToInt(4.f * Walkable / 560.f));
		// one elite always stands just before the goal on the hinted route
		if (BeforeGoal != L.Goal && L.At(BeforeGoal).Type == ENagaraChunkType::Forest)
		{
			L.At(BeforeGoal).Type = ENagaraChunkType::Elite;
			Free.Remove(L.Index(BeforeGoal));
		}
		for (int32 k = 0; k < Few - 1; ++k)
		{
			const float Lo = 0.3f + 0.2f * k;
			Take(ENagaraChunkType::Elite, 1, 4, FMath::Min(Lo, 0.8f), FMath::Min(Lo + 0.2f, 1.f));
		}
		Take(ENagaraChunkType::Secret, Few, 4);
		Take(ENagaraChunkType::Puzzle, Few, 4);
		Take(ENagaraChunkType::Camp, FMath::RoundToInt(Walkable * 0.08f), 3);
		Take(ENagaraChunkType::TrapGround, FMath::RoundToInt(Walkable * 0.06f), 2);
		Take(ENagaraChunkType::Cache, FMath::RoundToInt(Walkable * 0.03f), 3);
		Take(ENagaraChunkType::Ruin, FMath::RoundToInt(Walkable * 0.09f), 2);
		Take(ENagaraChunkType::Clearing, FMath::RoundToInt(Walkable * 0.12f), 2);
		return true;
	}
}

bool NagaraMap::IsWalkable(ENagaraChunkType Type)
{
	return Type != ENagaraChunkType::Blocked && Type != ENagaraChunkType::DeepWater;
}

FIntPoint NagaraMap::DirOffset(int32 Dir)
{
	switch (Dir)
	{
	case 0: return FIntPoint(1, 0);
	case 1: return FIntPoint(0, 1);
	case 2: return FIntPoint(-1, 0);
	default: return FIntPoint(0, -1);
	}
}

ENagaraEdge FNagaraMapLayout::GetEdge(const FIntPoint& P, int32 Dir) const
{
	const FIntPoint Q = P + NagaraMap::DirOffset(Dir);
	if (!IsInside(P) || !IsInside(Q))
	{
		return ENagaraEdge::Blocked;
	}
	switch (Dir)
	{
	case 0: return At(P).EdgeX;
	case 1: return At(P).EdgeY;
	case 2: return At(Q).EdgeX;
	default: return At(Q).EdgeY;
	}
}

bool FNagaraMapLayout::CanWalk(const FIntPoint& P, int32 Dir) const
{
	const ENagaraEdge Edge = GetEdge(P, Dir);
	return Edge == ENagaraEdge::Open || Edge == ENagaraEdge::Ramp;
}

FNagaraMapLayout NagaraMap::Generate(int32 Seed, int32 Length, int32 Width, int32 Level)
{
	Length = FMath::Clamp(Length, 6, 96);
	Width = FMath::Clamp(Width, 5, 64);
	Level = FMath::Max(Level, 1);
	FNagaraMapLayout L;
	// a rare seed can box the goal in; retry deterministically so the same seed still gives the same level
	for (int32 Attempt = 0; Attempt < 16; ++Attempt)
	{
		if (TryGenerate(L, Seed + Attempt * 7919, Length, Width, Level))
		{
			break;
		}
	}
	L.Seed = Seed;
	return L;
}

int32 NagaraMap::CountSeparateRoutes(const FNagaraMapLayout& L, int32 MaxRoutes)
{
	// unit-capacity max flow: each open edge can carry one route in either direction
	TArray<int8> Cap;
	Cap.Init(0, L.Chunks.Num() * 4);
	for (int32 i = 0; i < L.Chunks.Num(); ++i)
	{
		for (int32 Dir = 0; Dir < 4; ++Dir)
		{
			Cap[i * 4 + Dir] = L.CanWalk(L.Cell(i), Dir) ? 1 : 0;
		}
	}
	const int32 Source = L.Index(L.Start);
	const int32 Sink = L.Index(L.Goal);
	int32 Routes = 0;
	TArray<int32> From;
	TArray<int32> Queue;
	while (Routes < MaxRoutes)
	{
		From.Init(-2, L.Chunks.Num());
		Queue.Reset();
		Queue.Add(Source);
		From[Source] = -1;
		for (int32 Head = 0; Head < Queue.Num() && From[Sink] == -2; ++Head)
		{
			const int32 U = Queue[Head];
			for (int32 Dir = 0; Dir < 4; ++Dir)
			{
				if (Cap[U * 4 + Dir] > 0)
				{
					const int32 V = L.Index(L.Cell(U) + DirOffset(Dir));
					if (From[V] == -2)
					{
						From[V] = U * 4 + Dir;
						Queue.Add(V);
					}
				}
			}
		}
		if (From[Sink] == -2)
		{
			break;
		}
		for (int32 V = Sink; V != Source;)
		{
			const int32 Arc = From[V];
			const int32 U = Arc / 4;
			const int32 Dir = Arc % 4;
			Cap[U * 4 + Dir] -= 1;
			Cap[V * 4 + Opposite(Dir)] += 1;
			V = U;
		}
		++Routes;
	}
	return Routes;
}

int32 NagaraMap::CountType(const FNagaraMapLayout& L, ENagaraChunkType Type)
{
	int32 Count = 0;
	for (const FNagaraChunk& C : L.Chunks)
	{
		Count += C.Type == Type ? 1 : 0;
	}
	return Count;
}

FString NagaraMap::Validate(const FNagaraMapLayout& L)
{
	if (L.Chunks.Num() != L.Length * L.Width || L.Chunks.Num() == 0)
	{
		return TEXT("layout is empty");
	}
	if (!L.IsInside(L.Start) || !L.IsInside(L.Goal) || L.At(L.Start).Type != ENagaraChunkType::Start || L.At(L.Goal).Type != ENagaraChunkType::Goal)
	{
		return TEXT("start or goal chunk is missing");
	}
	int32 Walkable = 0;
	for (int32 i = 0; i < L.Chunks.Num(); ++i)
	{
		const FNagaraChunk& C = L.Chunks[i];
		const FIntPoint P = L.Cell(i);
		if (IsWalkable(C.Type))
		{
			++Walkable;
			if (C.Distance == INDEX_NONE)
			{
				return FString::Printf(TEXT("chunk (%d,%d) cannot be reached from the start"), P.X, P.Y);
			}
		}
		for (int32 Dir = 0; Dir < 2; ++Dir)
		{
			const FIntPoint Q = P + DirOffset(Dir);
			if (!L.IsInside(Q))
			{
				continue;
			}
			const FNagaraChunk& D = L.At(Q);
			const ENagaraEdge Edge = L.GetEdge(P, Dir);
			const bool bBothWalk = IsWalkable(C.Type) && IsWalkable(D.Type);
			const int32 Step = FMath::Abs(C.Tier - D.Tier);
			if ((Edge == ENagaraEdge::Open && (!bBothWalk || Step != 0)) || (Edge == ENagaraEdge::Ramp && (!bBothWalk || Step != 1)))
			{
				return FString::Printf(TEXT("edge at (%d,%d) is open across a cliff or into water"), P.X, P.Y);
			}
		}
	}
	if (L.At(L.Start).Tier != 0 || L.At(L.Goal).Tier != 2)
	{
		return TEXT("the start is not on low ground or the goal is not on high ground");
	}
	if (L.At(L.Goal).Distance < L.Length - 1)
	{
		return TEXT("the goal is closer than the length of the map");
	}
	if (CountSeparateRoutes(L, 2) < 2)
	{
		return TEXT("fewer than two separate routes from start to goal");
	}
	if (CountType(L, ENagaraChunkType::Camp) < FMath::Max(1, Walkable / 25) || CountType(L, ENagaraChunkType::Elite) < 1
		|| CountType(L, ENagaraChunkType::Secret) < 1 || CountType(L, ENagaraChunkType::Puzzle) < 1 || CountType(L, ENagaraChunkType::Cache) < 1)
	{
		return TEXT("too few camps, elites, secrets, puzzles or caches");
	}
	return FString();
}

FString NagaraMap::Describe(const FNagaraMapLayout& L)
{
	int32 Open = 0, Ramps = 0, Ridges = 0, Cliffs = 0, Tiers[3] = { 0, 0, 0 };
	for (int32 i = 0; i < L.Chunks.Num(); ++i)
	{
		Tiers[FMath::Clamp(int32(L.Chunks[i].Tier), 0, 2)]++;
		for (int32 Dir = 0; Dir < 2; ++Dir)
		{
			switch (L.GetEdge(L.Cell(i), Dir))
			{
			case ENagaraEdge::Open: ++Open; break;
			case ENagaraEdge::Ramp: ++Ramps; break;
			case ENagaraEdge::Ridge: ++Ridges; break;
			case ENagaraEdge::Cliff: ++Cliffs; break;
			default: break;
			}
		}
	}
	return FString::Printf(TEXT("%dx%d chunks, goal %d steps away; forest %d, clearing %d, ruin %d, camp %d, trap %d, cache %d, secret %d, puzzle %d, elite %d, ford %d, deep water %d, rock %d; tiers %d/%d/%d; edges open %d, ramp %d, ridge %d, cliff %d"),
		L.Length, L.Width, L.IsInside(L.Goal) ? L.At(L.Goal).Distance : -1,
		CountType(L, ENagaraChunkType::Forest), CountType(L, ENagaraChunkType::Clearing), CountType(L, ENagaraChunkType::Ruin),
		CountType(L, ENagaraChunkType::Camp), CountType(L, ENagaraChunkType::TrapGround), CountType(L, ENagaraChunkType::Cache),
		CountType(L, ENagaraChunkType::Secret), CountType(L, ENagaraChunkType::Puzzle), CountType(L, ENagaraChunkType::Elite),
		CountType(L, ENagaraChunkType::Ford), CountType(L, ENagaraChunkType::DeepWater), CountType(L, ENagaraChunkType::Blocked),
		Tiers[0], Tiers[1], Tiers[2], Open, Ramps, Ridges, Cliffs);
}

FString NagaraMap::Draw(const FNagaraMapLayout& L)
{
	FString Out;
	for (int32 Y = L.Width - 1; Y >= 0; --Y)
	{
		for (int32 X = 0; X < L.Length; ++X)
		{
			const FNagaraChunk& C = L.At(X, Y);
			TCHAR Ch = TEXT('.');
			switch (C.Type)
			{
			case ENagaraChunkType::Blocked: Ch = TEXT('#'); break;
			case ENagaraChunkType::DeepWater: Ch = TEXT('~'); break;
			case ENagaraChunkType::Ford: Ch = TEXT('='); break;
			case ENagaraChunkType::Clearing: Ch = TEXT('o'); break;
			case ENagaraChunkType::Ruin: Ch = TEXT('R'); break;
			case ENagaraChunkType::Camp: Ch = TEXT('C'); break;
			case ENagaraChunkType::TrapGround: Ch = TEXT('T'); break;
			case ENagaraChunkType::Cache: Ch = TEXT('$'); break;
			case ENagaraChunkType::Secret: Ch = TEXT('?'); break;
			case ENagaraChunkType::Puzzle: Ch = TEXT('P'); break;
			case ENagaraChunkType::Elite: Ch = TEXT('E'); break;
			case ENagaraChunkType::Start: Ch = TEXT('S'); break;
			case ENagaraChunkType::Goal: Ch = TEXT('G'); break;
			default: Ch = C.bOnPath ? TEXT(':') : (C.Tier == 2 ? TEXT('^') : (C.Tier == 1 ? TEXT('-') : TEXT('.'))); break;
			}
			Out.AppendChar(Ch);
		}
		Out.AppendChar(TEXT('\n'));
	}
	return Out;
}
