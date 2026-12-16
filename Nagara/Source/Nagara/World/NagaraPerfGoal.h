#pragma once

#include "CoreMinimal.h"
#include "HAL/IConsoleManager.h"

namespace NagaraWorld
{
	// Loading time only. Always report actual generation time separately from gameplay performance.
	constexpr double LayoutWatchdogMs = 10000.0;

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
