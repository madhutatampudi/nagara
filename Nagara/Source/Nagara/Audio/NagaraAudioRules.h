// NAGARA - audio rules (pure, unit-tested in Tests/NagaraAudioTests.cpp): per-event settings, variation choice
// without immediate repeats, and the music state choice with hold time so it never flickers.

#pragma once

#include "CoreMinimal.h"
#include "NagaraAudioTypes.h"

/** Which sound class (volume slider) an event plays on */
enum class ENagaraSoundGroup : uint8 { Effects, Voice, Interface, Music, Ambience };

enum class ENagaraMusicState : uint8 { None, Menu, Explore, Combat, Boss, Victory, Death };

/** Fixed settings of one event. Distances in cm; the sound is full volume inside InnerCm and fades out linearly over FalloffCm. */
struct FNagaraSoundSpec
{
	ENagaraSound Event;
	const TCHAR* Prefix;       // file name prefix: /Game/Audio/<Folder>/<Prefix>_01 ... _08
	ENagaraSoundGroup Group;
	float InnerCm;             // 0 = not placed in the world (2D)
	float FalloffCm;
	int32 MaxConcurrent;
	float PitchJitter;         // +- fraction
	float VolumeJitter;        // +- fraction
	bool bLoop;                // music and ambience; they stream
};

namespace NagaraAudio
{
	constexpr int32 MaxVariations = 8;

	/** One row per ENagaraSound, in enum order. Tells carry far (a raider swinging from behind must be heard) and are never dropped. */
	inline const FNagaraSoundSpec& Spec(ENagaraSound E)
	{
		using G = ENagaraSoundGroup;
		static const FNagaraSoundSpec Table[] =
		{
			{ ENagaraSound::HeroSwingLight, TEXT("HeroSwingLight"), G::Effects,   0.f,    0.f, 3, 0.08f, 0.10f, false },
			{ ENagaraSound::HeroSwingHeavy, TEXT("HeroSwingHeavy"), G::Effects,   0.f,    0.f, 2, 0.06f, 0.10f, false },
			{ ENagaraSound::HitFlesh,       TEXT("HitFlesh"),       G::Effects, 600.f, 2400.f, 6, 0.08f, 0.10f, false },
			{ ENagaraSound::HitArmour,      TEXT("HitArmour"),      G::Effects, 600.f, 2400.f, 6, 0.08f, 0.10f, false },
			{ ENagaraSound::Block,          TEXT("Block"),          G::Effects, 600.f, 2400.f, 4, 0.06f, 0.08f, false },
			{ ENagaraSound::PerfectBlock,   TEXT("PerfectBlock"),   G::Effects,   0.f,    0.f, 2, 0.03f, 0.05f, false },
			{ ENagaraSound::GuardBreak,     TEXT("GuardBreak"),     G::Effects, 800.f, 2800.f, 3, 0.05f, 0.05f, false },
			{ ENagaraSound::HeroHurt,       TEXT("HeroHurt"),       G::Voice,     0.f,    0.f, 2, 0.06f, 0.08f, false },
			{ ENagaraSound::HeroDeath,      TEXT("HeroDeath"),      G::Voice,     0.f,    0.f, 1, 0.02f, 0.00f, false },
			{ ENagaraSound::Dodge,          TEXT("Dodge"),          G::Effects,   0.f,    0.f, 2, 0.08f, 0.10f, false },
			{ ENagaraSound::OutOfBreath,    TEXT("OutOfBreath"),    G::Voice,     0.f,    0.f, 1, 0.04f, 0.05f, false },
			// tells: loud, wide, 4 at once, never prevented (StopOldest), so every raider winding up is heard from any side
			{ ENagaraSound::EnemyTell,      TEXT("EnemyTell"),      G::Effects, 1500.f, 3200.f, 4, 0.04f, 0.05f, false },
			{ ENagaraSound::EnemyTellHeavy, TEXT("EnemyTellHeavy"), G::Effects, 1800.f, 3600.f, 3, 0.03f, 0.05f, false },
			{ ENagaraSound::EnemySwing,     TEXT("EnemySwing"),     G::Effects, 700.f, 2600.f, 4, 0.08f, 0.10f, false },
			{ ENagaraSound::EnemyDeath,     TEXT("EnemyDeath"),     G::Effects, 700.f, 2800.f, 3, 0.08f, 0.10f, false },
			{ ENagaraSound::Finisher,       TEXT("Finisher"),       G::Effects, 800.f, 2800.f, 2, 0.04f, 0.05f, false },
			{ ENagaraSound::BossCharge,     TEXT("BossCharge"),     G::Effects, 2000.f, 5000.f, 1, 0.03f, 0.05f, false },
			{ ENagaraSound::BossSpore,      TEXT("BossSpore"),      G::Effects, 2000.f, 5000.f, 1, 0.03f, 0.05f, false },
			{ ENagaraSound::BossRopeSnap,   TEXT("BossRopeSnap"),   G::Effects, 2000.f, 5000.f, 1, 0.03f, 0.05f, false },
			{ ENagaraSound::BossStun,       TEXT("BossStun"),       G::Effects, 2000.f, 5000.f, 1, 0.03f, 0.05f, false },
			{ ENagaraSound::UiClick,        TEXT("UiClick"),        G::Interface, 0.f,    0.f, 2, 0.03f, 0.05f, false },
			{ ENagaraSound::UiHover,        TEXT("UiHover"),        G::Interface, 0.f,    0.f, 2, 0.03f, 0.05f, false },
			{ ENagaraSound::Footstep, TEXT("Footstep"), G::Effects, 0.f, 0.f, 3, 0.14f, 0.25f, false },
			{ ENagaraSound::AstraGather, TEXT("AstraGather"), G::Effects, 0.f, 0.f, 1, 0.05f, 0.05f, false },
			{ ENagaraSound::AstraBreaker, TEXT("AstraBreaker"), G::Effects, 0.f, 0.f, 2, 0.05f, 0.05f, false },
			{ ENagaraSound::AstraSerpent, TEXT("AstraSerpent"), G::Effects, 0.f, 0.f, 2, 0.05f, 0.05f, false },
			{ ENagaraSound::AstraBastion, TEXT("AstraBastion"), G::Effects, 0.f, 0.f, 2, 0.03f, 0.05f, false },
			{ ENagaraSound::AstraStorm, TEXT("AstraStorm"), G::Effects, 0.f, 0.f, 1, 0.03f, 0.00f, false },
			{ ENagaraSound::AstraBolt, TEXT("AstraBolt"), G::Effects, 1500.f, 4000.f, 4, 0.12f, 0.15f, false },
			{ ENagaraSound::MusicMenu,      TEXT("MusicMenu"),      G::Music,     0.f,    0.f, 1, 0.f,   0.f,   true  },
			{ ENagaraSound::MusicExplore,   TEXT("MusicExplore"),   G::Music,     0.f,    0.f, 1, 0.f,   0.f,   true  },
			{ ENagaraSound::MusicCombat,    TEXT("MusicCombat"),    G::Music,     0.f,    0.f, 1, 0.f,   0.f,   true  },
			{ ENagaraSound::MusicBoss,      TEXT("MusicBoss"),      G::Music,     0.f,    0.f, 1, 0.f,   0.f,   true  },
			{ ENagaraSound::MusicVictory,   TEXT("MusicVictory"),   G::Music,     0.f,    0.f, 1, 0.f,   0.f,   false },
			{ ENagaraSound::MusicDeath,     TEXT("MusicDeath"),     G::Music,     0.f,    0.f, 1, 0.f,   0.f,   false },
			{ ENagaraSound::AmbForest,      TEXT("AmbForest"),      G::Ambience,  0.f,    0.f, 1, 0.f,   0.f,   true  },
			{ ENagaraSound::FireLoop, TEXT("FireLoop"), G::Ambience, 180.f, 1300.f, 1, 0.f, 0.f, true },
		};
		static_assert(UE_ARRAY_COUNT(Table) == int32(ENagaraSound::Count), "one spec row per ENagaraSound");
		return Table[FMath::Clamp(int32(E), 0, int32(ENagaraSound::Count) - 1)];
	}

	/** Content folder under /Game/Audio for an event (the import script uses the same rule) */
	inline const TCHAR* FolderFor(ENagaraSoundGroup G)
	{
		switch (G)
		{
		case ENagaraSoundGroup::Music: return TEXT("Music");
		case ENagaraSoundGroup::Ambience: return TEXT("Ambience");
		case ENagaraSoundGroup::Interface: return TEXT("UI");
		default: return TEXT("SFX");
		}
	}

	/** Index of a variation, never the one played last when there is a choice. Unit in [0,1). */
	inline int32 PickVariation(int32 Num, int32 LastIndex, float Unit)
	{
		if (Num <= 1) { return 0; }
		const bool bHasLast = LastIndex >= 0 && LastIndex < Num;
		const int32 Choices = bHasLast ? Num - 1 : Num;
		int32 I = FMath::Clamp(int32(Unit * float(Choices)), 0, Choices - 1);
		if (bHasLast && I >= LastIndex) { ++I; }
		return I;
	}

	/** Pitch or volume multiplier: 1 +- Jitter. Signed unit in [-1,1]. */
	inline float Jitter(float Amount, float SignedUnit) { return 1.f + Amount * FMath::Clamp(SignedUnit, -1.f, 1.f); }
}

/** What the world looks like right now, from the audio subsystem's slow poll */
struct FNagaraMusicInput
{
	bool bMenu = false;        // the main menu level
	bool bHeroDead = false;
	bool bVictory = false;     // route complete or boss defeated
	bool bBossFight = false;   // boss awake and alive
	int32 EngagedEnemies = 0;  // awake, alive raiders near the hero
};

struct FNagaraMusicTuning
{
	/** Combat lingers this long after the last enemy falls or loses the hero */
	float CombatHold = 5.f;
	/** A state is not left for a calmer one sooner than this (death and victory stingers finish; no flicker) */
	float MinDwell = 2.f;
};

/** Pure state machine. Priority: Menu > Death > Victory > Boss > Combat > Explore. */
struct FNagaraMusicState
{
	ENagaraMusicState Current = ENagaraMusicState::None;
	float TimeInState = 0.f;
	float TimeSinceThreat = 1000.f;

	void Reset() { *this = FNagaraMusicState(); }

	static int32 Rank(ENagaraMusicState S)
	{
		switch (S)
		{
		case ENagaraMusicState::Menu: return 6;
		case ENagaraMusicState::Death: return 5;
		case ENagaraMusicState::Victory: return 4;
		case ENagaraMusicState::Boss: return 3;
		case ENagaraMusicState::Combat: return 2;
		case ENagaraMusicState::Explore: return 1;
		default: return 0;
		}
	}

	/** Advances by DeltaSeconds and returns the (possibly new) state */
	ENagaraMusicState Update(float DeltaSeconds, const FNagaraMusicInput& In, const FNagaraMusicTuning& T = FNagaraMusicTuning())
	{
		TimeInState += DeltaSeconds;
		const bool bThreat = In.EngagedEnemies > 0;
		TimeSinceThreat = bThreat ? 0.f : TimeSinceThreat + DeltaSeconds;

		ENagaraMusicState Want;
		if (In.bMenu) { Want = ENagaraMusicState::Menu; }
		else if (In.bHeroDead) { Want = ENagaraMusicState::Death; }
		else if (In.bVictory) { Want = ENagaraMusicState::Victory; }
		else if (In.bBossFight) { Want = ENagaraMusicState::Boss; }
		else if (bThreat || (Current == ENagaraMusicState::Combat && TimeSinceThreat < T.CombatHold)) { Want = ENagaraMusicState::Combat; }
		else { Want = ENagaraMusicState::Explore; }

		// a more urgent state starts at once; a calmer one waits out the minimum time, so stingers finish and nothing flickers
		if (Want != Current && (Current == ENagaraMusicState::None || Rank(Want) > Rank(Current) || TimeInState >= T.MinDwell))
		{
			Current = Want;
			TimeInState = 0.f;
		}
		return Current;
	}
};
