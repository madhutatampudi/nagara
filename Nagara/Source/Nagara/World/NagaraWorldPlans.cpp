// NAGARA - hand-made land plans per layout (world 1 only for now) and the spec that carries them.
// All positions are fractions of the map (X of SizeX, Y of SizeY); heights and radii are cm.
// Starting values; the owner tunes positions at the Task 7 gate. Landmark names are PLACEHOLDERS, not lore.

#include "NagaraWorlds.h"

namespace
{
	/** cm: the map's width (FNagaraTerrainSpec::SizeY), for turning metres into Y fractions */
	constexpr double PlanSizeY = 120000.0;

	FNagaraPlannedLandform Landform(ENagaraLandformKind Kind, TArray<FVector2D> Line, float Height, float Radius,
		float FlatTop = 0.f, FVector2D Steep = FVector2D::ZeroVector, bool bSpine = false)
	{
		FNagaraPlannedLandform L;
		L.Kind = Kind;
		L.Line = MoveTemp(Line);
		L.Height = Height;
		L.Radius = Radius;
		L.FlatTopRadius = FlatTop;
		L.SteepSide = Steep;
		L.bSpine = bSpine;
		return L;
	}

	FNagaraPlannedLandmark Landmark(ENagaraLandmarkId Id, FVector2D Spot, FVector2D Approach, float Footprint)
	{
		FNagaraPlannedLandmark M;
		M.Id = Id;
		M.Spot = Spot;
		M.Approach = Approach;
		M.FootprintRadius = Footprint;
		return M;
	}

	FNagaraLandPlan MakeWorld1Plan()
	{
		FNagaraLandPlan P;
		P.Outline = {
			{ 0.02, -0.12 }, { 0.10, -0.28 }, { 0.22, -0.27 }, { 0.33, -0.34 }, { 0.42, -0.33 },
			{ 0.48, -0.22 }, { 0.60, -0.30 }, { 0.73, -0.30 }, { 0.86, -0.22 }, { 0.98, -0.14 },
			{ 0.98, 0.14 }, { 0.88, 0.24 }, { 0.76, 0.27 }, { 0.68, 0.33 }, { 0.58, 0.25 },
			{ 0.50, 0.18 }, { 0.40, 0.33 }, { 0.26, 0.34 }, { 0.14, 0.25 }, { 0.02, 0.12 } };

		// the pool is 15.5 m from the lip, as the existing waterfall carving expects
		P.Waterfall.Lip = FVector2D(0.695, 0.155);
		P.Waterfall.Pool = FVector2D(0.687, 0.149);
		P.Waterfall.Drop = 2600.f;
		P.Waterfall.Width = 1250.f;
		P.Waterfall.PoolRadius = 900.f;
		P.ReliefScale = 1.12f;
		P.River = { { 0.687, 0.149 }, { 0.60, 0.06 }, { 0.52, -0.04 }, { 0.45, -0.09 }, { 0.36, -0.06 }, { 0.28, -0.12 } };

		using K = ENagaraLandformKind;
		P.Landforms = {
			Landform(K::Ridge, { { 0.12, -0.20 }, { 0.20, -0.22 }, { 0.28, -0.19 } }, 4000.f, 6500.f, 0.f, FVector2D::ZeroVector, true),
			Landform(K::Ridge, { { 0.47, 0.22 }, { 0.52, 0.12 }, { 0.58, 0.10 } }, 5600.f, 7500.f, 0.f, FVector2D::ZeroVector, true),
			Landform(K::Ridge, { { 0.62, -0.20 }, { 0.70, -0.14 }, { 0.80, -0.12 } }, 1800.f, 4000.f),
			Landform(K::Ridge, { { 0.82, 0.16 }, { 0.86, 0.10 } }, 3300.f, 5500.f, 0.f, FVector2D::ZeroVector, true),
			Landform(K::Ridge, { { 0.855, -0.115 }, { 0.865, -0.04 }, { 0.845, 0.045 } }, 3500.f, 6500.f, 0.f, FVector2D::ZeroVector, true),   // across the long east view
			Landform(K::Knoll, { { 0.44, -0.20 } }, 3000.f, 7000.f, 900.f, FVector2D(0.0, 1.0)),          // tower
			Landform(K::Knoll, { { 0.715, 0.165 } }, 1200.f, 6000.f, 3500.f, FVector2D(-0.89, -0.46)),    // waterfall step
			Landform(K::Hilltop, { { 0.27, 0.20 } }, 1800.f, 9000.f, 2000.f),                              // circle
			Landform(K::Hollow, { { 0.33, 0.02 } }, 300.f, 5000.f),
			Landform(K::Hollow, { { 0.58, -0.12 } }, 250.f, 4000.f),
			Landform(K::Hilltop, { { 0.20, 0.246 } }, 700.f, 7400.f, 2900.f) };                           // the Keep's terrace; last, so the others keep their random draws
		P.OffTrailRelief = {
			Landform(K::Ridge, { { 0.405, -0.16 }, { 0.435, -0.12 }, { 0.468, -0.105 } }, 1150.f, 4550.f),
			Landform(K::Ridge, { { 0.492, -0.205 }, { 0.515, -0.16 }, { 0.548, -0.145 } }, 1300.f, 5200.f),
			Landform(K::Knoll, { { 0.913, -0.045 } }, 950.f, 5500.f),
			Landform(K::Hollow, { { 0.535, -0.197 } }, 300.f, 4600.f) };

		// The waterfall Spot and Approach lie on open ground downstream (south) of the pool, beside the gorge's head, where the walk
		// grid can enter; the trail reaches them from the gorge mouth. The gorge's own south ledge is not used (moved in Task 5 from
		// 0.684, 0.134 and 0.673, 0.121). A ground shot at the gate confirms the approach.
		P.Landmarks = {
			Landmark(ENagaraLandmarkId::Watchtower, FVector2D(0.435, -0.207), FVector2D(0.429, -0.223), 4000.f),
			Landmark(ENagaraLandmarkId::StoneCircle, FVector2D(0.27, 0.185), FVector2D(0.27, 0.1625), 3500.f),
			Landmark(ENagaraLandmarkId::Waterfall, FVector2D(0.6822, 0.1367), FVector2D(0.6778, 0.1333), 3000.f) };

		// The walled hill city (PLACEHOLDER name; Docs/Design/2026-12-01-world1-hill-city-temple-design.md). The temple
		// (Summit) is on ridge 3's crest: the places design's (0.72, -0.16) lay 29 m north of the crest, on the far flank, so
		// it moved south onto it. The market is 125 m down the south slope; the axis runs due north. Owner-approved change
		// 2026-12-01 (option A1): the footprint grew from 160 m to 200 m (125 m to the summit plus CityBehindSummit 75 m) so
		// the grand temple (front stair 22 m, terrace and back steps 87 m) sits whole on the ground it was built for; its hall
		// centre is at 142 m, 17 m past Summit. The market stays put (moving it 17 m down the axis re-routed trail seed 7 and
		// sealed 86 walkable cells by the waterfall pool, Plan.Water).
		// Terraces: market 0 for 33 m; a 40 m hillside (about 1:2.1) the switchback street climbs; a +18.75 m forecourt
		// at the temple stair's toe (73-82 m); a 22 m ramp under the temple stair; the summit +26 m from 104 m on (96 m deep).
		P.City.bSet = true;
		P.City.Summit = FVector2D(0.72, -0.136);
		P.City.Market = FVector2D(0.72, -0.136 + 12500.0 / PlanSizeY);
		P.City.Width = 11000.f;
		P.City.BlendBand = 3000.f;
		P.City.Terraces = { { 0.f, 0.f }, { 7300.f, 1875.f, 4000.f }, { 10400.f, 2600.f, 2200.f } };
		// its landmark: the trail ends at the main gate, passing 15 m outside it
		P.Landmarks.Add(Landmark(ENagaraLandmarkId::HillCity, P.City.Market, P.City.Market + FVector2D(0.0, 1500.0 / PlanSizeY), 9000.f));
		// the Raiders' Keep (places design 2026-11-29, place 1): faces north, the trail ends 7 m before its gate
		P.Landmarks.Add(Landmark(ENagaraLandmarkId::RaidersKeep, FVector2D(0.20, 0.24), FVector2D(0.20, 0.2275), 3500.f));
		return P;
	}
}

const FNagaraLandPlan& NagaraWorlds::LandPlan(int32 Index)
{
	static const FNagaraLandPlan World1 = MakeWorld1Plan();
	static const FNagaraLandPlan None;
	return Index == 1 ? World1 : None;
}

FNagaraTerrainSpec NagaraWorlds::WorldSpec(int32 Index, float InSpurSpacing)
{
	FNagaraTerrainSpec Spec = TerrainSpec(InSpurSpacing);
	const FNagaraLandPlan& Plan = LandPlan(Index);
	if (Plan.IsSet())
	{
		Spec.Plan = Plan;
		Spec.SpurSpacing = 0.f; // the plan draws the ridges
	}
	return Spec;
}
