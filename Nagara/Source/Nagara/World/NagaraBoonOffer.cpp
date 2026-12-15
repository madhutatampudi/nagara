// NAGARA - the open-world boon offers (see header).

#include "NagaraBoonOffer.h"
#include "NagaraBoonDraft.h"
#include "NagaraBoonScreen.h"
#include "NagaraCLI.h"
#include "NagaraCharacter.h"
#include "NagaraCombatComponent.h"
#include "NagaraInteractable.h"
#include "NagaraRunSubsystem.h"
#include "NagaraStorySubsystem.h"
#include "NagaraUIManager.h"
#include "EngineUtils.h"
#include "Engine/GameInstance.h"
#include "Engine/World.h"
#include "GameFramework/PlayerController.h"

const FName NagaraBoonOffer::ShrineId(TEXT("RunBoonShrine"));

namespace
{
	UNagaraRunSubsystem* RunOf(const UObject* Ctx)
	{
		const UWorld* W = Ctx ? Ctx->GetWorld() : nullptr;
		UGameInstance* GI = W ? W->GetGameInstance() : nullptr;
		return GI ? GI->GetSubsystem<UNagaraRunSubsystem>() : nullptr;
	}

	bool StoryActive(const UObject* Ctx)
	{
		const UWorld* W = Ctx ? Ctx->GetWorld() : nullptr;
		UGameInstance* GI = W ? W->GetGameInstance() : nullptr;
		const UNagaraStorySubsystem* Story = GI ? GI->GetSubsystem<UNagaraStorySubsystem>() : nullptr;
		return Story && Story->IsStoryActive();
	}

	int32 TotalRanks(const UNagaraCombatComponent* Combat)
	{
		int32 N = 0;
		if (Combat) { for (const TPair<FName, int32>& KV : Combat->GetActiveBoons()) { N += KV.Value; } }
		return N;
	}

	ANagaraInteractable* FindShrine(UWorld* World)
	{
		for (TActorIterator<ANagaraInteractable> It(World); It; ++It)
		{
			if (It->InteractId == NagaraBoonOffer::ShrineId) { return *It; }
		}
		return nullptr;
	}
}

ANagaraInteractable* NagaraBoonOffer::SpawnShrine(UWorld* World, const FVector& At)
{
	const UNagaraRunSubsystem* Run = RunOf(World);
	if (!World || !Run || StoryActive(World) || !NagaraBoonRules::OpeningOfferDue(Run->IsOpeningBoonOffered()))
	{
		return nullptr;
	}
	const FTransform Xf(FRotator::ZeroRotator, At);
	ANagaraInteractable* Shrine = World->SpawnActorDeferred<ANagaraInteractable>(ANagaraInteractable::StaticClass(), Xf, nullptr, nullptr,
		ESpawnActorCollisionHandlingMethod::AlwaysSpawn);
	if (!Shrine)
	{
		return nullptr;
	}
	Shrine->InteractId = ShrineId;
	Shrine->Kind = ENagaraInteractKind::OfferBoon;
	Shrine->PromptLabel = NSLOCTEXT("NagaraBoon", "ShrinePrompt", "Take an opening boon"); // PLACEHOLDER
	Shrine->bRunShrine = true;
	Shrine->bReusable = false;
	Shrine->FinishSpawning(Xf);
	return Shrine;
}

bool NagaraBoonOffer::OfferOpening(ANagaraCharacter* Hero)
{
	UNagaraRunSubsystem* Run = RunOf(Hero);
	UNagaraCombatComponent* Combat = Hero ? Hero->GetCombat() : nullptr;
	if (!Run || !Combat || StoryActive(Hero) || !NagaraBoonRules::OpeningOfferDue(Run->IsOpeningBoonOffered()))
	{
		return false;
	}
	const TArray<FName> Draft = NagaraBoonRules::RollOpening(Run->GetSeed(), Run->GetLevel(), Combat->GetActiveBoons());
	if (Draft.Num() == 0)
	{
		return false;
	}
	APlayerController* PC = Cast<APlayerController>(Hero->GetController());
	if (NagaraCLI::IsAutomatedCheck() || !PC)
	{
		Combat->ApplyBoon(Draft[0]);
		Run->CheckBoonId = Draft[0];
		Run->MarkOpeningBoonOffered();
		return true;
	}
	const UNagaraUIManager* UI = UNagaraUIManager::Get(PC);
	if (!UI || UI->HasActiveUI())
	{
		return false; // another screen is open: spend nothing, the shrine stays
	}
	Run->MarkOpeningBoonOffered();
	UNagaraBoonScreen::OpenDraft(PC, Draft, NSLOCTEXT("NagaraBoon", "OpeningTitle", "OPENING BOON"), false); // PLACEHOLDER
	return true;
}

void NagaraBoonOffer::OfferElite(ANagaraCharacter* Hero)
{
	UNagaraRunSubsystem* Run = RunOf(Hero);
	UNagaraCombatComponent* Combat = Hero ? Hero->GetCombat() : nullptr;
	APlayerController* PC = Hero ? Cast<APlayerController>(Hero->GetController()) : nullptr;
	if (!Run || !Combat || !PC || NagaraCLI::IsAutomatedCheck() || StoryActive(Hero)
		|| !NagaraBoonRules::EliteOfferDue(Run->GetEliteBoonLevel(), Run->GetLevel()))
	{
		return;
	}
	const TArray<FName> Draft = NagaraBoonRules::RollEliteDraft(Run->GetSeed(), Run->GetLevel(), Combat->GetActiveBoons());
	const UNagaraUIManager* UI = UNagaraUIManager::Get(PC);
	if (Draft.Num() == 0 || !UI || UI->HasActiveUI())
	{
		return;
	}
	Run->MarkEliteBoonOffered();
	UNagaraBoonScreen::OpenDraft(PC, Draft, NSLOCTEXT("NagaraBoon", "EliteTitle", "WARDEN'S BOON"), false); // PLACEHOLDER
}

bool NagaraBoonOffer::CheckOffered(UWorld* World, ANagaraCharacter* Hero, FString& Detail)
{
	UNagaraRunSubsystem* Run = RunOf(Hero);
	UNagaraCombatComponent* Combat = Hero ? Hero->GetCombat() : nullptr;
	ANagaraInteractable* Shrine = FindShrine(World);
	if (!Run || !Combat || !Shrine)
	{
		Detail = FString::Printf(TEXT("no shrine beside the stash (shrine %d)"), Shrine != nullptr);
		return false;
	}
	const int32 Before = TotalRanks(Combat);
	Shrine->Interact(Hero);
	const FName Picked = Run->CheckBoonId;
	const int32 After = TotalRanks(Combat);
	const bool bAgain = OfferOpening(Hero); // a second try must offer nothing
	Shrine->Interact(Hero);
	const int32 Final = TotalRanks(Combat);
	const bool bOpening = NagaraBoonRules::OpeningIds().Contains(Picked);
	const bool bPass = Before == 0 && After == 1 && Final == 1 && !bAgain && bOpening && Run->IsOpeningBoonOffered()
		&& Combat->GetBoonRank(Picked) == 1;
	Detail = FString::Printf(TEXT("picked %s (ranks %d -> %d, after a second try %d, second offer %d), in the opening four %d"),
		*Picked.ToString(), Before, After, Final, bAgain ? 1 : 0, bOpening ? 1 : 0);
	return bPass;
}

bool NagaraBoonOffer::CheckCarried(UWorld* World, ANagaraCharacter* Hero, FString& Detail)
{
	const UNagaraRunSubsystem* Run = RunOf(Hero);
	const UNagaraCombatComponent* Combat = Hero ? Hero->GetCombat() : nullptr;
	if (!Run || !Combat || Run->CheckBoonId.IsNone())
	{
		Detail = TEXT("no boon was picked on the first level");
		return false;
	}
	const bool bShrine = FindShrine(World) != nullptr;
	const int32 Rank = Combat->GetBoonRank(Run->CheckBoonId);
	Detail = FString::Printf(TEXT("%s rank %d on level %d (expected 1, total ranks %d), shrine offered again %d (expected 0)"),
		*Run->CheckBoonId.ToString(), Rank, Run->GetLevel(), TotalRanks(Combat), bShrine ? 1 : 0);
	return Rank == 1 && TotalRanks(Combat) == 1 && !bShrine && Run->IsOpeningBoonOffered();
}

bool NagaraBoonOffer::CheckReset(UWorld* World, ANagaraCharacter* Hero, FString& Detail)
{
	const UNagaraRunSubsystem* Run = RunOf(Hero);
	const UNagaraCombatComponent* Combat = Hero ? Hero->GetCombat() : nullptr;
	if (!Run || !Combat)
	{
		Detail = TEXT("no run or hero");
		return false;
	}
	const bool bShrine = FindShrine(World) != nullptr;
	Detail = FString::Printf(TEXT("after death: boon ranks %d (expected 0), opening pick used %d (expected 0), shrine back %d (expected 1)"),
		TotalRanks(Combat), Run->IsOpeningBoonOffered() ? 1 : 0, bShrine ? 1 : 0);
	return TotalRanks(Combat) == 0 && !Run->IsOpeningBoonOffered() && bShrine;
}
