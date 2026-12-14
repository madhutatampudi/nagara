// NAGARA - local playtest log (see the header).

#include "NagaraPlaytestLog.h"
#include "Combat/NagaraCLI.h"
#include "World/NagaraRunSubsystem.h"
#include "Engine/GameInstance.h"
#include "Engine/World.h"
#include "HAL/PlatformTime.h"
#include "Kismet/GameplayStatics.h"
#include "Misc/FileHelper.h"
#include "Misc/Guid.h"
#include "Misc/Paths.h"

bool FNagaraStuckRule::Update(float DeltaSeconds, const FVector& Pos, bool bInputHeld)
{
	if (!bHasAnchor || FVector::Dist(Pos, Anchor) > MinMoveCm)
	{
		// moved away: a new spot to measure from, and the rule re-arms
		Anchor = Pos;
		bHasAnchor = true;
		HeldSeconds = 0.f;
		bFired = false;
		return false;
	}
	if (!bInputHeld || bFired)
	{
		return false;
	}
	HeldSeconds += FMath::Max(DeltaSeconds, 0.f);
	if (HeldSeconds >= WindowSeconds)
	{
		bFired = true;
		return true;
	}
	return false;
}

void UNagaraPlaytestLog::Initialize(FSubsystemCollectionBase& Collection)
{
	Super::Initialize(Collection);
	bEnabled = !FParse::Param(FCommandLine::Get(), TEXT("NagaraNoPlaytestLog"));
	bAutomated = NagaraCLI::IsAutomatedCheck();
	SessionId = FGuid::NewGuid().ToString(EGuidFormats::Short);
	SessionStartSeconds = FPlatformTime::Seconds();
	FilePath = FPaths::Combine(FPaths::ProjectSavedDir(), TEXT("Playtest"),
		FString::Printf(TEXT("playtest_%s.jsonl"), *FDateTime::UtcNow().ToString(TEXT("%Y%m%d"))));
	Log(nullptr, TEXT("session_start"));
}

void UNagaraPlaytestLog::Deinitialize()
{
	Log(nullptr, TEXT("session_end"));
	Super::Deinitialize();
}

UNagaraPlaytestLog* UNagaraPlaytestLog::Get(const UObject* WorldContext)
{
	const UWorld* World = WorldContext ? WorldContext->GetWorld() : nullptr;
	const UGameInstance* GI = World ? World->GetGameInstance() : nullptr;
	return GI ? GI->GetSubsystem<UNagaraPlaytestLog>() : nullptr;
}

void UNagaraPlaytestLog::Log(const UObject* WorldContext, const TCHAR* Event, TOptional<FVector> Pos, const FString& Detail)
{
	if (!bEnabled)
	{
		return;
	}
	FString Map;
	if (const UWorld* World = WorldContext ? WorldContext->GetWorld() : nullptr)
	{
		Map = UGameplayStatics::GetCurrentLevelName(World, true);
	}
	const bool bStart = FCString::Strcmp(Event, TEXT("level_start")) == 0 || FCString::Strcmp(Event, TEXT("session_start")) == 0;
	if (const UNagaraRunSubsystem* Run = GetGameInstance() ? GetGameInstance()->GetSubsystem<UNagaraRunSubsystem>() : nullptr; Run && bStart)
	{
		CtxWorld = Run->GetWorldIndex();
		CtxLevel = Run->GetLevel();
		CtxLoop = Run->GetLoop();
	}
	const int32 WorldIdx = CtxWorld, Level = CtxLevel, Loop = CtxLoop;
	FString Line = FString::Printf(
		TEXT("{\"t\":\"%s\",\"session\":\"%s\",\"src\":\"%s\",\"event\":\"%s\",\"play_s\":%.1f,\"map\":\"%s\",\"world\":%d,\"level\":%d,\"loop\":%d"),
		*FDateTime::UtcNow().ToIso8601(), *SessionId, bAutomated ? TEXT("check") : TEXT("play"), Event,
		FPlatformTime::Seconds() - SessionStartSeconds, *Map.ReplaceCharWithEscapedChar(), WorldIdx, Level, Loop);
	if (Pos.IsSet())
	{
		Line += FString::Printf(TEXT(",\"x\":%.0f,\"y\":%.0f,\"z\":%.0f"), Pos->X, Pos->Y, Pos->Z);
	}
	if (!Detail.IsEmpty())
	{
		Line += FString::Printf(TEXT(",\"detail\":\"%s\""), *Detail.ReplaceCharWithEscapedChar());
	}
	Line += TEXT("}\n");
	WriteLine(Line);
}

void UNagaraPlaytestLog::WriteLine(const FString& Line) const
{
	FFileHelper::SaveStringToFile(Line, *FilePath, FFileHelper::EEncodingOptions::ForceUTF8WithoutBOM,
		&IFileManager::Get(), FILEWRITE_Append);
}
