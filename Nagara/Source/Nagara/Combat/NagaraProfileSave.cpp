// NAGARA - the loot profile save (see NagaraProfileSave.h).

#include "NagaraProfileSave.h"
#include "Kismet/GameplayStatics.h"
#include "NagaraCLI.h"

namespace
{
	const TCHAR* GProfileSlot = TEXT("NagaraProfile");
}

bool NagaraProfile::Upgrade(UNagaraProfileSave& Save)
{
	if (Save.Version > UNagaraProfileSave::CurrentVersion)
	{
		return false;   // written by a newer game: read it, never overwrite it
	}
	if (Save.Worn.Num() != NagaraLoot::SlotCount)
	{
		Save.Worn.SetNum(NagaraLoot::SlotCount);
	}
	Save.NextItemId = FMath::Max(Save.NextItemId, 1);
	// version 0 -> 1: nothing to migrate yet
	Save.Version = UNagaraProfileSave::CurrentVersion;
	return true;
}

bool NagaraProfile::AddToBag(UNagaraProfileSave& Save, const FNagaraGearItem& Item)
{
	if (!Item.IsValid() || Save.Bag.Num() >= UNagaraProfileSave::BagSize)
	{
		return false;
	}
	Save.Bag.Add(Item);
	if (Item.Tier == ENagaraGearTier::Set && Item.SetId >= 0 && Item.SetPiece >= 0)
	{
		Save.OwnedSetMask |= int32(1u << (Item.SetId * NagaraLoot::PiecesPerSet + Item.SetPiece));
	}
	return true;
}

bool NagaraProfile::Equip(UNagaraProfileSave& Save, int32 BagIndex)
{
	if (!Save.Bag.IsValidIndex(BagIndex))
	{
		return false;
	}
	if (Save.Worn.Num() != NagaraLoot::SlotCount)
	{
		Save.Worn.SetNum(NagaraLoot::SlotCount);
	}
	const FNagaraGearItem Item = Save.Bag[BagIndex];
	const int32 S = FMath::Clamp(int32(Item.Slot), 0, NagaraLoot::SlotCount - 1);
	const FNagaraGearItem Old = Save.Worn[S];
	Save.Worn[S] = Item;
	if (Old.IsValid())
	{
		Save.Bag[BagIndex] = Old;      // the piece it replaces takes its place in the bag
	}
	else
	{
		Save.Bag.RemoveAt(BagIndex);
	}
	return true;
}

TArray<FNagaraGearItem> NagaraProfile::WornList(const UNagaraProfileSave& Save)
{
	TArray<FNagaraGearItem> Out;
	for (const FNagaraGearItem& I : Save.Worn)
	{
		if (I.IsValid()) { Out.Add(I); }
	}
	return Out;
}

void UNagaraProfileSubsystem::Initialize(FSubsystemCollectionBase& Collection)
{
	Super::Initialize(Collection);
	// scripted checks start from an empty profile: the player's real save neither feeds nor fails them
	if (!NagaraCLI::IsAutomatedCheck() && UGameplayStatics::DoesSaveGameExist(GProfileSlot, 0))
	{
		Profile = Cast<UNagaraProfileSave>(UGameplayStatics::LoadGameFromSlot(GProfileSlot, 0));
	}
	if (!Profile)
	{
		Profile = NewObject<UNagaraProfileSave>(this);
	}
	bReadOnly = !NagaraProfile::Upgrade(*Profile);
}

bool UNagaraProfileSubsystem::Save()
{
	// scripted checks pick gear up too: they must never write the player's real profile
	if (!Profile || bReadOnly || NagaraCLI::IsAutomatedCheck())
	{
		return false;
	}
	return UGameplayStatics::SaveGameToSlot(Profile, GProfileSlot, 0);
}
