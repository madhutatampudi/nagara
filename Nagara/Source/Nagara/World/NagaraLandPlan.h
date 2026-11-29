// NAGARA - a hand-made land plan: outline, river, waterfall, landforms and landmarks, all as data.
// Plan: Docs/Plans/2026-11-28-highland-land-step1-plan.md. Data only; the rules live in NagaraTerrainPlan.cpp.
// Landmark names are PLACEHOLDERS, not lore.

#pragma once

#include "CoreMinimal.h"

enum class ENagaraLandformKind : uint8 { Ridge, Knoll, Hilltop, Hollow };

/** PLACEHOLDER names */
enum class ENagaraLandmarkId : uint8 { Waterfall, Watchtower, StoneCircle };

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
	/** cm, 800..1500 */
	float Drop = 1200.f;
	/** cm */
	float PoolRadius = 900.f;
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
	TArray<FNagaraPlannedLandmark> Landmarks;
	/** Small bumps per 100 ha, only where the bump noise allows */
	float BumpsPer100Ha = 26.f;
	/** cm */
	float BumpNoiseScale = 25000.f;
	/** Bumps only where the noise (-1..1) is above this */
	float BumpNoiseCut = 0.15f;

	bool IsSet() const { return Outline.Num() >= 3; }
};
