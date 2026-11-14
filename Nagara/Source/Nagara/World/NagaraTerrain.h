// NAGARA - map generation v2: one continuous generated world (Phase 5, third pass). Pure data and rules, no actors:
// organic regions, a smooth height field, rivers and lakes, and the sites where content stands on flat pads.
// Design: Docs/Design/2026-11-14-map-generation-v2-design.md

#pragma once

#include "CoreMinimal.h"
#include "NagaraMapLayout.h"

/** Every size is in cm. Defaults are the approved level 1: 1.8 km from start to goal, 1.2 km across. */
struct FNagaraTerrainSpec
{
	/** Length from start to goal, and width across */
	float SizeX = 180000.f;
	float SizeY = 120000.f;
	/** Extra length per level within a loop */
	float LengthPerLevel = 6000.f;
	/** Spacing of height samples */
	float CellSize = 200.f;

	/** Regions wanted, and the closest two region centres may be */
	int32 NumRegions = 24;
	float MinRegionSpacing = 22000.f;
	/** How far region borders are pushed around by noise, so none runs straight */
	float BorderWarp = 6000.f;
	/** Width of the smooth blend between the heights of neighbouring regions */
	float RegionBlend = 5000.f;

	/** Height of the rolling hills laid over the region heights */
	float HillAmplitude = 900.f;
	/** Region heights: the start is lowest, the goal highest */
	float RegionHeightMin = 0.f;
	float RegionHeightMax = 1600.f;
	/** Random spread of a region's height around its place on the climb, for valleys and plateaus */
	float RegionHeightSpread = 350.f;

	/** Steepest slope the hero and enemies can walk up, in degrees */
	float MaxWalkSlopeDeg = 35.f;
};

struct FNagaraRegion
{
	/** Centre of the region before its borders were warped, in local space */
	FVector2D Seed = FVector2D::ZeroVector;
	ENagaraChunkType Type = ENagaraChunkType::Forest;
	float BaseHeight = 0.f;
	/** 1 (easy) upward; rises with distance from the start and with the level */
	uint8 Difficulty = 1;
	/** Regions crossed from the start region */
	int32 Distance = 0;
	TArray<int32> Neighbours;
};

/**
 * Local space: X runs 0..SizeX from start to goal, Y runs -SizeY/2..+SizeY/2, heights are cm above the generator.
 * Sample (x, y) sits at (x * CellSize, -SizeY/2 + y * CellSize); arrays are indexed y * NumX + x.
 */
struct FNagaraTerrain
{
	int32 Seed = 0;
	int32 Level = 1;
	FNagaraTerrainSpec Spec;
	/** Length of this level (grows with the level) and its width */
	float SizeX = 0.f;
	float SizeY = 0.f;
	int32 NumX = 0;
	int32 NumY = 0;

	TArray<float> Height;
	TArray<uint8> RegionId;
	TArray<FNagaraRegion> Regions;
	int32 StartRegion = 0;
	int32 GoalRegion = 0;

	/** Water surface height per sample; -BIG_NUMBER where there is no water */
	TArray<float> WaterSurface;

	int32 Index(int32 X, int32 Y) const { return Y * NumX + X; }
	bool IsInside(int32 X, int32 Y) const { return X >= 0 && Y >= 0 && X < NumX && Y < NumY; }
	FVector2D SampleLocal(int32 X, int32 Y) const { return FVector2D(X * Spec.CellSize, -SizeY * 0.5f + Y * Spec.CellSize); }
};

namespace NagaraTerrain
{
	/** Builds a world. The same arguments always give the same world. */
	NAGARA_API FNagaraTerrain Generate(int32 Seed, int32 Level = 1, const FNagaraTerrainSpec& Spec = FNagaraTerrainSpec());

	/** Ground height at a local point, interpolated between samples; clamped to the map */
	NAGARA_API float SampleHeight(const FNagaraTerrain& T, const FVector2D& Local);
	/** Steepness of the ground at a local point, in degrees */
	NAGARA_API float SlopeDegAt(const FNagaraTerrain& T, const FVector2D& Local);
	/** Water depth at a local point; 0 where dry */
	NAGARA_API float SampleWaterDepth(const FNagaraTerrain& T, const FVector2D& Local);
	/** Region of the nearest sample */
	NAGARA_API int32 RegionAt(const FNagaraTerrain& T, const FVector2D& Local);

	/** One line of counts for logs */
	NAGARA_API FString Describe(const FNagaraTerrain& T);
}
