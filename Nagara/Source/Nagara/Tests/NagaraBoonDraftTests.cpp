// NAGARA - unit tests for the open-world boon draft rules (opening pick, elite pick, once-only gates).

#include "Misc/AutomationTest.h"
#include "NagaraBoonDraft.h"

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FNagaraBoonDraftTest, "Nagara.Story.BoonDraft", EAutomationTestFlags_ApplicationContextMask | EAutomationTestFlags::EngineFilter)
bool FNagaraBoonDraftTest::RunTest(const FString& Parameters)
{
	const TArray<FName> Allowed = NagaraBoonRules::OpeningIds();
	TestEqual(TEXT("The opening pool holds the four visible-move boons"), NagaraBoonRules::OpeningPool().Num(), 4);

	TSet<FString> Distinct;
	for (int32 Seed = 1; Seed <= 60; ++Seed)
	{
		const TArray<FName> A = NagaraBoonRules::RollOpening(Seed * 7919, 1);
		const TArray<FName> B = NagaraBoonRules::RollOpening(Seed * 7919, 1);
		TestEqual(TEXT("Opening draft offers 3 cards"), A.Num(), 3);
		TestTrue(TEXT("Same run seed gives the same draft"), A == B);
		TestTrue(TEXT("Cards are distinct"), A[0] != A[1] && A[1] != A[2] && A[0] != A[2]);
		for (const FName& Id : A) { TestTrue(TEXT("Opening cards come from the four"), Allowed.Contains(Id)); }
		FString Key;
		for (const FName& Id : A) { Key += Id.ToString() + TEXT("|"); }
		Distinct.Add(Key);
	}
	TestTrue(TEXT("Different run seeds offer different drafts"), Distinct.Num() > 1);

	TestTrue(TEXT("Draft seed differs by run seed, stage and level"),
		NagaraBoonRules::DraftSeed(5, NagaraBoonRules::EDraftStage::Opening, 1) != NagaraBoonRules::DraftSeed(6, NagaraBoonRules::EDraftStage::Opening, 1)
		&& NagaraBoonRules::DraftSeed(5, NagaraBoonRules::EDraftStage::Opening, 1) != NagaraBoonRules::DraftSeed(5, NagaraBoonRules::EDraftStage::Elite, 1)
		&& NagaraBoonRules::DraftSeed(5, NagaraBoonRules::EDraftStage::Elite, 1) != NagaraBoonRules::DraftSeed(5, NagaraBoonRules::EDraftStage::Elite, 2));

	// elite pick: 3 cards from the whole pool, never a maxed boon, and it leans towards the owned branch
	TMap<FName, int32> Owned;
	Owned.Add(TEXT("LightningRiposte"), 3);
	Owned.Add(TEXT("BastionEcho"), 1);
	int32 Protector = 0, Total = 0;
	for (int32 Seed = 1; Seed <= 200; ++Seed)
	{
		const TArray<FName> E = NagaraBoonRules::RollEliteDraft(Seed * 104729, 1, Owned);
		TestEqual(TEXT("Elite draft offers 3 cards"), E.Num(), 3);
		TestFalse(TEXT("A maxed boon is never offered"), E.Contains(TEXT("LightningRiposte")));
		for (const FName& Id : E)
		{
			const FNagaraBoonDef* D = NagaraBoonRules::FindDef(Id);
			if (D && D->Branch == ENagaraBoonBranch::Protector) { ++Protector; }
			++Total;
		}
	}
	// 2 of 11 offerable boons are Protector (BastionEcho upgrade + Iron Stance); unweighted that is under 20%
	TestTrue(TEXT("Elite draft leans towards the owned branch"), Total > 0 && float(Protector) / float(Total) > 0.25f);

	// once-only gates
	TestTrue(TEXT("Opening offered when unused"), NagaraBoonRules::OpeningOfferDue(false));
	TestFalse(TEXT("Opening not offered twice in a run"), NagaraBoonRules::OpeningOfferDue(true));
	TestTrue(TEXT("Elite pick due on a fresh level"), NagaraBoonRules::EliteOfferDue(0, 1));
	TestFalse(TEXT("Elite pick not offered twice on one level"), NagaraBoonRules::EliteOfferDue(1, 1));
	TestTrue(TEXT("Elite pick due again on the next level"), NagaraBoonRules::EliteOfferDue(1, 2));
	return true;
}
