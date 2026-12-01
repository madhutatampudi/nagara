// NAGARA - camp character traits (PROPOSED, 2026-12-01). Names are PLACEHOLDER.
// A trait is one habit the player can hear, and one small bonus once that person stays reunited.
// It does not answer who the hero is, why time loops, or what caused the fall.

#pragma once

#include "CoreMinimal.h"

namespace NagaraTraits
{
	struct FMods
	{
		/** Maren, once reunited: health potions heal this much extra (1.15 = +15%) */
		float PotionHeal = 1.f;
		/** Torvan: heavy posture damage */
		float HeavyPoise = 1.f;
		/** Ysa: move speed */
		float Move = 1.f;
		/** Haddu: Astra energy gained from blows, blocks and the oath */
		float AstraGain = 1.f;
	};

	/** The line they say. Empty when this id has no trait yet. */
	inline FString Line(FName SurvivorId)
	{
		if (SurvivorId == TEXT("Torvan"))
		{
			return TEXT("The levy never called me. I still know the timing. Hold the guard until you feel the blow, then answer. The bridge east is watched.");
		}
		if (SurvivorId == TEXT("Maren"))
		{
			return TEXT("I can close a cut. I cannot put a courtyard back together. The woods east still have the old traps. Take the arch when the camp can spare you.");
		}
		if (SurvivorId == TEXT("Ysa"))
		{
			return TEXT("I read the ground, not the people on it. The wet stone lies. Step where the moss is thin.");
		}
		if (SurvivorId == TEXT("Haddu"))
		{
			return TEXT("I keep the count. I will not tell you who was left off it. Bring me a tool with a maker's line and I will read that.");
		}
		return FString();
	}

	inline FMods ModsFor(const TSet<FName>& Reunited)
	{
		FMods M;
		if (Reunited.Contains(TEXT("Maren"))) { M.PotionHeal = 1.15f; }
		if (Reunited.Contains(TEXT("Torvan"))) { M.HeavyPoise = 1.10f; }
		if (Reunited.Contains(TEXT("Ysa"))) { M.Move = 1.08f; }
		if (Reunited.Contains(TEXT("Haddu"))) { M.AstraGain = 1.10f; }
		return M;
	}
}
