// NAGARA - the world 1 hill city's layout data asset (see the header).

#include "NagaraCityLayout.h"
#include "Math/RandomStream.h"

TArray<int32> NagaraCity::PickClimbSpawns(int32 NumCandidates, int32 Seed)
{
	TArray<int32> Pool;
	for (int32 i = 0; i < NumCandidates; ++i)
	{
		Pool.Add(i);
	}
	FRandomStream Rng(Seed ^ 0x2C1B3C6D);
	const int32 Count = FMath::Min(NumCandidates, Rng.RandRange(2, 4));
	TArray<int32> Picked;
	while (Picked.Num() < Count)
	{
		Picked.Add(Pool[Rng.RandHelper(Pool.Num())]);
		Pool.Remove(Picked.Last());
	}
	Picked.Sort();
	return Picked;
}
