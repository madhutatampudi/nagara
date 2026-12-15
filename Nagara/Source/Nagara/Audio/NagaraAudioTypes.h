// NAGARA - sound events and the table that maps each event to sound files.
// Files are dropped in later: nothing here needs a recompile (see NagaraAudioSettings and Docs/AudioEvents.md).

#pragma once

#include "CoreMinimal.h"
#include "NagaraAudioTypes.generated.h"

/** Every sound the game can ask for. Order is free to grow at the end; the config names events by name. */
UENUM(BlueprintType)
enum class ENagaraSound : uint8
{
	HeroSwingLight,
	HeroSwingHeavy,
	HitFlesh,
	HitArmour,
	Block,
	PerfectBlock,
	GuardBreak,
	HeroHurt,
	HeroDeath,
	Dodge,
	OutOfBreath,
	EnemyTell,
	EnemyTellHeavy,
	EnemySwing,
	EnemyDeath,
	Finisher,
	BossCharge,
	BossSpore,
	BossRopeSnap,
	BossStun,
	UiClick,
	UiHover,
	MusicMenu,
	MusicExplore,
	MusicCombat,
	MusicBoss,
	MusicVictory,
	MusicDeath,
	AmbForest,
	Count UMETA(Hidden)
};

/** One row of the config table: the files for one event. An empty row is the same as no row. */
USTRUCT()
struct FNagaraSoundEntry
{
	GENERATED_BODY()

	UPROPERTY(config) ENagaraSound Event = ENagaraSound::Count;
	/** Variations; one is picked at random, never the same twice in a row */
	UPROPERTY(config) TArray<TSoftObjectPtr<USoundBase>> Sounds;
};
