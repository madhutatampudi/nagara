// NAGARA - map generation v2: regions, height field, water and sites. See NagaraTerrain.h.

#include "NagaraTerrain.h"
#include "Math/RandomStream.h"
#include "Algo/Reverse.h"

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

	/** Planned worlds only: P lies within a planned landmark's keep-clear distance of its Spot (its FootprintRadius plus
	 *  LandmarkKeepClearExtra), or, when bHills, inside the real footprint (Radius) of a planned knoll or hilltop
	 *  (T.Hills, size 2: the hills are placed before the sites, not before the regions). Nothing else in a world with
	 *  no plan. A site pad on a knoll's flank would flatten it; a region seed is kept off the landmarks' ground too.
	 *  Sites (bHills) also keep off the hill city's footprint and band. */
	bool NearPlannedLandmark(const FNagaraTerrain& T, const FVector2D& P, bool bHills)
	{
		if (!T.Spec.Plan.IsSet())
		{
			return false;
		}
		for (const FNagaraPlannedLandmark& M : T.Spec.Plan.Landmarks)
		{
			if (FVector2D::Distance(P, NagaraTerrain::PlanToLocal(T, M.Spot)) < M.FootprintRadius + LandmarkKeepClearExtra)
			{
				return true;
			}
		}
		// sites (bHills) also keep off the hill city's footprint and its blend band, plus a pad's reach (2026-12-01: the
		// 200 m footprint reaches past the city landmark's keep-clear disc round the market)
		if (bHills && NagaraTerrain::IsInsideCity(T, P, T.Spec.Plan.City.BlendBand + 1500.f))
		{
			return true;
		}
		if (bHills)
		{
			for (const FNagaraHill& H : T.Hills)
			{
				if (H.Size == 2 && FVector2D::Distance(P, H.Centre) < H.Radius)
				{
					return true;
				}
			}
		}
		return false;
	}

	void PlaceRegions(FNagaraTerrain& T, FRandomStream& Rng)
	{
		const FNagaraTerrainSpec& S = T.Spec;
		T.Regions.Reset();
		// the start on the near end and the goal on the far end, both near the middle. They stand about 160 m in from
		// the map's ends, so the world's outline can close round behind them (at least 105 m behind) with its bank
		// still on the map.
		FNagaraRegion& Start = T.Regions.AddDefaulted_GetRef();
		Start.Seed = FVector2D(T.SizeX * 0.09f, Rng.FRandRange(-0.08f, 0.08f) * T.SizeY);
		FNagaraRegion& Goal = T.Regions.AddDefaulted_GetRef();
		Goal.Seed = FVector2D(T.SizeX * 0.91f, Rng.FRandRange(-0.08f, 0.08f) * T.SizeY);
		T.StartRegion = 0;
		T.GoalRegion = 1;

		// longer levels hold a few more regions
		const int32 Wanted = FMath::RoundToInt(S.NumRegions * T.SizeX / S.SizeX);
		for (int32 Try = 0; Try < 4000 && T.Regions.Num() < Wanted; ++Try)
		{
			const FVector2D P(Rng.FRandRange(0.f, T.SizeX), Rng.FRandRange(-0.5f, 0.5f) * T.SizeY);
			bool bFree = !NearPlannedLandmark(T, P, false);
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

		// height follows the biome's trend from the start toward the goal, with spread for valleys and plateaus
		const FNagaraTerrainSpec& S = T.Spec;
		const ENagaraTrend Trend = NagaraBiome::Profile(T.Biome).Trend;
		auto Along = [Trend](float C)
		{
			switch (Trend)
			{
			case ENagaraTrend::ClimbThenDrop: return 0.85f * C; // the drop beyond the goal's pass is its own step (DropPastGoal)
			case ENagaraTrend::Flat: return 0.5f - 0.3f * C;
			case ENagaraTrend::Fall: return 0.8f * (1.f - C);
			default: return 0.8f * C;
			}
		};
		const float Spread = Trend == ENagaraTrend::Flat ? S.RegionHeightSpread * 0.3f : S.RegionHeightSpread;
		for (int32 r = 0; r < N; ++r)
		{
			FNagaraRegion& R = T.Regions[r];
			const float Climb = float(FMath::Max(R.Distance, 0)) / MaxDistance;
			R.Difficulty = uint8(FMath::Clamp(1 + FMath::RoundToInt(4.f * Climb) + (Level - 1), 1, 8));
			R.BaseHeight = FMath::Clamp(S.RegionHeightMin + (S.RegionHeightMax - S.RegionHeightMin) * Along(Climb) + Rng.FRandRange(-Spread, Spread),
				S.RegionHeightMin, S.RegionHeightMax - 150.f);
		}
		// the ends: a climbing level's goal stands highest; a falling one starts high
		const float Range = S.RegionHeightMax - S.RegionHeightMin;
		T.Regions[T.StartRegion].BaseHeight = S.RegionHeightMin + Range * Along(0.f);
		T.Regions[T.GoalRegion].BaseHeight = (Trend == ENagaraTrend::Climb || Trend == ENagaraTrend::ClimbThenDrop) ? S.RegionHeightMax : S.RegionHeightMin + Range * Along(1.f);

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

namespace
{
	float Smooth01(float X)
	{
		X = FMath::Clamp(X, 0.f, 1.f);
		return X * X * (3.f - 2.f * X);
	}

	FIntPoint NearestSample(const FNagaraTerrain& T, const FVector2D& P)
	{
		return FIntPoint(FMath::Clamp(FMath::RoundToInt(P.X / T.Spec.CellSize), 0, T.NumX - 1),
			FMath::Clamp(FMath::RoundToInt((P.Y + T.SizeY * 0.5f) / T.Spec.CellSize), 0, T.NumY - 1));
	}

	/** Lowest ground across a river at P, out to Reach on both sides of its heading */
	float LowestAcross(const FNagaraTerrain& T, const FVector2D& P, const FVector2D& Dir, float Reach)
	{
		const FVector2D Side(-Dir.Y, Dir.X);
		float Low = NagaraTerrain::SampleHeight(T, P);
		for (float S : { -1.f, -0.75f, -0.5f, -0.25f, 0.25f, 0.5f, 0.75f, 1.f })
		{
			Low = FMath::Min(Low, NagaraTerrain::SampleHeight(T, P + Side * (S * Reach)));
		}
		return Low;
	}

	/** Spacing of points along a river course */
	constexpr float CourseStep = 400.f;

	/** Rebuilds a polyline with points CourseStep apart */
	TArray<FVector2D> Resample(const TArray<FVector2D>& In)
	{
		TArray<FVector2D> Out;
		if (In.Num() < 2)
		{
			return In;
		}
		Out.Add(In[0]);
		float Carry = 0.f;
		for (int32 i = 1; i < In.Num(); ++i)
		{
			const FVector2D A = In[i - 1], B = In[i];
			const float Len = FVector2D::Distance(A, B);
			float At = CourseStep - Carry;
			while (At <= Len)
			{
				Out.Add(A + (B - A) * (At / Len));
				At += CourseStep;
			}
			Carry = Len - (At - CourseStep);
		}
		return Out;
	}

	/** A river from one long side of the level to the other: drawn toward the far side, pulled downhill, meandering */
	/** A watercourse from Start toward Target: drawn toward it, pulled downhill, meandering, until it leaves the level.
	 *  Its X stays within XMin..XMax (a river crossing the level keeps to its stretch of it). */
	void TraceRiver(FNagaraTerrain& T, FRandomStream& Rng, const FVector2D& Start, const FVector2D& Target, float XMin, float XMax, FNagaraWaterBody& River,
		bool bEndAtXMin = false)
	{
		const float Half = T.SizeY * 0.5f;
		FVector2D P = Start;
		const FVector2D MeanderOffset(Rng.FRandRange(-100.f, 100.f), Rng.FRandRange(-100.f, 100.f));
		TArray<FVector2D> Raw = { P };
		FVector2D Heading = (Target - P).GetSafeNormal();
		for (int32 Step = 0; Step < 2000 && FMath::Abs(P.Y) <= Half && P.X >= 0.f && P.X <= T.SizeX && !(bEndAtXMin && P.X <= XMin + 1.f); ++Step)
		{
			const FVector2D ToTarget = (Target - P).GetSafeNormal();
			const float C = T.Spec.CellSize * 2.f;
			const FVector2D Down(-(NagaraTerrain::SampleHeight(T, P + FVector2D(C, 0.f)) - NagaraTerrain::SampleHeight(T, P - FVector2D(C, 0.f))),
				-(NagaraTerrain::SampleHeight(T, P + FVector2D(0.f, C)) - NagaraTerrain::SampleHeight(T, P - FVector2D(0.f, C))));
			const FVector2D Side(-ToTarget.Y, ToTarget.X);
			const float Meander = FMath::PerlinNoise2D(FVector2D(Step * 0.035f, 0.5f) + MeanderOffset);
			FVector2D Want = ToTarget * 1.f + Down.GetSafeNormal() * 0.5f + Side * (Meander * 1.6f);
			// a stream that starts and ends inside the world's outline (the Highland's) is turned back from it, so it never
			// runs out into a gorge through the bank
			if (bEndAtXMin)
			{
				const float Edge = NagaraTerrain::SampleEdgeDistance(T, P);
				if (Edge < 8000.f)
				{
					const FVector2D Inward(NagaraTerrain::SampleEdgeDistance(T, P + FVector2D(C, 0.f)) - NagaraTerrain::SampleEdgeDistance(T, P - FVector2D(C, 0.f)),
						NagaraTerrain::SampleEdgeDistance(T, P + FVector2D(0.f, C)) - NagaraTerrain::SampleEdgeDistance(T, P - FVector2D(0.f, C)));
					Want += Inward.GetSafeNormal() * (3.f * (1.f - FMath::Max(Edge, 0.f) / 8000.f));
				}
				// and kept apart from the streams before it: two Highland streams that met would stand at different
				// levels side by side (the inward turn above brings their sources closer than the rectangle did)
				FVector2D Away = FVector2D::ZeroVector;
				for (const FNagaraWaterBody& Other : T.Water)
				{
					if (&Other == &River || Other.bLake)
					{
						continue;
					}
					for (const FVector2D& Q : Other.Course)
					{
						const float D = FVector2D::Distance(P, Q);
						if (D < 9000.f)
						{
							Away += (P - Q).GetSafeNormal() * (1.f - D / 9000.f);
						}
					}
				}
				Want += Away.GetSafeNormal() * (3.f * FMath::Min(Away.Size(), 1.f));
			}
			// a Highland stream that still comes near an earlier one ends there in its own pool, short of it: where two
			// met, their waters would stand side by side at different levels. The gap clears both banks' cuts.
			bool bMeets = false;
			if (bEndAtXMin)
			{
				const float Gap = T.Spec.RiverWidthMax + 6000.f;
				for (const FNagaraWaterBody& Other : T.Water)
				{
					if (&Other == &River || Other.bLake)
					{
						continue;
					}
					for (const FVector2D& Q : Other.Course)
					{
						bMeets |= FVector2D::DistSquared(P, Q) < Gap * Gap;
					}
				}
			}
			if (bMeets && Raw.Num() > 1)
			{
				break;
			}
			Want = Want.GetSafeNormal();
			Heading = (Heading * 0.8f + Want * 0.2f).GetSafeNormal();
			// never turn back toward the side it came from
			if (FVector2D::DotProduct(Heading, ToTarget) < 0.2f)
			{
				Heading = (Heading + ToTarget).GetSafeNormal();
			}
			P += Heading * CourseStep;
			P.X = FMath::Clamp(P.X, XMin, XMax);
			Raw.Add(P);
		}
		// three passes of corner cutting, so the course bends smoothly
		for (int32 Pass = 0; Pass < 3; ++Pass)
		{
			TArray<FVector2D> Next = { Raw[0] };
			for (int32 i = 0; i + 1 < Raw.Num(); ++i)
			{
				Next.Add(FMath::Lerp(Raw[i], Raw[i + 1], 0.25f));
				Next.Add(FMath::Lerp(Raw[i], Raw[i + 1], 0.75f));
			}
			Next.Add(Raw.Last());
			Raw = MoveTemp(Next);
		}
		// Rivers swing from side to side. Noise alone sometimes leaves a reach dead straight for 100 m, so a sinuous
		// bend (wavelength and swing varied by noise) is laid over the traced course.
		const TArray<FVector2D> Traced = Resample(Raw);
		TArray<FVector2D> Bent;
		Bent.Reserve(Traced.Num());
		const FVector2D BendOffset(Rng.FRandRange(-100.f, 100.f), Rng.FRandRange(-100.f, 100.f));
		float Phase = Rng.FRandRange(0.f, 2.f * PI);
		for (int32 i = 0; i < Traced.Num(); ++i)
		{
			const FVector2D Dir = (Traced[FMath::Min(i + 1, Traced.Num() - 1)] - Traced[FMath::Max(i - 1, 0)]).GetSafeNormal();
			const float Wavelength = 22000.f * (1.f + 0.6f * FMath::PerlinNoise2D(FVector2D(i * 0.01f, 1.1f) + BendOffset));
			const float Swing = 1800.f * (1.f + 0.6f * FMath::PerlinNoise2D(FVector2D(i * 0.013f, 5.9f) + BendOffset));
			Phase += 2.f * PI * CourseStep / FMath::Max(Wavelength, 8000.f);
			// the bend fades in from the level's edge, so the river still starts and ends there
			const float Fade = Smooth01(FMath::Min(i, Traced.Num() - 1 - i) * CourseStep / 6000.f);
			Bent.Add(Traced[i] + FVector2D(-Dir.Y, Dir.X) * (Swing * Fade * FMath::Sin(Phase)));
		}
		River.Course = Resample(Bent);
		// it runs downhill from its higher end
		if (NagaraTerrain::SampleHeight(T, River.Course[0]) < NagaraTerrain::SampleHeight(T, River.Course.Last()))
		{
			Algo::Reverse(River.Course);
		}
	}

	/** Everything after a river's course is known: widths, surfaces, fords, bed and banks. WidthCap (if any) limits each
	 *  point's width; no ford is placed before course point FirstFord. */
	void CarveRiverCourse(FNagaraTerrain& T, FRandomStream& Rng, FNagaraWaterBody& River, const TArray<float>* WidthCap = nullptr, int32 FirstFord = 0)
	{
		const FNagaraTerrainSpec& S = T.Spec;
		const int32 N = River.Course.Num();
		const FVector2D WidthOffset(Rng.FRandRange(-100.f, 100.f), Rng.FRandRange(-100.f, 100.f));
		const float WobblePhaseA = Rng.FRandRange(0.f, 2.f * PI);
		const float WobblePhaseB = Rng.FRandRange(0.f, 2.f * PI);
		River.Width.SetNum(N);
		River.Surface.SetNum(N);
		TArray<float> Depth;
		Depth.SetNum(N);
		const float MaxBank = 3000.f;
		for (int32 i = 0; i < N; ++i)
		{
			// Slow swelling and narrowing over a few hundred metres, plus a fine wobble of each bank by about 3 m.
			// The wobble is two sine waves with unrelated periods (about 35 m and 76 m): noise has long flat
			// stretches and left banks running dead straight for 70 m.
			const float Wide = FMath::Clamp(0.5f + 1.4f * FMath::PerlinNoise2D(FVector2D(i * 0.012f, 3.3f) + WidthOffset), 0.f, 1.f);
			const float Wobble = 2.f * (180.f * FMath::Sin(i * 0.72f + WobblePhaseA) + 120.f * FMath::Sin(i * 0.33f + WobblePhaseB));
			River.Width[i] = FMath::Max(FMath::Lerp(S.RiverWidthMin, S.RiverWidthMax, Wide) + Wobble, S.RiverWidthMin * 0.6f);
			if (WidthCap && WidthCap->IsValidIndex(i))
			{
				River.Width[i] = FMath::Min(River.Width[i], (*WidthCap)[i]);
			}
			Depth[i] = FMath::Min(S.RiverDepth, River.Width[i] * S.RiverDepthPerWidth);
			const FVector2D Dir = (River.Course[FMath::Min(i + 1, N - 1)] - River.Course[FMath::Max(i - 1, 0)]).GetSafeNormal();
			// the surface stays below all ground across the cut banks, so water never spills past them on a hillside.
			// Beyond the world's outline the river keeps the level it has inside, in a gorge through the bank, so its
			// water never runs down the bank's face.
			const bool bOutside = NagaraTerrain::SampleEdgeDistance(T, River.Course[i]) <= 0.f;
			float Low = bOutside ? BIG_NUMBER : LowestAcross(T, River.Course[i], Dir, River.Width[i] * 0.5f + MaxBank) - 40.f;
			if (i == 0 && !bOutside)
			{
				// at its head the water also stays below the ground behind it, or it would stand above a dip there
				for (int32 k = 0; k < 16; ++k)
				{
					const FVector2D Ring(FMath::Cos(2.f * PI * k / 16), FMath::Sin(2.f * PI * k / 16));
					for (const float R : { 0.5f, 1.f })
					{
						Low = FMath::Min(Low, NagaraTerrain::SampleHeight(T, River.Course[0] + Ring * ((River.Width[0] * 0.5f + MaxBank) * R)) - 40.f);
					}
				}
			}
			River.Surface[i] = i == 0 ? Low : FMath::Min(River.Surface[i - 1], Low);
		}
		{
			int32 FirstIn = INDEX_NONE;
			for (int32 i = 0; i < N && FirstIn == INDEX_NONE; ++i)
			{
				FirstIn = River.Surface[i] < BIG_NUMBER * 0.5f ? i : INDEX_NONE;
			}
			for (int32 i = 0; i < N; ++i)
			{
				if (FirstIn == INDEX_NONE)
				{
					// wholly outside: it follows the ground
					const FVector2D Dir = (River.Course[FMath::Min(i + 1, N - 1)] - River.Course[FMath::Max(i - 1, 0)]).GetSafeNormal();
					const float Low = LowestAcross(T, River.Course[i], Dir, River.Width[i] * 0.5f + MaxBank) - 40.f;
					River.Surface[i] = i == 0 ? Low : FMath::Min(River.Surface[i - 1], Low);
				}
				else if (i < FirstIn)
				{
					River.Surface[i] = River.Surface[FirstIn];
				}
			}
		}

		// a ford at the narrowest point of every stretch, so no stretch is longer than CrossingEvery
		// (two fords can sit at the far ends of neighbouring stretches, so a stretch is under half the limit)
		const float Stretch = S.CrossingEvery * 0.45f;
		const int32 PerStretch = FMath::Max(1, FMath::FloorToInt(Stretch / CourseStep));
		const int32 Margin = FMath::Max(FMath::CeilToInt(3000.f / CourseStep), FirstFord); // not right at the level's edge
		TArray<float> FordWeight;
		FordWeight.SetNumZeroed(N);
		for (int32 Start = 0; Start < N; Start += PerStretch)
		{
			int32 Best = INDEX_NONE;
			for (int32 i = FMath::Max(Start, Margin); i < FMath::Min(Start + PerStretch, N - Margin); ++i)
			{
				// fords stand inside the world's outline, not right against it
				if (NagaraTerrain::SampleEdgeDistance(T, River.Course[i]) <= 3000.f)
				{
					continue;
				}
				if (Best == INDEX_NONE || River.Width[i] < River.Width[Best]) { Best = i; }
			}
			if (Best == INDEX_NONE)
			{
				continue;
			}
			T.Crossings.Add(River.Course[Best]);
			const float HalfLen = Rng.FRandRange(S.FordLengthMin, S.FordLengthMax) * 0.5f;
			for (int32 i = 0; i < N; ++i)
			{
				const float Along = FMath::Abs(i - Best) * CourseStep;
				// full ford over its length, easing back to the river's depth over the next 8 m
				FordWeight[i] = FMath::Max(FordWeight[i], 1.f - Smooth01((Along - HalfLen) / 800.f));
			}
		}
		for (int32 i = 0; i < N; ++i)
		{
			Depth[i] = FMath::Lerp(Depth[i], FMath::Min(S.FordDepth, Depth[i]), FordWeight[i]);
		}

		// nearest course segment per sample, then the bed and the banks
		TArray<float> Best;
		TArray<int32> BestSeg;
		TArray<float> BestT;
		Best.Init(BIG_NUMBER, T.NumX * T.NumY);
		BestSeg.Init(INDEX_NONE, T.NumX * T.NumY);
		BestT.Init(0.f, T.NumX * T.NumY);
		for (int32 i = 0; i + 1 < N; ++i)
		{
			const FVector2D A = River.Course[i], B = River.Course[i + 1];
			const float Reach = FMath::Max(River.Width[i], River.Width[i + 1]) * 0.5f + MaxBank;
			const FIntPoint Lo2 = NearestSample(T, FVector2D(FMath::Min(A.X, B.X) - Reach, FMath::Min(A.Y, B.Y) - Reach));
			const FIntPoint Hi2 = NearestSample(T, FVector2D(FMath::Max(A.X, B.X) + Reach, FMath::Max(A.Y, B.Y) + Reach));
			const FVector2D AB = B - A;
			const float Len2 = FMath::Max(AB.SizeSquared(), 1.f);
			for (int32 Y = Lo2.Y; Y <= Hi2.Y; ++Y)
			{
				for (int32 X = Lo2.X; X <= Hi2.X; ++X)
				{
					const FVector2D P = T.SampleLocal(X, Y);
					const float U = FMath::Clamp(FVector2D::DotProduct(P - A, AB) / Len2, 0.f, 1.f);
					const float D = FVector2D::Distance(P, A + AB * U);
					const int32 Index = T.Index(X, Y);
					if (D < Best[Index]) { Best[Index] = D; BestSeg[Index] = i; BestT[Index] = U; }
				}
			}
		}
		for (int32 Index = 0; Index < Best.Num(); ++Index)
		{
			const int32 i = BestSeg[Index];
			if (i == INDEX_NONE)
			{
				continue;
			}
			const float U = BestT[Index];
			const float Half = FMath::Lerp(River.Width[i], River.Width[i + 1], U) * 0.5f;
			const float Surface = FMath::Lerp(River.Surface[i], River.Surface[i + 1], U);
			const float Deep = FMath::Lerp(Depth[i], Depth[i + 1], U);
			const float Dist = Best[Index];
			// Beyond the outline (blended in over 6 m) the river runs in a gorge: deeper than wading across its whole
			// width (75 cm at the wall, then at most 70 cm deeper per sample) between banks too steep to climb, so no
			// one walks or wades out along it
			const float Gorge = T.EdgeDistance.IsValidIndex(Index) ? Smooth01(-T.EdgeDistance[Index] / 600.f) : 0.f;
			if (Dist < Half)
			{
				// the bed: deepest in the middle, rising smoothly to the edge
				const float Open = Deep * (1.f - Smooth01(Dist / Half));
				// never shallower than wading, right up to the wall, so no strip along it can be waded out
				const float Gorged = FMath::Max(S.WadeDepth + 15.f, FMath::Min(FMath::Max(Deep, S.WadeDepth + 60.f), (Half - Dist) * 0.35f));
				T.Height[Index] = Surface - FMath::Lerp(Open, Gorged, Gorge);
			}
			else if (Dist < Half + MaxBank)
			{
				T.Height[Index] = FMath::Min(T.Height[Index], Surface + (Dist - Half) * FMath::Lerp(S.BankSlope, 5.f, Gorge));
				// a Highland stream ends in a pool: around its end the ground rises to hold it (a tarn's lip), or the
				// valley falling on toward the start would let the water spill over the land beyond
				if (T.Biome == ENagaraBiome::Highland && i == N - 2 && U >= 1.f)
				{
					T.Height[Index] = FMath::Max(T.Height[Index], Surface + 40.f + (Dist - Half) * S.BankSlope * 0.5f);
				}
			}
			if (Dist < Half + MaxBank && T.Height[Index] < Surface)
			{
				T.WaterSurface[Index] = Surface;
			}
		}
	}

	// ---- the planned river (a land plan's River, GorgeLength, GorgeWallHeight)
	/** cm; the planned river's sideways swing at most */
	constexpr float PlannedMeanderAmplitude = 1500.f;
	/** cm; the planned river's widest point inside its gorge, so the walls stay close and the ledge reachable */
	constexpr float GorgeWidthCap = 1800.f;
	/** cm of course over which the width cap and the walls fade away after the gorge */
	constexpr float GorgeFade = 800.f;
	/** cm over which the gorge walls grow from nothing below the pool, so the pool itself stays open */
	constexpr float GorgeLeadIn = 1500.f;
	/** cm from the water's edge to the wall: the south bank's ledge (a walkable strip; the waterfall Spot and Approach lie on the open ground just beside it, downstream of the pool) and the north bank's */
	constexpr float GorgeSouthLedge = 700.f;
	constexpr float GorgeNorthLedge = 100.f;
	/** cm the wall rises over, from the ledge's edge to its full height */
	constexpr float GorgeWallRun = 600.f;
	/** cm of full-height wall before it falls back to the land, then the cm that fall takes */
	constexpr float GorgeWallTop = 800.f;
	constexpr float GorgeWallFall = 1400.f;
	/** cm; how far from the water's edge the walls reach (the bank cut's reach) */
	constexpr float GorgeReach = 3000.f;
	/** cm the ledge stands above the water */
	constexpr float GorgeLedgeHeight = 150.f;
	/** cm; the end pool's radius, and how deep its middle is */
	constexpr float EndPoolRadius = 3200.f;
	constexpr float EndPoolDepth = 250.f;
	/** cm; ground round the end pool is held above its water for this far past the rim */
	constexpr float EndPoolLip = 1200.f;

	/** Carves the plan's river: from the waterfall pool down a walled gorge, meandering, to a pool of its own. A planned world has
	 *  no other river and no lake. */
	void CarvePlannedRiver(FNagaraTerrain& T, FRandomStream& Rng)
	{
		const FNagaraLandPlan& Plan = T.Spec.Plan;
		TArray<FVector2D> Ctrl;
		for (const FVector2D& F : Plan.River)
		{
			Ctrl.Add(NagaraTerrain::PlanToLocal(T, F));
		}
		// a smooth line through the control points (Catmull-Rom), then points 400 cm apart
		TArray<FVector2D> Smooth;
		for (int32 s = 0; s + 1 < Ctrl.Num(); ++s)
		{
			const FVector2D P0 = Ctrl[FMath::Max(s - 1, 0)], P1 = Ctrl[s], P2 = Ctrl[s + 1], P3 = Ctrl[FMath::Min(s + 2, Ctrl.Num() - 1)];
			for (int32 k = 0; k < 40; ++k)
			{
				const float U = k / 40.f;
				Smooth.Add(0.5f * ((2.f * P1) + (-P0 + P2) * U + (2.f * P0 - 5.f * P1 + 4.f * P2 - P3) * (U * U) + (-P0 + 3.f * P1 - 3.f * P2 + P3) * (U * U * U)));
			}
		}
		Smooth.Add(Ctrl.Last());
		const TArray<FVector2D> Even = Resample(Smooth);
		const int32 N = Even.Num();
		// the meander: two sines, fading in below the gorge and out at the end pool, so the head and the end stay on their points
		FNagaraWaterBody& River = T.Water.AddDefaulted_GetRef();
		const float PhaseA = Rng.FRandRange(0.f, 2.f * PI);
		const float PhaseB = Rng.FRandRange(0.f, 2.f * PI);
		const float EndFade = EndPoolRadius + 1500.f;
		for (int32 i = 0; i < N; ++i)
		{
			const FVector2D Dir = (Even[FMath::Min(i + 1, N - 1)] - Even[FMath::Max(i - 1, 0)]).GetSafeNormal();
			const float Along = i * CourseStep;
			const float Fade = Smooth01((Along - Plan.GorgeLength) / 4000.f) * Smooth01((N - 1 - i) * CourseStep / EndFade);
			const float Swing = PlannedMeanderAmplitude * (0.75f * FMath::Sin(2.f * PI * Along / 15000.f + PhaseA) + 0.25f * FMath::Sin(2.f * PI * Along / 9000.f + PhaseB));
			River.Course.Add(Even[i] + FVector2D(-Dir.Y, Dir.X) * (Swing * Fade));
		}
		TArray<float> WidthCap;
		for (int32 i = 0; i < N; ++i)
		{
			WidthCap.Add(FMath::Lerp(GorgeWidthCap, 4000.f, Smooth01((i * CourseStep - Plan.GorgeLength) / 3000.f)));
		}

		// the bank cut round the head would eat the knoll's face behind the pool: what stands behind the head is put back
		const TArray<float> HeightBefore = T.Height;
		const TArray<float> WaterBefore = T.WaterSurface;
		const FVector2D Head = River.Course[0];
		const FVector2D HeadDir = (River.Course[1] - River.Course[0]).GetSafeNormal();
		CarveRiverCourse(T, Rng, River, &WidthCap, FMath::CeilToInt((Plan.GorgeLength + 1200.f) / CourseStep));
		{
			const float Reach = River.Width[0] * 0.5f + GorgeReach + T.Spec.CellSize * 2.f;
			const FIntPoint Lo = NearestSample(T, Head - FVector2D(Reach, Reach));
			const FIntPoint Hi = NearestSample(T, Head + FVector2D(Reach, Reach));
			for (int32 Y = Lo.Y; Y <= Hi.Y; ++Y)
			{
				for (int32 X = Lo.X; X <= Hi.X; ++X)
				{
					const FVector2D Rel = T.SampleLocal(X, Y) - Head;
					if (FVector2D::DotProduct(Rel, HeadDir) < 0.f && Rel.Size() < Reach)
					{
						T.Height[T.Index(X, Y)] = HeightBefore[T.Index(X, Y)];
						T.WaterSurface[T.Index(X, Y)] = WaterBefore[T.Index(X, Y)];
					}
				}
			}
		}

		// the gorge: both banks walled GorgeWallHeight above their ledges; the south ledge is wide enough to walk
		{
			const int32 LastSeg = FMath::Min(N - 2, FMath::CeilToInt((Plan.GorgeLength + GorgeFade) / CourseStep));
			TArray<float> Best;
			TArray<int32> BestSeg;
			TArray<float> BestT;
			Best.Init(BIG_NUMBER, T.NumX * T.NumY);
			BestSeg.Init(INDEX_NONE, T.NumX * T.NumY);
			BestT.Init(0.f, T.NumX * T.NumY);
			for (int32 i = 0; i <= LastSeg; ++i)
			{
				const FVector2D A = River.Course[i], B = River.Course[i + 1];
				const float Reach = FMath::Max(River.Width[i], River.Width[i + 1]) * 0.5f + GorgeReach;
				const FIntPoint Lo = NearestSample(T, FVector2D(FMath::Min(A.X, B.X) - Reach, FMath::Min(A.Y, B.Y) - Reach));
				const FIntPoint Hi = NearestSample(T, FVector2D(FMath::Max(A.X, B.X) + Reach, FMath::Max(A.Y, B.Y) + Reach));
				const FVector2D AB = B - A;
				const float Len2 = FMath::Max(AB.SizeSquared(), 1.f);
				for (int32 Y = Lo.Y; Y <= Hi.Y; ++Y)
				{
					for (int32 X = Lo.X; X <= Hi.X; ++X)
					{
						const FVector2D P = T.SampleLocal(X, Y);
						const float U = FMath::Clamp(FVector2D::DotProduct(P - A, AB) / Len2, 0.f, 1.f);
						const float D = FVector2D::Distance(P, A + AB * U);
						const int32 Index = T.Index(X, Y);
						if (D < Best[Index]) { Best[Index] = D; BestSeg[Index] = i; BestT[Index] = U; }
					}
				}
			}
			for (int32 Index = 0; Index < Best.Num(); ++Index)
			{
				const int32 i = BestSeg[Index];
				if (i == INDEX_NONE)
				{
					continue;
				}
				const float U = BestT[Index];
				const float Along = (i + U) * CourseStep;
				const float Weight = Smooth01(Along / GorgeLeadIn) * (1.f - Smooth01((Along - Plan.GorgeLength) / GorgeFade));
				const float Half = FMath::Lerp(River.Width[i], River.Width[i + 1], U) * 0.5f;
				const float Edge = Best[Index] - Half;
				if (Weight <= 0.f || Edge <= 0.f || (i == 0 && U <= 0.f))
				{
					continue;
				}
				// which bank: the south one is on the lower-Y side of the course
				const FVector2D Dir = (River.Course[i + 1] - River.Course[i]).GetSafeNormal();
				FVector2D South(-Dir.Y, Dir.X);
				South = South.Y > 0.f ? -South : South;
				const FVector2D Foot = FMath::Lerp(River.Course[i], River.Course[i + 1], U);
				const FVector2D Here = T.SampleLocal(Index % T.NumX, Index / T.NumX);
				const float LedgeEnd = FVector2D::DotProduct(Here - Foot, South) > 0.f ? GorgeSouthLedge : GorgeNorthLedge;
				const float Rise = Smooth01((Edge - LedgeEnd) / GorgeWallRun);
				const float Fall = 1.f - Smooth01((Edge - (LedgeEnd + GorgeWallRun + GorgeWallTop)) / GorgeWallFall);
				const float Surface = FMath::Lerp(River.Surface[i], River.Surface[i + 1], U);
				T.Height[Index] = FMath::Max(T.Height[Index], Surface + (GorgeLedgeHeight + Plan.GorgeWallHeight * Rise) * Fall * Weight);
			}
		}

		// the end pool: a bowl at the river's last point, its water at the river's last level, ringed by a low lip
		{
			const FVector2D C = River.Course.Last();
			const float Level = River.Surface.Last();
			const float PoolPhase = Rng.FRandRange(0.f, 2.f * PI);
			const float Reach = EndPoolRadius * 1.25f + EndPoolLip;
			const FIntPoint Lo = NearestSample(T, C - FVector2D(Reach, Reach));
			const FIntPoint Hi = NearestSample(T, C + FVector2D(Reach, Reach));
			for (int32 Y = Lo.Y; Y <= Hi.Y; ++Y)
			{
				for (int32 X = Lo.X; X <= Hi.X; ++X)
				{
					const FVector2D Rel = T.SampleLocal(X, Y) - C;
					const float Angle = FMath::Atan2(Rel.Y, Rel.X);
					const float Rim = EndPoolRadius * (1.f + 0.12f * FMath::Sin(Angle * 3.f + PoolPhase) + 0.06f * FMath::Cos(Angle * 5.f - PoolPhase));
					const float D = Rel.Size();
					const int32 Index = T.Index(X, Y);
					if (D < Rim)
					{
						T.Height[Index] = Level - 20.f - EndPoolDepth * (1.f - Smooth01(D / Rim));
						T.WaterSurface[Index] = Level;
					}
					else if (D < Rim + EndPoolLip && T.WaterSurface[Index] <= -BIG_NUMBER * 0.5f)
					{
						T.Height[Index] = FMath::Max(T.Height[Index], Level + 40.f + (D - Rim) * 0.15f);
					}
				}
			}
			FNagaraWaterBody& Pool = T.Water.AddDefaulted_GetRef();
			Pool.bLake = true;
			Pool.Course = { C };
			Pool.Width = { EndPoolRadius * 2.f };
			Pool.Surface = { Level };
		}
	}

	/** Cuts every river into the ground: a smooth bed under a surface that only ever falls, banks cut back at BankSlope */
	void CarveRivers(FNagaraTerrain& T, FRandomStream& Rng)
	{
		if (T.Spec.Plan.IsSet())
		{
			CarvePlannedRiver(T, Rng);
			return;
		}
		const FNagaraTerrainSpec& S = T.Spec;
		for (int32 r = 0; r < S.NumRivers; ++r)
		{
			FNagaraWaterBody& River = T.Water.AddDefaulted_GetRef();
			const float HalfY = T.SizeY * 0.5f;
			if (T.Biome == ENagaraBiome::Highland)
			{
				// Highland streams rise at the foot of the mountains in the far half of the valley (the land climbs
				// toward the pass), run down the valley and end in a pool about a third of the way along. The start
				// is the valley's low point: a stream running on to the near edge was drawn right past it, and one
				// cut out through the side mountains left water on the cliff faces.
				const float Side = (r % 2 == 0) ? 1.f : -1.f;
				const float StartY = T.Regions[T.StartRegion].Seed.Y;
				const float EndX = Rng.FRandRange(0.28f, 0.38f) * T.SizeX;
				// the source sits clear of the mountains' rise (their feet start up to about 150 m in and climb over 90 m)
				FVector2D From(Rng.FRandRange(0.6f, 0.8f) * T.SizeX, Side * (HalfY - 28000.f));
				// and inside the world's outline, clear of the bank beyond it
				for (int32 Step = 0; Step < 200 && NagaraTerrain::SampleEdgeDistance(T, From) < 6000.f; ++Step)
				{
					From.Y -= Side * 500.f;
				}
				const FVector2D To(EndX - 20000.f, (StartY > 0.f ? -1.f : 1.f) * Rng.FRandRange(0.1f, 0.35f) * HalfY);
				TraceRiver(T, Rng, From, To, EndX, T.SizeX, River, true);
			}
			else
			{
				// rivers cross the level from side to side, spread along it so they are crossed one after another
				const float Lo = 0.24f + 0.56f * r / FMath::Max(S.NumRivers, 1);
				const float Hi = Lo + 0.56f / FMath::Max(S.NumRivers, 1) - 0.06f;
				const bool bFromLeft = Rng.FRand() < 0.5f;
				const FVector2D From(Rng.FRandRange(Lo, Hi) * T.SizeX, bFromLeft ? -HalfY : HalfY);
				const FVector2D To(Rng.FRandRange(Lo, Hi) * T.SizeX, bFromLeft ? HalfY : -HalfY);
				TraceRiver(T, Rng, From, To, (Lo - 0.06f) * T.SizeX, (Hi + 0.06f) * T.SizeX, River);
			}

			CarveRiverCourse(T, Rng, River);
		}
	}

	/** Lakes fill low regions away from the rivers; their shores follow the ground, so no edge is straight */
	void AddLakes(FNagaraTerrain& T, FRandomStream& Rng)
	{
		if (T.Spec.Plan.IsSet())
		{
			return; // a planned world has the plan river and its end pool, no lakes
		}
		const FNagaraTerrainSpec& S = T.Spec;
		TArray<int32> Order;
		for (int32 r = 0; r < T.Regions.Num(); ++r)
		{
			if (r != T.StartRegion && r != T.GoalRegion)
			{
				Order.Add(r);
			}
		}
		Order.Sort([&](int32 A, int32 B) { return T.Regions[A].BaseHeight < T.Regions[B].BaseHeight; });
		int32 Made = 0;
		for (const int32 r : Order)
		{
			if (Made >= S.NumLakes)
			{
				break;
			}
			const FVector2D C = T.Regions[r].Seed;
			const float Radius = Rng.FRandRange(S.LakeRadiusMin, S.LakeRadiusMax);
			const float Reach = Radius * 1.4f;
			// clear of the start, the goal, the level's edge and every river
			bool bRoom = FVector2D::Distance(C, T.Regions[T.StartRegion].Seed) > Reach + S.WaterClearOfEnds
				&& FVector2D::Distance(C, T.Regions[T.GoalRegion].Seed) > Reach + S.WaterClearOfEnds
				&& C.X > Reach && C.X < T.SizeX - Reach && FMath::Abs(C.Y) < T.SizeY * 0.5f - Reach
				&& NagaraTerrain::SampleEdgeDistance(T, C) > Reach + 3000.f; // and inside the world's outline
			for (const FNagaraWaterBody& W : T.Water)
			{
				for (const FVector2D& P : W.Course)
				{
					bRoom &= FVector2D::Distance(P, C) > Reach + S.RiverWidthMax + 3000.f;
				}
			}
			if (!bRoom)
			{
				continue;
			}
			const FVector2D Off(Rng.FRandRange(-100.f, 100.f), Rng.FRandRange(-100.f, 100.f));
			auto Shape = [&](const FVector2D& P)
			{
				// distance from the centre measured against a wobbling radius
				const FVector2D D = P - C;
				const float Angle = FMath::Atan2(D.Y, D.X);
				const float R = Radius * (1.f + 0.28f * FMath::PerlinNoise2D(FVector2D(FMath::Cos(Angle), FMath::Sin(Angle)) * 1.8f + Off));
				return D.Size() / R;
			};
			// the surface sits just below the lowest point of a ring outside the shore, so the water cannot spill
			float Surface = BIG_NUMBER;
			for (float A = 0.f; A < 360.f; A += 5.f)
			{
				const FVector2D Dir(FMath::Cos(FMath::DegreesToRadians(A)), FMath::Sin(FMath::DegreesToRadians(A)));
				for (float Dist = Radius * 0.8f; Dist < Reach * 1.3f; Dist += 100.f)
				{
					if (Shape(C + Dir * Dist) >= 1.3f)
					{
						Surface = FMath::Min(Surface, NagaraTerrain::SampleHeight(T, C + Dir * Dist));
						break;
					}
				}
			}
			Surface -= 20.f;
			const FIntPoint Lo = NearestSample(T, C - FVector2D(Reach * 1.4f, Reach * 1.4f));
			const FIntPoint Hi = NearestSample(T, C + FVector2D(Reach * 1.4f, Reach * 1.4f));
			for (int32 Y = Lo.Y; Y <= Hi.Y; ++Y)
			{
				for (int32 X = Lo.X; X <= Hi.X; ++X)
				{
					const float D = Shape(T.SampleLocal(X, Y));
					if (D < 1.f)
					{
						const int32 Index = T.Index(X, Y);
						T.Height[Index] = FMath::Min(T.Height[Index], Surface - S.LakeDepth * (1.f - Smooth01(D)));
					}
				}
			}
			// the water is what can be reached from the middle below the surface, inside the ring
			TArray<FIntPoint> Stack = { NearestSample(T, C) };
			int32 Filled = 0;
			while (Stack.Num() > 0)
			{
				const FIntPoint P = Stack.Pop(EAllowShrinking::No);
				const int32 Index = T.Index(P.X, P.Y);
				if (T.WaterSurface[Index] > -BIG_NUMBER * 0.5f || T.Height[Index] >= Surface || Shape(T.SampleLocal(P.X, P.Y)) >= 1.3f)
				{
					continue;
				}
				T.WaterSurface[Index] = Surface;
				++Filled;
				for (const FIntPoint& Dd : { FIntPoint(1, 0), FIntPoint(-1, 0), FIntPoint(0, 1), FIntPoint(0, -1) })
				{
					if (T.IsInside(P.X + Dd.X, P.Y + Dd.Y)) { Stack.Add(P + Dd); }
				}
			}
			FNagaraWaterBody& Lake = T.Water.AddDefaulted_GetRef();
			Lake.bLake = true;
			Lake.Course = { C };
			Lake.Width = { Radius * 2.f };
			Lake.Surface = { Surface };
			++Made;
		}
	}
}

namespace
{
	/** Nearest water to P within Radius, sampled on rings; true if any is found */
	bool WaterNear(const FNagaraTerrain& T, const FVector2D& P, float Radius)
	{
		if (NagaraTerrain::SampleWaterDepth(T, P) > 0.f)
		{
			return true;
		}
		for (float R = 400.f; R <= Radius; R += 400.f)
		{
			const int32 Steps = FMath::Max(8, FMath::CeilToInt(2.f * PI * R / 400.f));
			for (int32 k = 0; k < Steps; ++k)
			{
				const float A = 2.f * PI * k / Steps;
				if (NagaraTerrain::SampleWaterDepth(T, P + FVector2D(FMath::Cos(A), FMath::Sin(A)) * R) > 0.f)
				{
					return true;
				}
			}
		}
		return false;
	}

	/** Highest minus lowest ground within Radius of P */
	float RiseNear(const FNagaraTerrain& T, const FVector2D& P, float Radius)
	{
		float Lo = NagaraTerrain::SampleHeight(T, P), Hi = Lo;
		for (float R = 600.f; R <= Radius; R += 600.f)
		{
			for (int32 k = 0; k < 12; ++k)
			{
				const float A = 2.f * PI * k / 12;
				const float H = NagaraTerrain::SampleHeight(T, P + FVector2D(FMath::Cos(A), FMath::Sin(A)) * R);
				Lo = FMath::Min(Lo, H);
				Hi = FMath::Max(Hi, H);
			}
		}
		return Hi - Lo;
	}

	/** A wall within 15 m of a pad whose foot lies 3 m or more below the pad: a drop beside the site (the validator's
	 *  rule, "site N by a wall") */
	bool DropBeside(const FNagaraTerrain& T, const FVector2D& P, float PadHeight)
	{
		const FNagaraTerrainSpec& S = T.Spec;
		for (int32 k = 0; k < 16; ++k)
		{
			const FVector2D Dir(FMath::Cos(2.f * PI * k / 16), FMath::Sin(2.f * PI * k / 16));
			for (float R = S.PadRadius; R <= S.PadRadius + 1500.f; R += 300.f)
			{
				const FVector2D Q = P + Dir * R;
				if (NagaraTerrain::ClassifyGround(T, Q) == NagaraTerrain::EGround::Wall && NagaraTerrain::SampleHeight(T, Q + Dir * 400.f) < PadHeight - 300.f)
				{
					return true;
				}
			}
		}
		return false;
	}

	void ApplyPad(FNagaraTerrain& T, FNagaraSite& Site);

	/** Flattens the ground under each pad to its median height, blending smoothly into the land around it */
	void ApplyPads(FNagaraTerrain& T)
	{
		for (FNagaraSite& Site : T.Sites)
		{
			ApplyPad(T, Site);
		}
	}

	/** Cutting pads can still leave a drop beside a site (a neighbour's pad, the knoll). Any such site, other than the
	 *  start and the goal, is moved to a clean spot of its own and given a fresh pad. */
	void MoveSitesOffDrops(FNagaraTerrain& T, FRandomStream& Rng)
	{
		const FNagaraTerrainSpec& S = T.Spec;
		const float Outer = S.PadRadius + S.PadBlend;
		for (int32 i = 0; i < T.Sites.Num(); ++i)
		{
			if (i == T.StartSite || i == T.GoalSite || !DropBeside(T, T.Sites[i].Local, T.Sites[i].Height))
			{
				continue;
			}
			for (int32 Try = 0; Try < 600; ++Try)
			{
				const float Edge = FMath::Max(Outer, S.SiteEdgeClear);
				const FVector2D P(Rng.FRandRange(Edge, T.SizeX - Edge), Rng.FRandRange(-T.SizeY * 0.5f + Edge, T.SizeY * 0.5f - Edge));
				bool bFree = true;
				for (int32 j = 0; j < T.Sites.Num() && bFree; ++j)
				{
					bFree = j == i || FVector2D::DistSquared(T.Sites[j].Local, P) >= FMath::Square(S.MinSiteSpacing);
				}
				if (!bFree || NearPlannedLandmark(T, P, true) || NagaraTerrain::SampleEdgeDistance(T, P) < Edge || RiseNear(T, P, Outer) > S.PadMaxRise || WaterNear(T, P, S.SiteWaterClear) || DropBeside(T, P, NagaraTerrain::SampleHeight(T, P) + S.PadMaxRise))
				{
					continue;
				}
				FNagaraSite& Site = T.Sites[i];
				Site.Local = P;
				Site.Region = NagaraTerrain::RegionAt(T, P);
				ApplyPad(T, Site);
				if (!DropBeside(T, Site.Local, Site.Height))
				{
					break;
				}
			}
		}
	}

	void ApplyPad(FNagaraTerrain& T, FNagaraSite& Site)
	{
		const FNagaraTerrainSpec& S = T.Spec;
		const float Outer = S.PadRadius + S.PadBlend;
		{
			const FIntPoint Lo = NearestSample(T, Site.Local - FVector2D(Outer, Outer));
			const FIntPoint Hi = NearestSample(T, Site.Local + FVector2D(Outer, Outer));
			TArray<float> Under;
			for (int32 Y = Lo.Y; Y <= Hi.Y; ++Y)
			{
				for (int32 X = Lo.X; X <= Hi.X; ++X)
				{
					if (FVector2D::Distance(T.SampleLocal(X, Y), Site.Local) <= S.PadRadius)
					{
						Under.Add(T.Height[T.Index(X, Y)]);
					}
				}
			}
			if (Under.Num() == 0)
			{
				return;
			}
			Under.Sort();
			Site.Height = Under[Under.Num() / 2];
			for (int32 Y = Lo.Y; Y <= Hi.Y; ++Y)
			{
				for (int32 X = Lo.X; X <= Hi.X; ++X)
				{
					const float D = FVector2D::Distance(T.SampleLocal(X, Y), Site.Local);
					if (D < Outer)
					{
						const int32 Index = T.Index(X, Y);
						// slightly larger than the pad, so its edge is flat too, then a smooth ease into the land
						const float W = Smooth01((D - S.PadRadius - 200.f) / (S.PadBlend - 200.f));
						T.Height[Index] = FMath::Lerp(Site.Height, T.Height[Index], W);
					}
				}
			}
		}
	}

	FNagaraChunk SiteRecord(const FNagaraTerrain& T, const FVector2D& P, ENagaraChunkType Type, FRandomStream& Rng)
	{
		FNagaraChunk C;
		C.Type = Type;
		C.Tier = 0;
		C.Distance = FMath::RoundToInt(P.X / T.Spec.SiteDistanceUnit);
		C.Difficulty = T.Regions[NagaraTerrain::RegionAt(T, P)].Difficulty;
		C.Variant = Rng.RandRange(0, 1023);
		C.bOnPath = false;
		return C;
	}

	/** Steepest fall away just beyond a pad's edge (degrees) that its blend does not steepen into a wall */
	constexpr float PadBlendFallDeg = 20.f;

	/** Scatters dry, gentle sites, then hands out kinds of content: the rarer ones first, by how far along they are */
	void PlaceSites(FNagaraTerrain& T, FRandomStream& Rng)
	{
		using C = ENagaraChunkType;
		const FNagaraTerrainSpec& S = T.Spec;
		T.Sites.Reset();
		auto Add = [&](const FVector2D& P, C Type)
		{
			FNagaraSite& Site = T.Sites.AddDefaulted_GetRef();
			Site.Local = P;
			Site.Region = NagaraTerrain::RegionAt(T, P);
			Site.Chunk = SiteRecord(T, P, Type, Rng);
			return T.Sites.Num() - 1;
		};
		T.StartSite = Add(T.Regions[T.StartRegion].Seed, C::Start);
		T.GoalSite = Add(T.Regions[T.GoalRegion].Seed, C::Goal);
		const FVector2D GoalAt = T.Regions[T.GoalRegion].Seed;
		const float Clear = S.SiteWaterClear;
		const float Outer = S.PadRadius + S.PadBlend;
		auto Fits = [&](const FVector2D& P)
		{
			// inside the world's outline, clear of the edge forest and the border wall
			const float Edge = FMath::Max(Outer, S.SiteEdgeClear);
			if (NagaraTerrain::SampleEdgeDistance(T, P) < Edge || NearPlannedLandmark(T, P, true))
			{
				return false;
			}
			for (const FNagaraSite& Other : T.Sites)
			{
				if (FVector2D::DistSquared(Other.Local, P) < FMath::Square(S.MinSiteSpacing))
				{
					return false;
				}
			}
			if (RiseNear(T, P, Outer) > S.PadMaxRise || WaterNear(T, P, Clear))
			{
				return false;
			}
			// never beside a drop: no wall within 15 m of the pad that falls away below it. The pad will be flattened
			// to its median height, which can stand up to half the allowed rise above the centre, so measure from there.
			const float Ground = NagaraTerrain::SampleHeight(T, P);
			const float Here = Ground + S.PadMaxRise;
			for (int32 k = 0; k < 16; ++k)
			{
				const FVector2D Dir(FMath::Cos(2.f * PI * k / 16), FMath::Sin(2.f * PI * k / 16));
				for (float R = S.PadRadius; R <= S.PadRadius + 1500.f; R += 300.f)
				{
					const FVector2D Q = P + Dir * R;
					const float Slope = NagaraTerrain::SlopeDegAt(T, Q);
					const float Foot = NagaraTerrain::SampleHeight(T, Q + Dir * 400.f);
					if (Slope >= S.MaxWalkSlopeDeg && Foot < Here - 300.f)
					{
						return false;
					}
					// The pad's blend steepens ground that already falls away beside it: a 20-degree fall just past the
					// pad's edge, 3 m below it, becomes a wall over 35 degrees once the pad is cut (hill flanks, banks)
					if (R <= S.PadRadius + S.PadBlend + 600.f && Slope >= PadBlendFallDeg && Foot < Ground - 300.f)
					{
						return false;
					}
				}
			}
			return true;
		};

		// the warden on the way into the goal: on the start side, within 150 m
		for (int32 Try = 0; Try < 400; ++Try)
		{
			const float A = FMath::DegreesToRadians(Rng.FRandRange(120.f, 240.f));
			const FVector2D P = GoalAt + FVector2D(FMath::Cos(A), FMath::Sin(A)) * Rng.FRandRange(S.MinSiteSpacing, 14000.f);
			if (Fits(P))
			{
				Add(P, C::Elite);
				break;
			}
		}

		// every other site: dart throwing, then kinds handed out
		const int32 Wanted = S.NumElite - 1 + S.NumSecret + S.NumPuzzle + S.NumCamp + S.NumTrapGround + S.NumCache + S.NumRuin + S.NumClearing;
		TArray<int32> Free;
		// about a third of the darts land beyond the outline, so half as many again are thrown as on the old rectangle
		for (int32 Try = 0; Try < 60000 && Free.Num() < Wanted; ++Try)
		{
			const FVector2D P(Rng.FRandRange(0.f, T.SizeX), Rng.FRandRange(-0.5f, 0.5f) * T.SizeY);
			if (Fits(P))
			{
				Free.Add(Add(P, C::Forest));
			}
		}
		const FVector2D StartAt = T.Regions[T.StartRegion].Seed;
		auto Take = [&](C Type, int32 Count, float MinSteps, float MinFrac = 0.f, float MaxFrac = 1.f)
		{
			// kinds that match their region come first (camps in camp country, ruins in ruined land), then any
			TArray<int32> Order = Free;
			for (int32 i = Order.Num() - 1; i > 0; --i)
			{
				Order.Swap(i, Rng.RandRange(0, i));
			}
			Order.StableSort([&](int32 A, int32 B) { return (T.Regions[T.Sites[A].Region].Type == Type) > (T.Regions[T.Sites[B].Region].Type == Type); });
			for (const int32 i : Order)
			{
				if (Count <= 0)
				{
					break;
				}
				FNagaraSite& Site = T.Sites[i];
				const float Frac = Site.Local.X / T.SizeX;
				if (FVector2D::Distance(Site.Local, StartAt) >= MinSteps * S.SiteDistanceUnit && Frac >= MinFrac && Frac <= MaxFrac)
				{
					Site.Chunk.Type = Type;
					Free.Remove(i);
					--Count;
				}
			}
			return Count;
		};
		// the other wardens spread along the level, as the old layout did
		for (int32 k = 0; k < S.NumElite - 1; ++k)
		{
			const float Lo = 0.3f + 0.2f * k;
			Take(C::Elite, 1, 4.f, FMath::Min(Lo, 0.8f), FMath::Min(Lo + 0.2f, 1.f));
		}
		Take(C::Secret, S.NumSecret, 4.f);
		Take(C::Puzzle, S.NumPuzzle, 4.f);
		Take(C::Camp, S.NumCamp, 3.f);
		Take(C::TrapGround, S.NumTrapGround, 2.f);
		Take(C::Cache, S.NumCache, 3.f);
		Take(C::Ruin, S.NumRuin, 2.f);
		Take(C::Clearing, S.NumClearing, 0.f);
		// any left over stay plain forest places; drop them so every site is one of the counted kinds
		for (int32 i = T.Sites.Num() - 1; i >= 0; --i)
		{
			if (T.Sites[i].Chunk.Type == C::Forest)
			{
				T.Sites.RemoveAt(i);
			}
		}
		for (int32 i = 0; i < T.Sites.Num(); ++i)
		{
			if (T.Sites[i].Chunk.Type == C::Start) { T.StartSite = i; }
			if (T.Sites[i].Chunk.Type == C::Goal) { T.GoalSite = i; }
		}
	}
}

namespace
{
	/** The level's biome overrides the matching numbers of the spec */
	FNagaraTerrainSpec ApplyProfile(const FNagaraTerrainSpec& In, const FNagaraBiomeProfile& P)
	{
		FNagaraTerrainSpec S = In;
		S.RegionHeightMin = P.HeightMin;
		S.RegionHeightMax = P.HeightMax;
		S.HillAmplitude = P.HillAmplitude;
		S.NumRivers = P.NumRivers;
		S.RiverWidthMin = P.RiverWidthMin;
		S.RiverWidthMax = P.RiverWidthMax;
		S.NumLakes = P.NumLakes;
		S.MinSiteSpacing = P.MinSiteSpacing;
		S.SiteWaterClear = P.SiteWaterClear;
		auto Scale = [&](int32 N, int32 Floor) { return FMath::Max(Floor, FMath::RoundToInt(N * P.SiteScale)); };
		S.NumElite = Scale(In.NumElite, 3);
		S.NumSecret = Scale(In.NumSecret, 3);
		S.NumPuzzle = Scale(In.NumPuzzle, 3);
		S.NumCamp = Scale(In.NumCamp, 1);
		S.NumTrapGround = Scale(In.NumTrapGround, 1);
		S.NumCache = Scale(In.NumCache, 1);
		S.NumRuin = Scale(In.NumRuin, 1);
		S.NumClearing = Scale(In.NumClearing, 1);
		return S;
	}

	/** 0 in this biome, toward 1 at the far end where the next biome begins, toward -1 at the start where the previous
	 *  one is carried in. The bands' inner edges are warped by noise, so the change is never a straight line. */
	void BuildBlend(FNagaraTerrain& T, FRandomStream& Rng)
	{
		T.BiomeBlend.Init(0.f, T.NumX * T.NumY);
		if (!T.NextBiome.IsSet() && !T.PrevBiome.IsSet())
		{
			return;
		}
		const FVector2D Off(Rng.FRandRange(-100.f, 100.f), Rng.FRandRange(-100.f, 100.f));
		for (int32 Y = 0; Y < T.NumY; ++Y)
		{
			const FVector2D P0 = T.SampleLocal(0, Y);
			// about 40 m of wobble on the band edge
			const float Warp = 4000.f * FMath::PerlinNoise2D(FVector2D(P0.Y / 15000.f, 0.5f) + Off) + 1500.f * FMath::PerlinNoise2D(FVector2D(P0.Y / 4000.f, 2.5f) + Off);
			for (int32 X = 0; X < T.NumX; ++X)
			{
				const float Lx = X * T.Spec.CellSize;
				float B = 0.f;
				if (T.NextBiome.IsSet())
				{
					// measured over whatever is left after the wobbled edge, so it is always exactly 1 at the far edge
					const float BandStart = T.SizeX - NagaraTerrain::BlendFar + Warp;
					B = Smooth01((Lx - BandStart) / FMath::Max(T.SizeX - BandStart, 1.f));
				}
				if (T.PrevBiome.IsSet() && B <= 0.f)
				{
					B = -(1.f - Smooth01(Lx / FMath::Max(NagaraTerrain::BlendNear + Warp * 0.5f, 1000.f)));
				}
				T.BiomeBlend[T.Index(X, Y)] = B;
			}
		}
	}

	/** Highland: the land falls away beyond the goal's pass, toward the wetlands of the next level */
	void DropPastGoal(FNagaraTerrain& T)
	{
		const float GoalX = T.Regions[T.GoalRegion].Seed.X;
		const float From = GoalX + 4000.f;
		if (From >= T.SizeX)
		{
			return;
		}
		for (int32 Y = 0; Y < T.NumY; ++Y)
		{
			for (int32 X = 0; X < T.NumX; ++X)
			{
				const float Lx = X * T.Spec.CellSize;
				if (Lx > From)
				{
					const int32 I = T.Index(X, Y);
					T.Height[I] -= (T.Height[I] - T.Spec.RegionHeightMin) * 0.5f * Smooth01((Lx - From) / (T.SizeX - From));
				}
			}
		}
	}

	/** The goal stands on a knoll 6-10 m above its surroundings, so its flame is seen from afar */
	void RaiseGoalKnoll(FNagaraTerrain& T, FRandomStream& Rng)
	{
		const FVector2D G = T.Regions[T.GoalRegion].Seed;
		const float Rise = Rng.FRandRange(600.f, 1000.f);
		const float Radius = 6000.f;
		const FIntPoint Lo = NearestSample(T, G - FVector2D(Radius, Radius));
		const FIntPoint Hi = NearestSample(T, G + FVector2D(Radius, Radius));
		for (int32 Y = Lo.Y; Y <= Hi.Y; ++Y)
		{
			for (int32 X = Lo.X; X <= Hi.X; ++X)
			{
				const float D = FVector2D::Distance(T.SampleLocal(X, Y), G);
				const int32 I = T.Index(X, Y);
				if (D < Radius && T.WaterSurface[I] <= -BIG_NUMBER * 0.5f)
				{
					T.Height[I] += Rise * (1.f - Smooth01((D - 1500.f) / (Radius - 1500.f)));
				}
			}
		}
	}
}

FNagaraTerrain NagaraTerrain::Generate(int32 Seed, int32 Level, const FNagaraTerrainSpec& InSpec)
{
	FNagaraTerrain T;
	T.Seed = Seed;
	T.Level = FMath::Max(Level, 1);
	T.Biome = NagaraBiome::ForLevel(T.Level);
	T.NextBiome = NagaraBiome::Next(T.Biome);
	T.PrevBiome = NagaraBiome::Previous(T.Level);
	const FNagaraTerrainSpec Spec = ApplyProfile(InSpec, NagaraBiome::Profile(T.Biome));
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
	FRandomStream BlendRng(Seed * 31 + T.Level * 7 + 11);
	BuildBlend(T, BlendRng);
	// the world's outline: an irregular playable area in place of the rectangle. It needs only the start and the goal,
	// and is drawn before the biome's landform so the Wetlands can set their water table from the playable land.
	FRandomStream OutlineRng(Seed * 61 + T.Level * 19 + 23);
	BuildOutline(T, OutlineRng);
	FRandomStream LandRng(Seed * 97 + T.Level * 13 + 17);
	if (T.Biome == ENagaraBiome::Highland)
	{
		ApplyHighland(T, LandRng);
	}
	else if (T.Biome == ENagaraBiome::Wetlands)
	{
		ApplyWetlands(T, LandRng);
	}
	if (NagaraBiome::Profile(T.Biome).Trend == ENagaraTrend::ClimbThenDrop)
	{
		DropPastGoal(T);
	}
	// the land beyond the world's outline closed off
	ShapeOutside(T);
	// triangle hills of three sizes on the playable land, before the water is cut through them
	FRandomStream HillRng(Seed * 71 + T.Level * 29 + 31);
	PlaceHills(T, HillRng);
	// rain erosion over the land and the hills, before the rivers and lakes are cut; water, the Wetlands table flats and
	// the ground round the start and the goal stay untouched. Its own stream, so the draws of the rivers and sites after
	// it are the same with or without it.
	if (!Spec.bNoErosion)
	{
		FRandomStream ErosionRng(Seed * 83 + T.Level * 37 + 41);
		Erode(T, ErosionRng, ErosionProtectMask(T));
	}

	CarveRivers(T, Rng);
	AddLakes(T, Rng);

	// Two passes of softening under the water only. Where two cuts meet (a bank over a bed, the level's edge) the
	// bed can step; this keeps every bed slope gentle without moving any shore.
	for (int32 Pass = 0; Pass < 2; ++Pass)
	{
		const TArray<float> Before = T.Height;
		for (int32 Y = 1; Y + 1 < T.NumY; ++Y)
		{
			for (int32 X = 1; X + 1 < T.NumX; ++X)
			{
				const int32 Index = T.Index(X, Y);
				// beyond the outline the water is left as cut: a gorge's bed is meant to stay deeper than wading
				if (T.WaterSurface[Index] <= -BIG_NUMBER * 0.5f || T.EdgeDistance[Index] < 0.f)
				{
					continue;
				}
				float Sum = 0.f;
				for (int32 DY = -1; DY <= 1; ++DY)
				{
					for (int32 DX = -1; DX <= 1; ++DX)
					{
						Sum += Before[T.Index(X + DX, Y + DY)];
					}
				}
				// never raised to or above the surface, so wet stays wet
				T.Height[Index] = FMath::Min(Sum / 9.f, T.WaterSurface[Index] - 2.f);
			}
		}
	}

	FRandomStream KnollRng(Seed * 53 + T.Level * 3 + 5);
	RaiseGoalKnoll(T, KnollRng);
	// pits the hero could drop into but not leave (among mountain crests, mostly) are filled to their rims; filling one
	// can leave a smaller one beside it, so repeat a few times
	for (int32 Pass = 0; Pass < 3; ++Pass)
	{
		FillTrapPockets(T);
	}
	// planned world: the gorge's small cut-off ledges are built into the wall round them
	NagaraTerrain::FillGorgeIslets(T);
	PlaceSites(T, Rng);
	ApplyPads(T);
	MoveSitesOffDrops(T, Rng);
	FRandomStream LandmarkRng(Seed * 97 + T.Level * 19 + 11);
	NagaraTerrain::BuildScenicLandmarks(T, LandmarkRng);
	// the open worlds' branching trails (nothing unless Spec.Trails.Seed is set); before the last pit filling, since
	// grading a trail into a hillside can leave a pit beside it
	NagaraTerrain::PlanTrailNetwork(T);
	// cutting pads and scenic pools can make a pit again: fill until the validator's own search finds none
	for (int32 Pass = 0; Pass < 6 && FindTrapPockets(T) > 0; ++Pass)
	{
		FillTrapPockets(T);
	}
	// the planned hill city's terraces: the last height pass, so beyond its blend band the land is exactly as without it
	NagaraTerrain::ApplyCityTerraces(T);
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

float NagaraTerrain::RestingHeight(const FNagaraTerrain& T, const FVector2D& Local, float Footprint)
{
	const float Centre = SampleHeight(T, Local);
	const float R = FMath::Max(Footprint, 0.f) * 0.5f;
	float Low = Centre;
	if (R > 0.f)
	{
		const FVector2D Offsets[4] = { FVector2D(R, 0.f), FVector2D(-R, 0.f), FVector2D(0.f, R), FVector2D(0.f, -R) };
		for (const FVector2D& O : Offsets)
		{
			Low = FMath::Min(Low, SampleHeight(T, Local + O));
		}
	}
	return FMath::Max(Low, Centre - 30.f);
}

bool NagaraTerrain::OnMap(const FNagaraTerrain& T, const FVector2D& Local)
{
	return T.NumX >= 2 && T.NumY >= 2 && Local.X >= 0.f && Local.X <= (T.NumX - 1) * T.Spec.CellSize
		&& FMath::Abs(Local.Y) <= T.SizeY * 0.5f;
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

float NagaraTerrain::SampleBiomeBlend(const FNagaraTerrain& T, const FVector2D& Local)
{
	if (T.BiomeBlend.Num() != T.NumX * T.NumY || T.NumX < 1)
	{
		return 0.f;
	}
	const int32 X = FMath::Clamp(FMath::RoundToInt(Local.X / T.Spec.CellSize), 0, T.NumX - 1);
	const int32 Y = FMath::Clamp(FMath::RoundToInt((Local.Y + T.SizeY * 0.5f) / T.Spec.CellSize), 0, T.NumY - 1);
	return T.BiomeBlend[T.Index(X, Y)];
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
