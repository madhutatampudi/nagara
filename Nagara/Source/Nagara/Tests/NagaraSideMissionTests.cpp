// NAGARA - side mission rules (World/NagaraSideMissionRules.h): the state machine, the shrine's waves and ring, the quiet
// rescue and the reward choice. Pure: no world, no actors. The playable part is checked with -NagaraMissionCheck.

#include "Misc/AutomationTest.h"
#include "NagaraSideMissionRules.h"

#if WITH_DEV_AUTOMATION_TESTS

namespace
{
	constexpr EAutomationTestFlags NagaraSideMissionTestFlags = EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter;
	using SideState = ENagaraSideMissionState;
	using SideEvent = ENagaraSideMissionEvent;

	/** TestEqual has no overload for enum classes */
	template <typename T> void SideMissionExpectEq(FAutomationTestBase& Test, const FString& What, T Actual, T Expected)
	{
		Test.TestTrue(*What, Actual == Expected);
	}
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FNagaraSideMissionStateTest, "Nagara.SideMission.State", NagaraSideMissionTestFlags)
bool FNagaraSideMissionStateTest::RunTest(const FString&)
{
	// the normal way through
	SideMissionExpectEq(*this, TEXT("hidden + discover = found"), NagaraSideMission::Next(SideState::Hidden, SideEvent::Discover), SideState::Found);
	SideMissionExpectEq(*this, TEXT("found + start = active"), NagaraSideMission::Next(SideState::Found, SideEvent::Start), SideState::Active);
	SideMissionExpectEq(*this, TEXT("active + complete = done"), NagaraSideMission::Next(SideState::Active, SideEvent::Complete), SideState::Done);
	// walking straight into a site skips the found state
	SideMissionExpectEq(*this, TEXT("hidden + start = active"), NagaraSideMission::Next(SideState::Hidden, SideEvent::Start), SideState::Active);
	// failing and trying again
	SideMissionExpectEq(*this, TEXT("active + fail = failed"), NagaraSideMission::Next(SideState::Active, SideEvent::Fail), SideState::Failed);
	SideMissionExpectEq(*this, TEXT("failed + retry = found"), NagaraSideMission::Next(SideState::Failed, SideEvent::Retry), SideState::Found);

	// done is final, and an event that does not fit changes nothing
	for (SideEvent Event : { SideEvent::Discover, SideEvent::Start, SideEvent::Complete, SideEvent::Fail, SideEvent::Retry })
	{
		SideMissionExpectEq(*this, FString::Printf(TEXT("done stays done on event %d"), int32(Event)), NagaraSideMission::Next(SideState::Done, Event), SideState::Done);
	}
	SideMissionExpectEq(*this, TEXT("hidden cannot complete"), NagaraSideMission::Next(SideState::Hidden, SideEvent::Complete), SideState::Hidden);
	SideMissionExpectEq(*this, TEXT("hidden cannot fail"), NagaraSideMission::Next(SideState::Hidden, SideEvent::Fail), SideState::Hidden);
	SideMissionExpectEq(*this, TEXT("found cannot complete"), NagaraSideMission::Next(SideState::Found, SideEvent::Complete), SideState::Found);
	SideMissionExpectEq(*this, TEXT("found ignores a second discover"), NagaraSideMission::Next(SideState::Found, SideEvent::Discover), SideState::Found);
	SideMissionExpectEq(*this, TEXT("active cannot be discovered again"), NagaraSideMission::Next(SideState::Active, SideEvent::Discover), SideState::Active);
	SideMissionExpectEq(*this, TEXT("active cannot start again"), NagaraSideMission::Next(SideState::Active, SideEvent::Start), SideState::Active);
	SideMissionExpectEq(*this, TEXT("failed cannot complete"), NagaraSideMission::Next(SideState::Failed, SideEvent::Complete), SideState::Failed);
	SideMissionExpectEq(*this, TEXT("failed cannot start without a retry"), NagaraSideMission::Next(SideState::Failed, SideEvent::Start), SideState::Failed);

	// every state has a name
	for (SideState State : { SideState::Hidden, SideState::Found, SideState::Active, SideState::Done, SideState::Failed })
	{
		TestTrue(FString::Printf(TEXT("state %d has a name"), int32(State)), FCString::Strcmp(NagaraSideMission::StateName(State), TEXT("?")) != 0);
	}
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FNagaraSideMissionTriggerTest, "Nagara.SideMission.Triggers", NagaraSideMissionTestFlags)
bool FNagaraSideMissionTriggerTest::RunTest(const FString&)
{
	TestTrue(TEXT("inside a radius"), NagaraSideMission::InRadius(1000.f, 2500.f));
	TestTrue(TEXT("on the edge counts"), NagaraSideMission::InRadius(2500.f, 2500.f));
	TestFalse(TEXT("outside a radius"), NagaraSideMission::InRadius(2501.f, 2500.f));
	TestFalse(TEXT("the cave is not played"), NagaraSideMission::IsPlayable(ENagaraMissionKind::Cave));
	for (ENagaraMissionKind Kind : { ENagaraMissionKind::Bounty, ENagaraMissionKind::Rescue, ENagaraMissionKind::ShrineTrial, ENagaraMissionKind::CacheHunt })
	{
		TestTrue(FString::Printf(TEXT("kind %d is played"), int32(Kind)), NagaraSideMission::IsPlayable(Kind));
		// a mission is seen before it starts
		TestTrue(FString::Printf(TEXT("kind %d starts closer than it is seen"), int32(Kind)),
			NagaraSideMission::StartRadius(Kind) < NagaraSideMission::DiscoverRadius);
	}
	TestEqual(TEXT("the shrine starts at its ring"), NagaraSideMission::StartRadius(ENagaraMissionKind::ShrineTrial), NagaraSideMission::ShrineRingStart);
	// a clue stone is found from closer than a site is seen, and a cache is opened from closer still
	TestTrue(TEXT("clue radius is short"), NagaraSideMission::ClueRadius < NagaraSideMission::DiscoverRadius);
	TestTrue(TEXT("a cache opens by walking onto it"), NagaraSideMission::StartRadius(ENagaraMissionKind::CacheHunt) < NagaraSideMission::ClueRadius);
	// the captive is freed from closer than a sleeping raider wakes only if the camp stands beyond the wake radius
	TestTrue(TEXT("free radius is inside the wake radius"), NagaraSideMission::FreeRadius < NagaraSideMission::RaiderWakeRadius);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FNagaraSideMissionShrineTest, "Nagara.SideMission.Shrine", NagaraSideMissionTestFlags)
bool FNagaraSideMissionShrineTest::RunTest(const FString&)
{
	// waves of 3, 4, 4, and an elite only in the last
	TestEqual(TEXT("wave 1 size"), NagaraSideMission::ShrineWaveSize(0), 3);
	TestEqual(TEXT("wave 2 size"), NagaraSideMission::ShrineWaveSize(1), 4);
	TestEqual(TEXT("wave 3 size"), NagaraSideMission::ShrineWaveSize(2), 4);
	TestFalse(TEXT("no elite in wave 1"), NagaraSideMission::ShrineWaveHasElite(0));
	TestFalse(TEXT("no elite in wave 2"), NagaraSideMission::ShrineWaveHasElite(1));
	TestTrue(TEXT("an elite in wave 3"), NagaraSideMission::ShrineWaveHasElite(2));
	TestEqual(TEXT("three waves"), NagaraSideMission::ShrineWaves, 3);

	// the ring shrinks 1 m a wave: 14, 13, 12 m
	TestEqual(TEXT("ring 1"), NagaraSideMission::ShrineRingRadius(0), 1400.f);
	TestEqual(TEXT("ring 2"), NagaraSideMission::ShrineRingRadius(1), 1300.f);
	TestEqual(TEXT("ring 3"), NagaraSideMission::ShrineRingRadius(2), 1200.f);
	TestEqual(TEXT("ring never shrinks past the last wave"), NagaraSideMission::ShrineRingRadius(9), 1200.f);

	// leaving the ring: more than 5 s outside fails, coming back resets the clock
	TestFalse(TEXT("5 s outside is still fine"), NagaraSideMission::ShrineLeaveFails(5.f));
	TestTrue(TEXT("over 5 s fails"), NagaraSideMission::ShrineLeaveFails(5.01f));
	float Outside = 0.f;
	for (int32 i = 0; i < 20; ++i)
	{
		Outside = NagaraSideMission::ShrineOutsideTime(Outside, 0.2f, true);   // 4 s outside
	}
	TestFalse(TEXT("4 s outside does not fail"), NagaraSideMission::ShrineLeaveFails(Outside));
	Outside = NagaraSideMission::ShrineOutsideTime(Outside, 0.2f, false);
	TestEqual(TEXT("stepping back in clears the clock"), Outside, 0.f);
	for (int32 i = 0; i < 26; ++i)
	{
		Outside = NagaraSideMission::ShrineOutsideTime(Outside, 0.2f, true);   // 5.2 s outside
	}
	TestTrue(TEXT("5.2 s outside fails"), NagaraSideMission::ShrineLeaveFails(Outside));
	TestEqual(TEXT("a negative step adds nothing"), NagaraSideMission::ShrineOutsideTime(1.f, -3.f, true), 1.f);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FNagaraSideMissionRewardTest, "Nagara.SideMission.Reward", NagaraSideMissionTestFlags)
bool FNagaraSideMissionRewardTest::RunTest(const FString&)
{
	TestTrue(TEXT("quiet rescue"), NagaraSideMission::IsQuiet(0));
	TestFalse(TEXT("one raider woke: not quiet"), NagaraSideMission::IsQuiet(1));

	const FNagaraMissionReward Bounty = NagaraSideMission::RewardFor(ENagaraMissionKind::Bounty, false);
	SideMissionExpectEq(*this, TEXT("bounty source"), Bounty.Source, ENagaraDropSource::Bounty);
	TestFalse(TEXT("bounty has no bonus Rare"), Bounty.bBonusRare);
	const FNagaraMissionReward Shrine = NagaraSideMission::RewardFor(ENagaraMissionKind::ShrineTrial, false);
	SideMissionExpectEq(*this, TEXT("shrine source"), Shrine.Source, ENagaraDropSource::Elite);
	const FNagaraMissionReward Loud = NagaraSideMission::RewardFor(ENagaraMissionKind::Rescue, false);
	const FNagaraMissionReward Quiet = NagaraSideMission::RewardFor(ENagaraMissionKind::Rescue, true);
	TestFalse(TEXT("loud rescue: no bonus Rare"), Loud.bBonusRare);
	TestTrue(TEXT("quiet rescue: bonus Rare"), Quiet.bBonusRare);
	TestEqual(TEXT("rescue pays the same gold either way"), Loud.Gold, Quiet.Gold);
	TestTrue(TEXT("rescue pays gold"), Loud.Gold > 0);
	const FNagaraMissionReward Cache = NagaraSideMission::RewardFor(ENagaraMissionKind::CacheHunt, true);
	SideMissionExpectEq(*this, TEXT("cache source"), Cache.Source, ENagaraDropSource::Cache);
	TestFalse(TEXT("quiet means nothing to a cache"), Cache.bBonusRare);
	TestTrue(TEXT("cache pays gold"), Cache.Gold > 0);
	const FNagaraMissionReward Cave = NagaraSideMission::RewardFor(ENagaraMissionKind::Cave, true);
	TestEqual(TEXT("the cave pays no gold"), Cave.Gold, 0);

	// every played kind's source really drops something through the loot rules (the bounty always a set piece)
	const FNagaraLootTuning Tuning;
	for (ENagaraMissionKind Kind : { ENagaraMissionKind::Bounty, ENagaraMissionKind::Rescue, ENagaraMissionKind::ShrineTrial, ENagaraMissionKind::CacheHunt })
	{
		const FNagaraMissionReward R = NagaraSideMission::RewardFor(Kind, true);
		FRandomStream Rng(77 + int32(Kind));
		int32 NextId = 1;
		const TArray<FNagaraGearItem> Items = NagaraLoot::RollDrops(R.Source, 3, 0u, NextId, Rng, Tuning);
		TestTrue(FString::Printf(TEXT("kind %d drops gear"), int32(Kind)), Items.Num() >= 1);
		if (Kind == ENagaraMissionKind::Bounty)
		{
			TestTrue(TEXT("a bounty gives a set piece"), Items.ContainsByPredicate([](const FNagaraGearItem& I) { return I.Tier == ENagaraGearTier::Set; }));
		}
	}
	return true;
}

#endif // WITH_DEV_AUTOMATION_TESTS
