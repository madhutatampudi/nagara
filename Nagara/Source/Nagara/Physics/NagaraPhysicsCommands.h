// NAGARA - physics arena actions shared by console commands and the benchmark.

#pragma once

#include "CoreMinimal.h"

class UWorld;

namespace NagaraPhysicsCommands
{
	void Stress(UWorld* World, int32 Count);
	void BreakAll(UWorld* World);
	void RagdollAll(UWorld* World);
	void ResetArena(UWorld* World);
}
