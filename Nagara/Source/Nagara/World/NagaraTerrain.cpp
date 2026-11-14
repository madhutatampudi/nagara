// NAGARA - map generation v2: regions, height field, water and sites. See NagaraTerrain.h.

#include "NagaraTerrain.h"
#include "Math/RandomStream.h"

namespace
{
	/** Fractal Perlin noise in -1..1 (roughly). P is in noise units; Offset moves each seed to another part of the noise. */
	float Fbm(const FVector2D& P, const FVector2D& Offset, int32 Octaves, float Lacunarity = 2.1f, float Gain = 0.45f)
	{
		float Sum = 0.f, Amp = 1.f, Norm = 0.f;
		FVector2D Q = P;
		for (int32 i = 0; i < Octaves; ++i)
		{
			Sum += Amp * FMath::PerlinNoise2D(Q + Offset * (1.f + i * 0.37f));
			Norm += Amp;
			Amp *= Gain;
			Q *= Lacunarity;
		}
		return Sum / Norm;
	}

	struct FNoiseOffsets
	{
		FVector2D WarpA, WarpB, WarpC, WarpD, Hills;
	};

	/** Moves a point by layered noise, so straight Voronoi borders become irregular curves */
	FVector2D Warp(const FVector2D& P, const FNoiseOffsets& O, float Amount)
	{
		// Six layers from 400 m down to about 6 m. Perlin noise has broad flat patches; with only a few layers they
		// sometimes line up and leave a border running dead straight for 60 m, so the finer layers keep a real share.
		FVector2D D = FVector2D::ZeroVector;
		float Amp = Amount;
		float Scale = 1.f / 40000.f;
		for (int32 i = 0; i < 6; ++i)
		{
			const FVector2D Q = P * Scale;
			D.X += Amp * FMath::PerlinNoise2D(Q + O.WarpA + O.WarpC * (0.29f * i));
			D.Y += Amp * FMath::PerlinNoise2D(Q + O.WarpB + O.WarpD * (0.29f * i));
			Amp *= 0.62f;
			Scale *= 2.3f;
		}
		return P + D;
	}

	void PlaceRegions(FNagaraTerrain& T, FRandomStream& Rng)
	{
		const FNagaraTerrainSpec& S = T.Spec;
		T.Regions.Reset();
		// the start on the near end and the goal on the far end, both near the middle
		FNagaraRegion& Start = T.Regions.AddDefaulted_GetRef();
		Start.Seed = FVector2D(T.SizeX * 0.05f, Rng.FRandRange(-0.08f, 0.08f) * T.SizeY);
		FNagaraRegion& Goal = T.Regions.AddDefaulted_GetRef();
		Goal.Seed = FVector2D(T.SizeX * 0.95f, Rng.FRandRange(-0.08f, 0.08f) * T.SizeY);
		T.StartRegion = 0;
		T.GoalRegion = 1;

		// longer levels hold a few more regions
		const int32 Wanted = FMath::RoundToInt(S.NumRegions * T.SizeX / S.SizeX);
		for (int32 Try = 0; Try < 4000 && T.Regions.Num() < Wanted; ++Try)
		{
			const FVector2D P(Rng.FRandRange(0.f, T.SizeX), Rng.FRandRange(-0.5f, 0.5f) * T.SizeY);
			bool bFree = true;
			for (const FNagaraRegion& R : T.Regions)
			{
				if (FVector2D::DistSquared(R.Seed, P) < FMath::Square(S.MinRegionSpacing))
				{
					bFree = false;
					break;
				}
			}
			if (bFree)
			{
				T.Regions.AddDefaulted_GetRef().Seed = P;
			}
		}
	}

	/** Fills RegionId and the blended region height (without hills) per sample */
	void AssignSamples(FNagaraTerrain& T, const FNoiseOffsets& O, TArray<float>& RegionHeight, bool bHeights)
	{
		const int32 N = T.Regions.Num();
		const float Blend = FMath::Max(T.Spec.RegionBlend, 1.f);
		for (int32 Y = 0; Y < T.NumY; ++Y)
		{
			for (int32 X = 0; X < T.NumX; ++X)
			{
				const FVector2D Q = Warp(T.SampleLocal(X, Y), O, T.Spec.BorderWarp);
				// the three nearest region centres
				float D[3] = { BIG_NUMBER, BIG_NUMBER, BIG_NUMBER };
				int32 I[3] = { 0, 0, 0 };
				for (int32 r = 0; r < N; ++r)
				{
					const float Dist = FVector2D::Distance(Q, T.Regions[r].Seed);
					if (Dist < D[2])
					{
						int32 k = 2;
						while (k > 0 && Dist < D[k - 1])
						{
							D[k] = D[k - 1];
							I[k] = I[k - 1];
							--k;
						}
						D[k] = Dist;
						I[k] = r;
					}
				}
				const int32 Index = T.Index(X, Y);
				T.RegionId[Index] = uint8(I[0]);
				if (bHeights)
				{
					// a soft blend toward the neighbours near a border, so no step is ever seen
					float Sum = 0.f, Weight = 0.f;
					for (int32 k = 0; k < 3; ++k)
					{
						if (D[k] >= BIG_NUMBER)
						{
							continue;
						}
						const float W = FMath::Exp(-(D[k] - D[0]) / Blend);
						Sum += W * T.Regions[I[k]].BaseHeight;
						Weight += W;
					}
					RegionHeight[Index] = Sum / Weight;
				}
			}
		}
	}

	void LinkRegions(FNagaraTerrain& T, FRandomStream& Rng, int32 Level)
	{
		const int32 N = T.Regions.Num();
		TSet<int32> Pairs;
		for (int32 Y = 0; Y < T.NumY; ++Y)
		{
			for (int32 X = 0; X < T.NumX; ++X)
			{
				const int32 A = T.RegionId[T.Index(X, Y)];
				for (const FIntPoint& D : { FIntPoint(1, 0), FIntPoint(0, 1) })
				{
					if (T.IsInside(X + D.X, Y + D.Y))
					{
						const int32 B = T.RegionId[T.Index(X + D.X, Y + D.Y)];
						if (A != B)
						{
							Pairs.Add(FMath::Min(A, B) * 256 + FMath::Max(A, B));
						}
					}
				}
			}
		}
		TArray<int32> Sorted = Pairs.Array();
		Sorted.Sort(); // TSet order is not part of the seed: sort so neighbour lists are always the same
		for (const int32 Pair : Sorted)
		{
			T.Regions[Pair / 256].Neighbours.Add(Pair % 256);
			T.Regions[Pair % 256].Neighbours.Add(Pair / 256);
		}

		// distance from the start over neighbouring regions
		for (FNagaraRegion& R : T.Regions)
		{
			R.Distance = INDEX_NONE;
		}
		TArray<int32> Queue = { T.StartRegion };
		T.Regions[T.StartRegion].Distance = 0;
		for (int32 q = 0; q < Queue.Num(); ++q)
		{
			for (const int32 Nb : T.Regions[Queue[q]].Neighbours)
			{
				if (T.Regions[Nb].Distance == INDEX_NONE)
				{
					T.Regions[Nb].Distance = T.Regions[Queue[q]].Distance + 1;
					Queue.Add(Nb);
				}
			}
		}
		int32 MaxDistance = 1;
		for (const FNagaraRegion& R : T.Regions)
		{
			MaxDistance = FMath::Max(MaxDistance, R.Distance);
		}

		// height climbs from the start toward the goal, with spread for valleys and plateaus; the goal stands highest
		const FNagaraTerrainSpec& S = T.Spec;
		for (int32 r = 0; r < N; ++r)
		{
			FNagaraRegion& R = T.Regions[r];
			const float Climb = float(FMath::Max(R.Distance, 0)) / MaxDistance;
			R.Difficulty = uint8(FMath::Clamp(1 + FMath::RoundToInt(4.f * Climb) + (Level - 1), 1, 8));
			R.BaseHeight = FMath::Clamp(S.RegionHeightMin + (S.RegionHeightMax - S.RegionHeightMin) * 0.8f * Climb + Rng.FRandRange(-S.RegionHeightSpread, S.RegionHeightSpread),
				S.RegionHeightMin, S.RegionHeightMax - 150.f);
		}
		T.Regions[T.StartRegion].BaseHeight = S.RegionHeightMin;
		T.Regions[T.GoalRegion].BaseHeight = S.RegionHeightMax;

		// what each region is: about half forest, the rest a mix; one warden region just before the goal
		T.Regions[T.StartRegion].Type = ENagaraChunkType::Start;
		T.Regions[T.GoalRegion].Type = ENagaraChunkType::Goal;
		int32 Before = INDEX_NONE;
		for (const int32 Nb : T.Regions[T.GoalRegion].Neighbours)
		{
			if (Nb != T.StartRegion && (Before == INDEX_NONE || T.Regions[Nb].Distance < T.Regions[Before].Distance))
			{
				Before = Nb;
			}
		}
		if (Before != INDEX_NONE)
		{
			T.Regions[Before].Type = ENagaraChunkType::Elite;
		}
		TArray<int32> Free;
		for (int32 r = 0; r < N; ++r)
		{
			if (r != T.StartRegion && r != T.GoalRegion && r != Before)
			{
				Free.Add(r);
			}
		}
		for (int32 i = Free.Num() - 1; i > 0; --i)
		{
			Free.Swap(i, Rng.RandRange(0, i));
		}
		static const ENagaraChunkType Mix[] = { ENagaraChunkType::Clearing, ENagaraChunkType::Ruin, ENagaraChunkType::Camp, ENagaraChunkType::TrapGround };
		for (int32 i = 0; i < Free.Num(); ++i)
		{
			T.Regions[Free[i]].Type = i < Free.Num() / 2 ? ENagaraChunkType::Forest : Mix[i % UE_ARRAY_COUNT(Mix)];
		}
	}
}

FNagaraTerrain NagaraTerrain::Generate(int32 Seed, int32 Level, const FNagaraTerrainSpec& Spec)
{
	FNagaraTerrain T;
	T.Seed = Seed;
	T.Level = FMath::Max(Level, 1);
	T.Spec = Spec;
	T.SizeX = Spec.SizeX + Spec.LengthPerLevel * (T.Level - 1);
	T.SizeY = Spec.SizeY;
	T.NumX = FMath::RoundToInt(T.SizeX / Spec.CellSize) + 1;
	T.NumY = FMath::RoundToInt(T.SizeY / Spec.CellSize) + 1;
	const int32 Num = T.NumX * T.NumY;
	T.Height.SetNumZeroed(Num);
	T.RegionId.SetNumZeroed(Num);
	T.WaterSurface.Init(-BIG_NUMBER, Num);

	FRandomStream Rng(int32(uint32(Seed) * 2654435761u + uint32(T.Level) * 97u));
	FNoiseOffsets O;
	for (FVector2D* V : { &O.WarpA, &O.WarpB, &O.WarpC, &O.WarpD, &O.Hills })
	{
		*V = FVector2D(Rng.FRandRange(-100.f, 100.f), Rng.FRandRange(-100.f, 100.f));
	}

	PlaceRegions(T, Rng);
	TArray<float> RegionHeight;
	AssignSamples(T, O, RegionHeight, false);
	LinkRegions(T, Rng, T.Level);
	RegionHeight.SetNumZeroed(Num);
	AssignSamples(T, O, RegionHeight, true);

	// rolling hills over the region heights
	for (int32 Y = 0; Y < T.NumY; ++Y)
	{
		for (int32 X = 0; X < T.NumX; ++X)
		{
			const int32 Index = T.Index(X, Y);
			T.Height[Index] = RegionHeight[Index] + Spec.HillAmplitude * Fbm(T.SampleLocal(X, Y) / 30000.f, O.Hills, 4);
		}
	}
	return T;
}

float NagaraTerrain::SampleHeight(const FNagaraTerrain& T, const FVector2D& Local)
{
	if (T.NumX < 2 || T.NumY < 2)
	{
		return 0.f;
	}
	const float FX = FMath::Clamp(Local.X / T.Spec.CellSize, 0.f, float(T.NumX - 1));
	const float FY = FMath::Clamp((Local.Y + T.SizeY * 0.5f) / T.Spec.CellSize, 0.f, float(T.NumY - 1));
	const int32 X0 = FMath::Min(FMath::FloorToInt(FX), T.NumX - 2);
	const int32 Y0 = FMath::Min(FMath::FloorToInt(FY), T.NumY - 2);
	const float AX = FX - X0, AY = FY - Y0;
	const float H00 = T.Height[T.Index(X0, Y0)], H10 = T.Height[T.Index(X0 + 1, Y0)];
	const float H01 = T.Height[T.Index(X0, Y0 + 1)], H11 = T.Height[T.Index(X0 + 1, Y0 + 1)];
	return FMath::Lerp(FMath::Lerp(H00, H10, AX), FMath::Lerp(H01, H11, AX), AY);
}

float NagaraTerrain::SlopeDegAt(const FNagaraTerrain& T, const FVector2D& Local)
{
	const float C = T.Spec.CellSize;
	const float DX = (SampleHeight(T, Local + FVector2D(C, 0.f)) - SampleHeight(T, Local - FVector2D(C, 0.f))) / (2.f * C);
	const float DY = (SampleHeight(T, Local + FVector2D(0.f, C)) - SampleHeight(T, Local - FVector2D(0.f, C))) / (2.f * C);
	return FMath::RadiansToDegrees(FMath::Atan(FMath::Sqrt(DX * DX + DY * DY)));
}

float NagaraTerrain::SampleWaterDepth(const FNagaraTerrain& T, const FVector2D& Local)
{
	if (T.WaterSurface.Num() != T.NumX * T.NumY || T.NumX < 1)
	{
		return 0.f;
	}
	const int32 X = FMath::Clamp(FMath::RoundToInt(Local.X / T.Spec.CellSize), 0, T.NumX - 1);
	const int32 Y = FMath::Clamp(FMath::RoundToInt((Local.Y + T.SizeY * 0.5f) / T.Spec.CellSize), 0, T.NumY - 1);
	const float Surface = T.WaterSurface[T.Index(X, Y)];
	return Surface <= -BIG_NUMBER * 0.5f ? 0.f : FMath::Max(0.f, Surface - SampleHeight(T, Local));
}

int32 NagaraTerrain::RegionAt(const FNagaraTerrain& T, const FVector2D& Local)
{
	if (T.RegionId.Num() == 0)
	{
		return INDEX_NONE;
	}
	const int32 X = FMath::Clamp(FMath::RoundToInt(Local.X / T.Spec.CellSize), 0, T.NumX - 1);
	const int32 Y = FMath::Clamp(FMath::RoundToInt((Local.Y + T.SizeY * 0.5f) / T.Spec.CellSize), 0, T.NumY - 1);
	return T.RegionId[T.Index(X, Y)];
}

FString NagaraTerrain::Describe(const FNagaraTerrain& T)
{
	TMap<int32, int32> Counts;
	for (const FNagaraRegion& R : T.Regions)
	{
		Counts.FindOrAdd(int32(R.Type))++;
	}
	FString Out = FString::Printf(TEXT("%.0f x %.0f m, %d regions:"), T.SizeX / 100.f, T.SizeY / 100.f, T.Regions.Num());
	Counts.KeySort(TLess<int32>());
	for (const TPair<int32, int32>& P : Counts)
	{
		Out += FString::Printf(TEXT(" type%d=%d"), P.Key, P.Value);
	}
	return Out;
}
