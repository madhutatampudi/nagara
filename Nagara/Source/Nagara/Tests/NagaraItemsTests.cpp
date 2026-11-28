// NAGARA - quick-slot item rules. Design: Docs/Design/2026-11-28-hud-and-items-design.md

#include "Misc/AutomationTest.h"
#include "NagaraItems.h"

#if WITH_DEV_AUTOMATION_TESTS

namespace
{
	constexpr EAutomationTestFlags NagaraItemsTestFlags = EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter;
	using NagaraItems::EBlock;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FNagaraItemsCycleTest, "Nagara.Items.Rules.Cycle", NagaraItemsTestFlags)
bool FNagaraItemsCycleTest::RunTest(const FString& Parameters)
{
	TestEqual(TEXT("there are four quick slots"), NagaraItems::Count, 4);
	TestEqual(TEXT("Q from slot 0 picks slot 1"), NagaraItems::CycleSlot(0, 1), 1);
	TestEqual(TEXT("Q from the last slot wraps to slot 0"), NagaraItems::CycleSlot(3, 1), 0);
	TestEqual(TEXT("D-pad left from slot 0 wraps to the last slot"), NagaraItems::CycleSlot(0, -1), 3);
	TestEqual(TEXT("a slot out of range is clamped before stepping"), NagaraItems::CycleSlot(9, 1), 0);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FNagaraItemsCarryTest, "Nagara.Items.Rules.Carry", NagaraItemsTestFlags)
bool FNagaraItemsCarryTest::RunTest(const FString& Parameters)
{
	int32 Held = 7;
	TestEqual(TEXT("with 7 of 9 carried, 5 more fit only 2"), NagaraItems::AddCapped(Held, 5, 9), 2);
	TestEqual(TEXT("the count stops at the carry limit"), Held, 9);
	TestEqual(TEXT("a full stack takes nothing"), NagaraItems::AddCapped(Held, 1, 9), 0);
	int32 Empty = 0;
	TestEqual(TEXT("an empty slot takes a drop of 1"), NagaraItems::AddCapped(Empty, 1, 9), 1);
	TestEqual(TEXT("a negative add takes nothing"), NagaraItems::AddCapped(Empty, -3, 9), 0);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FNagaraItemsCanUseTest, "Nagara.Items.Rules.CanUse", NagaraItemsTestFlags)
bool FNagaraItemsCanUseTest::RunTest(const FString& Parameters)
{
	// arguments: item, held, alive, busy, cooldown left, HP, max HP, energy, max energy
	TestTrue(TEXT("a potion at half health can be used"), NagaraItems::CanUse(ENagaraItem::HealthPotion, 1, true, false, 0.f, 50.f, 100.f, 0.f, 100.f) == EBlock::None);
	TestTrue(TEXT("none held: NONE LEFT"), NagaraItems::CanUse(ENagaraItem::HealthPotion, 0, true, false, 0.f, 50.f, 100.f, 0.f, 100.f) == EBlock::Empty);
	TestTrue(TEXT("dead: refused"), NagaraItems::CanUse(ENagaraItem::Ration, 2, false, false, 0.f, 0.f, 100.f, 0.f, 100.f) == EBlock::Dead);
	TestTrue(TEXT("staggered or casting: NOT NOW"), NagaraItems::CanUse(ENagaraItem::Ration, 2, true, true, 0.f, 50.f, 100.f, 0.f, 100.f) == EBlock::Busy);
	TestTrue(TEXT("within a second of the last use: WAIT"), NagaraItems::CanUse(ENagaraItem::Ration, 2, true, false, 0.4f, 50.f, 100.f, 0.f, 100.f) == EBlock::Cooldown);
	TestTrue(TEXT("a potion is not wasted at full health"), NagaraItems::CanUse(ENagaraItem::HealthPotion, 2, true, false, 0.f, 100.f, 100.f, 0.f, 100.f) == EBlock::Full);
	TestTrue(TEXT("an elixir is not wasted at full energy"), NagaraItems::CanUse(ENagaraItem::AstraElixir, 2, true, false, 0.f, 50.f, 100.f, 100.f, 100.f) == EBlock::Full);
	TestTrue(TEXT("a ration can be eaten at full health (it lasts a minute)"), NagaraItems::CanUse(ENagaraItem::Ration, 2, true, false, 0.f, 100.f, 100.f, 0.f, 100.f) == EBlock::None);
	TestTrue(TEXT("a herb pouch can be used at full health"), NagaraItems::CanUse(ENagaraItem::HerbPouch, 1, true, false, 0.f, 100.f, 100.f, 100.f, 100.f) == EBlock::None);
	TestTrue(TEXT("every refusal but death has text for the HUD"), FString(NagaraItems::BlockText(EBlock::Empty)).Len() > 0 && FString(NagaraItems::BlockText(EBlock::Full)).Len() > 0);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FNagaraItemsDropsTest, "Nagara.Items.Rules.Drops", NagaraItemsTestFlags)
bool FNagaraItemsDropsTest::RunTest(const FString& Parameters)
{
	FRandomStream Rng(2026);
	int32 Seen[NagaraItems::Count] = { 0, 0, 0, 0 };
	for (int32 i = 0; i < 4000; ++i)
	{
		++Seen[int32(NagaraItems::RollDrop(Rng))];
	}
	for (int32 k = 0; k < NagaraItems::Count; ++k)
	{
		TestTrue(FString::Printf(TEXT("%s drops at all (%d of 4000)"), NagaraItems::Name(ENagaraItem(k)), Seen[k]), Seen[k] > 200);
	}
	TestTrue(FString::Printf(TEXT("potions drop more often than elixirs (%d vs %d)"), Seen[0], Seen[1]), Seen[0] > Seen[1]);
	TestTrue(FString::Printf(TEXT("rations drop more often than herbs (%d vs %d)"), Seen[3], Seen[2]), Seen[3] > Seen[2]);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FNagaraItemsRationTest, "Nagara.Items.Rules.Ration", NagaraItemsTestFlags)
bool FNagaraItemsRationTest::RunTest(const FString& Parameters)
{
	const FNagaraItemTuning Tune;
	TestEqual(TEXT("out of combat a ration gives 2% of 200 max health per second: 4 in one second"),
		NagaraItems::RationHeal(200.f, Tune.RationHealSharePerSecond, 10.f, Tune.RationHitPause, 1.f), 4.f, 0.001f);
	TestEqual(TEXT("within 5 s of a hit it gives nothing"), NagaraItems::RationHeal(200.f, Tune.RationHealSharePerSecond, 2.f, Tune.RationHitPause, 1.f), 0.f);
	TestEqual(TEXT("frame-rate independent: two half seconds give one second's worth"),
		2.f * NagaraItems::RationHeal(200.f, 0.02f, 10.f, 5.f, 0.5f), NagaraItems::RationHeal(200.f, 0.02f, 10.f, 5.f, 1.f), 0.001f);
	TestTrue(TEXT("a whole ration (60 s out of combat) gives back more health than a potion, only slower"),
		Tune.RationHealSharePerSecond * Tune.RationDuration > Tune.PotionHealShare);
	return true;
}

#endif
