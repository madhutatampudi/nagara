// NAGARA - the HUD palette (obsidian, royal gold, emerald, parchment; see .claude/rules/nagara-ui-code.md), shared by
// NagaraHUD.cpp and NagaraHUDArt.cpp. One definition here: the two files are compiled together in unity builds, where
// each keeping its own copy in an anonymous namespace is a redefinition error.

#pragma once

#include "CoreMinimal.h"

namespace NagaraHUDPalette
{
	inline const FLinearColor Gold(0.64f, 0.51f, 0.29f);
	inline const FLinearColor GoldDim(0.30f, 0.23f, 0.12f);
	inline const FLinearColor Emerald(0.10f, 0.85f, 0.45f);
	inline const FLinearColor Parchment(0.74f, 0.71f, 0.63f);
	inline const FLinearColor Obsidian(0.0025f, 0.004f, 0.0038f);
	inline const FLinearColor Blood(0.85f, 0.10f, 0.07f);

	/** C with its alpha scaled by Alpha */
	inline FLinearColor A(const FLinearColor& C, float Alpha) { return FLinearColor(C.R, C.G, C.B, C.A * Alpha); }
}
