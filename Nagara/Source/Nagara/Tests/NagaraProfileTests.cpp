// NAGARA - the loot profile save (Combat/NagaraProfileSave.h): a memory round trip keeps every field, versions upgrade or
// stay read-only, the bag fills and equipping swaps (loot core task 2). Memory only: no files.

#include "Misc/AutomationTest.h"
#include "NagaraProfileSave.h"
#include "Kismet/GameplayStatics.h"

#if WITH_DEV_AUTOMATION_TESTS

namespace
{
	constexpr EAutomationTestFlags NagaraProfileTestFlags = EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FNagaraProfileRoundTripTest, "Nagara.Loot.Profile.RoundTrip", NagaraProfileTestFlags)
bool FNagaraProfileRoundTripTest::RunTest(const FString&)
{
	const FNagaraLootTuning T;
	FRandomStream Rng(21);
	UNagaraProfileSave* A = NewObject<UNagaraProfileSave>();
	NagaraProfile::Upgrade(*A);
	for (int32 i = 0; i < 3; ++i)
	{
		A->Stash.Add(NagaraLoot::RollItem(ENagaraGearTier::Legendary, 4, 0u, A->NextItemId, Rng, T));
	}
	TestTrue(TEXT("a set piece goes in the bag"), NagaraProfile::AddToBag(*A, NagaraLoot::RollItem(ENagaraGearTier::Set, 2, 0u, A->NextItemId, Rng, T)));
	A->Gold = 345;

	TArray<uint8> Bytes;
	TestTrue(TEXT("the profile saves to memory"), UGameplayStatics::SaveGameToMemory(A, Bytes));
	UNagaraProfileSave* B = Cast<UNagaraProfileSave>(UGameplayStatics::LoadGameFromMemory(Bytes));
	if (!TestNotNull(TEXT("and loads back"), B))
	{
		return false;
	}
	TestEqual(TEXT("version kept"), B->Version, A->Version);
	TestEqual(TEXT("gold kept"), B->Gold, 345);
	TestEqual(TEXT("next id kept"), B->NextItemId, A->NextItemId);
	TestEqual(TEXT("owned set pieces kept"), B->OwnedSetMask, A->OwnedSetMask);
	TestTrue(TEXT("the set piece was marked owned"), A->OwnedSetMask != 0);
	TestEqual(TEXT("stash size kept"), B->Stash.Num(), 3);
	TestEqual(TEXT("bag size kept"), B->Bag.Num(), 1);
	TestEqual(TEXT("worn slots kept"), B->Worn.Num(), NagaraLoot::SlotCount);
	if (B->Stash.Num() == 3 && A->Stash.Num() == 3)
	{
		const FNagaraGearItem& X = A->Stash[1];
		const FNagaraGearItem& Y = B->Stash[1];
		bool bSame = X.Id == Y.Id && X.Slot == Y.Slot && X.Tier == Y.Tier && X.ItemLevel == Y.ItemLevel && X.Legendary == Y.Legendary
			&& X.Affixes.Num() == Y.Affixes.Num() && X.Main.Num() == Y.Main.Num();
		for (int32 i = 0; bSame && i < X.Affixes.Num(); ++i)
		{
			bSame = X.Affixes[i].Affix == Y.Affixes[i].Affix && FMath::IsNearlyEqual(X.Affixes[i].Value, Y.Affixes[i].Value);
		}
		TestTrue(TEXT("an item survives the round trip field for field"), bSame);
	}
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FNagaraProfileRulesTest, "Nagara.Loot.Profile.Rules", NagaraProfileTestFlags)
bool FNagaraProfileRulesTest::RunTest(const FString&)
{
	const FNagaraLootTuning T;
	FRandomStream Rng(8);
	UNagaraProfileSave* P = NewObject<UNagaraProfileSave>();
	TestTrue(TEXT("a fresh profile upgrades"), NagaraProfile::Upgrade(*P));
	TestEqual(TEXT("one worn entry per slot"), P->Worn.Num(), NagaraLoot::SlotCount);

	UNagaraProfileSave* Newer = NewObject<UNagaraProfileSave>();
	Newer->Version = UNagaraProfileSave::CurrentVersion + 1;
	TestFalse(TEXT("a save from a newer game is not upgraded (read-only)"), NagaraProfile::Upgrade(*Newer));
	UNagaraProfileSave* Older = NewObject<UNagaraProfileSave>();
	Older->Version = 0;
	TestTrue(TEXT("an older save is brought up to date"), NagaraProfile::Upgrade(*Older) && Older->Version == UNagaraProfileSave::CurrentVersion);

	for (int32 i = 0; i < UNagaraProfileSave::BagSize; ++i)
	{
		NagaraProfile::AddToBag(*P, NagaraLoot::RollItem(ENagaraGearTier::Magic, 1, 0u, P->NextItemId, Rng, T));
	}
	TestFalse(TEXT("a full bag takes no more"), NagaraProfile::AddToBag(*P, NagaraLoot::RollItem(ENagaraGearTier::Rare, 1, 0u, P->NextItemId, Rng, T)));
	TestEqual(TEXT("the bag holds 20"), P->Bag.Num(), UNagaraProfileSave::BagSize);

	// equip: the bag piece goes on, the worn piece of that slot comes back to the bag
	const FNagaraGearItem First = P->Bag[0];
	TestTrue(TEXT("equipping a bag piece works"), NagaraProfile::Equip(*P, 0));
	TestEqual(TEXT("it is worn in its slot"), P->Worn[int32(First.Slot)].Id, First.Id);
	const int32 BagAfterFirst = P->Bag.Num();
	int32 Same = INDEX_NONE;
	for (int32 i = 0; i < P->Bag.Num(); ++i)
	{
		if (P->Bag[i].Slot == First.Slot) { Same = i; break; }
	}
	if (Same != INDEX_NONE)
	{
		const int32 SecondId = P->Bag[Same].Id;
		TestTrue(TEXT("equipping a second piece of that slot works"), NagaraProfile::Equip(*P, Same));
		TestEqual(TEXT("the new piece is worn"), P->Worn[int32(First.Slot)].Id, SecondId);
		TestTrue(TEXT("the old piece went back to the bag"), P->Bag.ContainsByPredicate([&First](const FNagaraGearItem& I) { return I.Id == First.Id; }));
		TestEqual(TEXT("the bag size is unchanged by a swap"), P->Bag.Num(), BagAfterFirst);
	}
	TestFalse(TEXT("a bad bag index does nothing"), NagaraProfile::Equip(*P, 99));
	TestEqual(TEXT("the worn list feeds the stat sum"), NagaraProfile::WornList(*P).Num(), 1 + (Same != INDEX_NONE ? 0 : 0));
	return true;
}

#endif
