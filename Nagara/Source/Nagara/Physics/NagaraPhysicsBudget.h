// NAGARA - pure physics budget rules (no UObjects), shared by the subsystem and unit tests.

#pragma once

#include "CoreMinimal.h"

/** One physics body competing for an active simulation slot */
struct FNagaraBodyCandidate
{
	float DistanceSq = 0.f;       // squared distance to the player (cm^2)
	int32 Priority = 0;           // higher wins
	bool bCurrentlyActive = false;
	bool bAlwaysActive = false;   // ignores distance; still counts toward the cap
};

namespace NagaraPhysics
{
	/**
	 *  Chooses which bodies may simulate this update.
	 *  Eligible = always-active, or within ActivateRadius (or DeactivateRadius if already active, giving hysteresis).
	 *  Eligible bodies are ranked by always-active, then priority, then distance; the first MaxActive win.
	 */
	inline void SelectActiveBodies(TConstArrayView<FNagaraBodyCandidate> Candidates, int32 MaxActive,
		float ActivateRadius, float DeactivateRadius, TArray<bool>& OutActive)
	{
		OutActive.Init(false, Candidates.Num());

		const float ActivateSq = FMath::Square(ActivateRadius);
		const float DeactivateSq = FMath::Square(FMath::Max(ActivateRadius, DeactivateRadius));

		TArray<int32> Eligible;
		Eligible.Reserve(Candidates.Num());
		for (int32 i = 0; i < Candidates.Num(); ++i)
		{
			const FNagaraBodyCandidate& C = Candidates[i];
			const float LimitSq = C.bCurrentlyActive ? DeactivateSq : ActivateSq;
			if (C.bAlwaysActive || C.DistanceSq <= LimitSq)
			{
				Eligible.Add(i);
			}
		}

		Eligible.Sort([&Candidates](int32 A, int32 B)
		{
			const FNagaraBodyCandidate& CA = Candidates[A];
			const FNagaraBodyCandidate& CB = Candidates[B];
			if (CA.bAlwaysActive != CB.bAlwaysActive) { return CA.bAlwaysActive; }
			if (CA.Priority != CB.Priority) { return CA.Priority > CB.Priority; }
			return CA.DistanceSq < CB.DistanceSq;
		});

		const int32 Count = FMath::Min(FMath::Max(MaxActive, 0), Eligible.Num());
		for (int32 i = 0; i < Count; ++i)
		{
			OutActive[Eligible[i]] = true;
		}
	}

	/**
	 *  Chooses debris to remove: everything older than Lifetime, then the oldest pieces above MaxDebris.
	 *  SpawnTimes must be ordered oldest first. Output indices are ascending.
	 */
	inline void SelectDebrisToRemove(TConstArrayView<double> SpawnTimes, double Now, float Lifetime, int32 MaxDebris,
		TArray<int32>& OutRemove)
	{
		OutRemove.Reset();
		int32 Expired = 0;
		while (Expired < SpawnTimes.Num() && Now - SpawnTimes[Expired] >= Lifetime)
		{
			++Expired;
		}
		const int32 OverCap = FMath::Max(0, (SpawnTimes.Num() - Expired) - FMath::Max(MaxDebris, 0));
		for (int32 i = 0; i < Expired + OverCap; ++i)
		{
			OutRemove.Add(i);
		}
	}

	/** Absolute body limit: the soft cap plus a margin for bodies finishing their motion */
	inline int32 GetHardCap(int32 MaxActive, float Margin)
	{
		return FMath::Max(MaxActive, FMath::CeilToInt(MaxActive * (1.f + FMath::Max(Margin, 0.f))));
	}

	/** How many existing active ragdolls must be frozen before one more may start */
	inline int32 NumRagdollsToFreeze(int32 ActiveRagdolls, int32 MaxRagdolls)
	{
		return FMath::Max(0, ActiveRagdolls + 1 - FMath::Max(MaxRagdolls, 1));
	}

	/** Pressure plate: active when the weight on it reaches the requirement; a latched plate stays active */
	inline bool ComputePlateState(float MassOnPlateKg, float RequiredMassKg, bool bLatch, bool bWasActive)
	{
		return (bLatch && bWasActive) || MassOnPlateKg >= RequiredMassKg;
	}

	/** Splits a box of Size into a grid of roughly cubic pieces, at most MaxPieces in total */
	inline FIntVector ComputeBreakGrid(const FVector& Size, int32 MaxPieces, float TargetPieceSize)
	{
		auto Cells = [](double Extent, float Piece) { return FMath::Max(1, FMath::RoundToInt(Extent / FMath::Max(Piece, 1.f))); };
		FIntVector Grid(Cells(Size.X, TargetPieceSize), Cells(Size.Y, TargetPieceSize), Cells(Size.Z, TargetPieceSize));
		MaxPieces = FMath::Max(MaxPieces, 1);
		while (Grid.X * Grid.Y * Grid.Z > MaxPieces)
		{
			// shrink the axis with the most cells first
			int32& Largest = (Grid.X >= Grid.Y && Grid.X >= Grid.Z) ? Grid.X : (Grid.Y >= Grid.Z ? Grid.Y : Grid.Z);
			Largest = FMath::Max(1, Largest - 1);
		}
		return Grid;
	}
}
