// NAGARA - scripted physics benchmark (see header).
// Launch: UnrealEditor.exe Nagara.uproject /Game/Maps/Test/Lvl_PhysicsArena -game -NagaraBenchmark

#include "NagaraPhysicsBenchmark.h"
#include "NagaraPhysicsCommands.h"
#include "NagaraPhysicsSubsystem.h"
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

	// Fixed sequence. The first stage absorbs shader compilation and streaming hitches.
	Stages = {
		{ TEXT("Warmup"),        5.f, nullptr },
		{ TEXT("Idle"),          5.f, nullptr },
		{ TEXT("Boulders30"),    8.f, [](UWorld* W) { NagaraPhysicsCommands::Stress(W, 30); } },
		{ TEXT("Break+Ragdoll"), 6.f, [](UWorld* W) { NagaraPhysicsCommands::BreakAll(W); NagaraPhysicsCommands::RagdollAll(W); } },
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
