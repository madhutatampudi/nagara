// NAGARA - the open-world boon offers: a shrine beside the stash (opening pick, once per run) and a second pick
// when the first elite ground of a level is cleared. Draft rules live in NagaraBoonDraft.h (pure, unit tested).
// All player text is PLACEHOLDER.
#pragma once

#include "CoreMinimal.h"

class ANagaraCharacter;
class ANagaraInteractable;
class UWorld;

namespace NagaraBoonOffer
{
	extern const FName ShrineId;

	/** Open world only, when this run's opening pick is still unused: puts the shrine at At (world position, ground level) */
	ANagaraInteractable* SpawnShrine(UWorld* World, const FVector& At);

	/** Opens the opening draft (or auto-picks the first card in a scripted check). False if nothing was offered:
	 *  already used this run, Story Mode, or another screen is open (then nothing is spent). */
	bool OfferOpening(ANagaraCharacter* Hero);

	/** The elite pick: once per level, leaning towards the owned branch. Skipped in scripted checks and Story Mode. */
	void OfferElite(ANagaraCharacter* Hero);

	/** Scripted-check rows (-NagaraMapCheck): offered once and applied, carried to the next level, reset on death.
	 *  Each returns pass/fail and fills Detail. */
	bool CheckOffered(UWorld* World, ANagaraCharacter* Hero, FString& Detail);
	bool CheckCarried(UWorld* World, ANagaraCharacter* Hero, FString& Detail);
	bool CheckReset(UWorld* World, ANagaraCharacter* Hero, FString& Detail);
}
