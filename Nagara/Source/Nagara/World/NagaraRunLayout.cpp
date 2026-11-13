// NAGARA - seeded run layout.

#include "NagaraRunLayout.h"
#include "Math/RandomStream.h"

int32 FNagaraRunLayout::FindRoomAt(const FIntPoint& Cell) const
{
	return Rooms.IndexOfByPredicate([&Cell](const FNagaraRunRoom& R) { return R.Cell == Cell; });
}

FIntPoint NagaraRun::DirOffset(int32 Dir)
{
	switch (Dir)
	{
	case Forward: return FIntPoint(1, 0);
	case Left: return FIntPoint(0, 1);
	case Back: return FIntPoint(-1, 0);
	default: return FIntPoint(0, -1);
	}
}

int32 NagaraRun::NextSeed(int32 Seed)
{
	// xorshift-style scramble; never returns 0 so "0 = pick a random seed" stays unambiguous
	uint32 X = uint32(Seed) * 2654435761u + 0x9E3779B9u;
	X ^= X >> 15;
	X *= 2246822519u;
	X ^= X >> 13;
	const int32 Out = int32(X & 0x7FFFFFFF);
	return Out == 0 ? 1 : Out;
}

FNagaraRunLayout NagaraRun::Generate(int32 Seed, int32 MainRooms, int32 Branches)
{
	FNagaraRunLayout L;
	L.Seed = Seed;
	MainRooms = FMath::Clamp(MainRooms, 5, 24);
	Branches = FMath::Clamp(Branches, 0, 8);
	L.NumMain = MainRooms;
	FRandomStream Rng(Seed);

	// ---- main route: a walk that never steps backwards and never reverses sideways, so it cannot cross itself
	FIntPoint Pos(0, 0);
	int32 LastDir = Forward;
	for (int32 i = 0; i < MainRooms; ++i)
	{
		FNagaraRunRoom Room;
		Room.Cell = Pos;
		Room.MainIndex = i;
		Room.Variant = Rng.RandRange(0, 9999);
		Room.Difficulty = FMath::Clamp(1 + (i * 4) / (MainRooms - 1), 1, 5);
		if (i > 0)
		{
			Room.EntranceDir = Opposite(LastDir);
			Room.Doors |= 1 << Room.EntranceDir;
		}
		if (i < MainRooms - 1)
		{
			int32 Options[4];
			int32 NumOptions = 0;
			Options[NumOptions++] = Forward;
			Options[NumOptions++] = Forward; // forward twice as likely: runs read as a journey, not a spiral
			if (LastDir != Right && i > 0) { Options[NumOptions++] = Left; }
			if (LastDir != Left && i > 0) { Options[NumOptions++] = Right; }
			const int32 Dir = Options[Rng.RandRange(0, NumOptions - 1)];
			Room.ExitDir = Dir;
			Room.Doors |= 1 << Dir;
			LastDir = Dir;
			Pos += DirOffset(Dir);
		}
		L.Rooms.Add(Room);
	}

	// ---- room types: fixed start and finale, a shuffled middle with no immediate repeats where avoidable
	L.Rooms[0].Type = ENagaraRoomType::Start;
	L.Rooms[MainRooms - 1].Type = ENagaraRoomType::Landmark;
	L.Rooms[MainRooms - 2].Type = ENagaraRoomType::Elite;
	const int32 Middle = MainRooms - 3;
	TArray<ENagaraRoomType> Bag;
	const ENagaraRoomType Core[3] = { ENagaraRoomType::Path, ENagaraRoomType::Combat, ENagaraRoomType::TrapPuzzle };
	for (int32 i = 0; i < Middle; ++i)
	{
		if (i < 3)
		{
			Bag.Add(Core[i]);
		}
		else
		{
			const int32 Roll = Rng.RandRange(0, 3);
			Bag.Add(Roll <= 1 ? ENagaraRoomType::Combat : (Roll == 2 ? ENagaraRoomType::TrapPuzzle : ENagaraRoomType::Path));
		}
	}
	for (int32 i = Bag.Num() - 1; i > 0; --i)
	{
		Bag.Swap(i, Rng.RandRange(0, i));
	}
	for (int32 Pass = 0; Pass < 2; ++Pass)
	{
		for (int32 i = 1; i < Bag.Num(); ++i)
		{
			if (Bag[i] == Bag[i - 1])
			{
				for (int32 j = i + 1; j < Bag.Num(); ++j)
				{
					if (Bag[j] != Bag[i - 1] && (i + 1 >= Bag.Num() || j == i + 1 || Bag[j] != Bag[i + 1]))
					{
						Bag.Swap(i, j);
						break;
					}
				}
			}
		}
	}
	for (int32 i = 0; i < Middle; ++i)
	{
		L.Rooms[1 + i].Type = Bag[i];
	}

	// ---- side branches: dead-end secret or treasure rooms hanging off middle rooms
	TArray<int32> Hosts;
	for (int32 i = 1; i <= MainRooms - 3; ++i)
	{
		Hosts.Add(i);
	}
	for (int32 i = Hosts.Num() - 1; i > 0; --i)
	{
		Hosts.Swap(i, Rng.RandRange(0, i));
	}
	int32 Added = 0;
	bool bFirstBranchSecret = false;
	for (int32 HostIdx = 0; HostIdx < Hosts.Num() && Added < Branches; ++HostIdx)
	{
		const int32 Host = Hosts[HostIdx];
		int32 Free[4];
		int32 NumFree = 0;
		for (int32 Dir = 0; Dir < NumDirs; ++Dir)
		{
			if (!L.Rooms[Host].HasDoor(Dir) && L.FindRoomAt(L.Rooms[Host].Cell + DirOffset(Dir)) == INDEX_NONE)
			{
				Free[NumFree++] = Dir;
			}
		}
		if (NumFree == 0)
		{
			continue;
		}
		const int32 Dir = Free[Rng.RandRange(0, NumFree - 1)];
		FNagaraRunRoom Branch;
		Branch.Cell = L.Rooms[Host].Cell + DirOffset(Dir);
		// alternate so a run with two branches has one of each
		const bool bSecret = Added == 0 ? Rng.RandRange(0, 1) == 0 : !bFirstBranchSecret;
		bFirstBranchSecret = Added == 0 ? bSecret : bFirstBranchSecret;
		Branch.Type = bSecret ? ENagaraRoomType::Secret : ENagaraRoomType::Treasure;
		Branch.ParentRoom = Host;
		Branch.Difficulty = L.Rooms[Host].Difficulty;
		Branch.Variant = Rng.RandRange(0, 9999);
		Branch.EntranceDir = Opposite(Dir);
		Branch.Doors = 1 << Branch.EntranceDir;
		L.Rooms[Host].Doors |= 1 << Dir;
		L.Rooms.Add(Branch);
		++Added;
	}
	return L;
}

FString NagaraRun::Validate(const FNagaraRunLayout& L)
{
	if (L.NumMain < 5 || L.Rooms.Num() < L.NumMain)
	{
		return TEXT("fewer than five main rooms");
	}

	// unique cells
	TSet<FIntPoint> Cells;
	for (const FNagaraRunRoom& R : L.Rooms)
	{
		bool bDuplicate = false;
		Cells.Add(R.Cell, &bDuplicate);
		if (bDuplicate)
		{
			return FString::Printf(TEXT("two rooms share cell (%d,%d)"), R.Cell.X, R.Cell.Y);
		}
	}

	// doorways must match on both sides (socket compatibility)
	for (int32 i = 0; i < L.Rooms.Num(); ++i)
	{
		for (int32 Dir = 0; Dir < NumDirs; ++Dir)
		{
			if (!L.Rooms[i].HasDoor(Dir))
			{
				continue;
			}
			const int32 Other = L.FindRoomAt(L.Rooms[i].Cell + DirOffset(Dir));
			if (Other == INDEX_NONE)
			{
				return FString::Printf(TEXT("room %d has a doorway into nothing"), i);
			}
			if (!L.Rooms[Other].HasDoor(Opposite(Dir)))
			{
				return FString::Printf(TEXT("doorway between rooms %d and %d is one-sided"), i, Other);
			}
		}
	}

	// every room reachable from the start
	TArray<bool> Seen;
	Seen.Init(false, L.Rooms.Num());
	TArray<int32> Queue;
	Queue.Add(0);
	Seen[0] = true;
	for (int32 Head = 0; Head < Queue.Num(); ++Head)
	{
		const FNagaraRunRoom& R = L.Rooms[Queue[Head]];
		for (int32 Dir = 0; Dir < NumDirs; ++Dir)
		{
			if (R.HasDoor(Dir))
			{
				const int32 Other = L.FindRoomAt(R.Cell + DirOffset(Dir));
				if (Other != INDEX_NONE && !Seen[Other])
				{
					Seen[Other] = true;
					Queue.Add(Other);
				}
			}
		}
	}
	for (int32 i = 0; i < Seen.Num(); ++i)
	{
		if (!Seen[i])
		{
			return FString::Printf(TEXT("room %d cannot be reached from the start"), i);
		}
	}

	// main route order, sockets and pacing
	TArray<FNagaraRoomInfo> Infos;
	int32 Combat = 0;
	for (int32 i = 0; i < L.NumMain; ++i)
	{
		const FNagaraRunRoom& R = L.Rooms[i];
		if (R.MainIndex != i)
		{
			return FString::Printf(TEXT("main room %d is out of order"), i);
		}
		if (i > 0 && R.Difficulty < L.Rooms[i - 1].Difficulty)
		{
			return FString::Printf(TEXT("difficulty drops at main room %d"), i);
		}
		if (i > 0 && (R.EntranceDir == INDEX_NONE || !R.HasDoor(R.EntranceDir)))
		{
			return FString::Printf(TEXT("main room %d has no entrance doorway"), i);
		}
		if (i < L.NumMain - 1 && (R.ExitDir == INDEX_NONE || L.FindRoomAt(R.Cell + DirOffset(R.ExitDir)) != i + 1))
		{
			return FString::Printf(TEXT("main room %d does not lead to room %d"), i, i + 1);
		}
		Combat += (R.Type == ENagaraRoomType::Combat || R.Type == ENagaraRoomType::Elite) ? 1 : 0;
		FNagaraRoomInfo Info;
		Info.RouteIndex = i;
		Info.Type = R.Type;
		Info.NumEntrances = i > 0 ? 1 : 0;
		Info.NumExits = i < L.NumMain - 1 ? 1 : 0;
		Infos.Add(Info);
	}
	const FString RouteProblem = NagaraWorld::ValidateRoute(Infos);
	if (!RouteProblem.IsEmpty())
	{
		return RouteProblem;
	}
	if (L.Rooms[L.NumMain - 2].Type != ENagaraRoomType::Elite)
	{
		return TEXT("no elite fight before the finale");
	}
	if (Combat < 2)
	{
		return TEXT("fewer than two fights on the main route");
	}

	// branches are dead ends hanging off the main route
	for (int32 i = L.NumMain; i < L.Rooms.Num(); ++i)
	{
		const FNagaraRunRoom& R = L.Rooms[i];
		if (R.MainIndex != INDEX_NONE || !L.Rooms.IsValidIndex(R.ParentRoom) || R.ParentRoom >= L.NumMain)
		{
			return FString::Printf(TEXT("branch room %d is not attached to the main route"), i);
		}
		if (FMath::CountBits(uint32(R.Doors)) != 1)
		{
			return FString::Printf(TEXT("branch room %d is not a dead end"), i);
		}
	}
	return FString();
}

FString NagaraRun::Describe(const FNagaraRunLayout& L)
{
	auto Letter = [](ENagaraRoomType T) -> const TCHAR*
	{
		switch (T)
		{
		case ENagaraRoomType::Start: return TEXT("S");
		case ENagaraRoomType::Path: return TEXT("P");
		case ENagaraRoomType::Combat: return TEXT("C");
		case ENagaraRoomType::TrapPuzzle: return TEXT("T");
		case ENagaraRoomType::Secret: return TEXT("X");
		case ENagaraRoomType::Treasure: return TEXT("R"); // reward room
		case ENagaraRoomType::Elite: return TEXT("E");
		case ENagaraRoomType::Landmark: return TEXT("L");
		default: return TEXT("?");
		}
	};
	FString Out;
	for (int32 i = 0; i < L.Rooms.Num(); ++i)
	{
		if (i == L.NumMain)
		{
			Out += TEXT("| ");
		}
		Out += FString::Printf(TEXT("%s(%d,%d) "), Letter(L.Rooms[i].Type), L.Rooms[i].Cell.X, L.Rooms[i].Cell.Y);
	}
	return Out.TrimEnd();
}
