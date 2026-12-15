// NAGARA - pure rules for the open-world boon drafts: the opening pick at the start shrine and the elite pick.
// Seeded from the RUN seed (never from an object's name), so each loop offers something different and a seed reproduces.
// Boon names stay PLACEHOLDER until the owner's narrative lock.
#pragma once

#include "CoreMinimal.h"
#include "NagaraStoryTypes.h"

namespace NagaraBoonRules
{
	enum class EDraftStage : uint8 { Opening = 0, Elite = 1 };

	/** The boons that visibly change a move; the only ones the opening draft may hold (owner, 2026-12-15) */
	inline TArray<FName> OpeningIds()
	{
		return { FName(TEXT("LightningRiposte")), FName(TEXT("BastionEcho")), FName(TEXT("MirageSlash")), FName(TEXT("ShatterWave")) };
	}

	inline TArray<FNagaraBoonDef> OpeningPool()
	{
		TArray<FNagaraBoonDef> Out;
		const TArray<FName> Ids = OpeningIds();
		for (const FNagaraBoonDef& D : DefaultPool())
		{
			if (Ids.Contains(D.Id)) { Out.Add(D); }
		}
		return Out;
	}

	/** Stable, well-mixed seed for one draft: same run seed + stage + level always gives the same three cards */
	inline int32 DraftSeed(int32 RunSeed, EDraftStage Stage, int32 Level)
	{
		uint32 H = uint32(RunSeed) * 2654435761u;
		H ^= (uint32(Stage) + 1u) * 0x9E3779B1u;
		H = H * 2246822519u + uint32(Level) * 3266489917u;
		H ^= H >> 15;
		H *= 2246822519u;
		H ^= H >> 13;
		return int32(H & 0x7fffffffu);
	}

	/** The opening pick: 3 of the 4 visible-move boons */
	inline TArray<FName> RollOpening(int32 RunSeed, int32 Level, const TMap<FName, int32>& Owned = TMap<FName, int32>())
	{
		FRandomStream Rng(DraftSeed(RunSeed, EDraftStage::Opening, Level));
		return RollDraft(OpeningPool(), Owned, false, Rng, 3);
	}

	/** The elite pick: the whole pool, weighted towards the branch already owned (and upgrades of owned boons) */
	inline TArray<FName> RollEliteDraft(int32 RunSeed, int32 Level, const TMap<FName, int32>& Owned)
	{
		FRandomStream Rng(DraftSeed(RunSeed, EDraftStage::Elite, Level));
		return RollDraft(DefaultPool(), Owned, true, Rng, 3);
	}

	/** Once per run */
	inline bool OpeningOfferDue(bool bOpeningAlreadyOffered) { return !bOpeningAlreadyOffered; }

	/** Once per level visit: LastEliteOfferLevel is 0 until one has been offered */
	inline bool EliteOfferDue(int32 LastEliteOfferLevel, int32 Level) { return LastEliteOfferLevel != Level; }
}
