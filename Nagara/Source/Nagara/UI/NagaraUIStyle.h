// NAGARA - shared look for the menus (start menu, settings, dialogs, credits).
//
// Palette (Story Bible sec. 2A.1 "black obsidian, royal gold and emerald"; Docs/ArtDirection.md):
//   obsidian / charcoal backgrounds, royal gold for lines, titles and resting text, parchment for body text.
// FOCUS IS EMERALD. Owner decision 2026-11-17: the focused / hovered / pressed element glows emerald. This
// deliberately overrides the earlier rule "emerald is reserved for Astra, never on menu chrome"
// (.claude/rules/nagara-ui-code.md, game-shell design sec. 4.9) for UI focus only. Resting chrome stays gold.
//
// Optional art in DefaultGame.ini [NagaraMenuStyle] (all may be missing; the menus then use plain brushes):
//   HazeTexture = soft round glow sprite for haze and seed-lights;  MenuFont = title / menu font asset.

#pragma once

#include "CoreMinimal.h"
#include "Fonts/SlateFontInfo.h"
#include "Styling/SlateBrush.h"

namespace NagaraUI
{
	inline FLinearColor Gold()        { return FLinearColor(0.58f, 0.46f, 0.26f); }
	inline FLinearColor GoldBright()  { return FLinearColor(0.80f, 0.70f, 0.49f); }
	inline FLinearColor GoldDim()     { return FLinearColor(0.21f, 0.155f, 0.08f); }
	inline FLinearColor Parchment()   { return FLinearColor(0.60f, 0.57f, 0.50f); }
	inline FLinearColor Muted()       { return FLinearColor(0.27f, 0.26f, 0.235f); }
	inline FLinearColor Emerald()     { return FLinearColor(0.10f, 0.52f, 0.31f); }
	inline FLinearColor EmeraldBright() { return FLinearColor(0.62f, 1.00f, 0.78f); }
	inline FLinearColor Obsidian(float Alpha = 1.f) { return FLinearColor(0.0025f, 0.004f, 0.0038f, Alpha); }
	inline FLinearColor Charcoal(float Alpha = 0.96f) { return FLinearColor(0.005f, 0.0075f, 0.007f, Alpha); }
	/** Night under the canopy: near-black with a trace of green */
	inline FLinearColor Backdrop()    { return FLinearColor(0.012f, 0.018f, 0.016f, 1.f); }
	/** Canopy / ground mist */
	inline FLinearColor Haze(float Alpha) { return FLinearColor(0.08f, 0.32f, 0.24f, Alpha); }
	/** Seed-light motes */
	inline FLinearColor Mote(float Alpha) { return FLinearColor(1.00f, 0.74f, 0.32f, Alpha); }
	/** The Great Tree's trunk silhouette */
	inline FLinearColor Bark()        { return FLinearColor(0.028f, 0.026f, 0.024f, 1.f); }
	inline FLinearColor Clear()       { return FLinearColor(0.f, 0.f, 0.f, 0.f); }
	/** Alternating ledger rows (settings) */
	inline FLinearColor RowStripe(bool bOdd) { return bOdd ? FLinearColor(0.006f, 0.0065f, 0.008f, 1.f) : FLinearColor(0.009f, 0.0095f, 0.011f, 1.f); }

	/** Focus (owner decision: emerald) */
	inline FLinearColor FocusGlow()   { return FLinearColor(0.10f, 0.85f, 0.45f, 0.55f); }
	inline FLinearColor FocusText()   { return EmeraldBright(); }
	inline FLinearColor FocusRowFill(){ return FLinearColor(0.05f, 0.42f, 0.24f, 0.32f); }

	/** Body text is never below 11 units (UI rule); menu items 18-22, headings 28-40 (game-shell design sec. 4.9) */
	constexpr float MinTextSize = 11.f;
	constexpr float ItemTextSize = 22.f;
	constexpr float BodyTextSize = 16.f;
	constexpr float HeadingSize = 36.f;

	/** Ambient mote cap: kept tiny for Android under the 30 FPS lock */
	inline int32 MaxMotes()
	{
#if PLATFORM_DESKTOP
		return 24;
#else
		return 12;
#endif
	}

	/** One focus stop per row: 56 units on PC, 88 on touch screens (design sec. 4.8) */
	inline float RowHeight()
	{
#if PLATFORM_DESKTOP
		return 50.f;
#else
		return 88.f;
#endif
	}

	inline bool IsDesktop()
	{
#if PLATFORM_DESKTOP
		return true;
#else
		return false;
#endif
	}

	/** Engine font, or the [NagaraMenuStyle] MenuFont asset when it loads */
	FSlateFontInfo Font(float Size, bool bBold, float TextScale = 1.f, int32 LetterSpacing = 0);
	/** Soft round brush (haze, motes, glow): the HazeTexture when it loads, else a fully rounded box */
	FSlateBrush SoftBrush(const FLinearColor& Tint);
	/** Art cut from the owner's reference images: /Game/UI/Textures/T_UI_<Name>, or HUD/<Name> for a T_HUD_ name (Tools/UIArt). Empty (draws nothing)
	 *  when the texture is missing, so a missing asset never breaks a menu. */
	FSlateBrush ArtBrush(const TCHAR* Name);
	/** Native pixel size of that art, or zero */
	FVector2D ArtSize(const TCHAR* Name);
	/** The smoke band behind a chosen word, and the worn tapered line that divides a page (Tools/UIArt/src/souls_art.py) */
	FSlateBrush VeilBrush(const FLinearColor& Tint);
	FSlateBrush RuleBrush(float Width);
	/** Plain solid brush (lines, bark, diamonds). Size is what an Image asks for: set it on thin lines, SetDesiredSizeOverride is dropped before the widget is built. */
	FSlateBrush SolidBrush(const FLinearColor& Tint, const FVector2D& Size = FVector2D(32.f, 32.f));

	inline float EaseOutCubic(float T) { T = FMath::Clamp(T, 0.f, 1.f); const float U = 1.f - T; return 1.f - U * U * U; }
	/** Frame-rate independent approach factor for an ease with rate K per second */
	inline float Approach(float UiDt, float K) { return 1.f - FMath::Exp(-FMath::Max(UiDt, 0.f) * K); }
}
