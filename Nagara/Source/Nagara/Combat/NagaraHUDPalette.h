// NAGARA - the HUD palette (obsidian, royal gold, emerald, parchment; see .claude/rules/nagara-ui-code.md), shared by
// NagaraHUD.cpp and NagaraHUDArt.cpp. One definition here: the two files are compiled together in unity builds, where
// each keeping its own copy in an anonymous namespace is a redefinition error.

#pragma once

#include "CoreMinimal.h"

namespace NagaraHUDPalette
{
	inline const FLinearColor Gold(0.86f, 0.66f, 0.22f);
	inline const FLinearColor GoldDim(0.55f, 0.42f, 0.16f);
	inline const FLinearColor Emerald(0.10f, 0.85f, 0.45f);
	inline const FLinearColor Parchment(0.93f, 0.90f, 0.82f);
	inline const FLinearColor Obsidian(0.02f, 0.02f, 0.025f);
	inline const FLinearColor Blood(0.85f, 0.10f, 0.07f);

	/** C with its alpha scaled by Alpha */
	inline FLinearColor A(const FLinearColor& C, float Alpha) { return FLinearColor(C.R, C.G, C.B, C.A * Alpha); }
}
