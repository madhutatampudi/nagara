// NAGARA - the audio table, read from DefaultGame.ini section [/Script/Nagara.NagaraAudioSettings].
//
// Drop-in rule (no recompile): an event with no row, or an empty row, looks for /Game/Audio/<Folder>/<Prefix>_01 ... _08
// (the names Tools/Python/import_audio.py makes). A row with Sounds overrides that. Nothing found = silent, logged once.
//   +Events=(Event=EnemyTell,Sounds=("/Game/Audio/SFX/Tell_A.Tell_A","/Game/Audio/SFX/Tell_B.Tell_B"))

#pragma once

#include "CoreMinimal.h"
#include "UObject/Object.h"
#include "NagaraAudioTypes.h"
#include "NagaraAudioSettings.generated.h"

UCLASS(config=Game, defaultconfig)
class UNagaraAudioSettings : public UObject
{
	GENERATED_BODY()

public:

	/** Master switch for everything in this layer */
	UPROPERTY(config) bool bEnabled = true;
	/** Seconds to cross-fade between music states */
	UPROPERTY(config) float MusicFadeSeconds = 2.f;
	/** Seconds the combat music stays after the last raider falls */
	UPROPERTY(config) float CombatHoldSeconds = 5.f;
	/** Raiders this close (cm) to the hero, awake and alive, count as a fight */
	UPROPERTY(config) float CombatRadiusCm = 2200.f;
	/** Overrides per event; see the file header */
	UPROPERTY(config) TArray<FNagaraSoundEntry> Events;
};
