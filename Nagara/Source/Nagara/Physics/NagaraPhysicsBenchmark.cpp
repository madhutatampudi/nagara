// NAGARA - scripted physics benchmark (see header).
// Launch: UnrealEditor.exe Nagara.uproject /Game/Maps/Test/Lvl_PhysicsArena -game -NagaraBenchmark

#include "NagaraPhysicsBenchmark.h"
#include "NagaraPhysicsCommands.h"
#include "NagaraPhysicsSubsystem.h"
#include "NagaraBreakableActor.h"
#include "NagaraGate.h"
#include "NagaraPhysicsDoor.h"
#include "NagaraPhysicsProp.h"
#include "NagaraPressurePlate.h"
#include "NagaraPushableBlock.h"
#include "NagaraRagdollDummy.h"
#include "NagaraWindZone.h"
#include "Components/StaticMeshComponent.h"
#include "EngineUtils.h"
#include "Engine/Engine.h"
#include "Engine/World.h"
#include "HAL/PlatformTime.h"
#include "Misc/CommandLine.h"
#include "Misc/DateTime.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"
#include "ProfilingDebugging/CsvProfiler.h"
#include "RenderTimer.h"
#include "TimerManager.h"
#include "DynamicRHI.h"

DEFINE_LOG_CATEGORY_STATIC(LogNagaraBenchmark, Log, All);

ANagaraPhysicsBenchmark::ANagaraPhysicsBenchmark()
{
	PrimaryActorTick.bCanEverTick = true;
	PrimaryActorTick.bStartWithTickEnabled = false;
}

void ANagaraPhysicsBenchmark::BeginPlay()
{
	Super::BeginPlay();

	bLaunchedFromCommandLine = FParse::Param(FCommandLine::Get(), TEXT("NagaraBenchmark"));
	if (!bLaunchedFromCommandLine && !bRunInPlay)
	{
		return;
	}

	// remember where the wind-zone crates start
	for (TActorIterator<ANagaraWindZone> Wind(GetWorld()); Wind; ++Wind)
	{
		for (TActorIterator<ANagaraPhysicsProp> Prop(GetWorld()); Prop; ++Prop)
		{
			if (!Prop->IsA<ANagaraBoulder>() && FVector::Dist2D(Prop->GetActorLocation(), Wind->GetActorLocation()) < 900.f)
			{
				WindCrates.Add({ *Prop, Prop->GetActorLocation() });
			}
		}
	}

	// Fixed sequence. The first stage absorbs shader compilation and streaming hitches.
	Stages = {
		{ TEXT("Warmup"),        5.f, nullptr },
		{ TEXT("Idle"),          5.f, [this](UWorld*) { StartStationChecks(); } },
		{ TEXT("Boulders30"),    8.f, [this](UWorld* W) { CheckPuzzleAndDoor(); NagaraPhysicsCommands::Stress(W, 30); } },
		{ TEXT("Break+Ragdoll"), 6.f, [this](UWorld* W)
			{
				CheckImpactsBeforeScripted();
				bScriptedImpactsStarted = true;
				NagaraPhysicsCommands::BreakAll(W);
				NagaraPhysicsCommands::RagdollAll(W);
			} },
		{ TEXT("Boulders60"),   10.f, [](UWorld* W) { NagaraPhysicsCommands::Stress(W, 60); } }, // spawns over 6 s
		{ TEXT("Settle"),        5.f, nullptr },
	};
	Results.SetNum(Stages.Num());

	if (GEngine)
	{
		// measure uncapped
		GEngine->Exec(GetWorld(), TEXT("t.MaxFPS 0"));
		GEngine->Exec(GetWorld(), TEXT("r.VSync 0"));
		GEngine->Exec(GetWorld(), TEXT("nagara.Physics.Debug 1"));
	}

#if CSV_PROFILER
	if (!FCsvProfiler::IsCapturing())
	{
		FCsvProfiler::Get()->BeginCapture();
	}
#endif

	UE_LOG(LogNagaraBenchmark, Display, TEXT("NAGARA_BENCH start (%d stages)"), Stages.Num());
	SetActorTickEnabled(true);
	EnterStage(0);
}

void ANagaraPhysicsBenchmark::EnterStage(int32 Index)
{
	CurrentStage = Index;
	StageTime = 0.f;
	if (Stages.IsValidIndex(Index))
	{
		UE_LOG(LogNagaraBenchmark, Display, TEXT("NAGARA_BENCH stage %s"), *Stages[Index].Name);
		if (Stages[Index].OnEnter)
		{
			Stages[Index].OnEnter(GetWorld());
		}
	}
}

void ANagaraPhysicsBenchmark::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);

	if (bFinished || !Results.IsValidIndex(CurrentStage))
	{
		return;
	}

	FStageStats& S = Results[CurrentStage];
	const double FrameMs = DeltaSeconds * 1000.0;
	S.Frames++;
	S.FrameMsSum += FrameMs;
	S.FrameMsMax = FMath::Max(S.FrameMsMax, FrameMs);
	S.GameMsSum += FPlatformTime::ToMilliseconds(GGameThreadTime);
	S.RenderMsSum += FPlatformTime::ToMilliseconds(GRenderThreadTime);
	S.GpuMsSum += FPlatformTime::ToMilliseconds(RHIGetGPUFrameCycles(0));

	// watch for boulders knocking dummies down on their own (before the scripted RagdollAll)
	if (!bScriptedImpactsStarted && !bDummyHitByBoulder)
	{
		for (TActorIterator<ANagaraRagdollDummy> It(GetWorld()); It; ++It)
		{
			if (It->IsRagdolling()) { bDummyHitByBoulder = true; break; }
		}
	}

	if (const UNagaraPhysicsSubsystem* Physics = GetWorld()->GetSubsystem<UNagaraPhysicsSubsystem>())
	{
		const FNagaraPhysicsStats P = Physics->GetStats();
		S.PeakSimulating = FMath::Max(S.PeakSimulating, P.SimulatingBodies);
		S.PeakAwake = FMath::Max(S.PeakAwake, P.AwakeBodies);
		S.PeakRagdolls = FMath::Max(S.PeakRagdolls, P.ActiveRagdolls);
		S.PeakDebris = FMath::Max(S.PeakDebris, P.Debris);
	}

	StageTime += DeltaSeconds;
	if (StageTime >= Stages[CurrentStage].Duration)
	{
		if (CurrentStage + 1 < Stages.Num())
		{
			EnterStage(CurrentStage + 1);
		}
		else
		{
			Finish();
		}
	}
}

void ANagaraPhysicsBenchmark::Finish()
{
	bFinished = true;
	SetActorTickEnabled(false);

	FString Csv = TEXT("Stage,Frames,AvgFrameMs,AvgFPS,MaxFrameMs,AvgGameThreadMs,AvgRenderThreadMs,AvgGpuMs,PeakSimulating,PeakAwake,PeakRagdolls,PeakDebris\n");
	for (int32 i = 0; i < Stages.Num(); ++i)
	{
		const FStageStats& S = Results[i];
		const double N = FMath::Max(1, S.Frames);
		const double AvgFrame = S.FrameMsSum / N;
		const FString Line = FString::Printf(TEXT("%s,%d,%.2f,%.1f,%.2f,%.2f,%.2f,%.2f,%d,%d,%d,%d"),
			*Stages[i].Name, S.Frames, AvgFrame, AvgFrame > 0 ? 1000.0 / AvgFrame : 0.0, S.FrameMsMax,
			S.GameMsSum / N, S.RenderMsSum / N, S.GpuMsSum / N,
			S.PeakSimulating, S.PeakAwake, S.PeakRagdolls, S.PeakDebris);
		Csv += Line + TEXT("\n");
		UE_LOG(LogNagaraBenchmark, Display, TEXT("NAGARA_BENCH %s"), *Line);
	}

	CheckWind();
	Csv += TEXT("\nCheck,Result,Detail\n");
	for (const FCheck& C : Checks)
	{
		Csv += FString::Printf(TEXT("%s,%s,%s\n"), *C.Name, C.bPass ? TEXT("PASS") : TEXT("FAIL"), *C.Detail);
	}

	const FString Path = FPaths::ProjectSavedDir() / TEXT("Profiling") /
		FString::Printf(TEXT("NagaraPhysicsBenchmark_%s.csv"), *FDateTime::Now().ToString(TEXT("%Y%m%d_%H%M%S")));
	FFileHelper::SaveStringToFile(Csv, *Path);
	UE_LOG(LogNagaraBenchmark, Display, TEXT("NAGARA_BENCH summary written to %s"), *Path);

#if CSV_PROFILER
	if (FCsvProfiler::IsCapturing())
	{
		// Finishes at the end of the frame, then writes Saved/Profiling/CSV (includes Chaos timings).
		// Don't Wait() here: this is the thread that has to finish the frame.
		FCsvProfiler::Get()->EndCapture();
	}
#endif

	UE_LOG(LogNagaraBenchmark, Display, TEXT("NAGARA_BENCH done"));
	if (bLaunchedFromCommandLine && bQuitWhenDone)
	{
		// give the CSV writer a few frames to flush before quitting
		FTimerHandle QuitTimer;
		GetWorldTimerManager().SetTimer(QuitTimer, FTimerDelegate::CreateLambda([]()
		{
			FPlatformMisc::RequestExit(false, TEXT("NagaraPhysicsBenchmark"));
		}), 3.f, false);
	}
}

// ---------------------------------------------------------------- station checks

void ANagaraPhysicsBenchmark::AddCheck(const FString& Name, bool bPass, const FString& Detail)
{
	Checks.Add({ Name, bPass, Detail });
	UE_LOG(LogNagaraBenchmark, Display, TEXT("NAGARA_CHECK %s %s (%s)"), bPass ? TEXT("PASS") : TEXT("FAIL"), *Name, *Detail);
}

void ANagaraPhysicsBenchmark::StartStationChecks()
{
	UWorld* World = GetWorld();

	// Puzzle: place the block on the plate (player pushing it is a manual play-test item)
	TActorIterator<ANagaraPushableBlock> Block(World);
	TActorIterator<ANagaraPressurePlate> Plate(World);
	if (Block && Plate)
	{
		Block->SetActorLocation(Plate->GetActorLocation() + FVector(0.f, 0.f, 80.f), false, nullptr, ETeleportType::ResetPhysics);
	}

	// Door: spin the leaf about the vertical axis (velocity change, mass independent).
	// Note: a straight linear shove through the leaf centre was cancelled by the hinge solver in testing.
	TActorIterator<ANagaraPhysicsDoor> Door(World);
	if (Door && Door->GetLeaf())
	{
		UStaticMeshComponent* Leaf = Door->GetLeaf();
		DoorStartYaw = Leaf->GetComponentRotation().Yaw;
		DoorStartLocation = Leaf->GetComponentLocation();
		Leaf->AddAngularImpulseInDegrees(FVector(0.f, 0.f, 180.f), NAME_None, true);
	}
}

void ANagaraPhysicsBenchmark::CheckPuzzleAndDoor()
{
	UWorld* World = GetWorld();

	TActorIterator<ANagaraPressurePlate> Plate(World);
	TActorIterator<ANagaraGate> Gate(World);
	if (Plate && Gate)
	{
		AddCheck(TEXT("Plate pressed by block"), Plate->IsActive(), FString::Printf(TEXT("mass on plate %.0f kg"), Plate->GetMassOnPlate()));
		AddCheck(TEXT("Gate opened by plate"), Gate->IsOpen(), Gate->IsOpen() ? TEXT("open") : TEXT("closed"));
	}
	else
	{
		AddCheck(TEXT("Plate/gate present"), false, TEXT("missing actor"));
	}

	TActorIterator<ANagaraPhysicsDoor> Door(World);
	if (Door && Door->GetLeaf())
	{
		const UStaticMeshComponent* Leaf = Door->GetLeaf();
		const float Swing = FMath::Abs(FRotator::NormalizeAxis(Leaf->GetComponentRotation().Yaw - DoorStartYaw));
		const float Drift = FVector::Dist(Leaf->GetComponentLocation(), DoorStartLocation);
		const bool bLevel = FMath::Abs(Leaf->GetComponentRotation().Pitch) < 5.f && FMath::Abs(Leaf->GetComponentRotation().Roll) < 5.f;
		AddCheck(TEXT("Door swings on hinge"), Swing > 15.f && Drift < 120.f && bLevel,
			FString::Printf(TEXT("swing %.0f deg, centre moved %.0f cm, upright %s"), Swing, Drift, bLevel ? TEXT("yes") : TEXT("no")));
	}
	else
	{
		AddCheck(TEXT("Door present"), false, TEXT("missing actor"));
	}
}

void ANagaraPhysicsBenchmark::CheckImpactsBeforeScripted()
{
	TActorIterator<ANagaraBreakableActor> Wall(GetWorld());
	AddCheck(TEXT("Boulder breaks wall on its own"), Wall && Wall->IsBroken(), Wall && Wall->IsBroken() ? TEXT("broken by impact") : TEXT("still intact before BreakAll"));
	AddCheck(TEXT("Boulder knocks dummy down on its own"), bDummyHitByBoulder, bDummyHitByBoulder ? TEXT("ragdolled by impact") : TEXT("no dummy hit before RagdollAll"));
}

void ANagaraPhysicsBenchmark::CheckWind()
{
	float MaxMove = 0.f;
	for (const TPair<TWeakObjectPtr<AActor>, FVector>& Crate : WindCrates)
	{
		if (const AActor* A = Crate.Key.Get())
		{
			MaxMove = FMath::Max(MaxMove, static_cast<float>(FVector::Dist2D(A->GetActorLocation(), Crate.Value)));
		}
	}
	AddCheck(TEXT("Wind moves crates"), WindCrates.Num() > 0 && MaxMove > 100.f,
		FString::Printf(TEXT("%d crates, max moved %.0f cm"), WindCrates.Num(), MaxMove));
}
