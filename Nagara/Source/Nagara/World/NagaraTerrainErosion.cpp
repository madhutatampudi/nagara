// NAGARA - map generation: rain erosion. Raindrops run down the land after the hills, picking soil up where they speed
// downhill and dropping it where they slow or climb, so the rain gathers into gullies and fills the flats; then a short
// thermal pass slumps ground steeper than 40 degrees. Water, the Wetlands table flats and the ground round the start and
// the goal are never touched, nor is anything beyond the world's outline (its bank must stay steeper than the hero can
// climb).
// Design: Docs/Design/2026-11-14-handmade-pieces-map-design.md, section 4. Starting values; tune against screenshots.

#include "NagaraTerrain.h"
#include "NagaraBiome.h"
#include "Math/RandomStream.h"

namespace
{
	// ---- the hydraulic pass. A droplet moves one sample per step; heights are measured in cell sizes, so a height
	// difference over one step is the slope's tangent.
	/** How much of its old direction a droplet keeps each step */
	constexpr float ErosionInertia = 0.05f;
	/** Soil a droplet can carry: this times its drop per step, its speed and its water */
	constexpr float ErosionCapacity = 4.f;
	/** The least a droplet can carry, so it still takes a little on near-flat ground (in height units) */
	constexpr float ErosionMinCapacity = 0.01f;
	/** Share of its spare capacity a droplet takes up each step, and share of its excess it drops */
	constexpr float ErosionErodeRate = 0.3f;
	constexpr float ErosionDepositRate = 0.3f;
	/** Share of a droplet's water lost each step */
	constexpr float ErosionEvaporate = 0.02f;
	/** Speed gained per unit of height dropped. Kept low: tried at 0-30 against the Gullies test (seeds 1-5, level 1);
	 *  faster droplets carry more soil and drop it in the hollows, which fills the gullies back in (x0.2-1.1 at 12-30) */
	constexpr float ErosionGravity = 1.f;
	/** Most steps a droplet lives */
	constexpr int32 ErosionMaxSteps = 64;
	/** Radius of the patch a droplet wears away, in samples */
	constexpr int32 ErosionBrushRadius = 3;

	// ---- the thermal pass
	/** Ground steeper than this slumps toward its lowest neighbour by half the excess */
	constexpr float ErosionTalusDeg = 40.f;

	// ---- the protected ground (cm)
	/** Wetlands ground this close to the water table stays as it is: the flats the pools spread over */
	constexpr float ErosionTableBand = 60.f;
	/** Ground this close to the start and the goal regions' seeds stays as it is */
	constexpr float ErosionEndsClear = 6000.f;
	/** A large hill's ground stays as built where the hill raises it by at least this share of its height (its upper
	 *  part, all round), and on its steeper side wherever it raises it by at least the foot share */
	constexpr float ErosionHillUpper = 0.5f;
	constexpr float ErosionHillFoot = 0.05f;

	// ---- settling the carved ground
	/** Ground the rain moved by at least this much (cm) settles to under the walk slope less this margin (degrees), so a
	 *  carved gully never has sides the hero cannot walk out over. Designed walls (mountains, large hills' faces) the
	 *  rain did not move keep their steepness. */
	constexpr float ErosionCarvedMin = 20.f;
	constexpr float ErosionSettleMarginDeg = 3.f;
	/** Passes of settling; each moves half the excess, so a step comes within the angle in a few passes and the loop
	 *  ends early once nothing exceeds it */
	constexpr int32 ErosionSettlePasses = 16;

	struct FErosionBrushTap
	{
		int32 DX = 0;
		int32 DY = 0;
		float Weight = 0.f;
	};

	/** The samples within the brush's radius, weighted by their nearness to its centre; the weights sum to 1 */
	TArray<FErosionBrushTap> ErosionBrush()
	{
		TArray<FErosionBrushTap> Taps;
		float Sum = 0.f;
		for (int32 DY = -ErosionBrushRadius; DY <= ErosionBrushRadius; ++DY)
		{
			for (int32 DX = -ErosionBrushRadius; DX <= ErosionBrushRadius; ++DX)
			{
				const float D = FMath::Sqrt(float(DX * DX + DY * DY));
				if (D < ErosionBrushRadius)
				{
					FErosionBrushTap Tap;
					Tap.DX = DX;
					Tap.DY = DY;
					Tap.Weight = 1.f - D / ErosionBrushRadius;
					Sum += Tap.Weight;
					Taps.Add(Tap);
				}
			}
		}
		for (FErosionBrushTap& Tap : Taps)
		{
			Tap.Weight /= Sum;
		}
		return Taps;
	}
}

TArray<uint8> NagaraTerrain::ErosionProtectMask(const FNagaraTerrain& T)
{
	const int32 Num = T.NumX * T.NumY;
	TArray<uint8> Protect;
	Protect.SetNumZeroed(Num);
	const bool bWetlands = T.Biome == ENagaraBiome::Wetlands;
	const bool bEnds = T.Regions.IsValidIndex(T.StartRegion) && T.Regions.IsValidIndex(T.GoalRegion);
	const FVector2D StartAt = bEnds ? T.Regions[T.StartRegion].Seed : FVector2D::ZeroVector;
	const FVector2D GoalAt = bEnds ? T.Regions[T.GoalRegion].Seed : FVector2D::ZeroVector;
	for (int32 Y = 0; Y < T.NumY; ++Y)
	{
		for (int32 X = 0; X < T.NumX; ++X)
		{
			const int32 I = T.Index(X, Y);
			const FVector2D P = T.SampleLocal(X, Y);
			const bool bWet = T.WaterSurface.IsValidIndex(I) && T.WaterSurface[I] > -BIG_NUMBER * 0.5f;
			const bool bTable = bWetlands && FMath::Abs(T.Height[I] - T.WaterTable) <= ErosionTableBand;
			const bool bNearEnds = bEnds && FMath::Min(FVector2D::DistSquared(P, StartAt), FVector2D::DistSquared(P, GoalAt)) <= FMath::Square(ErosionEndsClear);
			Protect[I] = (bWet || bTable || bNearEnds) ? 1 : 0;
		}
	}
	// Large hills are designed walls (one face 40-48 degrees; the route goes round) and screens (their top hides the
	// way ahead). Rain would carve the wall down to a walkable slope and lower the top, so their upper half and their
	// steeper face stay as built.
	for (const FNagaraHill& Hill : T.Hills)
	{
		if (Hill.Size != 2 || Hill.Height <= 0.f)
		{
			continue;
		}
		const FVector2D Steep(-Hill.Crest.Y, Hill.Crest.X);
		const int32 X0 = FMath::Max(0, FMath::FloorToInt((Hill.Centre.X - Hill.Radius) / T.Spec.CellSize));
		const int32 X1 = FMath::Min(T.NumX - 1, FMath::CeilToInt((Hill.Centre.X + Hill.Radius) / T.Spec.CellSize));
		const int32 Y0 = FMath::Max(0, FMath::FloorToInt((Hill.Centre.Y - Hill.Radius + T.SizeY * 0.5f) / T.Spec.CellSize));
		const int32 Y1 = FMath::Min(T.NumY - 1, FMath::CeilToInt((Hill.Centre.Y + Hill.Radius + T.SizeY * 0.5f) / T.Spec.CellSize));
		for (int32 Y = Y0; Y <= Y1; ++Y)
		{
			for (int32 X = X0; X <= X1; ++X)
			{
				const FVector2D P = T.SampleLocal(X, Y);
				const float Rise = HillHeightAt(Hill, P);
				const bool bUpper = Rise >= ErosionHillUpper * Hill.Height;
				const bool bWallFace = Rise >= ErosionHillFoot * Hill.Height && FVector2D::DotProduct(P - Hill.Centre, Steep) > 0.f;
				if (bUpper || bWallFace)
				{
					Protect[T.Index(X, Y)] = 1;
				}
			}
		}
	}
	return Protect;
}

void NagaraTerrain::Erode(FNagaraTerrain& T, FRandomStream& Rng, const TArray<uint8>& Protect)
{
	const int32 Num = T.NumX * T.NumY;
	if (T.NumX < 4 || T.NumY < 4 || T.Height.Num() != Num || Protect.Num() != Num || T.EdgeDistance.Num() != Num)
	{
		return;
	}
	const float Unit = T.Spec.CellSize;
	// a sample erosion may change: unprotected, inside the world's outline
	TArray<uint8> Free;
	Free.SetNumZeroed(Num);
	TArray<int32> Starts;
	for (int32 i = 0; i < Num; ++i)
	{
		if (!Protect[i] && T.EdgeDistance[i] > 0.f)
		{
			Free[i] = 1;
			Starts.Add(i);
		}
	}
	if (Starts.Num() == 0)
	{
		return;
	}
	TArray<float>& H = T.Height;
	// height (in height units) and its gradient at a point given in samples, read bilinearly
	auto HeightAndGradient = [&](float PX, float PY, float& OutH, float& OutGX, float& OutGY)
	{
		const int32 X0 = FMath::FloorToInt(PX), Y0 = FMath::FloorToInt(PY);
		const float FX = PX - X0, FY = PY - Y0;
		const float H00 = H[T.Index(X0, Y0)] / Unit, H10 = H[T.Index(X0 + 1, Y0)] / Unit;
		const float H01 = H[T.Index(X0, Y0 + 1)] / Unit, H11 = H[T.Index(X0 + 1, Y0 + 1)] / Unit;
		OutGX = (H10 - H00) * (1.f - FY) + (H11 - H01) * FY;
		OutGY = (H01 - H00) * (1.f - FX) + (H11 - H10) * FX;
		OutH = H00 * (1.f - FX) * (1.f - FY) + H10 * FX * (1.f - FY) + H01 * (1.f - FX) * FY + H11 * FX * FY;
	};
	const TArray<FErosionBrushTap> Brush = ErosionBrush();
	// how much the rain moved each sample, either way (cm): carved ground settles after
	TArray<float> Moved;
	Moved.SetNumZeroed(Num);
	// the lowest each sample may be worn to (cm). In the Wetlands, dry ground above the water table is never worn below
	// the table's protected band: a dry hollow under the waterline would fill later as a sudden deep hole.
	TArray<float> Floor;
	Floor.Init(-BIG_NUMBER, Num);
	if (T.Biome == ENagaraBiome::Wetlands)
	{
		for (int32 i = 0; i < Num; ++i)
		{
			if (Free[i] && H[i] >= T.WaterTable)
			{
				Floor[i] = T.WaterTable + ErosionTableBand;
			}
		}
	}

	// ---- the hydraulic pass
	for (int32 Drop = 0; Drop < T.Spec.ErosionDroplets; ++Drop)
	{
		const int32 From = Starts[Rng.RandRange(0, Starts.Num() - 1)];
		float PX = FMath::Min(float(From % T.NumX) + Rng.FRand(), float(T.NumX - 2) + 0.999f);
		float PY = FMath::Min(float(From / T.NumX) + Rng.FRand(), float(T.NumY - 2) + 0.999f);
		float DirX = 0.f, DirY = 0.f, Speed = 1.f, Water = 1.f, Sediment = 0.f;
		for (int32 Step = 0; Step < ErosionMaxSteps; ++Step)
		{
			const int32 CX = FMath::FloorToInt(PX), CY = FMath::FloorToInt(PY);
			const float FX = PX - CX, FY = PY - CY;
			float Here, GX, GY;
			HeightAndGradient(PX, PY, Here, GX, GY);
			DirX = DirX * ErosionInertia - GX * (1.f - ErosionInertia);
			DirY = DirY * ErosionInertia - GY * (1.f - ErosionInertia);
			const float Len = FMath::Sqrt(DirX * DirX + DirY * DirY);
			if (Len < UE_KINDA_SMALL_NUMBER)
			{
				break;
			}
			DirX /= Len;
			DirY /= Len;
			const float NX = PX + DirX, NY = PY + DirY;
			// off the map, out of the playable land or onto protected ground: the droplet ends
			if (NX < 0.f || NY < 0.f || NX >= float(T.NumX - 1) || NY >= float(T.NumY - 1)
				|| !Free[T.Index(FMath::RoundToInt(NX), FMath::RoundToInt(NY))])
			{
				break;
			}
			float There, NGX, NGY;
			HeightAndGradient(NX, NY, There, NGX, NGY);
			const float DeltaH = There - Here;
			const float Capacity = FMath::Max(-DeltaH * Speed * Water * ErosionCapacity, ErosionMinCapacity);
			if (Sediment > Capacity || DeltaH > 0.f)
			{
				// drop soil at the old point, over its four samples: uphill, enough to fill the step; else a share of
				// the excess
				const float Amount = DeltaH > 0.f ? FMath::Min(DeltaH, Sediment) : (Sediment - Capacity) * ErosionDepositRate;
				const int32 Corner[4] = { T.Index(CX, CY), T.Index(CX + 1, CY), T.Index(CX, CY + 1), T.Index(CX + 1, CY + 1) };
				const float Share[4] = { (1.f - FX) * (1.f - FY), FX * (1.f - FY), (1.f - FX) * FY, FX * FY };
				for (int32 k = 0; k < 4; ++k)
				{
					if (Free[Corner[k]] && Share[k] > 0.f)
					{
						H[Corner[k]] += Amount * Share[k] * Unit;
						Moved[Corner[k]] += Amount * Share[k] * Unit;
						Sediment -= Amount * Share[k];
					}
				}
				Sediment = FMath::Max(Sediment, 0.f);
			}
			else
			{
				// take soil up over the brush round the old point, never more than the drop ahead (no holes dug)
				const float Amount = FMath::Min((Capacity - Sediment) * ErosionErodeRate, -DeltaH);
				for (const FErosionBrushTap& Tap : Brush)
				{
					const int32 X = CX + Tap.DX, Y = CY + Tap.DY;
					if (!T.IsInside(X, Y))
					{
						continue;
					}
					const int32 I = T.Index(X, Y);
					if (!Free[I])
					{
						continue;
					}
					const float Take = FMath::Min(Amount * Tap.Weight, FMath::Max(0.f, (H[I] - Floor[I]) / Unit));
					H[I] -= Take * Unit;
					Moved[I] += Take * Unit;
					Sediment += Take;
				}
			}
			Speed = FMath::Sqrt(FMath::Max(0.f, Speed * Speed - DeltaH * ErosionGravity));
			Water *= 1.f - ErosionEvaporate;
			PX = NX;
			PY = NY;
		}
	}

	// ---- slumping: ground steeper than Angle toward its lowest neighbour by half the excess, on the samples Which allows
	auto Slump = [&](float AngleDeg, int32 Passes, const TArray<uint8>& Which)
	{
		const float Talus = FMath::Tan(FMath::DegreesToRadians(AngleDeg));
		TArray<float> Delta;
		for (int32 Pass = 0; Pass < Passes; ++Pass)
		{
			Delta.Reset();
			Delta.SetNumZeroed(Num);
			bool bAny = false;
			for (int32 Y = 1; Y + 1 < T.NumY; ++Y)
			{
				for (int32 X = 1; X + 1 < T.NumX; ++X)
				{
					const int32 I = T.Index(X, Y);
					if (!Which[I])
					{
						continue;
					}
					int32 Low = INDEX_NONE;
					float Excess = 0.f;
					for (int32 DY = -1; DY <= 1; ++DY)
					{
						for (int32 DX = -1; DX <= 1; ++DX)
						{
							if (DX == 0 && DY == 0)
							{
								continue;
							}
							const int32 J = T.Index(X + DX, Y + DY);
							if (!Which[J])
							{
								continue;
							}
							const float Dist = (DX != 0 && DY != 0 ? UE_SQRT_2 : 1.f) * Unit;
							const float E = H[I] - H[J] - Talus * Dist;
							if (E > Excess)
							{
								Excess = E;
								Low = J;
							}
						}
					}
					if (Low != INDEX_NONE)
					{
						Delta[I] -= Excess * 0.5f;
						Delta[Low] += Excess * 0.5f;
						bAny = true;
					}
				}
			}
			if (!bAny)
			{
				break;
			}
			for (int32 i = 0; i < Num; ++i)
			{
				if (Which[i] && Delta[i] != 0.f)
				{
					H[i] = FMath::Max(H[i] + Delta[i], Floor[i]);
				}
			}
		}
	};

	// ---- the thermal pass: any free ground past the talus angle
	Slump(ErosionTalusDeg, T.Spec.ThermalPasses, Free);
	// ---- then the ground the rain carved settles toward the walk slope, so a gully does not keep sides the hero cannot
	// walk out over. A pair of free samples settles when either of them was carved (a gully's floor against its uncarved
	// rim); a carved sample below protected ground inside the outline rises alone toward it, since protected ground
	// never changes. Walls the rain did not touch (mountains) keep their steepness, and so does the outline's bank:
	// ground beyond the outline is never leaned against, so the bank stays steeper than the hero can climb.
	TArray<uint8> Carved;
	Carved.SetNumZeroed(Num);
	for (int32 i = 0; i < Num; ++i)
	{
		Carved[i] = Free[i] && Moved[i] >= ErosionCarvedMin ? 1 : 0;
	}
	const float Settle = FMath::Tan(FMath::DegreesToRadians(T.Spec.MaxWalkSlopeDeg - ErosionSettleMarginDeg));
	TArray<float> Delta;
	for (int32 Pass = 0; Pass < ErosionSettlePasses; ++Pass)
	{
		Delta.Reset();
		Delta.SetNumZeroed(Num);
		bool bAny = false;
		for (int32 Y = 1; Y + 1 < T.NumY; ++Y)
		{
			for (int32 X = 1; X + 1 < T.NumX; ++X)
			{
				const int32 I = T.Index(X, Y);
				if (!Free[I])
				{
					continue;
				}
				int32 Low = INDEX_NONE;
				float Excess = 0.f, Lift = 0.f;
				for (int32 DY = -1; DY <= 1; ++DY)
				{
					for (int32 DX = -1; DX <= 1; ++DX)
					{
						if (DX == 0 && DY == 0)
						{
							continue;
						}
						const int32 J = T.Index(X + DX, Y + DY);
						const float Step = Settle * (DX != 0 && DY != 0 ? UE_SQRT_2 : 1.f) * Unit;
						if (Free[J])
						{
							// two free samples: material goes downhill when either was carved
							const float E = H[I] - H[J] - Step;
							if ((Carved[I] || Carved[J]) && E > Excess)
							{
								Excess = E;
								Low = J;
							}
						}
						else if (Carved[I] && Protect[J] && T.EdgeDistance[J] > 0.f)
						{
							// protected ground inside the outline above a carved sample: the carved sample alone rises
							// toward it, filling the foot of the step. Never the other way: sinking toward lower protected
							// ground (a deep river bed) dug dry chasms beside the water.
							Lift = FMath::Max(Lift, H[J] - Step - H[I]);
						}
					}
				}
				if (Low != INDEX_NONE)
				{
					Delta[I] -= Excess * 0.5f;
					Delta[Low] += Excess * 0.5f;
					bAny = true;
				}
				if (Lift > 0.f)
				{
					Delta[I] += Lift * 0.5f;
					bAny = true;
				}
			}
		}
		if (!bAny)
		{
			break;
		}
		for (int32 i = 0; i < Num; ++i)
		{
			if (Free[i] && Delta[i] != 0.f)
			{
				H[i] = FMath::Max(H[i] + Delta[i], Floor[i]);
			}
		}
	}
}
