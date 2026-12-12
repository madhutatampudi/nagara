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
	FVector2D D = Local - H.Centre;
	if (D.SizeSquared() >= FMath::Square(H.Radius) || H.HalfLength <= 0.f)
	{
		return 0.f;
	}
	if (H.FlatTopRadius > 0.f)
	{
		// the level top: the sides start where it ends, so the point is measured from the top's rim
		const float Dist = D.Size();
		D = Dist <= H.FlatTopRadius ? FVector2D::ZeroVector : D * ((Dist - H.FlatTopRadius) / Dist);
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
	if (T.Spec.Plan.IsSet())
	{
		PlacePlannedLandforms(T, Rng);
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

// ---- the plan's landforms (Task 3 of the highland land plan): ridges, knolls, hilltops, hollows, noise-gated bumps

namespace
{
	/** A ridge has 3 to 6 hills, each spaced 0.6 to 0.9 of its reach from the last; their heights vary this much (+-30%),
	 *  the tallest off-centre */
	constexpr int32 PlanRidgeHillsMin = 3;
	constexpr int32 PlanRidgeHillsMax = 6;
	constexpr float PlanRidgeSpacingMin = 0.6f;
	constexpr float PlanRidgeSpacingMax = 0.9f;
	constexpr float PlanRidgeHeightVary = 0.3f;
	/** Where along a ridge (0..1, or its mirror) the tallest hill stands */
	constexpr float PlanRidgePeakMin = 0.25f;
	constexpr float PlanRidgePeakMax = 0.4f;
	/** A knoll's wall is 40-48 degrees; the side opposite it is under 28 (steepest point, degrees), aimed at 22-26 */
	constexpr float PlanKnollWallMinDeg = 43.f;
	constexpr float PlanKnollWallMaxDeg = 47.f;
	constexpr float PlanKnollGentleMinDeg = 22.f;
	constexpr float PlanKnollGentleMaxDeg = 26.f;
	/** A hilltop is under 21 degrees on every side (steepest point), aimed at 17-19 */
	constexpr float PlanTopMinDeg = 17.f;
	constexpr float PlanTopMaxDeg = 19.f;
	/** Past a level top's rim the land under the hill is eased onto the top's level over this distance (cm) */
	constexpr float PlanFlatBlend = 2000.f;
	/** A planned hill's slope is measured on a 2 m grid, by central differences over 1 m (cm) */
	constexpr float PlanSlopeStep = 200.f;
	constexpr float PlanSlopeDelta = 50.f;

	/** True when the hill rises anywhere on the disc (centre C, radius R): checked at the centre and on two rings */
	bool PlanFootprintTouches(const FNagaraHill& Hill, const FVector2D& C, float R)
	{
		if (FVector2D::Distance(C, Hill.Centre) >= Hill.Radius + R)
		{
			return false;
		}
		if (NagaraTerrain::HillHeightAt(Hill, C) > 0.f)
		{
			return true;
		}
		for (int32 Ring = 1; Ring <= 2; ++Ring)
		{
			for (int32 i = 0; i < 16; ++i)
			{
				const float A = 2.f * PI * i / 16.f;
				if (NagaraTerrain::HillHeightAt(Hill, C + FVector2D(FMath::Cos(A), FMath::Sin(A)) * (R * Ring * 0.5f)) > 0.f)
				{
					return true;
				}
			}
		}
		return false;
	}

	float PlanSmooth(float X)
	{
		const float C = FMath::Clamp(X, 0.f, 1.f);
		return C * C * (3.f - 2.f * C);
	}

	/** The hill's reach from its centre, noise and level top included */
	void PlanUpdateRadius(FNagaraHill& H)
	{
		H.HalfLength = FMath::Max(H.HalfLength, FMath::Max(H.GentleWidth, 1.f));
		H.Radius = (1.f + HillNoise) * FMath::Max(H.HalfLength, FMath::Max(H.SteepWidth, H.GentleWidth)) + H.FlatTopRadius;
	}

	/** Steepest slope (degrees) on the steeper side (left of the crest) and on the other side, over the whole hill */
	void PlanMeasureSlopes(const FNagaraHill& H, float& OutSteep, float& OutGentle)
	{
		const FVector2D Across(-H.Crest.Y, H.Crest.X);
		float BestSteep = 0.f, BestGentle = 0.f;
		for (float X = -H.Radius; X <= H.Radius; X += PlanSlopeStep)
		{
			for (float Y = -H.Radius; Y <= H.Radius; Y += PlanSlopeStep)
			{
				const FVector2D P = H.Centre + FVector2D(X, Y);
				const float DX = (NagaraTerrain::HillHeightAt(H, P + FVector2D(PlanSlopeDelta, 0.f)) - NagaraTerrain::HillHeightAt(H, P - FVector2D(PlanSlopeDelta, 0.f))) / (2.f * PlanSlopeDelta);
				const float DY = (NagaraTerrain::HillHeightAt(H, P + FVector2D(0.f, PlanSlopeDelta)) - NagaraTerrain::HillHeightAt(H, P - FVector2D(0.f, PlanSlopeDelta))) / (2.f * PlanSlopeDelta);
				const float Slope2 = DX * DX + DY * DY;
				float& Best = FVector2D::DotProduct(P - H.Centre, Across) > 0.f ? BestSteep : BestGentle;
				Best = FMath::Max(Best, Slope2);
			}
		}
		OutSteep = FMath::RadiansToDegrees(FMath::Atan(FMath::Sqrt(BestSteep)));
		OutGentle = FMath::RadiansToDegrees(FMath::Atan(FMath::Sqrt(BestGentle)));
	}

	/** Sets the two sides' widths from the slopes wanted and the height, then narrows or widens each until the
	 *  steepest measured point of its side is the slope wanted (the width is nearly inverse to the slope). MinReach is
	 *  the least the gentler side reaches (cm): a wide, low hill is never narrower than the plan drew it. */
	void PlanFitSides(FNagaraHill& H, float WantSteepDeg, float WantGentleDeg, float MinReach)
	{
		const float Rise = HillProfilePeak * HillNoiseSteepen * H.Height;
		H.SteepWidth = Rise / FMath::Tan(FMath::DegreesToRadians(WantSteepDeg));
		H.GentleWidth = Rise / FMath::Tan(FMath::DegreesToRadians(WantGentleDeg));
		H.HalfLength = FMath::Max(0.5f * 1.6f * (H.SteepWidth + H.GentleWidth), H.GentleWidth);
		for (int32 Pass = 0; Pass < 4; ++Pass)
		{
			PlanUpdateRadius(H);
			float Steep = 0.f, Gentle = 0.f;
			PlanMeasureSlopes(H, Steep, Gentle);
			if (Steep > 1.f)
			{
				H.SteepWidth *= FMath::Tan(FMath::DegreesToRadians(Steep)) / FMath::Tan(FMath::DegreesToRadians(WantSteepDeg));
			}
			if (Gentle > 1.f)
			{
				H.GentleWidth *= FMath::Tan(FMath::DegreesToRadians(Gentle)) / FMath::Tan(FMath::DegreesToRadians(WantGentleDeg));
			}
		}
		const float Least = MinReach / (1.f + HillNoise);
		// (the steeper side is left as fitted: its slope is a rule, the plan's radius is not)
		H.GentleWidth = FMath::Max(H.GentleWidth, Least);
		PlanUpdateRadius(H);
	}

	/** Adds one planned hill to the land. A level top is made exactly level: its level is the land's mean under it plus
	 *  the hill's height, and the land round it is eased onto that over PlanFlatBlend. */
	void PlanAddHill(FNagaraTerrain& T, const FNagaraHill& H)
	{
		FIntPoint Lo, Hi;
		HillBox(T, H.Centre, H.Radius, Lo, Hi);
		float Level = 0.f;
		if (H.FlatTopRadius > 0.f)
		{
			float Sum = 0.f;
			int32 Count = 0;
			for (int32 Y = Lo.Y; Y <= Hi.Y; ++Y)
			{
				for (int32 X = Lo.X; X <= Hi.X; ++X)
				{
					if (FVector2D::DistSquared(T.SampleLocal(X, Y), H.Centre) <= FMath::Square(H.FlatTopRadius))
					{
						Sum += T.Height[T.Index(X, Y)];
						++Count;
					}
				}
			}
			const int32 CX = FMath::Clamp(FMath::RoundToInt(H.Centre.X / T.Spec.CellSize), 0, T.NumX - 1);
			const int32 CY = FMath::Clamp(FMath::RoundToInt((H.Centre.Y + T.SizeY * 0.5f) / T.Spec.CellSize), 0, T.NumY - 1);
			Level = (Count > 0 ? Sum / Count : T.Height[T.Index(CX, CY)]) + H.Height;
		}
		for (int32 Y = Lo.Y; Y <= Hi.Y; ++Y)
		{
			for (int32 X = Lo.X; X <= Hi.X; ++X)
			{
				const FVector2D P = T.SampleLocal(X, Y);
				const float Add = NagaraTerrain::HillHeightAt(H, P);
				if (Add <= 0.f)
				{
					continue;
				}
				const int32 I = T.Index(X, Y);
				float Result = T.Height[I] + Add;
				if (H.FlatTopRadius > 0.f)
				{
					const float Dist = float(FVector2D::Distance(P, H.Centre));
					const float W = 1.f - PlanSmooth((Dist - H.FlatTopRadius) / PlanFlatBlend);
					Result += W * (Level - (T.Height[I] + H.Height));
				}
				T.Height[I] = Result;
			}
		}
	}
	/** A natural rocky spine (Docs/Plans/2026-12-10-world1-lively-land-plan.md, task 1). The crest follows the plan's line but
	 *  wanders sideways, its height rises and dips (the dips are saddles, at most about 25 degrees to cross), its width varies,
	 *  and a ridged-noise crest makes it jagged (about 25% of the height near the top). Side spurs leave the crest at 55-75
	 *  degrees, lower and narrower, and die out downhill. Everything is added to the land as the highest of its strips. */
	struct FSpineStrip
	{
		TArray<FVector2D> Pts;   // dense, every SpineStep cm
		float Width = 0.f;
		float Height = 0.f;
		bool bSpur = false;
		TArray<float> Mult;      // 0..1 along the strip, per point
		TArray<float> WidthMul;  // per point
	};
	constexpr float SpineStep = 400.f;

	void PlanAddSpine(FNagaraTerrain& T, FRandomStream& Rng, const TArray<FVector2D>& Line, const FNagaraPlannedLandform& L, TArray<TPair<FVector2D, float>>& Discs)
	{
		const float W = L.Radius;
		const FVector2D NoiseAt(Rng.FRandRange(-100.f, 100.f), Rng.FRandRange(-100.f, 100.f));
		auto Noise = [&NoiseAt](float A, float B) { return FMath::PerlinNoise2D(FVector2D(A, B) + NoiseAt); };

		// dense polyline of the plan's line
		TArray<FVector2D> Base;
		TArray<FVector2D> Tan;
		float Length = 0.f;
		for (int32 i = 0; i + 1 < Line.Num(); ++i)
		{
			const float Seg = float(FVector2D::Distance(Line[i], Line[i + 1]));
			const FVector2D Dir = (Line[i + 1] - Line[i]).GetSafeNormal();
			for (float D = 0.f; D < Seg; D += SpineStep)
			{
				Base.Add(Line[i] + Dir * D);
				Tan.Add(Dir);
			}
			Length += Seg;
		}
		Base.Add(Line.Last());
		Tan.Add(FVector2D(Tan.Last()));
		const int32 N = Base.Num();

		FSpineStrip Main;
		Main.Width = W;
		Main.Height = L.Height;
		const int32 Saddles = FMath::Max(1, FMath::RoundToInt(Length / 9000.f));
		TArray<float> SaddleAt;
		for (int32 k = 0; k < Saddles; ++k)
		{
			SaddleAt.Add(Length * (k + 0.5f + Rng.FRandRange(-0.25f, 0.25f)) / Saddles);
		}
		for (int32 i = 0; i < N; ++i)
		{
			const float S = i * SpineStep;
			const FVector2D Side(-Tan[i].Y, Tan[i].X);
			Main.Pts.Add(Base[i] + Side * (0.45f * W * Noise(S / 7000.f, 3.1f)));
			float M = 0.78f + 0.3f * Noise(S / 4500.f, 7.7f);
			for (const float Sa : SaddleAt)
			{
				M *= 1.f - 0.62f * (1.f - PlanSmooth(FMath::Abs(S - Sa) / 1700.f));
			}
			const float EndFade = 0.25f + 0.75f * PlanSmooth(FMath::Min(S, Length - S) / (0.15f * Length));
			Main.Mult.Add(FMath::Clamp(M, 0.f, 1.f) * EndFade);
			Main.WidthMul.Add(0.8f + 0.4f * (0.5f + 0.5f * Noise(S / 5200.f, 11.3f)));
		}
		TArray<FSpineStrip> Strips;
		Strips.Add(Main);

		// side spurs, alternating sides, one about every 70 m of crest
		const int32 Spurs = FMath::Max(1, FMath::RoundToInt(Length / 7000.f));
		for (int32 k = 0; k < Spurs; ++k)
		{
			const float S = Length * (k + 0.5f + Rng.FRandRange(-0.3f, 0.3f)) / Spurs;
			const int32 I = FMath::Clamp(FMath::RoundToInt(S / SpineStep), 1, N - 2);
			const float Sign = (k % 2 == 0) ? 1.f : -1.f;
			const float Turn = FMath::DegreesToRadians(Sign * Rng.FRandRange(55.f, 75.f));
			FVector2D Dir = Tan[I].GetRotated(FMath::RadiansToDegrees(Turn));
			const float SpurLen = Rng.FRandRange(3000.f, 6500.f);
			FSpineStrip Spur;
			Spur.bSpur = true;
			Spur.Width = W * Rng.FRandRange(0.45f, 0.6f);
			Spur.Height = L.Height * Rng.FRandRange(0.55f, 0.75f) * (0.5f + 0.5f * Main.Mult[I]);
			FVector2D P = Main.Pts[I];
			const int32 Steps = FMath::Max(2, FMath::RoundToInt(SpurLen / SpineStep));
			for (int32 n = 0; n <= Steps; ++n)
			{
				const float U = float(n) / Steps;
				Spur.Pts.Add(P);
				Spur.Mult.Add(1.f - PlanSmooth(U));
				Spur.WidthMul.Add(1.f - 0.35f * U);
				// the spur curls a little as it runs out
				Dir = Dir.GetRotated(Sign * 2.f * Noise(P.X / 3000.f, P.Y / 3000.f));
				P += Dir * SpineStep;
			}
			Strips.Add(Spur);
		}

		// per cell: the highest strip's rise, then added once
		TArray<float> Add;
		Add.Init(0.f, T.NumX * T.NumY);
		for (const FSpineStrip& St : Strips)
		{
			float MinX = BIG_NUMBER, MaxX = -BIG_NUMBER, MinY = BIG_NUMBER, MaxY = -BIG_NUMBER;
			for (const FVector2D& P : St.Pts)
			{
				MinX = FMath::Min(MinX, P.X); MaxX = FMath::Max(MaxX, P.X);
				MinY = FMath::Min(MinY, P.Y); MaxY = FMath::Max(MaxY, P.Y);
			}
			const float Reach = St.Width * 1.3f;
			FIntPoint Lo, Hi;
			HillBox(T, FVector2D((MinX + MaxX) * 0.5f, (MinY + MaxY) * 0.5f), 0.5f * FMath::Max(MaxX - MinX, MaxY - MinY) * 1.5f + Reach, Lo, Hi);
			for (int32 Y = Lo.Y; Y <= Hi.Y; ++Y)
			{
				for (int32 X = Lo.X; X <= Hi.X; ++X)
				{
					const FVector2D C = T.SampleLocal(X, Y);
					float Best = BIG_NUMBER;
					int32 BestI = 0;
					for (int32 i = 0; i + 1 < St.Pts.Num(); ++i)
					{
						const FVector2D Q = FMath::ClosestPointOnSegment2D(C, St.Pts[i], St.Pts[i + 1]);
						const float D = float(FVector2D::Distance(C, Q));
						if (D < Best) { Best = D; BestI = i; }
					}
					const float Width = St.Width * St.WidthMul[BestI];
					if (Best >= Width) { continue; }
					const float Prof = 1.f - PlanSmooth(Best / Width);
					// jagged crest: two octaves of ridged noise, strongest near the top
					const float R1 = 1.f - FMath::Abs(Noise(C.X / 2200.f, C.Y / 2200.f));
					const float R2 = 1.f - FMath::Abs(Noise(C.X / 900.f + 40.f, C.Y / 900.f + 40.f));
					const float Ridged = FMath::Clamp(((0.65f * R1 + 0.35f * R2) - 0.4f) / 0.6f, 0.f, 1.f);
					const float Jag = 1.f - 0.35f * (1.f - Ridged) * Prof;
					const float V = St.Height * St.Mult[BestI] * Prof * Jag;
					float& A = Add[T.Index(X, Y)];
					A = FMath::Max(A, V);
				}
			}
			for (int32 i = 0; i < St.Pts.Num(); i += 3)
			{
				Discs.Add(TPair<FVector2D, float>(St.Pts[i], 0.4f * St.Width));
			}
		}
		for (int32 I = 0; I < Add.Num(); ++I)
		{
			T.Height[I] += Add[I];
		}
	}

	/** Natural relief over the whole playable land (Docs/Plans/2026-12-10-world1-lively-land-plan.md, task 4). Rolling hills (domain
	 *  warped, 7-22 m high, 80-250 m across), knolls, dry gullies that run across the slope toward the river, rock steps and
	 *  broken ground (1-2 m). Added to the land before erosion and the water, and kept off the ground that must stay as designed:
	 *  the start and the goal, every disc (hollows, landmarks), the river's banks, the city band and the outline's edge. No berms
	 *  along trails: the trails are graded into this land afterwards. Plan.ReliefScale 0 turns it off. */
	void PlanAddRelief(FNagaraTerrain& T, FRandomStream& Rng, const TArray<TPair<FVector2D, float>>& Discs, const FVector2D& StartAt, const FVector2D& GoalAt)
	{
		const FNagaraLandPlan& Plan = T.Spec.Plan;
		const float K = Plan.ReliefScale;
		FVector2D O[13];
		for (FVector2D& V : O)
		{
			V = FVector2D(Rng.FRandRange(-100.f, 100.f), Rng.FRandRange(-100.f, 100.f));
		}
		if (K <= 0.f)
		{
			return;
		}
		TArray<FVector2D> River;
		TArray<float> RiverAt; // cm along the river at each point
		float RiverLen = 0.f;
		for (const FVector2D& F : Plan.River)
		{
			if (River.Num() > 0)
			{
				RiverLen += float(FVector2D::Distance(River.Last(), NagaraTerrain::PlanToLocal(T, F)));
			}
			River.Add(NagaraTerrain::PlanToLocal(T, F));
			RiverAt.Add(RiverLen);
		}
		// the city's own ground: its footprint from 90 m before the market to the back gate, Width across plus its blend band
		const bool bCity = Plan.City.bSet;
		FVector2D CityFrom = FVector2D::ZeroVector, CityDir = FVector2D(1.f, 0.f);
		float CityLen = 0.f;
		if (bCity)
		{
			const FVector2D S = NagaraTerrain::PlanToLocal(T, Plan.City.Summit), M = NagaraTerrain::PlanToLocal(T, Plan.City.Market);
			CityFrom = M;
			CityDir = (S - M).GetSafeNormal();
			CityLen = float(FVector2D::Distance(S, M)) + CityBehindSummit;
		}
		TArray<float> Delta;
		Delta.Init(0.f, T.NumX * T.NumY);
		for (int32 Y = 0; Y < T.NumY; ++Y)
		{
			for (int32 X = 0; X < T.NumX; ++X)
			{
				const int32 I = T.Index(X, Y);
				if (T.EdgeDistance[I] <= 0.f)
				{
					continue;
				}
				const FVector2D P = T.SampleLocal(X, Y);
				float Keep = PlanSmooth(T.EdgeDistance[I] / 6000.f);
				Keep = FMath::Min(Keep, PlanSmooth((float(FVector2D::Distance(P, StartAt)) - HillEndClear) / 6000.f));
				Keep = FMath::Min(Keep, PlanSmooth((float(FVector2D::Distance(P, GoalAt)) - HillEndClear) / 6000.f));
				for (const TPair<FVector2D, float>& D : Discs)
				{
					Keep = FMath::Min(Keep, PlanSmooth((float(FVector2D::Distance(P, D.Key)) - D.Value) / 6000.f));
				}
				if (bCity)
				{
					const FVector2D Rel = P - CityFrom;
					const float Along = FVector2D::DotProduct(Rel, CityDir);
					const float Across = FMath::Abs(Rel.X * CityDir.Y - Rel.Y * CityDir.X);
					const float Out = FMath::Max(FMath::Max(-9000.f - Along, Along - CityLen), Across - (0.5f * Plan.City.Width + Plan.City.BlendBand));
					Keep = FMath::Min(Keep, PlanSmooth(Out / 6000.f));
				}
				// the river: the nearest point, the distance, and the way along it
				float RiverD = BIG_NUMBER, RiverS = 0.f;
				for (int32 i = 0; i + 1 < River.Num(); ++i)
				{
					const FVector2D Q = FMath::ClosestPointOnSegment2D(P, River[i], River[i + 1]);
					const float D = float(FVector2D::Distance(P, Q));
					if (D < RiverD)
					{
						RiverD = D;
						RiverS = RiverAt[i] + float(FVector2D::Distance(River[i], Q));
					}
				}
				if (River.Num() > 1)
				{
					Keep = FMath::Min(Keep, PlanSmooth((RiverD - 1500.f) / 6500.f));
				}
				if (Keep <= 0.f)
				{
					continue;
				}
				const FVector2D Wp = P + 6000.f * FVector2D(FMath::PerlinNoise2D(P / 25000.f + O[0]), FMath::PerlinNoise2D(P / 25000.f + O[1]));
				const float Amp = 1300.f + 2200.f * (0.5f + 0.5f * FMath::PerlinNoise2D(P / 60000.f + O[2]));
				const float Roll = Amp * (0.65f * FMath::PerlinNoise2D(Wp / 14000.f + O[3]) + 0.35f * FMath::PerlinNoise2D(Wp / 6500.f + O[4]));
				const float Knoll = 900.f * FMath::Pow(FMath::Max(0.f, FMath::PerlinNoise2D(Wp / 9000.f + O[5]) - 0.25f) / 0.75f, 1.2f);
				const float Step = 200.f * PlanSmooth((FMath::PerlinNoise2D(Wp / 11000.f + O[8]) - 0.30f) / 0.08f);
				const float Mound = 1300.f * FMath::PerlinNoise2D(Wp / 4800.f + O[11]) + 500.f * FMath::PerlinNoise2D(Wp / 2800.f + O[12]);
				const float Broken = 140.f * FMath::PerlinNoise2D(P / 2000.f + O[9]) + 60.f * FMath::PerlinNoise2D(P / 800.f + O[10]);
				// gullies: valley lines of a noise stretched along the way to the river (its coordinates are the distance from the
				// river, long, and the way along it, short), so they run across the slope toward the river
				float Gully = 0.f;
				if (River.Num() > 1)
				{
					const float N = FMath::PerlinNoise2D(FVector2D(RiverD / 20000.f, RiverS / 3200.f) + O[6]);
					const float Valley = 1.f - PlanSmooth((FMath::Abs(N) - 0.05f) / 0.4f);
					Gully = 260.f * Valley * (0.6f + 0.4f * FMath::PerlinNoise2D(FVector2D(RiverD / 15000.f, RiverS / 9000.f) + O[7]));
				}
				Delta[I] = K * Keep * (1.3f * Roll + Mound + Knoll + Step + Broken - Gully);
			}
		}
		// the relief alone may not be steeper than 26 degrees between neighbours (a few relaxation passes), so that on land that
		// was walkable it stays walkable
		const float Lim = FMath::Tan(FMath::DegreesToRadians(26.f)) * T.Spec.CellSize;
		for (int32 Pass = 0; Pass < 4; ++Pass)
		{
			for (int32 Y = 0; Y < T.NumY; ++Y)
			{
				for (int32 X = 0; X < T.NumX; ++X)
				{
					for (const FIntPoint& D : { FIntPoint(1, 0), FIntPoint(0, 1) })
					{
						if (X + D.X >= T.NumX || Y + D.Y >= T.NumY)
						{
							continue;
						}
						float& A = Delta[T.Index(X, Y)];
						float& B = Delta[T.Index(X + D.X, Y + D.Y)];
						const float Over = FMath::Abs(A - B) - Lim;
						if (Over > 0.f)
						{
							const float Move = 0.5f * Over * FMath::Sign(B - A);
							A += Move;
							B -= Move;
						}
					}
				}
			}
		}
		for (int32 I = 0; I < Delta.Num(); ++I)
		{
			T.Height[I] += Delta[I];
		}
	}
}

void NagaraTerrain::PlacePlannedLandforms(FNagaraTerrain& T, FRandomStream& Rng)
{
	const FNagaraLandPlan& Plan = T.Spec.Plan;
	const float Scale = NagaraBiome::Profile(T.Biome).HillScale;
	const FVector2D StartAt = T.Regions[T.StartRegion].Seed;
	const FVector2D GoalAt = T.Regions[T.GoalRegion].Seed;
	// what bumps keep clear of: a disc (centre, radius) per hollow and landmark, and each planned hill's own footprint
	TArray<TPair<FVector2D, float>> Discs;
	// the hills made from the plan: bumps keep off the ground each one really covers (not just the plan's radius)
	TArray<FNagaraHill> Planned;

	for (const FNagaraPlannedLandform& L : Plan.Landforms)
	{
		TArray<FVector2D> Line;
		for (const FVector2D& F : L.Line)
		{
			Line.Add(PlanToLocal(T, F));
		}
		if (Line.Num() == 0)
		{
			continue;
		}
		if (L.Kind == ENagaraLandformKind::Ridge)
		{
			if (Line.Num() < 2)
			{
				continue;
			}
			if (L.bSpine)
			{
				PlanAddSpine(T, Rng, Line, L, Discs);
				continue;
			}
			float Length = 0.f;
			for (int32 i = 0; i + 1 < Line.Num(); ++i)
			{
				Length += float(FVector2D::Distance(Line[i], Line[i + 1]));
			}
			// one hill's shape at the ridge's own height: its reach sets how many stand along the line
			// (the ridge's hills share its two slopes, so their reach grows with their height and the probe's is the nominal reach)
			const float RidgeSteepDeg = Rng.FRandRange(HillSteepMinDeg[1], HillSteepMaxDeg[1]);
			const float RidgeGentleDeg = Rng.FRandRange(HillGentleMinDeg[1], HillGentleMaxDeg[1]);
			FNagaraHill Probe = MakeHill(Rng, 1, 1.f, Line[0]);
			Probe.Height = L.Height;
			PlanFitSides(Probe, RidgeSteepDeg, RidgeGentleDeg, L.Radius);
			// the fewest gaps that keep each at most 0.9 of the reach (then at least 0.6 of it, unless the count is clamped)
			const int32 Count = FMath::Clamp(FMath::CeilToInt(Length / (PlanRidgeSpacingMax * Probe.Radius)) + 1, PlanRidgeHillsMin, PlanRidgeHillsMax);
			const float Spacing = Length / (Count - 1);
			float Peak = Rng.FRandRange(PlanRidgePeakMin, PlanRidgePeakMax);
			Peak = Rng.FRand() < 0.5f ? Peak : 1.f - Peak;
			const float Far = FMath::Max(Peak, 1.f - Peak);
			for (int32 n = 0; n < Count; ++n)
			{
				const float Along = Spacing * n;
				// the point and the direction of the line there
				float Left = Along;
				FVector2D At = Line[0], Dir = (Line[1] - Line[0]).GetSafeNormal();
				for (int32 i = 0; i + 1 < Line.Num(); ++i)
				{
					const float Seg = float(FVector2D::Distance(Line[i], Line[i + 1]));
					Dir = (Line[i + 1] - Line[i]).GetSafeNormal();
					if (Left <= Seg || i + 2 == Line.Num())
					{
						At = Line[i] + Dir * FMath::Min(Left, Seg);
						break;
					}
					Left -= Seg;
				}
				const float T01 = Length > 0.f ? Along / Length : 0.f;
				const float Vary = 1.f - PlanRidgeHeightVary + 2.f * PlanRidgeHeightVary * FMath::Max(0.f, 1.f - FMath::Abs(T01 - Peak) / Far);
				FNagaraHill H = MakeHill(Rng, 1, 1.f, At);
				H.Crest = Dir;
				H.Height = L.Height * Vary;
				PlanFitSides(H, RidgeSteepDeg, RidgeGentleDeg, L.Radius);
				T.Hills.Add(H);
				PlanAddHill(T, H);
				Planned.Add(H);
			}
		}
		else if (L.Kind == ENagaraLandformKind::Knoll || L.Kind == ENagaraLandformKind::Hilltop)
		{
			const bool bKnoll = L.Kind == ENagaraLandformKind::Knoll;
			FNagaraHill H = MakeHill(Rng, 2, 1.f, Line[0]);
			H.Height = L.Height;
			H.FlatTopRadius = L.FlatTopRadius;
			if (bKnoll && !L.SteepSide.IsNearlyZero())
			{
				// the steeper side is left of the crest (+90 degrees): the crest is the face's direction turned back 90
				const FVector2D Face = L.SteepSide.GetSafeNormal();
				H.Crest = FVector2D(Face.Y, -Face.X);
				// the outline's noise pulls the foot in most straight ahead of the wall (-15% at the angle 90 degrees),
				// so the wall is at its steepest where the face looks
				H.NoisePhaseA = 0.5f * PI;
				H.NoisePhaseB = 0.f;
			}
			if (bKnoll)
			{
				PlanFitSides(H, Rng.FRandRange(PlanKnollWallMinDeg, PlanKnollWallMaxDeg), Rng.FRandRange(PlanKnollGentleMinDeg, PlanKnollGentleMaxDeg), L.Radius - L.FlatTopRadius);
			}
			else
			{
				// round: the same reach every way, so no side is the steeper one
				const float Deg = Rng.FRandRange(PlanTopMinDeg, PlanTopMaxDeg);
				PlanFitSides(H, Deg, Deg, L.Radius - L.FlatTopRadius);
				H.SteepWidth = H.GentleWidth = H.HalfLength = FMath::Max(H.SteepWidth, H.GentleWidth);
				PlanUpdateRadius(H);
			}
			H.Size = 2;
			T.Hills.Add(H);
			PlanAddHill(T, H);
			Planned.Add(H);
		}
	}

	// hollows last, so they cut through whatever stands there: a smooth bowl, only on the playable land
	for (const FNagaraPlannedLandform& L : Plan.Landforms)
	{
		if (L.Kind != ENagaraLandformKind::Hollow || L.Line.Num() == 0)
		{
			continue;
		}
		const FVector2D C = PlanToLocal(T, L.Line[0]);
		FIntPoint Lo, Hi;
		HillBox(T, C, L.Radius, Lo, Hi);
		for (int32 Y = Lo.Y; Y <= Hi.Y; ++Y)
		{
			for (int32 X = Lo.X; X <= Hi.X; ++X)
			{
				const int32 I = T.Index(X, Y);
				const float D = float(FVector2D::Distance(T.SampleLocal(X, Y), C)) / L.Radius;
				if (D < 1.f && T.EdgeDistance[I] > 0.f)
				{
					T.Height[I] -= L.Height * (1.f - PlanSmooth(D));
				}
			}
		}
		Discs.Add(TPair<FVector2D, float>(C, L.Radius));
	}
	for (const FNagaraPlannedLandmark& M : Plan.Landmarks)
	{
		Discs.Add(TPair<FVector2D, float>(PlanToLocal(T, M.Spot), M.FootprintRadius));
	}

	PlanAddRelief(T, Rng, Discs, StartAt, GoalAt);

	// small bumps: where the noise allows, at the plan's rate over the whole playable land
	int32 Inside = 0;
	for (const float E : T.EdgeDistance)
	{
		Inside += E > 0.f ? 1 : 0;
	}
	const float Hectares = Inside * FMath::Square(T.Spec.CellSize) / 1.0e8f;
	const int32 Wanted = FMath::RoundToInt(Plan.BumpsPer100Ha * Hectares / 100.f);
	const FVector2D NoiseAt(Rng.FRandRange(-100.f, 100.f), Rng.FRandRange(-100.f, 100.f));
	TArray<FNagaraHill> Bumps;
	for (int32 Try = 0; Try < Wanted * 400 && Bumps.Num() < Wanted; ++Try)
	{
		const FVector2D C(Rng.FRandRange(0.f, T.SizeX), Rng.FRandRange(-0.5f, 0.5f) * T.SizeY);
		if (FMath::PerlinNoise2D(C / Plan.BumpNoiseScale + NoiseAt) <= Plan.BumpNoiseCut)
		{
			continue;
		}
		FNagaraHill H = MakeHill(Rng, 0, Scale, C);
		if (FMath::Min(FVector2D::Distance(C, StartAt), FVector2D::Distance(C, GoalAt)) < HillEndClear + H.Radius || SampleEdgeDistance(T, C) < H.Radius)
		{
			continue;
		}
		bool bFree = true;
		for (const TPair<FVector2D, float>& Disc : Discs)
		{
			bFree = bFree && FVector2D::Distance(C, Disc.Key) >= Disc.Value + H.Radius;
		}
		for (const FNagaraHill& P : Planned)
		{
			bFree = bFree && !PlanFootprintTouches(P, C, H.Radius);
		}
		for (const FNagaraHill& Other : Bumps)
		{
			bFree = bFree && FVector2D::Distance(Other.Centre, C) >= HillSpacing * FMath::Max(Other.Radius, H.Radius);
		}
		if (bFree)
		{
			Bumps.Add(H);
		}
	}
	for (const FNagaraHill& H : Bumps)
	{
		T.Hills.Add(H);
		PlanAddHill(T, H);
	}
}
