// NAGARA - Phase 2 automation tests: physics budget rules and test-arena assets.

#include "Misc/AutomationTest.h"
#include "NagaraPhysicsBudget.h"
#include "NagaraBoulderSpawner.h"
#include "NagaraBreakableActor.h"
#include "NagaraGate.h"
#include "NagaraPhysicsBenchmark.h"
#include "NagaraPhysicsDoor.h"
#include "NagaraPhysicsProp.h"
#include "NagaraPressurePlate.h"
#include "NagaraPushableBlock.h"
#include "NagaraRagdollDummy.h"
#include "NagaraWindZone.h"
#include "Engine/Level.h"
#include "Engine/World.h"

#if WITH_DEV_AUTOMATION_TESTS

namespace
{
	constexpr EAutomationTestFlags NagaraPhysicsTestFlags = EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter;

	FNagaraBodyCandidate Body(float DistanceCm, int32 Priority = 0, bool bActive = false, bool bAlways = false)
	{
		FNagaraBodyCandidate C;
		C.DistanceSq = DistanceCm * DistanceCm;
		C.Priority = Priority;
		C.bCurrentlyActive = bActive;
		C.bAlwaysActive = bAlways;
		return C;
	}
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FNagaraBudgetCapTest, "Nagara.Physics.Budget.CapKeepsNearest", NagaraPhysicsTestFlags)
bool FNagaraBudgetCapTest::RunTest(const FString&)
{
	const TArray<FNagaraBodyCandidate> C = { Body(900), Body(100), Body(500), Body(300) };
	TArray<bool> Active;
	NagaraPhysics::SelectActiveBodies(C, 2, 3000.f, 3600.f, Active);
	TestTrue(TEXT("Nearest (100) active"), Active[1]);
	TestTrue(TEXT("Second nearest (300) active"), Active[3]);
	TestFalse(TEXT("500 over cap"), Active[2]);
	TestFalse(TEXT("900 over cap"), Active[0]);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FNagaraBudgetPriorityTest, "Nagara.Physics.Budget.PriorityAndAlwaysActive", NagaraPhysicsTestFlags)
bool FNagaraBudgetPriorityTest::RunTest(const FString&)
{
	// far puzzle block (priority 10) beats a near prop; always-active beats everything, even out of range
	const TArray<FNagaraBodyCandidate> C = { Body(100, 0), Body(2500, 10), Body(9000, 0, false, true) };
	TArray<bool> Active;
	NagaraPhysics::SelectActiveBodies(C, 2, 3000.f, 3600.f, Active);
	TestTrue(TEXT("Always-active body simulates out of range"), Active[2]);
	TestTrue(TEXT("High-priority puzzle block keeps its slot"), Active[1]);
	TestFalse(TEXT("Low-priority prop loses the last slot"), Active[0]);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FNagaraBudgetHysteresisTest, "Nagara.Physics.Budget.DistanceHysteresis", NagaraPhysicsTestFlags)
bool FNagaraBudgetHysteresisTest::RunTest(const FString&)
{
	// 3300 cm: outside activation (3000) but inside deactivation (3600)
	TArray<bool> Active;
	NagaraPhysics::SelectActiveBodies({ Body(3300, 0, false) }, 10, 3000.f, 3600.f, Active);
	TestFalse(TEXT("Inactive body at 33 m does not wake"), Active[0]);
	NagaraPhysics::SelectActiveBodies({ Body(3300, 0, true) }, 10, 3000.f, 3600.f, Active);
	TestTrue(TEXT("Active body at 33 m stays awake"), Active[0]);
	NagaraPhysics::SelectActiveBodies({ Body(3700, 0, true) }, 10, 3000.f, 3600.f, Active);
	TestFalse(TEXT("Active body at 37 m is frozen"), Active[0]);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FNagaraHardCapTest, "Nagara.Physics.Budget.HardCap", NagaraPhysicsTestFlags)
bool FNagaraHardCapTest::RunTest(const FString&)
{
	TestEqual(TEXT("64 + 25% = 80"), NagaraPhysics::GetHardCap(64, 0.25f), 80);
	TestEqual(TEXT("No margin = soft cap"), NagaraPhysics::GetHardCap(64, 0.f), 64);
	TestEqual(TEXT("Negative margin ignored"), NagaraPhysics::GetHardCap(64, -1.f), 64);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FNagaraDebrisTest, "Nagara.Physics.Debris.LifetimeAndCap", NagaraPhysicsTestFlags)
bool FNagaraDebrisTest::RunTest(const FString&)
{
	TArray<int32> Remove;
	// spawned at t=0,1,2,3,4,5; now=7, lifetime 6 -> t=0 and t=1 expired
	NagaraPhysics::SelectDebrisToRemove({ 0.0, 1.0, 2.0, 3.0, 4.0, 5.0 }, 7.0, 6.f, 100, Remove);
	TestEqual(TEXT("Two expired pieces removed"), Remove.Num(), 2);

	// none expired, cap 4 -> two oldest removed
	NagaraPhysics::SelectDebrisToRemove({ 0.0, 1.0, 2.0, 3.0, 4.0, 5.0 }, 5.0, 60.f, 4, Remove);
	TestEqual(TEXT("Over cap by two"), Remove.Num(), 2);
	TestTrue(TEXT("Oldest removed first"), Remove.Num() == 2 && Remove[0] == 0 && Remove[1] == 1);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FNagaraRagdollCapTest, "Nagara.Physics.Ragdoll.Cap", NagaraPhysicsTestFlags)
bool FNagaraRagdollCapTest::RunTest(const FString&)
{
	TestEqual(TEXT("Room available: freeze none"), NagaraPhysics::NumRagdollsToFreeze(2, 4), 0);
	TestEqual(TEXT("At cap: freeze one"), NagaraPhysics::NumRagdollsToFreeze(4, 4), 1);
	TestEqual(TEXT("Cap lowered below count: freeze down to fit"), NagaraPhysics::NumRagdollsToFreeze(5, 2), 4);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FNagaraPlateTest, "Nagara.Physics.PressurePlate.State", NagaraPhysicsTestFlags)
bool FNagaraPlateTest::RunTest(const FString&)
{
	TestFalse(TEXT("Player alone (80 kg) does not press a 150 kg plate"), NagaraPhysics::ComputePlateState(80.f, 150.f, false, false));
	TestTrue(TEXT("Block (300 kg) presses it"), NagaraPhysics::ComputePlateState(300.f, 150.f, false, false));
	TestFalse(TEXT("Removing the block releases it"), NagaraPhysics::ComputePlateState(0.f, 150.f, false, true));
	TestTrue(TEXT("Latched plate stays pressed"), NagaraPhysics::ComputePlateState(0.f, 150.f, true, true));
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FNagaraBreakGridTest, "Nagara.Physics.Breakable.Grid", NagaraPhysicsTestFlags)
bool FNagaraBreakGridTest::RunTest(const FString&)
{
	// 40 x 600 x 300 cm wall, 75 cm pieces, max 24
	const FIntVector G = NagaraPhysics::ComputeBreakGrid(FVector(40, 600, 300), 24, 75.f);
	TestTrue(TEXT("Piece count within cap"), G.X * G.Y * G.Z <= 24);
	TestEqual(TEXT("Thin wall is one piece thick"), G.X, 1);
	TestTrue(TEXT("Wall splits along its length"), G.Y > 1 && G.Z > 1);
	const FIntVector One = NagaraPhysics::ComputeBreakGrid(FVector(10, 10, 10), 24, 75.f);
	TestEqual(TEXT("Tiny object stays one piece"), One.X * One.Y * One.Z, 1);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FNagaraArenaAssetsTest, "Nagara.Physics.Arena.MapContents", NagaraPhysicsTestFlags)
bool FNagaraArenaAssetsTest::RunTest(const FString&)
{
	UWorld* Arena = LoadObject<UWorld>(nullptr, TEXT("/Game/Maps/Test/Lvl_PhysicsArena.Lvl_PhysicsArena"));
	if (!TestNotNull(TEXT("Lvl_PhysicsArena loads"), Arena) || !Arena->PersistentLevel)
	{
		return false;
	}

	auto Count = [Arena](UClass* Class)
	{
		int32 N = 0;
		for (const AActor* A : Arena->PersistentLevel->Actors) { if (A && A->IsA(Class)) { ++N; } }
		return N;
	};

	TestTrue(TEXT("1 Ramp: boulder spawner"), Count(ANagaraBoulderSpawner::StaticClass()) >= 1);
	TestTrue(TEXT("2 Pushable block"), Count(ANagaraPushableBlock::StaticClass()) >= 1);
	TestTrue(TEXT("3 Breakable wall"), Count(ANagaraBreakableActor::StaticClass()) >= 1);
	TestTrue(TEXT("4 Physics door"), Count(ANagaraPhysicsDoor::StaticClass()) >= 1);
	TestTrue(TEXT("5 Ragdoll dummy"), Count(ANagaraRagdollDummy::StaticClass()) >= 1);
	TestTrue(TEXT("6 Wind zone"), Count(ANagaraWindZone::StaticClass()) >= 1);
	TestTrue(TEXT("7 Pressure plate"), Count(ANagaraPressurePlate::StaticClass()) >= 1);
	TestTrue(TEXT("7 Gate"), Count(ANagaraGate::StaticClass()) >= 1);
	TestTrue(TEXT("Benchmark actor"), Count(ANagaraPhysicsBenchmark::StaticClass()) >= 1);
	return true;
}

#endif // WITH_DEV_AUTOMATION_TESTS
