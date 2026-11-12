// NAGARA - Phase 4 automation tests: trap timing, route validation and the route map wiring.

#include "Misc/AutomationTest.h"
#include "NagaraWorldTypes.h"

#if WITH_DEV_AUTOMATION_TESTS

namespace
{
	constexpr EAutomationTestFlags NagaraWorldTestFlags = EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter;

	FNagaraRoomInfo Room(int32 Index, ENagaraRoomType Type, int32 In, int32 Out)
	{
		FNagaraRoomInfo R;
		R.RouteIndex = Index;
		R.Type = Type;
		R.NumEntrances = In;
		R.NumExits = Out;
		return R;
	}
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FNagaraSpikeCycleTest, "Nagara.World.Traps.SpikeCycle", NagaraWorldTestFlags)
bool FNagaraSpikeCycleTest::RunTest(const FString& Parameters)
{
	// rest 1.6, warn 0.6, up 0.8, down 0.4 => cycle 3.4
	float A = -1.f;
	TestTrue(TEXT("rest at 0"), NagaraWorld::SpikePhaseAt(0.f, 1.6f, 0.6f, 0.8f, 0.4f, A) == ENagaraSpikePhase::Rest && A == 0.f);
	TestTrue(TEXT("warn at 1.8"), NagaraWorld::SpikePhaseAt(1.8f, 1.6f, 0.6f, 0.8f, 0.4f, A) == ENagaraSpikePhase::Warn && A > 0.f && A < 0.5f);
	TestTrue(TEXT("up at 2.5"), NagaraWorld::SpikePhaseAt(2.5f, 1.6f, 0.6f, 0.8f, 0.4f, A) == ENagaraSpikePhase::Up && A == 1.f);
	TestTrue(TEXT("down at 3.2"), NagaraWorld::SpikePhaseAt(3.2f, 1.6f, 0.6f, 0.8f, 0.4f, A) == ENagaraSpikePhase::Down && A > 0.f && A < 1.f);
	TestTrue(TEXT("wraps to rest at 3.5"), NagaraWorld::SpikePhaseAt(3.5f, 1.6f, 0.6f, 0.8f, 0.4f, A) == ENagaraSpikePhase::Rest);
	TestTrue(TEXT("negative time wraps"), NagaraWorld::SpikePhaseAt(-0.3f, 1.6f, 0.6f, 0.8f, 0.4f, A) == ENagaraSpikePhase::Down);
	TestTrue(TEXT("zero cycle stays down"), NagaraWorld::SpikePhaseAt(5.f, 0.f, 0.f, 0.f, 0.f, A) == ENagaraSpikePhase::Rest && A == 0.f);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FNagaraSwingTest, "Nagara.World.Traps.Swing", NagaraWorldTestFlags)
bool FNagaraSwingTest::RunTest(const FString& Parameters)
{
	TestEqual(TEXT("centre at t=0"), NagaraWorld::SwingAngleAt(0.f, 60.f, 3.2f, 0.f), 0.f, 0.01f);
	TestEqual(TEXT("full swing at quarter period"), NagaraWorld::SwingAngleAt(0.8f, 60.f, 3.2f, 0.f), 60.f, 0.01f);
	TestEqual(TEXT("other side at 3/4 period"), NagaraWorld::SwingAngleAt(2.4f, 60.f, 3.2f, 0.f), -60.f, 0.01f);
	TestEqual(TEXT("phase offset shifts the swing"), NagaraWorld::SwingAngleAt(0.f, 60.f, 3.2f, 0.25f), 60.f, 0.01f);
	TestEqual(TEXT("zero period is safe"), NagaraWorld::SwingAngleAt(1.f, 60.f, 0.f, 0.f), 0.f);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FNagaraRouteValidationTest, "Nagara.World.Route.Validation", NagaraWorldTestFlags)
bool FNagaraRouteValidationTest::RunTest(const FString& Parameters)
{
	using T = ENagaraRoomType;
	const TArray<FNagaraRoomInfo> Good = {
		Room(2, T::Combat, 1, 1), Room(0, T::Start, 1, 1), Room(4, T::Landmark, 1, 0), Room(1, T::Path, 1, 1), Room(3, T::TrapPuzzle, 1, 1) };
	TestTrue(TEXT("valid route (any order)"), NagaraWorld::ValidateRoute(Good).IsEmpty());

	TArray<FNagaraRoomInfo> Bad = Good;
	Bad[0].RouteIndex = 1;
	TestTrue(TEXT("duplicate index"), NagaraWorld::ValidateRoute(Bad).Contains(TEXT("twice")));

	Bad = Good;
	Bad[2].RouteIndex = 7;
	TestTrue(TEXT("gap in indices"), NagaraWorld::ValidateRoute(Bad).Contains(TEXT("outside")));

	Bad = Good;
	Bad[1].Type = T::Path;
	TestTrue(TEXT("no start room"), NagaraWorld::ValidateRoute(Bad).Contains(TEXT("Start")));

	Bad = Good;
	Bad[2].Type = T::Path;
	TestTrue(TEXT("no finale"), NagaraWorld::ValidateRoute(Bad).Contains(TEXT("last room")));

	Bad = Good;
	Bad[0].NumEntrances = 0;
	TestTrue(TEXT("room without entrance"), NagaraWorld::ValidateRoute(Bad).Contains(TEXT("no entrance")));

	Bad = Good;
	Bad[3].NumExits = 0;
	TestTrue(TEXT("room without exit"), NagaraWorld::ValidateRoute(Bad).Contains(TEXT("no exit")));

	TestFalse(TEXT("single room rejected"), NagaraWorld::ValidateRoute({ Room(0, T::Start, 1, 1) }).IsEmpty());
	return true;
}

#endif
