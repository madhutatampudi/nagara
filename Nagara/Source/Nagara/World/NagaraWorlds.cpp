// NAGARA - the five hand-picked open-world layouts.

#include "NagaraWorlds.h"

namespace
{
	// Seeds picked from the 2026-11-27 survey (40 seeds per biome; all valid with two separate routes).
	// Highest layout score per biome; the second Highland valley is a different seed of the same biome.
	const FNagaraWorldLayout GLayouts[NagaraWorlds::Count] = {
		{ 1, TEXT("Highland Valley"),   1, 1 }, // score 0.872
		{ 2, TEXT("Wetland Pools"),    17, 2 }, // score 0.866
		{ 3, TEXT("River Steps"),      17, 3 }, // score 0.892 closed; re-picked 2026-11-27: seed 25 lost its second route to the ridge spurs
		{ 4, TEXT("Deepwood Gorge"),   30, 4 }, // score 0.862
		{ 5, TEXT("Highland Pass"),    12, 1 }, // score 0.868
	};

	uint32 Mix(uint32 X)
	{
		// integer hash so neighbouring entropies give unrelated picks
		X ^= X >> 16; X *= 0x7FEB352Du; X ^= X >> 15; X *= 0x846CA68Bu; X ^= X >> 16;
		return X;
	}
}

int32 NagaraWorlds::ClampIndex(int32 Index)
{
	return FMath::Clamp(Index, 1, Count);
}

const FNagaraWorldLayout& NagaraWorlds::Get(int32 Index)
{
	return GLayouts[ClampIndex(Index) - 1];
}

int32 NagaraWorlds::PickFirst(uint32 Entropy)
{
	return int32(Mix(Entropy) % uint32(Count)) + 1;
}

int32 NagaraWorlds::Next(int32 Index)
{
	return ClampIndex(Index) % Count + 1;
}

int32 NagaraWorlds::PickOther(int32 Index, uint32 Entropy)
{
	const int32 Current = ClampIndex(Index);
	// one of the Count - 1 others, never the current one
	const int32 Offset = int32(Mix(Entropy) % uint32(Count - 1)) + 1;
	return (Current - 1 + Offset) % Count + 1;
}

FNagaraTerrainSpec NagaraWorlds::TerrainSpec(float InSpurSpacing)
{
	FNagaraTerrainSpec Spec;
	Spec.SpurSpacing = FMath::Max(InSpurSpacing, 0.f);
	return Spec;
}
