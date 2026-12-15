// NAGARA - audio rules (pure): variation choice, event table, music state choice.

#include "Misc/AutomationTest.h"
#include "NagaraAudioRules.h"

#if WITH_DEV_AUTOMATION_TESTS

namespace
{
	constexpr EAutomationTestFlags NagaraAudioTestFlags = EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter;

	/** Steps the machine in 0.25 s ticks (the subsystem's poll rate) */
	ENagaraMusicState Run(FNagaraMusicState& S, const FNagaraMusicInput& In, float Seconds)
	{
		ENagaraMusicState R = S.Current;
		for (float t = 0.f; t < Seconds - 0.001f; t += 0.25f) { R = S.Update(0.25f, In); }
		return R;
	}
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FNagaraAudioNoRepeatTest, "Nagara.Audio.Variation.NeverRepeatsInARow", NagaraAudioTestFlags)
bool FNagaraAudioNoRepeatTest::RunTest(const FString&)
{
	FRandomStream Rng(7);
	for (int32 Num = 2; Num <= NagaraAudio::MaxVariations; ++Num)
	{
		int32 Last = -1;
		for (int32 i = 0; i < 400; ++i)
		{
			const int32 Pick = NagaraAudio::PickVariation(Num, Last, Rng.GetFraction());
			TestTrue(TEXT("in range"), Pick >= 0 && Pick < Num);
			TestTrue(TEXT("not the last one"), Pick != Last);
			Last = Pick;
		}
	}
	TestEqual(TEXT("one variation"), NagaraAudio::PickVariation(1, 0, 0.9f), 0);
	TestEqual(TEXT("none"), NagaraAudio::PickVariation(0, -1, 0.5f), 0);
	// every variation can come up
	TArray<bool> Seen; Seen.Init(false, 5);
	int32 Last = -1;
	for (int32 i = 0; i < 200; ++i) { Last = NagaraAudio::PickVariation(5, Last, Rng.GetFraction()); Seen[Last] = true; }
	for (bool b : Seen) { TestTrue(TEXT("all five used"), b); }
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FNagaraAudioSpecTableTest, "Nagara.Audio.Table.OneRowPerEventAndTellsCarryFar", NagaraAudioTestFlags)
bool FNagaraAudioSpecTableTest::RunTest(const FString&)
{
	TSet<FString> Prefixes;
	for (int32 i = 0; i < int32(ENagaraSound::Count); ++i)
	{
		const FNagaraSoundSpec& S = NagaraAudio::Spec(ENagaraSound(i));
		TestEqual(TEXT("row matches its event"), int32(S.Event), i);
		TestFalse(TEXT("prefix is unique"), Prefixes.Contains(FString(S.Prefix)));
		Prefixes.Add(FString(S.Prefix));
		TestTrue(TEXT("at least one voice"), S.MaxConcurrent >= 1);
		TestTrue(TEXT("falloff goes with a placed sound"), (S.InnerCm > 0.f) == (S.FalloffCm > 0.f));
	}
	const FNagaraSoundSpec& Tell = NagaraAudio::Spec(ENagaraSound::EnemyTell);
	TestTrue(TEXT("a tell is audible from 15 m or more"), Tell.InnerCm >= 1500.f && Tell.FalloffCm >= 3000.f);
	TestTrue(TEXT("heavy tell carries at least as far"), NagaraAudio::Spec(ENagaraSound::EnemyTellHeavy).InnerCm >= Tell.InnerCm);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FNagaraMusicEnterLeaveTest, "Nagara.Audio.Music.CombatEntersAtOnceAndLeavesAfterHold", NagaraAudioTestFlags)
bool FNagaraMusicEnterLeaveTest::RunTest(const FString&)
{
	auto Is = [this](const TCHAR* W, ENagaraMusicState A, ENagaraMusicState B) { TestEqual(W, int32(A), int32(B)); };
	FNagaraMusicState S;
	FNagaraMusicInput In;
	Is(TEXT("starts in explore"), Run(S, In, 1.f), ENagaraMusicState::Explore);
	Run(S, In, 5.f);
	In.EngagedEnemies = 2;
	Is(TEXT("a camp wakes: combat at once"), S.Update(0.25f, In), ENagaraMusicState::Combat);
	In.EngagedEnemies = 0;
	Is(TEXT("last raider falls: still combat after 4 s"), Run(S, In, 4.f), ENagaraMusicState::Combat);
	Is(TEXT("then explore"), Run(S, In, 2.f), ENagaraMusicState::Explore);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FNagaraMusicNoFlickerTest, "Nagara.Audio.Music.FlickeringEnemyDoesNotFlickerMusic", NagaraAudioTestFlags)
bool FNagaraMusicNoFlickerTest::RunTest(const FString&)
{
	auto Is = [this](const TCHAR* W, ENagaraMusicState A, ENagaraMusicState B) { TestEqual(W, int32(A), int32(B)); };
	FNagaraMusicState S;
	FNagaraMusicInput In;
	Run(S, In, 10.f);
	int32 Changes = 0;
	ENagaraMusicState Prev = S.Current;
	for (int32 i = 0; i < 80; ++i) // 20 s of one enemy appearing and vanishing every 0.75 s
	{
		In.EngagedEnemies = (i % 3 == 0) ? 1 : 0;
		const ENagaraMusicState Now = S.Update(0.25f, In);
		if (Now != Prev) { ++Changes; Prev = Now; }
	}
	TestTrue(TEXT("one change into combat, no more"), Changes <= 1);
	Is(TEXT("ends in combat"), S.Current, ENagaraMusicState::Combat);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FNagaraMusicPriorityTest, "Nagara.Audio.Music.PriorityMenuDeathVictoryBossCombat", NagaraAudioTestFlags)
bool FNagaraMusicPriorityTest::RunTest(const FString&)
{
	auto Is = [this](const TCHAR* W, ENagaraMusicState A, ENagaraMusicState B) { TestEqual(W, int32(A), int32(B)); };
	FNagaraMusicState S;
	FNagaraMusicInput In;
	In.bMenu = true;
	Is(TEXT("menu"), Run(S, In, 0.5f), ENagaraMusicState::Menu);
	In = FNagaraMusicInput();
	In.EngagedEnemies = 3;
	In.bBossFight = true;
	Is(TEXT("boss beats combat"), Run(S, In, 3.f), ENagaraMusicState::Boss);
	In.bHeroDead = true;
	Is(TEXT("death beats boss, at once"), S.Update(0.25f, In), ENagaraMusicState::Death);
	In.bHeroDead = false; // respawn
	Is(TEXT("death stinger is not cut short"), S.Update(0.25f, In), ENagaraMusicState::Death);
	Run(S, In, 3.f);
	Is(TEXT("then back to the boss"), S.Current, ENagaraMusicState::Boss);
	In.bBossFight = false;
	In.bVictory = true;
	Is(TEXT("victory"), S.Update(0.25f, In), ENagaraMusicState::Victory);
	In.EngagedEnemies = 5;
	Is(TEXT("victory beats combat"), Run(S, In, 3.f), ENagaraMusicState::Victory);
	S.Reset();
	TestEqual(TEXT("reset forgets everything (level reload)"), int32(S.Current), int32(ENagaraMusicState::None));
	return true;
}

#endif
