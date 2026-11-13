// NAGARA - Phase 4 automation tests: trap timing, route validation and the route map wiring.

#include "Misc/AutomationTest.h"
#include "NagaraWorldTypes.h"
#include "NagaraRunLayout.h"
#include "NagaraMapLayout.h"
#include "NagaraGreatTree.h"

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

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FNagaraRunLayoutTest, "Nagara.World.Run.Layout", NagaraWorldTestFlags)
bool FNagaraRunLayoutTest::RunTest(const FString& Parameters)
{
	// the same seed always gives the same run (reproducible bug reports)
	const FNagaraRunLayout A = NagaraRun::Generate(12345);
	const FNagaraRunLayout B = NagaraRun::Generate(12345);
	TestEqual(TEXT("same seed, same layout"), NagaraRun::Describe(A), NagaraRun::Describe(B));
	bool bSameVariants = A.Rooms.Num() == B.Rooms.Num();
	for (int32 i = 0; bSameVariants && i < A.Rooms.Num(); ++i)
	{
		bSameVariants = A.Rooms[i].Variant == B.Rooms[i].Variant && A.Rooms[i].Doors == B.Rooms[i].Doors;
	}
	TestTrue(TEXT("same seed, same room contents"), bSameVariants);

	// every seed is valid, for several run lengths
	int32 Invalid = 0;
	FString FirstProblem;
	TSet<FString> Distinct;
	for (int32 Seed = 1; Seed <= 400; ++Seed)
	{
		for (int32 Main : { 5, 7, 10 })
		{
			const FNagaraRunLayout L = NagaraRun::Generate(Seed, Main, 2);
			const FString Problem = NagaraRun::Validate(L);
			if (!Problem.IsEmpty())
			{
				++Invalid;
				if (FirstProblem.IsEmpty()) { FirstProblem = FString::Printf(TEXT("seed %d main %d: %s"), Seed, Main, *Problem); }
			}
			if (Main == 7) { Distinct.Add(NagaraRun::Describe(L)); }
		}
	}
	TestEqual(FString::Printf(TEXT("all 1200 generated runs valid (%s)"), *FirstProblem), Invalid, 0);
	// no two runs should look the same: nearly every seed gives a different shape and room order
	TestTrue(FString::Printf(TEXT("400 seeds give %d distinct layouts (need 300+)"), Distinct.Num()), Distinct.Num() >= 300);

	// the validator catches broken layouts
	FNagaraRunLayout Broken = NagaraRun::Generate(7);
	Broken.Rooms[2].Doors = 0;
	TestFalse(TEXT("one-sided doorway rejected"), NagaraRun::Validate(Broken).IsEmpty());
	Broken = NagaraRun::Generate(7);
	Broken.Rooms[3].Cell = Broken.Rooms[1].Cell;
	TestFalse(TEXT("overlapping rooms rejected"), NagaraRun::Validate(Broken).IsEmpty());
	Broken = NagaraRun::Generate(7);
	Broken.Rooms[Broken.NumMain - 2].Type = ENagaraRoomType::Path;
	TestFalse(TEXT("missing elite rejected"), NagaraRun::Validate(Broken).IsEmpty());

	// loop seeds: deterministic, never zero, and they move on
	TestEqual(TEXT("next seed is deterministic"), NagaraRun::NextSeed(99), NagaraRun::NextSeed(99));
	TestTrue(TEXT("next seed differs"), NagaraRun::NextSeed(99) != 99 && NagaraRun::NextSeed(99) > 0);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FNagaraMapLayoutTest, "Nagara.World.Map.Layout", NagaraWorldTestFlags)
bool FNagaraMapLayoutTest::RunTest(const FString& Parameters)
{
	// the same seed always gives the same level
	const FNagaraMapLayout A = NagaraMap::Generate(4242);
	const FNagaraMapLayout B = NagaraMap::Generate(4242);
	TestEqual(TEXT("same seed, same level"), NagaraMap::Draw(A), NagaraMap::Draw(B));
	TestEqual(TEXT("default size is 32 x 20 chunks"), A.Chunks.Num(), 640);
	UE_LOG(LogTemp, Display, TEXT("NAGARA_MAP seed 4242: %s"), *NagaraMap::Describe(A));
	UE_LOG(LogTemp, Display, TEXT("NAGARA_MAPDRAW %s"), *NagaraMap::Draw(A).Replace(TEXT("\n"), TEXT("|")));

	// every level is sound: all chunks reachable, two separate routes, content present
	int32 Invalid = 0;
	FString FirstProblem;
	TSet<FString> Distinct;
	int32 MinCamps = MAX_int32, MaxCamps = 0, MinRamps = MAX_int32;
	for (int32 Seed = 1; Seed <= 300; ++Seed)
	{
		const FNagaraMapLayout L = NagaraMap::Generate(Seed);
		const FString Problem = NagaraMap::Validate(L);
		if (!Problem.IsEmpty())
		{
			++Invalid;
			if (FirstProblem.IsEmpty()) { FirstProblem = FString::Printf(TEXT("seed %d: %s"), Seed, *Problem); }
		}
		Distinct.Add(NagaraMap::Draw(L));
		const int32 Camps = NagaraMap::CountType(L, ENagaraChunkType::Camp);
		MinCamps = FMath::Min(MinCamps, Camps);
		MaxCamps = FMath::Max(MaxCamps, Camps);
		int32 Ramps = 0;
		for (int32 i = 0; i < L.Chunks.Num(); ++i)
		{
			Ramps += (L.Chunks[i].EdgeX == ENagaraEdge::Ramp ? 1 : 0) + (L.Chunks[i].EdgeY == ENagaraEdge::Ramp ? 1 : 0);
		}
		MinRamps = FMath::Min(MinRamps, Ramps);
	}
	TestEqual(FString::Printf(TEXT("300 full-size levels all valid (%s)"), *FirstProblem), Invalid, 0);
	TestEqual(TEXT("every seed gives a different level"), Distinct.Num(), 300);
	TestTrue(FString::Printf(TEXT("camps per level %d-%d (want 25-60)"), MinCamps, MaxCamps), MinCamps >= 25 && MaxCamps <= 60);
	TestTrue(FString::Printf(TEXT("at least %d ramps per level (want 10+)"), MinRamps), MinRamps >= 10);

	// other sizes and later levels
	Invalid = 0;
	FirstProblem.Reset();
	for (int32 Seed = 1; Seed <= 150; ++Seed)
	{
		for (const FIntPoint& Size : { FIntPoint(16, 10), FIntPoint(40, 24) })
		{
			const FNagaraMapLayout L = NagaraMap::Generate(Seed, Size.X, Size.Y, 3);
			const FString Problem = NagaraMap::Validate(L);
			if (!Problem.IsEmpty())
			{
				++Invalid;
				if (FirstProblem.IsEmpty()) { FirstProblem = FString::Printf(TEXT("seed %d %dx%d: %s"), Seed, Size.X, Size.Y, *Problem); }
			}
		}
	}
	TestEqual(FString::Printf(TEXT("300 levels at other sizes all valid (%s)"), *FirstProblem), Invalid, 0);
	TestTrue(TEXT("later levels are harder"), NagaraMap::Generate(9, 32, 20, 3).At(A.Start + FIntPoint(1, 0)).Difficulty
		> NagaraMap::Generate(9, 32, 20, 1).At(A.Start + FIntPoint(1, 0)).Difficulty);

	// the validator catches broken levels
	FNagaraMapLayout Broken = NagaraMap::Generate(7);
	for (FNagaraChunk& C : Broken.Chunks) { if (C.EdgeX == ENagaraEdge::Cliff) { C.EdgeX = ENagaraEdge::Open; break; } }
	TestFalse(TEXT("an open edge across a cliff is rejected"), NagaraMap::Validate(Broken).IsEmpty());
	Broken = NagaraMap::Generate(7);
	for (int32 Dir = 0; Dir < 4; ++Dir)
	{
		const FIntPoint Q = Broken.Goal + NagaraMap::DirOffset(Dir);
		if (!Broken.IsInside(Q)) { continue; }
		if (Dir == 0) { Broken.At(Broken.Goal).EdgeX = ENagaraEdge::Ridge; }
		else if (Dir == 1) { Broken.At(Broken.Goal).EdgeY = ENagaraEdge::Ridge; }
		else if (Dir == 2) { Broken.At(Q).EdgeX = ENagaraEdge::Ridge; }
		else { Broken.At(Q).EdgeY = ENagaraEdge::Ridge; }
	}
	TestFalse(TEXT("a walled-off goal is rejected"), NagaraMap::Validate(Broken).IsEmpty());
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FNagaraGreatTreePlanTest, "Nagara.World.GreatTree.Plan", NagaraWorldTestFlags)
bool FNagaraGreatTreePlanTest::RunTest(const FString& Parameters)
{
	// Asset 001: the plan must hit the blueprint's modelling targets whatever the seed
	const FNagaraGreatTreeSpec Spec;
	for (int32 Seed = 1; Seed <= 40; ++Seed)
	{
		TArray<FNagaraTreePiece> Pieces, Again;
		NagaraGreatTree::Plan(Spec, Seed, Pieces);
		NagaraGreatTree::Plan(Spec, Seed, Again);
		bool bSame = Pieces.Num() == Again.Num();
		int32 Counts[7] = { 0, 0, 0, 0, 0, 0, 0 };
		bool bSizes = true;
		for (int32 i = 0; i < Pieces.Num(); ++i)
		{
			bSame = bSame && Pieces[i].Anchor.Equals(Again[i].Anchor) && Pieces[i].Size == Again[i].Size;
			const FNagaraTreePiece& P = Pieces[i];
			++Counts[int32(P.Part)];
			switch (P.Part)
			{
			case ENagaraTreePart::PrimaryRoot: bSizes &= P.Size >= Spec.PrimaryRootWidthMin && P.Size <= Spec.PrimaryRootWidthMax; break;
			case ENagaraTreePart::SecondaryRoot: bSizes &= P.Size >= Spec.SecondaryRootWidthMin && P.Size <= Spec.SecondaryRootWidthMax; break;
			case ENagaraTreePart::Limb: bSizes &= P.Size >= Spec.LimbLengthMin && P.Size <= Spec.LimbLengthMax; break;
			case ENagaraTreePart::Stem: bSizes &= P.Size <= Spec.Height; break;
			case ENagaraTreePart::Core: bSizes &= P.Size <= Spec.TrunkDiameter; break;
			case ENagaraTreePart::Bough: bSizes &= (P.Anchor + P.Rotation.RotateVector(FVector(0.f, 0.f, P.Size))).Z + P.Size * 0.48f * FMath::Sqrt(FMath::Max(0.f, 1.f - FMath::Square(float(P.Rotation.GetUpVector().Z)))) <= Spec.Height; break; // crown included
			default: break;
			}
		}
		float Height = 0.f, Canopy = 0.f;
		NagaraGreatTree::PlannedExtent(Spec, Pieces, Height, Canopy);
		if (!bSame || !bSizes || Counts[int32(ENagaraTreePart::Stem)] != Spec.Stems || Counts[int32(ENagaraTreePart::Core)] != 1 || Counts[int32(ENagaraTreePart::Bough)] != Spec.Boughs || Counts[int32(ENagaraTreePart::PrimaryRoot)] != Spec.PrimaryRoots || Counts[int32(ENagaraTreePart::SecondaryRoot)] != Spec.SecondaryRoots || Counts[int32(ENagaraTreePart::Limb)] != Spec.Limbs || Counts[int32(ENagaraTreePart::Canopy)] != Spec.CanopyClusters
			|| FMath::Abs(Height - Spec.Height) > Spec.Height * 0.06f || FMath::Abs(Canopy - Spec.CanopyDiameter) > Spec.CanopyDiameter * 0.08f)
		{
			AddError(FString::Printf(TEXT("seed %d: same %d, sizes in range %d, parts %d/%d/%d/%d/%d/%d/%d, height %.0f cm (target %.0f), canopy %.0f cm (target %.0f)"),
				Seed, bSame, bSizes, Counts[0], Counts[1], Counts[2], Counts[3], Counts[4], Counts[5], Counts[6], Height, Spec.Height, Canopy, Spec.CanopyDiameter));
			break;
		}
	}
	return true;
}

#endif
