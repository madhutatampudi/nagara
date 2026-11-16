#pragma once

#include "CoreMinimal.h"
#include "HAL/IConsoleManager.h"

namespace NagaraWorld
{
	/** Frames per second a check needs: its own goal, lowered to the game's cap (t.MaxFPS, 30 since 2026-11-16) when one is
	 *  set, less Slack because a capped game reads a little under the cap. */
	inline float PerfGoalFps(float WantedFps, float Slack = 2.f)
	{
		float Cap = 0.f;
		if (const IConsoleVariable* Var = IConsoleManager::Get().FindConsoleVariable(TEXT("t.MaxFPS")))
		{
			Cap = Var->GetFloat();
		}
		return Cap > 0.f && Cap < WantedFps ? Cap - Slack : WantedFps;
	}
}
