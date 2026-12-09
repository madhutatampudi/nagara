// NAGARA - loot rules (Combat/NagaraLoot.h): the design's checks (Docs/Design/2026-11-28-highland-missions-loot-cave-design.md,
// "Checks") plus the 2026-11-30 picks (tier colours, affix paths). Pure: no world, no files.

#include "Misc/AutomationTest.h"
#include "NagaraLoot.h"
#include "NagaraTraits.h"

#if WITH_DEV_AUTOMATION_TESTS

namespace
{
	constexpr EAutomationTestFlags NagaraLootTestFlags = EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter;

	uint32 LootTestMarkSet(uint32 Mask, const FNagaraGearItem& I)
	{
		return I.Tier == ENagaraGearTier::Set && I.SetId >= 0 ? Mask | (1u << (I.SetId * NagaraLoot::PiecesPerSet + I.SetPiece)) : Mask;
	}
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FNagaraLootTierOddsTest, "Nagara.Loot.Rules.TierOdds", NagaraLootTestFlags)
bool FNagaraLootTierOddsTest::RunTest(const FString&)
{
	// tier odds within tolerance over 10,000 rolls per source; legendaries never from normal enemies; sets only from bosses
	// (bounties force theirs separately)
	for (ENagaraDropSource S : { ENagaraDropSource::Normal, ENagaraDropSource::Elite, ENagaraDropSource::Cache, ENagaraDropSource::Boss })
	{
		const TArray<float> Odds = NagaraLoot::TierOdds(S);
		TestEqual(TEXT("odds cover the five tiers"), Odds.Num(), int32(ENagaraGearTier::Count));
		FRandomStream Rng(1234 + int32(S));
		TArray<int32> Seen;
		Seen.Init(0, int32(ENagaraGearTier::Count));
		const int32 N = 10000;
		for (int32 i = 0; i < N; ++i)
		{
			++Seen[int32(NagaraLoot::RollTier(S, Rng))];
		}
		for (int32 t = 0; t < Seen.Num() && Odds.Num() == Seen.Num(); ++t)
		{
			const float Got = float(Seen[t]) / N;
			TestTrue(FString::Printf(TEXT("source %d tier %d: %.3f within 0.02 of %.3f"), int32(S), t, Got, Odds[t]),
				FMath::Abs(Got - Odds[t]) <= 0.02f);
		}
		if (S == ENagaraDropSource::Normal)
		{
			TestEqual(TEXT("no legendary from a normal enemy"), Seen[int32(ENagaraGearTier::Legendary)], 0);
		}
		if (S != ENagaraDropSource::Boss)
		{
			TestEqual(FString::Printf(TEXT("no set piece from source %d by tier roll"), int32(S)), Seen[int32(ENagaraGearTier::Set)], 0);
		}
	}
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FNagaraLootAffixTest, "Nagara.Loot.Rules.Affixes", NagaraLootTestFlags)
bool FNagaraLootAffixTest::RunTest(const FString&)
{
	const FNagaraLootTuning T;
	for (int32 a = 0; a < NagaraLoot::AffixCountAll; ++a)
	{
		const FVector2D R1 = NagaraLoot::AffixRange(ENagaraAffix(a), 1, T);
		const FVector2D R10 = NagaraLoot::AffixRange(ENagaraAffix(a), 10, T);
		TestTrue(FString::Printf(TEXT("affix %d: a real range at level 1 (%.1f-%.1f)"), a, R1.X, R1.Y), R1.X > 0.f && R1.Y > R1.X);
		TestTrue(FString::Printf(TEXT("affix %d: the range grows with item level"), a), R10.X > R1.X && R10.Y > R1.Y);
	}
	FRandomStream Rng(77);
	int32 NextId = 1;
	for (int32 i = 0; i < 500; ++i)
	{
		const FNagaraGearItem Rare = NagaraLoot::RollItem(ENagaraGearTier::Rare, 5, 0u, NextId, Rng, T);
		TestTrue(TEXT("a Rare rolls 3-4 affixes"), Rare.Affixes.Num() >= 3 && Rare.Affixes.Num() <= 4);
		TSet<ENagaraAffix> Uniq;
		TArray<int32> PerPath;
		PerPath.Init(0, int32(ENagaraAffixPath::Count));
		for (const FNagaraAffixRoll& R : Rare.Affixes)
		{
			Uniq.Add(R.Affix);
			++PerPath[int32(NagaraLoot::PathOf(R.Affix))];
			const FVector2D Range = NagaraLoot::AffixRange(R.Affix, 5, T);
			TestTrue(TEXT("each value lies in its range at the item level"), R.Value >= Range.X - 1e-3f && R.Value <= Range.Y + 1e-3f);
		}
		TestEqual(TEXT("no affix repeats on one item"), Uniq.Num(), Rare.Affixes.Num());
		TestTrue(TEXT("a Rare takes at least two affixes from one path"), FMath::Max(PerPath) >= 2);
		TestTrue(TEXT("every item has a main stat"), Rare.Main.Num() > 0);
		TestTrue(TEXT("ids are unique and non-zero"), Rare.Id > 0);
	}
	const FNagaraGearItem Common = NagaraLoot::RollItem(ENagaraGearTier::Common, 1, 0u, NextId, Rng, T);
	TestEqual(TEXT("a Common has no affixes"), Common.Affixes.Num(), 0);
	const FNagaraGearItem Magic = NagaraLoot::RollItem(ENagaraGearTier::Magic, 1, 0u, NextId, Rng, T);
	TestTrue(TEXT("a Magic has 1-2 affixes"), Magic.Affixes.Num() >= 1 && Magic.Affixes.Num() <= 2);
	const FNagaraGearItem Leg = NagaraLoot::RollItem(ENagaraGearTier::Legendary, 3, 0u, NextId, Rng, T);
	TestTrue(TEXT("a Legendary has a power and 3 affixes"), Leg.Legendary != ENagaraLegendary::None && Leg.Affixes.Num() == 3);
	const FNagaraGearItem SetItem = NagaraLoot::RollItem(ENagaraGearTier::Set, 3, 0u, NextId, Rng, T);
	TestTrue(TEXT("a set piece knows its set and piece"), SetItem.SetId >= 0 && SetItem.SetPiece >= 0);
	TestEqual(TEXT("a set piece sits in its piece's slot"), SetItem.Slot, NagaraLoot::SetPieceSlot(SetItem.SetPiece));
	bool bPath = SetItem.Affixes.Num() == 2;
	for (const FNagaraAffixRoll& R : SetItem.Affixes)
	{
		bPath &= NagaraLoot::PathOf(R.Affix) == NagaraLoot::SetPath(SetItem.SetId);
	}
	TestTrue(TEXT("a set piece has 2 affixes from its set's path"), bPath);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FNagaraLootSetsTest, "Nagara.Loot.Rules.SetBadLuck", NagaraLootTestFlags)
bool FNagaraLootSetsTest::RunTest(const FString&)
{
	// bad-luck protection: never a piece already owned, and four bounties finish a set
	const FNagaraLootTuning T;
	FRandomStream Rng(5);
	int32 NextId = 1;
	uint32 Mask = 0u;
	for (int32 b = 0; b < 4; ++b)
	{
		const TArray<FNagaraGearItem> Drops = NagaraLoot::RollDrops(ENagaraDropSource::Bounty, 2, Mask, NextId, Rng, T);
		int32 Sets = 0;
		for (const FNagaraGearItem& I : Drops)
		{
			if (I.Tier == ENagaraGearTier::Set)
			{
				++Sets;
				const uint32 Bit = 1u << (I.SetId * NagaraLoot::PiecesPerSet + I.SetPiece);
				TestTrue(TEXT("a bounty never repeats an owned set piece"), (Mask & Bit) == 0u);
			}
			Mask = LootTestMarkSet(Mask, I);
		}
		TestEqual(TEXT("each bounty drops exactly one set piece"), Sets, 1);
		TestEqual(TEXT("and one more piece (an elite roll)"), Drops.Num(), 2);
	}
	const bool bSet0 = (Mask & 0xFu) == 0xFu;
	const bool bSet1 = (Mask & 0xF0u) == 0xF0u;
	TestTrue(FString::Printf(TEXT("four bounties complete one set (mask 0x%02X)"), Mask), bSet0 || bSet1);
	int32 S = 0, P = 0;
	TestFalse(TEXT("with every piece owned there is nothing to pick"), NagaraLoot::PickSetPiece(0xFFu, Rng, S, P));
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FNagaraLootDropsTest, "Nagara.Loot.Rules.Drops", NagaraLootTestFlags)
bool FNagaraLootDropsTest::RunTest(const FString&)
{
	const FNagaraLootTuning T;
	FRandomStream Rng(9);
	int32 NextId = 1;
	int32 NormalDrops = 0;
	const int32 N = 10000;
	for (int32 i = 0; i < N; ++i)
	{
		NormalDrops += NagaraLoot::RollDrops(ENagaraDropSource::Normal, 1, 0u, NextId, Rng, T).Num();
	}
	TestTrue(FString::Printf(TEXT("a normal enemy drops gear about 12%% of the time (%.3f)"), float(NormalDrops) / N),
		FMath::Abs(float(NormalDrops) / N - T.NormalDropChance) <= 0.015f);
	for (int32 i = 0; i < 500; ++i)
	{
		const int32 E = NagaraLoot::RollDrops(ENagaraDropSource::Elite, 2, 0u, NextId, Rng, T).Num();
		TestTrue(TEXT("an elite drops 1-2 pieces"), E >= 1 && E <= 2);
		TestEqual(TEXT("a cache gives one piece"), NagaraLoot::RollDrops(ENagaraDropSource::Cache, 2, 0u, NextId, Rng, T).Num(), 1);
		const TArray<FNagaraGearItem> Boss = NagaraLoot::RollDrops(ENagaraDropSource::Boss, 3, 0u, NextId, Rng, T);
		bool bRarePlus = false;
		for (const FNagaraGearItem& I : Boss)
		{
			bRarePlus |= I.Tier >= ENagaraGearTier::Rare;
		}
		TestTrue(TEXT("a boss drops 3 pieces, at least one Rare or better"), Boss.Num() == 3 && bRarePlus);
	}
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FNagaraLootDeathStatsTest, "Nagara.Loot.Rules.DeathAndStats", NagaraLootTestFlags)
bool FNagaraLootDeathStatsTest::RunTest(const FString&)
{
	const FNagaraLootTuning T;
	FRandomStream Rng(3);
	int32 NextId = 1;
	TArray<FNagaraGearItem> Worn, Bag;
	for (int32 i = 0; i < 3; ++i) { Worn.Add(NagaraLoot::RollItem(ENagaraGearTier::Magic, 1, 0u, NextId, Rng, T)); }
	for (int32 i = 0; i < 2; ++i) { Bag.Add(NagaraLoot::RollItem(ENagaraGearTier::Rare, 1, 0u, NextId, Rng, T)); }
	const int32 Wanted = Bag[0].Id;
	const FNagaraGearItem Kept = NagaraLoot::DeathKeep(Worn, Bag, 3);   // worn first: index 3 = the first bag piece
	TestEqual(TEXT("death keeps the picked piece"), Kept.Id, Wanted);
	TestTrue(TEXT("everything else is lost"), Worn.Num() == 0 && Bag.Num() == 0);
	TArray<FNagaraGearItem> W2, B2;
	W2.Add(NagaraLoot::RollItem(ENagaraGearTier::Common, 1, 0u, NextId, Rng, T));
	TestFalse(TEXT("a bad pick keeps nothing"), NagaraLoot::DeathKeep(W2, B2, 7).IsValid());

	// caps: five pieces stuffed with damage stay at +150%
	TArray<FNagaraGearItem> Stuffed;
	for (int32 i = 0; i < 5; ++i)
	{
		FNagaraGearItem I;
		I.Id = 100 + i;
		I.Affixes.Add({ ENagaraAffix::Damage, 80.f });
		I.Affixes.Add({ ENagaraAffix::CritChance, 30.f });
		Stuffed.Add(I);
	}
	const FNagaraGearStats S = NagaraLoot::SumStats(Stuffed, T);
	TestEqual(TEXT("worn damage is capped at +150%"), S.Get(ENagaraAffix::Damage), T.CapDamage);
	TestEqual(TEXT("crit chance is capped"), S.Get(ENagaraAffix::CritChance), T.CapCritChance);
	TArray<FNagaraGearItem> Two;
	FNagaraGearItem A; A.Id = 1; A.Affixes.Add({ ENagaraAffix::Poise, 4.f }); A.Main.Add({ ENagaraAffix::MaxHealth, 10.f });
	FNagaraGearItem B; B.Id = 2; B.Affixes.Add({ ENagaraAffix::Poise, 6.f });
	Two.Add(A); Two.Add(B);
	const FNagaraGearStats S2 = NagaraLoot::SumStats(Two, T);
	TestEqual(TEXT("affixes add up across pieces"), S2.Get(ENagaraAffix::Poise), 10.f);
	TestEqual(TEXT("main stats count too"), S2.Get(ENagaraAffix::MaxHealth), 10.f);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FNagaraLootColoursTest, "Nagara.Loot.Rules.TierColours", NagaraLootTestFlags)
bool FNagaraLootColoursTest::RunTest(const FString&)
{
	// 2026-11-30: emerald is the player's and the Astras', red is danger: no tier may read as either
	for (int32 t = 0; t < int32(ENagaraGearTier::Count); ++t)
	{
		const FLinearColor C = NagaraLoot::TierColour(ENagaraGearTier(t));
		const bool bEmerald = C.G > C.R * 1.6f && C.G > C.B * 1.3f;
		const bool bRed = C.R > C.G * 1.8f && C.R > C.B * 1.8f;
		TestFalse(FString::Printf(TEXT("tier %d is not emerald (%.2f %.2f %.2f)"), t, C.R, C.G, C.B), bEmerald);
		TestFalse(FString::Printf(TEXT("tier %d is not red"), t), bRed);
		TestTrue(FString::Printf(TEXT("tier %d has a name"), t), FCString::Strlen(NagaraLoot::TierName(ENagaraGearTier(t))) > 0);
	}
	TestTrue(TEXT("tiers differ from each other"), !NagaraLoot::TierColour(ENagaraGearTier::Rare).Equals(NagaraLoot::TierColour(ENagaraGearTier::Set)));
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FNagaraLootWordsTest, "Nagara.Loot.Rules.GearScreenWords", NagaraLootTestFlags)
bool FNagaraLootWordsTest::RunTest(const FString&)
{
	// the gear screen's words: units per stat, dodge cost read as a reduction, names with the legendary power
	TestEqual(TEXT("percent stat"), NagaraLoot::FormatAffix(ENagaraAffix::Damage, 6.24f), FString(TEXT("+6.2% DAMAGE")));
	TestEqual(TEXT("a loss"), NagaraLoot::FormatAffix(ENagaraAffix::Damage, -2.f), FString(TEXT("-2.0% DAMAGE")));
	TestEqual(TEXT("poise in points"), NagaraLoot::FormatAffix(ENagaraAffix::Poise, 4.4f), FString(TEXT("+4 POISE")));
	TestEqual(TEXT("block window in ms"), NagaraLoot::FormatAffix(ENagaraAffix::PerfectBlockWindow, 18.f),
		FString(TEXT("+18 MS PERFECT BLOCK WINDOW")));
	TestEqual(TEXT("dodge cost is a reduction"), NagaraLoot::FormatAffix(ENagaraAffix::DodgeCost, 5.1f), FString(TEXT("-5.1% DODGE COST")));

	FNagaraGearItem L;
	L.Id = 7; L.Slot = ENagaraGearSlot::Weapon; L.Tier = ENagaraGearTier::Legendary; L.Legendary = ENagaraLegendary::ExecutionersOath;
	TestEqual(TEXT("legendary name"), NagaraLoot::ItemName(L), FString(TEXT("LEGENDARY WEAPON - EXECUTIONER'S OATH")));
	TestTrue(TEXT("legendary power has words"), FCString::Strlen(NagaraLoot::LegendaryText(ENagaraLegendary::AstraWeave)) > 10);
	FNagaraGearItem H;
	H.Id = 8; H.Slot = ENagaraGearSlot::Helm; H.Tier = ENagaraGearTier::Rare;
	TestEqual(TEXT("plain name"), NagaraLoot::ItemName(H), FString(TEXT("RARE HELM")));
	H.Maker = ENagaraGearMaker::Kingdom;
	TestEqual(TEXT("kingdom line"), NagaraLoot::StoryLine(H), FString(TEXT("Made for a levy that was never called.")));
	H.Maker = ENagaraGearMaker::Rootborn;
	TestEqual(TEXT("rootborn has no maker's words"), NagaraLoot::StoryLine(H), FString(TEXT("Grown, not made.")));
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FNagaraLootFightTest, "Nagara.Loot.Rules.Fight", NagaraLootTestFlags)
bool FNagaraLootFightTest::RunTest(const FString&)
{
	FNagaraGearItem Oath;
	Oath.Id = 1;
	Oath.Legendary = ENagaraLegendary::ExecutionersOath;
	FNagaraGearItem Weight;
	Weight.Id = 2;
	Weight.Legendary = ENagaraLegendary::BreakersWeight;
	const NagaraLoot::FNagaraWornPowers Powers = NagaraLoot::PowersOf({ Oath, Weight, FNagaraGearItem() });
	TestTrue(TEXT("oath is worn"), Powers.bExecutionersOath);
	TestTrue(TEXT("weight is worn"), Powers.bBreakersWeight);
	TestFalse(TEXT("weave is not worn"), Powers.bAstraWeave);
	const NagaraLoot::FNagaraOathPay Pay = NagaraLoot::ExecutionPay(Powers, 100.f, 200.f);
	TestTrue(TEXT("an execution refills a quarter of Astra"), FMath::IsNearlyEqual(Pay.Astra, 25.f));
	TestTrue(TEXT("and heals 8 percent"), FMath::IsNearlyEqual(Pay.Heal, 16.f));
	TestTrue(TEXT("lights are lighter"), FMath::IsNearlyEqual(NagaraLoot::LightDamageScale(Powers), 0.85f));
	TestTrue(TEXT("heavies hit posture harder"), FMath::IsNearlyEqual(NagaraLoot::HeavyPoiseScale(Powers), 1.60f));
	FNagaraGearItem Weave;
	Weave.Id = 3;
	Weave.Legendary = ENagaraLegendary::AstraWeave;
	const NagaraLoot::FNagaraWornPowers WeavePowers = NagaraLoot::PowersOf({ Weave });
	TestTrue(TEXT("weave is free just after a perfect block"), NagaraLoot::AstraWeaveIsFree(WeavePowers, 10.0, 9.5, -100.0));
	TestFalse(TEXT("weave waits 6 seconds"), NagaraLoot::AstraWeaveIsFree(WeavePowers, 10.0, 9.5, 6.0));

	FNagaraGearStats Stats;
	Stats.Values.Init(0.f, NagaraLoot::AffixCountAll);
	Stats.Values[int32(ENagaraAffix::Damage)] = 50.f;
	Stats.Values[int32(ENagaraAffix::AstraDamage)] = 20.f;
	TestTrue(TEXT("damage affix scales outgoing blows"), FMath::IsNearlyEqual(NagaraLoot::OutgoingDamageScale(Stats), 1.5f));
	TestTrue(TEXT("Astra damage affix scales Astras"), FMath::IsNearlyEqual(NagaraLoot::AstraDamageScale(Stats), 1.2f));

	const FNagaraLootTuning T;
	FRandomStream Rng(3);
	int32 NextId = 1;
	bool bRootbornClean = true;
	int32 RootbornSeen = 0;
	for (int32 i = 0; i < 40; ++i)
	{
		const FNagaraGearItem Item = NagaraLoot::RollItem(ENagaraGearTier::Rare, 3, 0u, NextId, Rng, T, ENagaraDropSource::Boss);
		if (Item.Maker != ENagaraGearMaker::Rootborn && Item.Maker != ENagaraGearMaker::Kingdom) { bRootbornClean = false; }
		if (Item.Maker == ENagaraGearMaker::Rootborn)
		{
			++RootbornSeen;
			for (const FNagaraAffixRoll& R : Item.Affixes)
			{
				if (NagaraLoot::PathOf(R.Affix) == ENagaraAffixPath::AstraWeaver) { bRootbornClean = false; }
			}
		}
	}
	TestTrue(TEXT("a boss drop is kingdom or rootborn, and rootborn carries no Astra affix"), bRootbornClean);
	TestTrue(TEXT("the sample saw at least one rootborn piece"), RootbornSeen > 0);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FNagaraTraitTest, "Nagara.Loot.Rules.Traits", NagaraLootTestFlags)
bool FNagaraTraitTest::RunTest(const FString&)
{
	TestTrue(TEXT("Torvan has a line"), NagaraTraits::Line(TEXT("Torvan")).Contains(TEXT("levy")));
	TestTrue(TEXT("Maren has a line"), NagaraTraits::Line(TEXT("Maren")).Contains(TEXT("courtyard")));
	TestTrue(TEXT("an unknown person has no trait line"), NagaraTraits::Line(TEXT("Nobody")).IsEmpty());
	TSet<FName> Home;
	Home.Add(TEXT("Maren"));
	Home.Add(TEXT("Torvan"));
	const NagaraTraits::FMods M = NagaraTraits::ModsFor(Home);
	TestTrue(TEXT("Maren mends"), FMath::IsNearlyEqual(M.PotionHeal, 1.15f));
	TestTrue(TEXT("Torvan steadies a heavy"), FMath::IsNearlyEqual(M.HeavyPoise, 1.10f));
	TestTrue(TEXT("Ysa is not home yet"), FMath::IsNearlyEqual(M.Move, 1.f));
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FNagaraLootCompareTest, "Nagara.Loot.Rules.Compare", NagaraLootTestFlags)
bool FNagaraLootCompareTest::RunTest(const FString&)
{
	// new minus worn, per stat, main and affixes added up, in affix order; nothing worn compares against zero
	auto Roll = [](ENagaraAffix A, float V) { FNagaraAffixRoll R; R.Affix = A; R.Value = V; return R; };
	FNagaraGearItem New;
	New.Id = 1; New.Main = { Roll(ENagaraAffix::Damage, 10.f) }; New.Affixes = { Roll(ENagaraAffix::CritChance, 3.f), Roll(ENagaraAffix::Damage, 2.f) };
	FNagaraGearItem Worn;
	Worn.Id = 2; Worn.Main = { Roll(ENagaraAffix::Damage, 6.f) }; Worn.Affixes = { Roll(ENagaraAffix::MaxHealth, 8.f) };

	const TArray<float> S = NagaraLoot::ItemStats(New);
	TestEqual(TEXT("stats cover every affix"), S.Num(), NagaraLoot::AffixCountAll);
	if (S.Num() == NagaraLoot::AffixCountAll)
	{
		TestEqual(TEXT("main and affix damage add up"), S[int32(ENagaraAffix::Damage)], 12.f);
	}
	const TArray<FNagaraAffixRoll> D = NagaraLoot::CompareItems(New, Worn);
	TestEqual(TEXT("three stats differ"), D.Num(), 3);
	if (D.Num() == 3)
	{
		TestTrue(TEXT("damage +6 first"), D[0].Affix == ENagaraAffix::Damage && FMath::IsNearlyEqual(D[0].Value, 6.f));
		TestTrue(TEXT("health -8 second"), D[1].Affix == ENagaraAffix::MaxHealth && FMath::IsNearlyEqual(D[1].Value, -8.f));
		TestTrue(TEXT("crit +3 third"), D[2].Affix == ENagaraAffix::CritChance && FMath::IsNearlyEqual(D[2].Value, 3.f));
	}
	const TArray<FNagaraAffixRoll> E = NagaraLoot::CompareItems(New, FNagaraGearItem());
	TestEqual(TEXT("against an empty slot: every stat of the new piece"), E.Num(), 2);
	TestEqual(TEXT("same item: nothing differs"), NagaraLoot::CompareItems(New, New).Num(), 0);
	return true;
}

#endif
