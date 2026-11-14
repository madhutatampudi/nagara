// NAGARA - map generation: one landform pass per biome, laid over the shared height field before water and sites.
// Design: Docs/Design/2026-11-14-biome-map-generation-design.md, section 3.

#include "NagaraTerrain.h"
#include "Math/RandomStream.h"

namespace
{
	float LandSmooth01(float X)
	{
		X = FMath::Clamp(X, 0.f, 1.f);
		return X * X * (3.f - 2.f * X);
	}

	/** Ridged noise in 0..1: sharp crests where the noise crosses zero, like mountain ridges */
	float Ridged(const FVector2D& P, const FVector2D& Offset, int32 Octaves)
	{
		float Sum = 0.f, Amp = 1.f, Norm = 0.f;
		FVector2D Q = P;
		for (int32 i = 0; i < Octaves; ++i)
		{
			const float N = 1.f - FMath::Abs(FMath::PerlinNoise2D(Q + Offset * (1.f + 0.41f * i)));
			Sum += Amp * N * N;
			Norm += Amp;
			Amp *= 0.5f;
			Q *= 2.07f;
		}
		return Sum / Norm;
	}
}

void NagaraTerrain::ApplyHighland(FNagaraTerrain& T, FRandomStream& Rng)
{
	// Picture 3: a broad meadow valley walled along both long sides by mountains 60-120 m high, whose feet start
	// 75-150 m in from the edge and wander along the level. They fade out where the level turns into the
	// wetlands, so the far end is the pass the Great Tree is seen through.
	const float Half = T.SizeY * 0.5f;
	const FVector2D InsetOff(Rng.FRandRange(-100.f, 100.f), Rng.FRandRange(-100.f, 100.f));
	const FVector2D RidgeOff(Rng.FRandRange(-100.f, 100.f), Rng.FRandRange(-100.f, 100.f));
	const FVector2D SideOff(Rng.FRandRange(-100.f, 100.f), Rng.FRandRange(-100.f, 100.f));
	for (int32 Y = 0; Y < T.NumY; ++Y)
	{
		for (int32 X = 0; X < T.NumX; ++X)
		{
			const FVector2D L = T.SampleLocal(X, Y);
			const float Side = L.Y >= 0.f ? 1.f : -1.f;
			// where the mountains' feet are, different on each side and wandering along the level
			const FVector2D InsetAt(L.X / 30000.f, Side * 3.7f);
			const float Inset = 11000.f + 3500.f * FMath::PerlinNoise2D(InsetAt + InsetOff) + 1500.f * FMath::PerlinNoise2D(InsetAt * 3.3f + SideOff);
			const float ToEdge = Half - FMath::Abs(L.Y);
			const float Rise = LandSmooth01((Inset - ToEdge) / 9000.f);
			if (Rise <= 0.f)
			{
				continue;
			}
			const float Crest = Ridged(L / 9000.f, RidgeOff, 4);
			const float Fade = 1.f - FMath::Max(0.f, T.BiomeBlend[T.Index(X, Y)]);
			T.Height[T.Index(X, Y)] += FMath::Pow(Rise, 1.3f) * (6000.f + 6000.f * Crest) * Fade;
		}
	}

	// two to four low plateaus in the valley, with sides gentle enough to walk up
	const int32 NumPlateaus = Rng.RandRange(2, 4);
	const FVector2D StartAt = T.Regions[T.StartRegion].Seed;
	const FVector2D GoalAt = T.Regions[T.GoalRegion].Seed;
	for (int32 k = 0, Tries = 0; k < NumPlateaus && Tries < 200; ++Tries)
	{
		const FVector2D C(Rng.FRandRange(0.2f, 0.75f) * T.SizeX, Rng.FRandRange(-0.45f, 0.45f) * (Half - 25000.f) * 2.f * 0.5f);
		if (FVector2D::Distance(C, StartAt) < 12000.f || FVector2D::Distance(C, GoalAt) < 12000.f)
		{
			continue;
		}
		++k;
		const float Radius = Rng.FRandRange(2500.f, 4500.f);
		const float Lift = Rng.FRandRange(400.f, 600.f);
		const float Edge = Lift * 3.f; // about 18 degrees
		for (int32 Y = 0; Y < T.NumY; ++Y)
		{
			for (int32 X = 0; X < T.NumX; ++X)
			{
				const float D = FVector2D::Distance(T.SampleLocal(X, Y), C);
				if (D < Radius + Edge)
				{
					T.Height[T.Index(X, Y)] += Lift * (1.f - LandSmooth01((D - Radius) / Edge));
				}
			}
		}
	}
}
