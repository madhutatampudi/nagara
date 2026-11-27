// NAGARA - the loop.

#include "NagaraRunSubsystem.h"
#include "NagaraRunLayout.h"
#include "NagaraWorlds.h"
#include "Engine/GameInstance.h"
#include "Engine/World.h"
#include "Kismet/GameplayStatics.h"
#include "Misc/CommandLine.h"
#include "Misc/DateTime.h"
#include "TimerManager.h"

DEFINE_LOG_CATEGORY_STATIC(LogNagaraRun, Log, All);

int32 UNagaraRunSubsystem::BeginRun(int32 FixedSeed)
{
	if (Seed == 0)
	{
		// first run of the session: -NagaraSeed=1234 reproduces a reported run, otherwise start somewhere new
		int32 FromCommandLine = 0;
		if (FixedSeed != 0)
		{
			Seed = FixedSeed;
		}
		else if (FParse::Value(FCommandLine::Get(), TEXT("NagaraSeed="), FromCommandLine) && FromCommandLine != 0)
		{
			Seed = FromCommandLine;
		}
		else
		{
			Seed = NagaraRun::NextSeed(int32(FDateTime::Now().GetTicks() & 0x7FFFFFFF));
		}
		// -NagaraLevel=N starts the first run at level N, so any biome of the journey can be checked directly
		int32 StartLevel = 0;
		if (FParse::Value(FCommandLine::Get(), TEXT("NagaraLevel="), StartLevel) && StartLevel > 1)
		{
			Level = StartLevel;
		}
	}
	bRunActive = true;
	bEnding = false;
	if (!Carry.bValid)
	{
		// a new loop starts with nothing; a new level within a loop keeps its power-ups
		Buffs.Reset();
		BuffOrder.Reset();
	}
	UE_LOG(LogNagaraRun, Display, TEXT("NAGARA_RUN loop %d level %d begins, seed %d (deaths %d, completions %d)"), Loop, Level, Seed, Deaths, Completions);
	return Seed;
}

void UNagaraRunSubsystem::ChooseWorld(int32 Index)
{
	WorldIndex = Index > 0 ? NagaraWorlds::ClampIndex(Index) : NagaraWorlds::PickFirst(uint32(FPlatformTime::Cycles()));
	UE_LOG(LogNagaraRun, Display, TEXT("NAGARA_RUN menu chose world %d (%s)"), WorldIndex, Index > 0 ? TEXT("picked") : TEXT("random"));
}

int32 UNagaraRunSubsystem::BeginWorld()
{
	if (WorldIndex == 0)
	{
		// first open-world run of the session
		int32 Forced = 0;
		if (FParse::Value(FCommandLine::Get(), TEXT("NagaraWorld="), Forced) && Forced > 0)
		{
			WorldIndex = NagaraWorlds::ClampIndex(Forced);
		}
		else if (FParse::Value(FCommandLine::Get(), TEXT("NagaraSeed="), Forced) && Forced != 0)
		{
			WorldIndex = -1; // a reported seed is being reproduced: keep building from raw seeds this session
		}
		else
		{
			WorldIndex = NagaraWorlds::PickFirst(uint32(Seed));
		}
	}
	if (WorldIndex > 0)
	{
		const FNagaraWorldLayout& W = NagaraWorlds::Get(WorldIndex);
		UE_LOG(LogNagaraRun, Display, TEXT("NAGARA_RUN world %d of %d: %s (PLACEHOLDER name), terrain seed %d, terrain level %d"),
			W.Index, NagaraWorlds::Count, W.Name, W.TerrainSeed, W.TerrainLevel);
	}
	return GetWorldIndex();
}

void UNagaraRunSubsystem::EndRun(UObject* WorldContext, bool bVictory, float Delay)
{
	if (bEnding || !bRunActive)
	{
		return;
	}
	UWorld* World = WorldContext ? WorldContext->GetWorld() : nullptr;
	if (!World)
	{
		return;
	}
	bEnding = true;
	Level = 1;
	Carry = FCarry();
	(bVictory ? Completions : Deaths)++;
	UE_LOG(LogNagaraRun, Display, TEXT("NAGARA_RUN loop %d ended (%s), seed %d"), Loop, bVictory ? TEXT("completed") : TEXT("death"), Seed);
	++Loop;
	Seed = NagaraRun::NextSeed(Seed);
	if (WorldIndex > 0)
	{
		WorldIndex = NagaraWorlds::PickOther(WorldIndex, uint32(Seed)); // a new loop starts in a different world
	}
	ReloadLevel = FName(*UGameplayStatics::GetCurrentLevelName(World, true));
	World->GetTimerManager().SetTimer(ReloadTimer, this, &UNagaraRunSubsystem::Reload, FMath::Max(Delay, 0.1f), false);
}

void UNagaraRunSubsystem::AdvanceLevel(UObject* WorldContext, const FCarry& InCarry, float Delay)
{
	if (bEnding || !bRunActive)
	{
		return;
	}
	UWorld* World = WorldContext ? WorldContext->GetWorld() : nullptr;
	if (!World)
	{
		return;
	}
	bEnding = true;
	++Completions;
	Carry = InCarry;
	Carry.bValid = true;
	UE_LOG(LogNagaraRun, Display, TEXT("NAGARA_RUN level %d of loop %d completed, seed %d"), Level, Loop, Seed);
	++Level;
	Seed = NagaraRun::NextSeed(Seed);
	if (WorldIndex > 0)
	{
		WorldIndex = NagaraWorlds::Next(WorldIndex); // the journey goes on to the next world
	}
	ReloadLevel = FName(*UGameplayStatics::GetCurrentLevelName(World, true));
	World->GetTimerManager().SetTimer(ReloadTimer, this, &UNagaraRunSubsystem::Reload, FMath::Max(Delay, 0.1f), false);
}

void UNagaraRunSubsystem::Reload()
{
	bRunActive = false;
	if (UWorld* World = GetGameInstance() ? GetGameInstance()->GetWorld() : nullptr)
	{
		UGameplayStatics::OpenLevel(World, ReloadLevel);
	}
}

void UNagaraRunSubsystem::AddBuff(const FString& Name)
{
	int32& Count = Buffs.FindOrAdd(Name);
	if (Count == 0)
	{
		BuffOrder.Add(Name);
	}
	++Count;
}

FString UNagaraRunSubsystem::GetBuffSummary() const
{
	FString Out;
	for (const FString& Name : BuffOrder)
	{
		const int32 Count = Buffs.FindRef(Name);
		Out += Count > 1 ? FString::Printf(TEXT("%s x%d   "), *Name, Count) : Name + TEXT("   ");
	}
	return Out.TrimEnd();
}

void UNagaraRunSubsystem::GetBuffs(TArray<TPair<FString, int32>>& Out) const
{
	Out.Reset();
	for (const FString& Name : BuffOrder)
	{
		Out.Emplace(Name, Buffs.FindRef(Name));
	}
}
