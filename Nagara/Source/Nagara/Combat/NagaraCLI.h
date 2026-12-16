// NAGARA - strict separation between interactive play (including -NagaraSeed=N) and automated CLI checks.
#pragma once

#include "CoreMinimal.h"
#include "Misc/CommandLine.h"
#include "Misc/Parse.h"

namespace NagaraCLI
{
	/** True only when the process was launched for an unattended check, benchmark, or screenshot tour. */
	inline bool IsAutomatedCheck(const TCHAR* CmdLine = nullptr)
	{
		const TCHAR* Cmd = CmdLine ? CmdLine : FCommandLine::Get();
		if (!Cmd || !*Cmd)
		{
			return false;
		}
		static const TCHAR* CheckSwitches[] = {
			TEXT("NagaraUITour"),
			TEXT("NagaraCombatCheck"),
			TEXT("NagaraAstraCheck"),
			TEXT("NagaraRouteCheck"),
			TEXT("NagaraRunCheck"),
			TEXT("NagaraTutorialCheck"),
			TEXT("NagaraStoryCheck"),
			TEXT("NagaraMapCheck"),
			TEXT("NagaraMissionCheck"),
			TEXT("NagaraBenchmark"),
			TEXT("NagaraTerrainCheck"),
			TEXT("NagaraShot"),
			TEXT("NagaraClosedShot"),   // 2026-11-28: was missing, so focus loss paused the tour and the Dev Pin showed
			TEXT("NagaraUIShot"),
			TEXT("NagaraIdleShot"),
			TEXT("NagaraHeroQA"),
			TEXT("NagaraHeroQAShots"),
			TEXT("NagaraSwordClip"),
			TEXT("NagaraGaitClip"),
			TEXT("NagaraIdleClip"),
			TEXT("NagaraTreeShot"),
		};
		for (const TCHAR* Sw : CheckSwitches)
		{
			if (FParse::Param(Cmd, Sw))
			{
				return true;
			}
			const FString EqPrefix = FString::Printf(TEXT("-%s="), Sw);
			if (FCString::Strifind(Cmd, *EqPrefix) != nullptr)
			{
				return true;
			}
		}
		return false;
	}
}
