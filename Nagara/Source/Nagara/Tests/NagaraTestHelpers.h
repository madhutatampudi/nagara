// NAGARA - helpers shared by the automation tests (header only, test builds only).

#pragma once

#include "CoreMinimal.h"
#include "NagaraTerrain.h"

namespace NagaraTestHelpers
{
	/** Longest run of border samples that stays on one row or column: a straight border the player would see.
	 *  Ids holds one value per sample (a region, wet or dry, inside or outside); a border is where neighbours differ. */
	inline int32 LongestStraightRun(const FNagaraTerrain& T, const TArray<uint8>& Ids, FIntPoint* OutWhere = nullptr)
	{
		int32 Longest = 0;
		auto Note = [&](int32 Run, int32 X, int32 Y) { if (Run > Longest) { Longest = Run; if (OutWhere) { *OutWhere = FIntPoint(X, Y); } } };
		// a border between columns x and x+1, followed down the rows
		for (int32 X = 0; X + 1 < T.NumX; ++X)
		{
			int32 Run = 0;
			for (int32 Y = 0; Y < T.NumY; ++Y)
			{
				Run = Ids[Y * T.NumX + X] != Ids[Y * T.NumX + X + 1] ? Run + 1 : 0;
				Note(Run, X, Y);
			}
		}
		// a border between rows y and y+1, followed along the columns
		for (int32 Y = 0; Y + 1 < T.NumY; ++Y)
		{
			int32 Run = 0;
			for (int32 X = 0; X < T.NumX; ++X)
			{
				Run = Ids[Y * T.NumX + X] != Ids[(Y + 1) * T.NumX + X] ? Run + 1 : 0;
				Note(Run, X, Y);
			}
		}
		return Longest;
	}
}
