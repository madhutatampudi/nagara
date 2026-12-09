// NAGARA - the player's profile save for loot (loot core task 2; design Docs/Design/2026-11-28-highland-missions-loot-cave-design.md,
// "Saving"): the stash, the worn gear and bag, the owned set pieces, the gold. Slot "NagaraProfile", one version number for
// later changes. Saved on stash changes, on death, on world change and on quit (callers use UNagaraProfileSubsystem::Save).

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/SaveGame.h"
#include "Subsystems/GameInstanceSubsystem.h"
#include "NagaraLoot.h"
#include "NagaraProfileSave.generated.h"

UCLASS()
class NAGARA_API UNagaraProfileSave : public USaveGame
{
	GENERATED_BODY()

public:
	static constexpr int32 CurrentVersion = 1;
	static constexpr int32 StashSize = 40;
	static constexpr int32 BagSize = 20;

	UPROPERTY(SaveGame) int32 Version = CurrentVersion;
	/** Kept through death; filled at the stash chest */
	UPROPERTY(SaveGame) TArray<FNagaraGearItem> Stash;
	/** One entry per gear slot (ENagaraGearSlot order); Id 0 = nothing worn there */
	UPROPERTY(SaveGame) TArray<FNagaraGearItem> Worn;
	UPROPERTY(SaveGame) TArray<FNagaraGearItem> Bag;
	/** Owned set pieces: 4 bits per set (NagaraLoot::PickSetPiece) */
	UPROPERTY(SaveGame) int32 OwnedSetMask = 0;
	UPROPERTY(SaveGame) int32 NextItemId = 1;
	/** Counted, not spent yet (the design's gold) */
	UPROPERTY(SaveGame) int32 Gold = 0;
};

namespace NagaraProfile
{
	/** Worn sized to the slots, then any older save brought to the current version. False for a save from a newer game
	 *  (it is read but must not be overwritten). */
	NAGARA_API bool Upgrade(UNagaraProfileSave& Save);
	/** Into the bag unless it is full; a set piece is marked owned */
	NAGARA_API bool AddToBag(UNagaraProfileSave& Save, const FNagaraGearItem& Item);
	/** Puts bag piece BagIndex on; whatever was worn in that slot goes to the bag in its place */
	NAGARA_API bool Equip(UNagaraProfileSave& Save, int32 BagIndex);
	/** The worn pieces as a list for NagaraLoot::SumStats */
	NAGARA_API TArray<FNagaraGearItem> WornList(const UNagaraProfileSave& Save);
	/** Bag piece BagIndex into the stash (false when the stash is full or there is no such piece) */
	NAGARA_API bool MoveToStash(UNagaraProfileSave& Save, int32 BagIndex);
	/** Stash piece StashIndex into the bag (false when the bag is full or there is no such piece) */
	NAGARA_API bool MoveToBag(UNagaraProfileSave& Save, int32 StashIndex);
	/** The owned-set bits rebuilt from what is really held (stash, bag, worn): a set piece lost on death drops again */
	NAGARA_API int32 HeldSetMask(const UNagaraProfileSave& Save);
	/** Death (owner's option C): the pieces the player may keep, worn first (slot order), then the bag */
	NAGARA_API TArray<FNagaraGearItem> DeathPickList(const UNagaraProfileSave& Save);
	/** Death (option C): keeps entry PickIndex of DeathPickList and loses the rest of worn and bag. The kept piece goes to the
	 *  stash; when the stash is full it stays in the bag instead (builder's call on the design's open "stash full" question).
	 *  Returns the kept piece, or an empty item when there was nothing to keep (then nothing changes). */
	NAGARA_API FNagaraGearItem KeepOnDeath(UNagaraProfileSave& Save, int32 PickIndex);
}

/** Holds the profile for the session: loaded on start (a new one when none is saved), saved on demand */
UCLASS()
class NAGARA_API UNagaraProfileSubsystem : public UGameInstanceSubsystem
{
	GENERATED_BODY()

public:
	virtual void Initialize(FSubsystemCollectionBase& Collection) override;

	UNagaraProfileSave* GetProfile() const { return Profile; }
	/** Writes the profile to its slot; false when it came from a newer game version or the write failed */
	bool Save();

private:
	UPROPERTY() TObjectPtr<UNagaraProfileSave> Profile;
	bool bReadOnly = false;
};
