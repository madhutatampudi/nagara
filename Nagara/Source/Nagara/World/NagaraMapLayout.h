// NAGARA - seeded layout of one open level (Phase 5, open chunk map). Pure data and rules, no actors:
// a grid of chunks with height tiers, rivers, open or closed edges and a type per chunk.
// Design: Docs/Design/2026-11-13-open-chunk-map-design.md

#pragma once

#include "CoreMinimal.h"

enum class ENagaraChunkType : uint8
{
	Blocked,     // rock mass, not walkable
	DeepWater,   // river too deep to cross, not walkable
	Ford,        // shallow river crossing, waded slowly
	Forest,
	Clearing,
	Ruin,
	Camp,        // raiders
	TrapGround,
	Cache,       // reward guarded by spikes
	Secret,      // rare reward behind a cracked wall
	Puzzle,      // push-block opens a walled reward
	Elite,       // warden
	Start,
	Goal
};

enum class ENagaraEdge : uint8
{
	Open,     // same tier, walk straight across
	Ramp,     // one tier apart, joined by a slope
	Ridge,    // same tier, closed by rock
	Cliff,    // different tiers with no slope (can be dropped down, never climbed)
	Blocked   // one side is not walkable, or the map border
};

struct FNagaraChunk
{
	ENagaraChunkType Type = ENagaraChunkType::Forest;
	/** Height level: 0 low, 1 mid, 2 high */
	int8 Tier = 0;
	/** 1 (easy) upward; rises with distance from the start and with the level number */
	uint8 Difficulty = 1;
	int32 Variant = 0;
	/** Steps from the start over open edges; INDEX_NONE if unreachable */
	int32 Distance = INDEX_NONE;
	/** On the hinted route from start to goal */
	bool bOnPath = false;
	/** Edge toward +X (forward) and toward +Y */
	ENagaraEdge EdgeX = ENagaraEdge::Blocked;
	ENagaraEdge EdgeY = ENagaraEdge::Blocked;
};

struct FNagaraMapLayout
{
	int32 Seed = 0;
	int32 Level = 1;
	/** Chunks along X (start to goal) and along Y */
	int32 Length = 0;
	int32 Width = 0;
	TArray<FNagaraChunk> Chunks;
	FIntPoint Start = FIntPoint::ZeroValue;
	FIntPoint Goal = FIntPoint::ZeroValue;

	bool IsInside(int32 X, int32 Y) const { return X >= 0 && Y >= 0 && X < Length && Y < Width; }
	bool IsInside(const FIntPoint& P) const { return IsInside(P.X, P.Y); }
	int32 Index(int32 X, int32 Y) const { return Y * Length + X; }
	int32 Index(const FIntPoint& P) const { return Index(P.X, P.Y); }
	FIntPoint Cell(int32 Index) const { return FIntPoint(Index % Length, Index / Length); }
	const FNagaraChunk& At(int32 X, int32 Y) const { return Chunks[Index(X, Y)]; }
	const FNagaraChunk& At(const FIntPoint& P) const { return Chunks[Index(P)]; }
	FNagaraChunk& At(int32 X, int32 Y) { return Chunks[Index(X, Y)]; }
	FNagaraChunk& At(const FIntPoint& P) { return Chunks[Index(P)]; }

	/** Edge between a chunk and its neighbour in Dir (0 +X, 1 +Y, 2 -X, 3 -Y); Blocked at the border */
	ENagaraEdge GetEdge(const FIntPoint& P, int32 Dir) const;
	/** True if the hero can walk from P to its neighbour in Dir and back */
	bool CanWalk(const FIntPoint& P, int32 Dir) const;
};

namespace NagaraMap
{
	NAGARA_API bool IsWalkable(ENagaraChunkType Type);
	NAGARA_API FIntPoint DirOffset(int32 Dir);

	/** Builds a level. The same arguments always give the same level. */
	NAGARA_API FNagaraMapLayout Generate(int32 Seed, int32 Length = 32, int32 Width = 20, int32 Level = 1);

	/** Empty when sound; otherwise the first problem (unreachable chunks, fewer than two routes, missing content...) */
	NAGARA_API FString Validate(const FNagaraMapLayout& Layout);

	/** Number of routes from start to goal that share no edge, counted up to MaxRoutes */
	NAGARA_API int32 CountSeparateRoutes(const FNagaraMapLayout& Layout, int32 MaxRoutes = 2);

	NAGARA_API int32 CountType(const FNagaraMapLayout& Layout, ENagaraChunkType Type);

	/** One line of counts for logs, e.g. "640 chunks: forest 301, camp 44, ..." */
	NAGARA_API FString Describe(const FNagaraMapLayout& Layout);

	/** Text picture of the level, one character per chunk, for logs and bug reports */
	NAGARA_API FString Draw(const FNagaraMapLayout& Layout);
}
