// NAGARA - map generation: triangle hills. Hills of three clearly different sizes, each an elongated cone along a
// crest with a steeper and a gentler side and a wobbled outline, so no two look alike. Their heights are added to the
// land, so hills that overlap stack into ridges. Large hills stand near the line from the start to the goal, so they
// hide the way ahead and the route bends round them.
// Design: Docs/Design/2026-11-14-handmade-pieces-map-design.md, sections 3.4 and 4. Starting values; tune against
// screenshots.

#include "NagaraTerrain.h"
#include "NagaraBiome.h"
#include "Math/RandomStream.h"

namespace
{
	/** Hills per 100 ha of playable land: small, medium, large */
	constexpr float HillsPer100Ha[3] = { 26.f, 9.f, 3.f };
	/** Height range of each size before the biome's HillScale (cm) */
	constexpr float HillHeightMin[3] = { 400.f, 1200.f, 2500.f };
	constexpr float HillHeightMax[3] = { 800.f, 2000.f, 4000.f };
	/** Steepest each side ends up (degrees), noise included: small and medium hills stay under 30 on every side; a large
	 *  hill has a wall up to 50 on one side and a side under 28 on the other that climbs it */
	constexpr float HillSteepMinDeg[3] = { 24.f, 24.f, 40.f };
	constexpr float HillSteepMaxDeg[3] = { 28.5f, 28.5f, 48.f };
	constexpr float HillGentleMinDeg[3] = { 14.f, 14.f, 18.f };
	constexpr float HillGentleMaxDeg[3] = { 21.f, 21.f, 26.f };
	/** Length over width */
	constexpr float HillElongMin = 1.3f;
	constexpr float HillElongMax = 2.0f;
	/** Noise on the radius, either way */
	constexpr float HillNoise = 0.15f;
	/** Share of the profile, at the top and at the foot, that is rounded off; the rest is a straight cone side */
	constexpr float HillRound = 0.2f;
	/** The profile's steepest rise over its average, and the most the outline's noise can steepen a side (a smaller
	 *  radius, and the wobble's own turn): the sides are sized so the steepest point keeps its limit */
	constexpr float HillProfilePeak = 1.f / (1.f - HillRound);
	constexpr float HillNoiseSteepen = 1.25f;
	/** Clear of the start and the goal (cm), and how near the start-goal line a large hill stands */
	constexpr float HillEndClear = 6000.f;
	constexpr float HillLargeNearLine = 15000.f;
	/** The screening hill ahead of the start: how much farther than its clear ground it may stand, and how far off the
	 *  line (cm) */
	constexpr float HillScreenSlack = 6000.f;
	constexpr float HillScreenSide = 3000.f;
	/** Same-size hills at least this many radii apart */
	constexpr float HillSpacing = 2.5f;

	/** The profile across the hill, 1 at the top (R = 0) to 0 at the foot (R = 1): a straight cone side between a
	 *  rounded top and a foot that eases into the land */
	float HillProfile(float R)
	{
		if (R >= 1.f)
		{
			return 0.f;
		}
		const float Tt = HillRound;
		float Integral;
		if (R < Tt)
		{
			Integral = R * R / (2.f * Tt);
		}
		else if (R <= 1.f - Tt)
		{
			Integral = Tt * 0.5f + (R - Tt);
		}
		else
		{
			Integral = (1.f - Tt) - FMath::Square(1.f - R) / (2.f * Tt);
		}
		return FMath::Max(0.f, 1.f - HillProfilePeak * Integral);
	}

	/** Builds a hill's shape: its sides sized from their slopes, its crest from its length over width */
	FNagaraHill MakeHill(FRandomStream& Rng, uint8 Size, float Scale, const FVector2D& Centre, float* OutSteepDeg = nullptr)
	{
		FNagaraHill H;
		H.Size = Size;
		H.Centre = Centre;
		const float Angle = Rng.FRandRange(0.f, 2.f * PI);
		H.Crest = FVector2D(FMath::Cos(Angle), FMath::Sin(Angle));
		H.Height = Rng.FRandRange(HillHeightMin[Size], HillHeightMax[Size]) * Scale;
		const float Rise = HillProfilePeak * HillNoiseSteepen * H.Height;
		const float Steep = Rng.FRandRange(HillSteepMinDeg[Size], HillSteepMaxDeg[Size]);
		if (OutSteepDeg) { *OutSteepDeg = Steep; }
		const float Gentle = Rng.FRandRange(HillGentleMinDeg[Size], HillGentleMaxDeg[Size]);
		H.SteepWidth = Rise / FMath::Tan(FMath::DegreesToRadians(Steep));
		H.GentleWidth = Rise / FMath::Tan(FMath::DegreesToRadians(Gentle));
		// never shorter along the crest than the gentle side's reach, so the ends of the crest are no steeper than it
		H.HalfLength = FMath::Max(0.5f * Rng.FRandRange(HillElongMin, HillElongMax) * (H.SteepWidth + H.GentleWidth), H.GentleWidth);
		H.NoisePhaseA = Rng.FRandRange(0.f, 2.f * PI);
		H.NoisePhaseB = Rng.FRandRange(0.f, 2.f * PI);
		H.Radius = (1.f + HillNoise) * FMath::Max(H.HalfLength, FMath::Max(H.SteepWidth, H.GentleWidth));
		return H;
	}

	/** Steepest the hill's own height gets on its steeper side (degrees), on a 2 m grid */
	float HillSteepSide(const FNagaraHill& H)
	{
		const FVector2D Across(-H.Crest.Y, H.Crest.X);
		const float D = 50.f;
		float Best = 0.f;
		for (float U = -H.Radius; U <= H.Radius; U += 200.f)
		{
			for (float V = 100.f; V <= H.SteepWidth * (1.f + HillNoise); V += 200.f)
			{
				const FVector2D P = H.Centre + H.Crest * U + Across * V;
				const float DX = (NagaraTerrain::HillHeightAt(H, P + FVector2D(D, 0.f)) - NagaraTerrain::HillHeightAt(H, P - FVector2D(D, 0.f))) / (2.f * D);
				const float DY = (NagaraTerrain::HillHeightAt(H, P + FVector2D(0.f, D)) - NagaraTerrain::HillHeightAt(H, P - FVector2D(0.f, D))) / (2.f * D);
				Best = FMath::Max(Best, DX * DX + DY * DY);
			}
		}
		return FMath::RadiansToDegrees(FMath::Atan(FMath::Sqrt(Best)));
	}

	/** A large hill's wall is sized with room for the noise, so it comes out gentler than meant: measure it and narrow
	 *  the wall until its steepest point is the slope it was given (twice, as the slope is nearly inverse to the width) */
	void HillTrueWall(FNagaraHill& H, float WantDeg)
	{
		for (int32 Pass = 0; Pass < 2; ++Pass)
		{
			const float Got = HillSteepSide(H);
			if (Got <= 1.f)
			{
				return;
			}
			const float Fit = FMath::Tan(FMath::DegreesToRadians(Got)) / FMath::Tan(FMath::DegreesToRadians(WantDeg));
			// never wider than the hill's other reaches, so its radius still holds all of it
			H.SteepWidth = FMath::Min(H.SteepWidth * Fit, FMath::Max(H.HalfLength, H.GentleWidth));
		}
	}

	/** Index range of samples a disc covers */
	void HillBox(const FNagaraTerrain& T, const FVector2D& C, float R, FIntPoint& Lo, FIntPoint& Hi)
	{
		const float Half = T.SizeY * 0.5f;
		Lo = FIntPoint(FMath::Clamp(FMath::FloorToInt((C.X - R) / T.Spec.CellSize), 0, T.NumX - 1), FMath::Clamp(FMath::FloorToInt((C.Y - R + Half) / T.Spec.CellSize), 0, T.NumY - 1));
		Hi = FIntPoint(FMath::Clamp(FMath::CeilToInt((C.X + R) / T.Spec.CellSize), 0, T.NumX - 1), FMath::Clamp(FMath::CeilToInt((C.Y + R + Half) / T.Spec.CellSize), 0, T.NumY - 1));
	}
}

float NagaraTerrain::HillHeightAt(const FNagaraHill& H, const FVector2D& Local)
{
	const FVector2D D = Local - H.Centre;
	if (D.SizeSquared() >= FMath::Square(H.Radius) || H.HalfLength <= 0.f)
	{
		return 0.f;
	}
	const FVector2D Across(-H.Crest.Y, H.Crest.X);
	const float U = FVector2D::DotProduct(D, H.Crest) / H.HalfLength;
	const float Vc = FVector2D::DotProduct(D, Across);
	const float V = Vc / (Vc > 0.f ? H.SteepWidth : H.GentleWidth);
	const float Rho = FMath::Sqrt(U * U + V * V);
	// two slow waves round the outline: the hill's foot pushed out or in by up to 15%
	const float Theta = FMath::Atan2(V, U);
	const float Noise = HillNoise * (0.55f * FMath::Sin(2.f * Theta + H.NoisePhaseA) + 0.45f * FMath::Sin(3.f * Theta + H.NoisePhaseB));
	return H.Height * HillProfile(Rho / (1.f + Noise));
}

void NagaraTerrain::PlaceHills(FNagaraTerrain& T, FRandomStream& Rng)
{
	T.Hills.Reset();
	if (T.Spec.bNoHills || T.EdgeDistance.Num() != T.NumX * T.NumY || !T.Regions.IsValidIndex(T.StartRegion) || !T.Regions.IsValidIndex(T.GoalRegion))
	{
		return;
	}
	const float Scale = NagaraBiome::Profile(T.Biome).HillScale;
	const bool bWetlands = T.Biome == ENagaraBiome::Wetlands;
	// the sites of the start and the goal are put at their regions' seeds later
	const FVector2D StartAt = T.Regions[T.StartRegion].Seed;
	const FVector2D GoalAt = T.Regions[T.GoalRegion].Seed;
	int32 Inside = 0;
	for (const float E : T.EdgeDistance)
	{
		Inside += E > 0.f ? 1 : 0;
	}
	const float Hectares = Inside * FMath::Square(T.Spec.CellSize) / 1.0e8f;

	// large first (they claim the line ahead), then medium, then small among them
	for (int32 Size = 2; Size >= 0; --Size)
	{
		if (bWetlands && Size > 0)
		{
			continue;
		}
		const int32 Wanted = FMath::RoundToInt(HillsPer100Ha[Size] * Hectares / 100.f);
		int32 Placed = 0;
		if (Size == 2 && Wanted > 0)
		{
			// One large hill always screens the way ahead of the start: on the start-goal line, just past the start's
			// clear ground, its crest across the view and its wall facing the start, so the face the start sees is short
			// and the land behind it lies in its shadow.
			const FVector2D Dir = (GoalAt - StartAt).GetSafeNormal();
			for (int32 Try = 0; Try < 200; ++Try)
			{
				float WallDeg = 0.f;
				FNagaraHill H = MakeHill(Rng, 2, Scale, StartAt, &WallDeg);
				H.Crest = FVector2D(-Dir.Y, Dir.X); // steep side (+90 degrees from the crest) toward the start
				H.Centre = StartAt + Dir * (HillEndClear + H.Radius + Rng.FRandRange(0.f, HillScreenSlack)) + FVector2D(-Dir.Y, Dir.X) * Rng.FRandRange(-HillScreenSide, HillScreenSide);
				if (NagaraTerrain::SampleEdgeDistance(T, H.Centre) >= H.Radius && FVector2D::Distance(H.Centre, GoalAt) >= HillEndClear + H.Radius)
				{
					HillTrueWall(H, WallDeg);
					H.bScreen = true;
					T.Hills.Add(H);
					++Placed;
					break;
				}
			}
		}
		for (int32 Try = 0; Try < Wanted * 300 && Placed < Wanted; ++Try)
		{
			FVector2D C;
			if (Size == 2)
			{
				// near the straight line from the start to the goal
				const FVector2D Along = GoalAt - StartAt;
				const FVector2D Side = FVector2D(-Along.Y, Along.X).GetSafeNormal();
				C = StartAt + Along * Rng.FRandRange(0.f, 1.f) + Side * Rng.FRandRange(-HillLargeNearLine, HillLargeNearLine);
			}
			else
			{
				C = FVector2D(Rng.FRandRange(0.f, T.SizeX), Rng.FRandRange(-0.5f, 0.5f) * T.SizeY);
			}
			float WallDeg = 0.f;
			FNagaraHill H = MakeHill(Rng, uint8(Size), Scale, C, &WallDeg);
			if (FMath::Min(FVector2D::Distance(C, StartAt), FVector2D::Distance(C, GoalAt)) < HillEndClear + H.Radius)
			{
				continue;
			}
			if (NagaraTerrain::SampleEdgeDistance(T, C) < H.Radius)
			{
				continue;
			}
			// Wetlands: a hill rises out of a pool, so it is an island
			if (bWetlands && NagaraTerrain::SampleWaterDepth(T, C) <= 0.f)
			{
				continue;
			}
			bool bFree = true;
			for (const FNagaraHill& Other : T.Hills)
			{
				if (Other.Size == H.Size && FVector2D::Distance(Other.Centre, C) < HillSpacing * FMath::Max(Other.Radius, H.Radius))
				{
					bFree = false;
					break;
				}
			}
			if (!bFree)
			{
				continue;
			}
			if (Size == 2)
			{
				HillTrueWall(H, WallDeg);
			}
			T.Hills.Add(H);
			++Placed;
		}
	}

	// heights added, not maxed, so overlapping hills stack into ridges
	for (const FNagaraHill& H : T.Hills)
	{
		FIntPoint Lo, Hi;
		HillBox(T, H.Centre, H.Radius, Lo, Hi);
		for (int32 Y = Lo.Y; Y <= Hi.Y; ++Y)
		{
			for (int32 X = Lo.X; X <= Hi.X; ++X)
			{
				const float Add = NagaraTerrain::HillHeightAt(H, T.SampleLocal(X, Y));
				if (Add <= 0.f)
				{
					continue;
				}
				const int32 I = T.Index(X, Y);
				T.Height[I] += Add;
				// Wetlands: a hill that rises out of the water table is an island, dry ground
				if (T.WaterSurface[I] > -BIG_NUMBER * 0.5f && T.Height[I] >= T.WaterSurface[I])
				{
					T.WaterSurface[I] = -BIG_NUMBER;
				}
			}
		}
	}
}
