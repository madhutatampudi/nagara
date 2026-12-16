// NAGARA - a hand-made land plan: outline, river, waterfall, landforms and landmarks, all as data.
// Plan: Docs/Plans/2026-11-28-highland-land-step1-plan.md. Data only; the rules live in NagaraTerrainPlan.cpp.
// Landmark names are PLACEHOLDERS, not lore.

#pragma once

#include "CoreMinimal.h"

enum class ENagaraLandformKind : uint8 { Ridge, Knoll, Hilltop, Hollow };

/** PLACEHOLDER names */
enum class ENagaraLandmarkId : uint8 { Waterfall, Watchtower, StoneCircle, HillCity, RaidersKeep };

struct FNagaraPlannedLandform
{
	ENagaraLandformKind Kind = ENagaraLandformKind::Ridge;
	/** Fractions; a Ridge's crest polyline, else one point (the centre) */
	TArray<FVector2D> Line;
	/** cm above the land under it; a Hollow's depth (positive) */
	float Height = 0.f;
	/** cm; footprint (Ridge: reach of each crest hill from the line) */
	float Radius = 0.f;
	/** cm; level top (Knoll, Hilltop), 0 = none */
	float FlatTopRadius = 0.f;
	/** Unit direction the rock face looks (Knoll); zero = no face */
	FVector2D SteepSide = FVector2D::ZeroVector;
	/** Ridge only: a natural rocky spine instead of a chain of round hills. Height = crest height (cm), Radius = half-width
	 *  of the base (cm). The crest wanders, rises and dips (saddles <= 25 deg) and throws side spurs. */
	bool bSpine = false;
};

/** cm beyond a landmark's FootprintRadius that sites, region seeds and other trail ends keep from its Spot */
constexpr float LandmarkKeepClearExtra = 6000.f;

struct FNagaraPlannedLandmark
{
	ENagaraLandmarkId Id = ENagaraLandmarkId::Waterfall;
	/** Fractions; where its trail ends (tower top's edge, circle rim, pool shore) */
	FVector2D Spot = FVector2D::ZeroVector;
	/** Fractions; the trail must pass within 10 m of here (walkable side) */
	FVector2D Approach = FVector2D::ZeroVector;
	/** cm; sites, region seeds and other trail ends keep this + LandmarkKeepClearExtra away */
	float FootprintRadius = 0.f;
};

struct FNagaraPlannedWaterfall
{
	/** Fractions */
	FVector2D Lip = FVector2D::ZeroVector;
	FVector2D Pool = FVector2D::ZeroVector;
	/** cm from the plunge pool's surface to the lip */
	float Drop = 1200.f;
	float Width = 800.f;
	/** cm */
	float PoolRadius = 900.f;
};

/** cm along the city's axis of sloped bank below a terrace (its default Bank) */
constexpr float CityTerraceBank = 1100.f;
/** cm the city's footprint runs on past its Summit (the temple, its back steps and the back gate).
 *  Owner-approved change 2026-12-01: 3500 -> 7500, the footprint grew from 160 m to 200 m so the temple fits whole. */
constexpr float CityBehindSummit = 7500.f;

/** One level of the hill city's terraced ground (Docs/Plans/2026-12-01-world1-hill-city-plan.md, Task 3). The ground rises
 *  from the terrace before over Bank cm, ending at Along, and is level from there to the next bank. */
struct FNagaraCityTerrace
{
	float Along = 0.f;              // cm from the market edge, up the slope
	float Height = 0.f;             // cm above the market
	float Bank = CityTerraceBank;   // cm of sloped bank below this terrace
};

/** The walled hill city (PLACEHOLDER name): an oriented rectangle from the market edge (Market) up the slope, past the
 *  temple (Summit) by CityBehindSummit, Width across. The ground inside is re-shaped into Terraces and blended into the
 *  land round it over BlendBand. bSet = false: no city, the land is untouched. */
struct FNagaraPlannedCity
{
	bool bSet = false;
	FVector2D Market = FVector2D::ZeroVector;   // fractions: centre of the main gate (the trail end)
	FVector2D Summit = FVector2D::ZeroVector;   // fractions: temple centre; Market->Summit is the long axis
	float Width = 11000.f;                      // cm across the slope
	float BlendBand = 3000.f;                   // cm
	TArray<FNagaraCityTerrace> Terraces;        // ascending Along; the last one is the summit
};

struct FNagaraLandPlan
{
	/** Fractions (of SizeX, SizeY), closed polygon, 12-20 points, counter-clockwise */
	TArray<FVector2D> Outline;
	/** Fractions, 4-8 control points, from the waterfall pool downstream */
	TArray<FVector2D> River;
	/** cm of river below the pool walled on both banks */
	float GorgeLength = 6000.f;
	/** cm */
	float GorgeWallHeight = 900.f;
	FNagaraPlannedWaterfall Waterfall;
	TArray<FNagaraPlannedLandform> Landforms;
	TArray<FNagaraPlannedLandform> OffTrailRelief;
	TArray<FNagaraPlannedLandmark> Landmarks;
	/** The hill city (world 1 only); its ground is shaped last, after erosion and the trails */
	FNagaraPlannedCity City;
	/** Small bumps per 100 ha, only where the bump noise allows */
	float BumpsPer100Ha = 26.f;
	/** cm */
	float BumpNoiseScale = 25000.f;
	/** Bumps only where the noise (-1..1) is above this */
	float BumpNoiseCut = 0.15f;
	/** Natural relief over the whole land (rolling hills, gullies, rock steps, broken ground): 1 = as designed, 0 = none */
	float ReliefScale = 1.f;

	bool IsSet() const { return Outline.Num() >= 3; }
};
