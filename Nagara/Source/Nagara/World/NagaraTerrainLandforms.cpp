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

void NagaraTerrain::ApplyWetlands(FNagaraTerrain& T, FRandomStream& Rng)
{
	// Picture 5: low, nearly flat land where the ground sits around one water level, so shallow pools lie between
	// low banks and raised islands, with a few deeper channels. Almost all of it can be waded.
	const FVector2D ReliefOff(Rng.FRandRange(-100.f, 100.f), Rng.FRandRange(-100.f, 100.f));
	const FVector2D FineOff(Rng.FRandRange(-100.f, 100.f), Rng.FRandRange(-100.f, 100.f));
	for (int32 Y = 0; Y < T.NumY; ++Y)
	{
		for (int32 X = 0; X < T.NumX; ++X)
		{
			const FVector2D L = T.SampleLocal(X, Y);
			// gentle relief of about 1.5 m: hollows become pools, rises become banks
			T.Height[T.Index(X, Y)] += 160.f * FMath::PerlinNoise2D(L / 9000.f + ReliefOff) + 60.f * FMath::PerlinNoise2D(L / 2600.f + FineOff);
		}
	}

	// the water table: set so about 40% of the inner land (inside the world's outline, where it is drawn) lies below it
	TArray<float> Inner;
	const bool bOutline = T.EdgeDistance.Num() == T.NumX * T.NumY;
	for (int32 Y = 0; Y < T.NumY; Y += 4)
	{
		for (int32 X = 0; X < T.NumX; X += 4)
		{
			const int32 I = T.Index(X, Y);
			if (FMath::Abs(T.BiomeBlend[I]) < 0.2f && (!bOutline || T.EdgeDistance[I] > 0.f)) { Inner.Add(T.Height[I]); }
		}
	}
	Inner.Sort();
	const float Table = Inner.Num() > 0 ? Inner[Inner.Num() * 40 / 100] : 0.f;
	T.WaterTable = Table;

	const FVector2D StartAt = T.Regions[T.StartRegion].Seed;
	const FVector2D GoalAt = T.Regions[T.GoalRegion].Seed;
	// raised islands, 40-70 m across, standing 1-2.5 m out of the water
	const int32 NumIslands = Rng.RandRange(4, 8);
	TArray<TPair<FVector2D, float>> Islands;
	for (int32 Tries = 0; Islands.Num() < NumIslands && Tries < 400; ++Tries)
	{
		const FVector2D C(Rng.FRandRange(0.15f, 0.85f) * T.SizeX, Rng.FRandRange(-0.35f, 0.35f) * T.SizeY);
		bool bRoom = FVector2D::Distance(C, StartAt) > 15000.f && FVector2D::Distance(C, GoalAt) > 15000.f;
		for (const TPair<FVector2D, float>& I : Islands) { bRoom &= FVector2D::Distance(C, I.Key) > 15000.f; }
		if (bRoom) { Islands.Add({ C, float(Rng.FRandRange(2000.f, 3500.f)) }); }
	}
	// short deep channels (deeper than wading, blocked until swimming), never long enough to close a route
	struct FChannel { FVector2D A, B; float Half; };
	TArray<FChannel> Channels;
	for (int32 k = 0, Tries = 0; k < 2 && Tries < 100; ++Tries)
	{
		const FVector2D A(Rng.FRandRange(0.25f, 0.75f) * T.SizeX, Rng.FRandRange(-0.3f, 0.3f) * T.SizeY);
		const float Angle = Rng.FRandRange(0.f, 2.f * PI);
		const FVector2D B = A + FVector2D(FMath::Cos(Angle), FMath::Sin(Angle)) * Rng.FRandRange(10000.f, 18000.f);
		if (FMath::Min(FVector2D::Distance(A, StartAt), FVector2D::Distance(B, StartAt)) < 15000.f || FMath::Min(FVector2D::Distance(A, GoalAt), FVector2D::Distance(B, GoalAt)) < 15000.f)
		{
			continue;
		}
		Channels.Add({ A, B, float(Rng.FRandRange(300.f, 500.f)) });
		++k;
	}

	for (int32 Y = 0; Y < T.NumY; ++Y)
	{
		for (int32 X = 0; X < T.NumX; ++X)
		{
			const FVector2D L = T.SampleLocal(X, Y);
			const int32 I = T.Index(X, Y);
			float H = T.Height[I];
			// pools stay wadeable: no hollow more than 55 cm below the table
			H = FMath::Max(H, Table - 55.f);
			// raise toward a target only near it (a plain "at least" lifted all the land to the water level, leaving none)
			auto RaiseNear = [&H](float Target, float Weight)
			{
				if (Weight > 0.f)
				{
					H = FMath::Lerp(H, FMath::Max(H, Target), Weight);
				}
			};
			for (const TPair<FVector2D, float>& Island : Islands)
			{
				const float D = FVector2D::Distance(L, Island.Key);
				RaiseNear(Table + 180.f, 1.f - LandSmooth01((D - Island.Value * 0.55f) / (Island.Value * 0.45f)));
			}
			// dry ground around the start and the goal
			for (const FVector2D& End : { StartAt, GoalAt })
			{
				const float D = FVector2D::Distance(L, End);
				RaiseNear(Table + 120.f, 1.f - LandSmooth01((D - 7000.f) / 3000.f));
			}
			// the land dries out toward the neighbouring biomes
			H += FMath::Abs(T.BiomeBlend[I]) * 350.f;
			for (const FChannel& C : Channels)
			{
				const FVector2D AB = C.B - C.A;
				const float U = FMath::Clamp(FVector2D::DotProduct(L - C.A, AB) / FMath::Max(AB.SizeSquared(), 1.f), 0.f, 1.f);
				const float D = FVector2D::Distance(L, C.A + AB * U);
				if (D < C.Half)
				{
					H = FMath::Min(H, Table - 60.f - 70.f * (1.f - LandSmooth01(D / C.Half)));
				}
			}
			T.Height[I] = H;
			if (H < Table)
			{
				T.WaterSurface[I] = Table;
			}
		}
	}
	FNagaraWaterBody& Marsh = T.Water.AddDefaulted_GetRef();
	Marsh.bLake = true;
	Marsh.Course = { FVector2D(T.SizeX * 0.5f, 0.f) };
	Marsh.Width = { T.SizeY };
	Marsh.Surface = { Table };
}
