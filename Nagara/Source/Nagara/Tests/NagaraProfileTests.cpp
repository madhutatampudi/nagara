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

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FNagaraProfileStashDeathTest, "Nagara.Loot.Profile.StashAndDeath", NagaraProfileTestFlags)
bool FNagaraProfileStashDeathTest::RunTest(const FString&)
{
	auto Piece = [](int32 Id, ENagaraGearSlot Slot) { FNagaraGearItem I; I.Id = Id; I.Slot = Slot; return I; };
	UNagaraProfileSave* P = NewObject<UNagaraProfileSave>();
	NagaraProfile::Upgrade(*P);
	P->Bag = { Piece(1, ENagaraGearSlot::Ring), Piece(2, ENagaraGearSlot::Helm), Piece(3, ENagaraGearSlot::Weapon) };

	// stash: pieces move both ways, never past either cap
	TestTrue(TEXT("bag piece into the stash"), NagaraProfile::MoveToStash(*P, 1));
	TestTrue(TEXT("moved: stash 1, bag 2"), P->Stash.Num() == 1 && P->Stash[0].Id == 2 && P->Bag.Num() == 2);
	TestTrue(TEXT("and back into the bag"), NagaraProfile::MoveToBag(*P, 0));
	TestTrue(TEXT("moved back: stash 0, bag 3"), P->Stash.Num() == 0 && P->Bag.Num() == 3 && P->Bag.Last().Id == 2);
	TestFalse(TEXT("no such bag piece"), NagaraProfile::MoveToStash(*P, 7));
	UNagaraProfileSave* Full = NewObject<UNagaraProfileSave>();
	NagaraProfile::Upgrade(*Full);
	for (int32 i = 0; i < UNagaraProfileSave::StashSize; ++i) { Full->Stash.Add(Piece(100 + i, ENagaraGearSlot::Ring)); }
	for (int32 i = 0; i < UNagaraProfileSave::BagSize; ++i) { Full->Bag.Add(Piece(200 + i, ENagaraGearSlot::Ring)); }
	TestFalse(TEXT("a full stash takes nothing"), NagaraProfile::MoveToStash(*Full, 0));
	TestFalse(TEXT("a full bag takes nothing"), NagaraProfile::MoveToBag(*Full, 0));
	TestTrue(TEXT("nothing moved"), Full->Stash.Num() == UNagaraProfileSave::StashSize && Full->Bag.Num() == UNagaraProfileSave::BagSize);

	// death (option C): worn first, then the bag; keep one, lose the rest; the kept piece goes to the stash
	// set pieces: the worn helm (set 0, piece 1) is kept, the carried ring (set 1, piece 3) is lost, the stashed amulet
	// (set 0, piece 2) was safe all along; only the lost one may drop again
	auto SetPiece = [&](int32 Id, ENagaraGearSlot Slot, int32 Set, int32 PieceIdx)
	{
		FNagaraGearItem I = Piece(Id, Slot); I.Tier = ENagaraGearTier::Set; I.SetId = Set; I.SetPiece = PieceIdx; return I;
	};
	auto Bit = [](int32 Set, int32 PieceIdx) { return int32(1u << (Set * NagaraLoot::PiecesPerSet + PieceIdx)); };
	UNagaraProfileSave* D = NewObject<UNagaraProfileSave>();
	NagaraProfile::Upgrade(*D);
	D->Worn[int32(ENagaraGearSlot::Helm)] = SetPiece(10, ENagaraGearSlot::Helm, 0, 1);
	D->Bag = { SetPiece(11, ENagaraGearSlot::Ring, 1, 3), Piece(12, ENagaraGearSlot::Weapon) };
	D->Stash = { SetPiece(9, ENagaraGearSlot::Amulet, 0, 2) };
	D->OwnedSetMask = Bit(0, 1) | Bit(1, 3) | Bit(0, 2);
	const TArray<FNagaraGearItem> List = NagaraProfile::DeathPickList(*D);
	TestTrue(TEXT("pick list: worn then bag"), List.Num() == 3 && List[0].Id == 10 && List[1].Id == 11 && List[2].Id == 12);
	const FNagaraGearItem Kept = NagaraProfile::KeepOnDeath(*D, 0);
	TestEqual(TEXT("the picked piece is kept"), Kept.Id, 10);
	TestEqual(TEXT("bag emptied"), D->Bag.Num(), 0);
	TestEqual(TEXT("worn still one entry per slot"), D->Worn.Num(), NagaraLoot::SlotCount);
	TestEqual(TEXT("nothing worn"), NagaraProfile::WornList(*D).Num(), 0);
	TestTrue(TEXT("kept piece added to the stash, old stash kept"), D->Stash.Num() == 2 && D->Stash[0].Id == 9 && D->Stash[1].Id == 10);
	TestEqual(TEXT("the lost set piece is no longer owned; the kept and the stashed ones still are"), D->OwnedSetMask,
		Bit(0, 1) | Bit(0, 2));

	// a full stash: the kept piece stays in the bag
	Full->Worn[0] = Piece(300, ENagaraGearSlot::Weapon);
	const FNagaraGearItem KeptFull = NagaraProfile::KeepOnDeath(*Full, 0);
	TestTrue(TEXT("full stash: kept piece in the bag"), KeptFull.Id == 300 && Full->Bag.Num() == 1 && Full->Bag[0].Id == 300
		&& Full->Stash.Num() == UNagaraProfileSave::StashSize);

	// nothing to keep: nothing changes
	UNagaraProfileSave* E = NewObject<UNagaraProfileSave>();
	NagaraProfile::Upgrade(*E);
	E->Stash = { Piece(5, ENagaraGearSlot::Ring) };
	TestFalse(TEXT("nothing to keep"), NagaraProfile::KeepOnDeath(*E, 0).IsValid());
	TestEqual(TEXT("stash untouched"), E->Stash.Num(), 1);
	return true;
}

#endif
