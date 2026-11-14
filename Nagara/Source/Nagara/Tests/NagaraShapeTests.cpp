// NAGARA - the world's outline: an irregular playable area in place of the rectangle.
// Design: Docs/Design/2026-11-14-handmade-pieces-map-design.md, section 5.

#include "Misc/AutomationTest.h"
#include "NagaraTerrain.h"
#include "NagaraTestHelpers.h"

#if WITH_DEV_AUTOMATION_TESTS

namespace
{
	constexpr EAutomationTestFlags NagaraShapeTestFlags = EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter;

	/** Every shape test runs seeds 1-10 on levels 1-8 (two rounds of the four biomes) */
	template <typename FnType>
	void ForEachShapeWorld(FnType&& Fn)
	{
		for (int32 Level = 1; Level <= 8; ++Level)
		{
			for (int32 Seed = 1; Seed <= 10; ++Seed)
			{
				Fn(NagaraTerrain::Generate(Seed, Level), Seed, Level);
			}
		}
	}

	FIntPoint ShapeNearestSample(const FNagaraTerrain& T, const FVector2D& P)
	{
		return FIntPoint(FMath::Clamp(FMath::RoundToInt(P.X / T.Spec.CellSize), 0, T.NumX - 1),
			FMath::Clamp(FMath::RoundToInt((P.Y + T.SizeY * 0.5f) / T.Spec.CellSize), 0, T.NumY - 1));
	}

	bool ShapeHasOutline(FAutomationTestBase& Test, const FNagaraTerrain& T, int32 Seed, int32 Level)
	{
		return Test.TestEqual(FString::Printf(TEXT("seed %d level %d: one edge distance per sample"), Seed, Level), T.EdgeDistance.Num(), T.NumX * T.NumY);
	}
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FNagaraShapeShareTest, "Nagara.World.Shape.Share", NagaraShapeTestFlags)
bool FNagaraShapeShareTest::RunTest(const FString& Parameters)
{
	ForEachShapeWorld([this](const FNagaraTerrain& T, int32 Seed, int32 Level)
	{
		if (!ShapeHasOutline(*this, T, Seed, Level)) { return; }
		int32 Inside = 0;
		for (const float D : T.EdgeDistance) { Inside += D > 0.f ? 1 : 0; }
		const float Share = float(Inside) / T.EdgeDistance.Num();
		TestTrue(FString::Printf(TEXT("seed %d level %d: the playable land is 60-75%% of the level (got %.1f%%)"), Seed, Level, Share * 100.f),
			Share >= T.Spec.PlayableShareMin && Share <= T.Spec.PlayableShareMax);
	});
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FNagaraShapeWidthTest, "Nagara.World.Shape.MinWidth", NagaraShapeTestFlags)
bool FNagaraShapeWidthTest::RunTest(const FString& Parameters)
{
	ForEachShapeWorld([this](const FNagaraTerrain& T, int32 Seed, int32 Level)
	{
		if (!ShapeHasOutline(*this, T, Seed, Level)) { return; }
		// shrink the land by half the narrowest width allowed: if the start and the goal are still joined, the land is
		// at least 150 m wide all the way between them
		const float Shrink = T.Spec.MinPlayableWidth * 0.5f;
		auto Kept = [&](const FIntPoint& P) { return T.IsInside(P.X, P.Y) && T.EdgeDistance[T.Index(P.X, P.Y)] >= Shrink; };
		const FIntPoint From = ShapeNearestSample(T, T.Sites[T.StartSite].Local);
		const FIntPoint To = ShapeNearestSample(T, T.Sites[T.GoalSite].Local);
		bool bJoined = false;
		if (Kept(From) && Kept(To))
		{
			TArray<uint8> Seen;
			Seen.SetNumZeroed(T.NumX * T.NumY);
			TArray<FIntPoint> Stack = { From };
			Seen[T.Index(From.X, From.Y)] = 1;
			while (Stack.Num() > 0 && !bJoined)
			{
				const FIntPoint C = Stack.Pop(EAllowShrinking::No);
				bJoined = C == To;
				for (const FIntPoint& D : { FIntPoint(1, 0), FIntPoint(-1, 0), FIntPoint(0, 1), FIntPoint(0, -1) })
				{
					const FIntPoint N = C + D;
					if (Kept(N) && !Seen[T.Index(N.X, N.Y)])
					{
						Seen[T.Index(N.X, N.Y)] = 1;
						Stack.Add(N);
					}
				}
			}
		}
		TestTrue(FString::Printf(TEXT("seed %d level %d: the land is at least %.0f m wide from the start to the goal (start kept %d, goal kept %d)"),
			Seed, Level, T.Spec.MinPlayableWidth / 100.f, Kept(From), Kept(To)), bJoined);
	});
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FNagaraShapeStraightTest, "Nagara.World.Shape.NoStraightEdge", NagaraShapeTestFlags)
bool FNagaraShapeStraightTest::RunTest(const FString& Parameters)
{
	ForEachShapeWorld([this](const FNagaraTerrain& T, int32 Seed, int32 Level)
	{
		if (!ShapeHasOutline(*this, T, Seed, Level)) { return; }
		// the land with a ring of outside round the map, so an outline lying along the map's own edge is seen too
		const int32 PX = T.NumX + 2, PY = T.NumY + 2;
		TArray<uint8> Inside;
		Inside.SetNumZeroed(PX * PY);
		for (int32 Y = 0; Y < T.NumY; ++Y)
		{
			for (int32 X = 0; X < T.NumX; ++X)
			{
				Inside[(Y + 1) * PX + X + 1] = T.EdgeDistance[T.Index(X, Y)] > 0.f ? 1 : 0;
			}
		}
		FIntPoint Where(0, 0);
		const int32 Run = NagaraTestHelpers::LongestStraightRunGrid(PX, PY, Inside, &Where);
		Where -= FIntPoint(1, 1);
		if (Run > 15)
		{
			// the land around the run, rows and columns, to show which way it runs
			auto Cell = [&](int32 X, int32 Y) { return X < -1 || Y < -1 || X > T.NumX || Y > T.NumY ? TEXT(".") : (Inside[(Y + 1) * PX + X + 1] ? TEXT("1") : TEXT("0")); };
			FString Rows, Cols;
			for (int32 DY = -1; DY <= 2; ++DY)
			{
				for (int32 DX = -22; DX <= 2; ++DX) { Rows += Cell(Where.X + DX, Where.Y + DY); }
				Rows += TEXT("/");
			}
			for (int32 DX = -1; DX <= 2; ++DX)
			{
				for (int32 DY = -22; DY <= 2; ++DY) { Cols += Cell(Where.X + DX, Where.Y + DY); }
				Cols += TEXT("/");
			}
			AddInfo(FString::Printf(TEXT("seed %d level %d run %d at %d,%d rows %s cols %s"), Seed, Level, Run, Where.X, Where.Y, *Rows, *Cols));
		}
		TestTrue(FString::Printf(TEXT("seed %d level %d: no stretch of the outline runs straight for over 30 m (longest %d samples at %d,%d; want 15 or fewer)"),
			Seed, Level, Run, Where.X, Where.Y), Run <= 15);
	});
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FNagaraShapeEndsTest, "Nagara.World.Shape.EndsInside", NagaraShapeTestFlags)
bool FNagaraShapeEndsTest::RunTest(const FString& Parameters)
{
	ForEachShapeWorld([this](const FNagaraTerrain& T, int32 Seed, int32 Level)
	{
		if (!ShapeHasOutline(*this, T, Seed, Level)) { return; }
		for (const int32 S : { T.StartSite, T.GoalSite })
		{
			const float D = NagaraTerrain::SampleEdgeDistance(T, T.Sites[S].Local);
			TestTrue(FString::Printf(TEXT("seed %d level %d: site %d (start or goal) stands at least 60 m inside the outline (%.0f m)"), Seed, Level, S, D / 100.f), D >= 6000.f);
		}
	});
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FNagaraShapeSitesTest, "Nagara.World.Shape.SitesInside", NagaraShapeTestFlags)
bool FNagaraShapeSitesTest::RunTest(const FString& Parameters)
{
	ForEachShapeWorld([this](const FNagaraTerrain& T, int32 Seed, int32 Level)
	{
		if (!ShapeHasOutline(*this, T, Seed, Level)) { return; }
		int32 Out = 0;
		float Worst = BIG_NUMBER;
		for (const FNagaraSite& Site : T.Sites)
		{
			const float D = NagaraTerrain::SampleEdgeDistance(T, Site.Local);
			Worst = FMath::Min(Worst, D);
			Out += D >= T.Spec.SiteEdgeClear ? 0 : 1;
		}
		TestEqual(FString::Printf(TEXT("seed %d level %d: every site at least %.0f m inside the outline (closest %.0f m)"), Seed, Level, T.Spec.SiteEdgeClear / 100.f, Worst / 100.f), Out, 0);
	});
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FNagaraShapeEdgeHoldsTest, "Nagara.World.Shape.EdgeHolds", NagaraShapeTestFlags)
bool FNagaraShapeEdgeHoldsTest::RunTest(const FString& Parameters)
{
	ForEachShapeWorld([this](const FNagaraTerrain& T, int32 Seed, int32 Level)
	{
		if (!ShapeHasOutline(*this, T, Seed, Level)) { return; }
		// Every outline sample (inside, with a neighbour outside, the map's edge counting as outside): walking 30 m
		// out, down the edge distance, must meet ground steeper than the hero can climb or water deeper than wading
		// while still on the map. A wall over 35 degrees is not enough: the hero climbs up to 44. Walking off the map
		// is not held: the outline must close the world on the map itself, round the ends too.
		int32 Outline = 0, Leaks = 0;
		FString Where;
		const float C = T.Spec.CellSize;
		for (int32 Y = 0; Y < T.NumY; ++Y)
		{
			for (int32 X = 0; X < T.NumX; ++X)
			{
				if (T.EdgeDistance[T.Index(X, Y)] <= 0.f)
				{
					continue;
				}
				FIntPoint OutsideStep(0, 0);
				for (const FIntPoint& D : { FIntPoint(1, 0), FIntPoint(-1, 0), FIntPoint(0, 1), FIntPoint(0, -1) })
				{
					if (!T.IsInside(X + D.X, Y + D.Y) || T.EdgeDistance[T.Index(X + D.X, Y + D.Y)] <= 0.f) { OutsideStep = D; }
				}
				if (OutsideStep == FIntPoint(0, 0))
				{
					continue;
				}
				++Outline;
				auto At = [&](int32 SX, int32 SY) { return T.EdgeDistance[T.Index(FMath::Clamp(SX, 0, T.NumX - 1), FMath::Clamp(SY, 0, T.NumY - 1))]; };
				FVector2D Out(At(X - 1, Y) - At(X + 1, Y), At(X, Y - 1) - At(X, Y + 1));
				Out = Out.IsNearlyZero() ? FVector2D(OutsideStep.X, OutsideStep.Y) : Out.GetSafeNormal();
				const FVector2D P = T.SampleLocal(X, Y);
				bool bHeld = false;
				float Steepest = 0.f, Deepest = 0.f;
				// follow the distance downhill (outward) step by step, as a walker heading straight out would
				FVector2D Q = P;
				for (float R = 0.f; R <= 3000.f && !bHeld; R += C * 0.5f)
				{
					if (R > 0.f)
					{
						const FVector2D G(NagaraTerrain::SampleEdgeDistance(T, Q - FVector2D(C, 0.f)) - NagaraTerrain::SampleEdgeDistance(T, Q + FVector2D(C, 0.f)),
							NagaraTerrain::SampleEdgeDistance(T, Q - FVector2D(0.f, C)) - NagaraTerrain::SampleEdgeDistance(T, Q + FVector2D(0.f, C)));
						Out = G.IsNearlyZero() ? Out : G.GetSafeNormal();
						Q += Out * (C * 0.5f);
					}
					if (Q.X < 0.f || Q.X > T.SizeX || FMath::Abs(Q.Y) > T.SizeY * 0.5f)
					{
						break; // off the map without meeting a wall or deep water
					}
					Steepest = FMath::Max(Steepest, NagaraTerrain::SlopeDegAt(T, Q));
					Deepest = FMath::Max(Deepest, NagaraTerrain::SampleWaterDepth(T, Q));
					bHeld = Steepest > T.Spec.ClimbSlopeDeg || Deepest > T.Spec.WadeDepth;
				}
				if (!bHeld)
				{
					++Leaks;
					const FVector2D End = Q;
					if (Where.Len() < 300)
					{
						Where += FString::Printf(TEXT("(%d,%d out %.2f,%.2f: steepest %.0f deg, deepest %.0f cm, edge distance at 30 m %.0f cm, rise %.0f cm) "), X, Y, Out.X, Out.Y,
							Steepest, Deepest, NagaraTerrain::SampleEdgeDistance(T, End), NagaraTerrain::SampleHeight(T, End) - NagaraTerrain::SampleHeight(T, P));
					}
				}
			}
		}
		TestTrue(FString::Printf(TEXT("seed %d level %d: has an outline (%d samples)"), Seed, Level, Outline), Outline > 1000);
		TestEqual(FString::Printf(TEXT("seed %d level %d: the outline holds everywhere (%d of %d outline samples lead out on foot: %s)"), Seed, Level, Leaks, Outline, *Where), Leaks, 0);
	});
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FNagaraShapeNoWadeOutsideTest, "Nagara.World.Shape.NoWadeOutside", NagaraShapeTestFlags)
bool FNagaraShapeNoWadeOutsideTest::RunTest(const FString& Parameters)
{
	ForEachShapeWorld([this](const FNagaraTerrain& T, int32 Seed, int32 Level)
	{
		if (!ShapeHasOutline(*this, T, Seed, Level)) { return; }
		// Beyond the outline (past the 6 m where a river's banks turn into a gorge's walls) any water is deeper than
		// wading: a shallow strip along a gorge wall or a shore would be a way out on foot that no slope shows
		int32 Shallow = 0;
		FString Where;
		for (int32 Y = 0; Y < T.NumY; ++Y)
		{
			for (int32 X = 0; X < T.NumX; ++X)
			{
				if (T.EdgeDistance[T.Index(X, Y)] >= -600.f)
				{
					continue;
				}
				const float D = NagaraTerrain::SampleWaterDepth(T, T.SampleLocal(X, Y));
				if (D > 0.f && D <= T.Spec.WadeDepth)
				{
					++Shallow;
					if (Where.Len() < 200) { Where += FString::Printf(TEXT("(%d,%d %.0f cm) "), X, Y, D); }
				}
			}
		}
		TestEqual(FString::Printf(TEXT("seed %d level %d: no wadeable water beyond the outline (%d samples: %s)"), Seed, Level, Shallow, *Where), Shallow, 0);
	});
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FNagaraShapeFordsTest, "Nagara.World.Shape.FordsInside", NagaraShapeTestFlags)
bool FNagaraShapeFordsTest::RunTest(const FString& Parameters)
{
	ForEachShapeWorld([this](const FNagaraTerrain& T, int32 Seed, int32 Level)
	{
		if (!ShapeHasOutline(*this, T, Seed, Level)) { return; }
		for (const FVector2D& F : T.Crossings)
		{
			const float D = NagaraTerrain::SampleEdgeDistance(T, F);
			TestTrue(FString::Printf(TEXT("seed %d level %d: the ford at (%.0f, %.0f) m is inside the outline (%.0f m)"), Seed, Level, F.X / 100.f, F.Y / 100.f, D / 100.f), D > 0.f);
		}
	});
	return true;
}

#endif
