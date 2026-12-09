// NAGARA - the hill city's terraced ground (PLACEHOLDER name). The city's footprint is an oriented rectangle from the
// market edge up the slope past the temple; inside it the ground is re-shaped into level terraces joined by sloped banks,
// and a band round it blends back into the land. It runs last in Generate, after erosion and the trails, so nothing
// beyond the band changes. Plan: Docs/Plans/2026-12-01-world1-hill-city-plan.md, Task 3.

#include "NagaraTerrain.h"

namespace
{
	/** cm per cell of the exported height grid */
	constexpr float CityExportCell = 100.f;
	/** cm either side of the city's axis, below the market edge, that trails may still use: the apron before the main
	 *  gate, where the city's own trail passes its Approach (15 m out) on the way in */
	constexpr float CityGateApronHalfWidth = 1500.f;

	/** The city's axes in terrain local space */
	struct FCityAxes
	{
		FVector2D Market = FVector2D::ZeroVector;
		FVector2D Axis = FVector2D(1.f, 0.f);    // market to summit
		FVector2D Across = FVector2D(0.f, 1.f);
		float Length = 0.f;                      // cm, market edge to the uphill end
		float HalfWidth = 0.f;                   // cm
	};

	FCityAxes CityAxes(const FNagaraTerrain& T)
	{
		const FNagaraPlannedCity& City = T.Spec.Plan.City;
		FCityAxes C;
		C.Market = NagaraTerrain::PlanToLocal(T, City.Market);
		const FVector2D ToSummit = NagaraTerrain::PlanToLocal(T, City.Summit) - C.Market;
		C.Axis = ToSummit.GetSafeNormal();
		C.Across = FVector2D(-C.Axis.Y, C.Axis.X);
		C.Length = float(ToSummit.Size()) + CityBehindSummit;
		C.HalfWidth = City.Width * 0.5f;
		return C;
	}

	/** Along and across of a point in the city frame */
	FVector2D CityCoords(const FCityAxes& C, const FVector2D& Local)
	{
		const FVector2D D = Local - C.Market;
		return FVector2D(FVector2D::DotProduct(D, C.Axis), FVector2D::DotProduct(D, C.Across));
	}

	/** cm from the footprint rectangle (0 inside) */
	float CityOutsideDistance(const FCityAxes& C, const FVector2D& Coords)
	{
		const float DX = FMath::Max3(0.f, float(-Coords.X), float(Coords.X) - C.Length);
		const float DY = FMath::Max(0.f, FMath::Abs(float(Coords.Y)) - C.HalfWidth);
		return FMath::Sqrt(DX * DX + DY * DY);
	}

	/** cm above the market at Along: level on each terrace, a straight bank (the terrace's Bank) up to each next one */
	float CityProfile(const TArray<FNagaraCityTerrace>& Terraces, float Along)
	{
		float H = Terraces.Num() > 0 ? Terraces[0].Height : 0.f;
		for (int32 i = 1; i < Terraces.Num(); ++i)
		{
			const float BankFoot = Terraces[i].Along - Terraces[i].Bank;
			if (Along >= Terraces[i].Along)
			{
				H = Terraces[i].Height;
			}
			else if (Along > BankFoot)
			{
				H = FMath::Lerp(Terraces[i - 1].Height, Terraces[i].Height, (Along - BankFoot) / Terraces[i].Bank);
			}
		}
		return H;
	}
}

float NagaraTerrain::CityLength(const FNagaraTerrain& T)
{
	return T.Spec.Plan.City.bSet ? CityAxes(T).Length : 0.f;
}

bool NagaraTerrain::IsInsideCity(const FNagaraTerrain& T, const FVector2D& Local, float Margin)
{
	if (!T.Spec.Plan.City.bSet)
	{
		return false;
	}
	const FCityAxes C = CityAxes(T);
	return CityOutsideDistance(C, CityCoords(C, Local)) <= Margin;
}

bool NagaraTerrain::IsCityTrailKeepOut(const FNagaraTerrain& T, const FVector2D& Local)
{
	const FNagaraPlannedCity& City = T.Spec.Plan.City;
	if (!City.bSet)
	{
		return false;
	}
	const FCityAxes C = CityAxes(T);
	const FVector2D Coords = CityCoords(C, Local);
	const bool bApron = Coords.X < 0.f && FMath::Abs(float(Coords.Y)) <= CityGateApronHalfWidth;
	return !bApron && CityOutsideDistance(C, Coords) <= City.BlendBand;
}

void NagaraTerrain::ApplyCityTerraces(FNagaraTerrain& T)
{
	const FNagaraPlannedCity& City = T.Spec.Plan.City;
	if (!City.bSet || T.Spec.bNoCityTerraces || City.Terraces.Num() == 0 || T.NumX < 2 || T.NumY < 2)
	{
		return;
	}
	const FCityAxes C = CityAxes(T);
	// the market sits on the natural ground at the gate; every terrace is measured from it
	const float Base = SampleHeight(T, C.Market);
	const float Band = FMath::Max(City.BlendBand, 1.f);
	for (int32 Y = 0; Y < T.NumY; ++Y)
	{
		for (int32 X = 0; X < T.NumX; ++X)
		{
			const FVector2D P = T.SampleLocal(X, Y);
			const FVector2D Coords = CityCoords(C, P);
			const float Out = CityOutsideDistance(C, Coords);
			if (Out > City.BlendBand)
			{
				continue;   // the same test as IsInsideCity(T, P, BlendBand): beyond it nothing changes
			}
			const float Terraced = Base + CityProfile(City.Terraces, FMath::Clamp(float(Coords.X), 0.f, C.Length));
			const int32 I = T.Index(X, Y);
			if (Out <= 0.f)
			{
				T.Height[I] = Terraced;
			}
			else if (Out < Band)
			{
				T.Height[I] = FMath::Lerp(Terraced, T.Height[I], FMath::SmoothStep(0.f, 1.f, Out / Band));
			}
		}
	}
}

FTransform NagaraTerrain::CityLocalFrame(const FNagaraTerrain& T)
{
	if (!T.Spec.Plan.City.bSet)
	{
		return FTransform::Identity;
	}
	const FCityAxes C = CityAxes(T);
	const float YawDeg = FMath::RadiansToDegrees(FMath::Atan2(float(C.Axis.Y), float(C.Axis.X)));
	return FTransform(FRotator(0.f, YawDeg, 0.f), FVector(C.Market, SampleHeight(T, C.Market)));
}

FString NagaraTerrain::CityHeightsJson(const FNagaraTerrain& T, const FVector& WorldOffset)
{
	const FNagaraPlannedCity& City = T.Spec.Plan.City;
	if (!City.bSet)
	{
		return FString();
	}
	const FCityAxes C = CityAxes(T);
	const FTransform Frame = CityLocalFrame(T);
	const FVector Origin = Frame.GetLocation();
	const float Band = City.BlendBand;
	const int32 W = FMath::FloorToInt((C.Length + 2.f * Band) / CityExportCell) + 1;
	const int32 H = FMath::FloorToInt((2.f * (C.HalfWidth + Band)) / CityExportCell) + 1;
	FString Z;
	Z.Reserve(W * H * 8);
	for (int32 Row = 0; Row < H; ++Row)
	{
		const float Side = -(C.HalfWidth + Band) + Row * CityExportCell;
		for (int32 Col = 0; Col < W; ++Col)
		{
			const float Along = -Band + Col * CityExportCell;
			const FVector2D P = C.Market + C.Axis * Along + C.Across * Side;
			if (Row > 0 || Col > 0)
			{
				Z += TEXT(",");
			}
			Z += FString::Printf(TEXT("%.1f"), SampleHeight(T, P) - Origin.Z);
		}
	}
	const FVector WorldOrigin = Origin + WorldOffset;
	return FString::Printf(TEXT("{\"cell_cm\":%.0f,\"origin\":[%.1f,%.1f,%.1f],\"yaw_deg\":%.4f,\"w\":%d,\"h\":%d,")
		TEXT("\"x0_cm\":%.1f,\"y0_cm\":%.1f,\"length_cm\":%.1f,\"width_cm\":%.1f,\"band_cm\":%.1f,\"z\":[%s]}"),
		CityExportCell, WorldOrigin.X, WorldOrigin.Y, WorldOrigin.Z, Frame.Rotator().Yaw, W, H,
		-Band, -(C.HalfWidth + Band), C.Length, City.Width, Band, *Z);
}
