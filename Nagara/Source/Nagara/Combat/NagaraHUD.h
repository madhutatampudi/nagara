// NAGARA - in-game HUD, drawn on the canvas with crisp Slate fonts.
//
// Design (after reviewing HUD guidance for action games and roguelites): one vitals cluster in the bottom-left
// corner, run information in the top-right, the objective in the top-left, and everything situational
// (move list, controls, banners, warnings) shown only when it is relevant. Palette: obsidian, royal gold, emerald.

#pragma once

#include "CoreMinimal.h"
#include "Fonts/SlateFontInfo.h"
#include "GameFramework/HUD.h"
#include "NagaraHUD.generated.h"

class ANagaraMapGenerator;
class ANagaraRunGenerator;
class UNagaraCombatComponent;
class UNagaraRouteSubsystem;
class UNagaraRunSubsystem;

UCLASS()
class ANagaraHUD : public AHUD
{
	GENERATED_BODY()

public:

	ANagaraHUD();

	virtual void DrawHUD() override;

private:

	enum class EAlign : uint8 { Left, Center, Right };

	// ---- drawing helpers (positions and sizes in 1080p units, scaled by S)
	FSlateFontInfo Font(float Size, bool bBold = false) const;
	FVector2D Measure(const FString& Text, const FSlateFontInfo& InFont) const;
	void Label(const FString& Text, float X, float Y, const FSlateFontInfo& InFont, FLinearColor Color, EAlign Align = EAlign::Left);
	void Box(float X, float Y, float W, float H, const FLinearColor& Color);
	void Frame(float X, float Y, float W, float H, const FLinearColor& Color, float Thickness = 1.f);
	void Diamond(float CX, float CY, float Radius, const FLinearColor& Color);

	// ---- panels
	void DrawVitals(const UNagaraCombatComponent* Combat, float Dt);
	void DrawBuffs(float X, float Y);
	/** The four Astra slots (keys 1-4) to the right of the health bar */
	void DrawAstraSlots(const UNagaraCombatComponent* Combat, float X, float CY);
	void DrawObjective(const UNagaraRouteSubsystem* Route);
	void DrawBanner(const UNagaraRouteSubsystem* Route);
	void DrawRunPanel(const UNagaraCombatComponent* Combat);
	void DrawMapPanel(const ANagaraMapGenerator* Map, const UNagaraRunSubsystem* Run);
	/** The continuous v2 world: the land around the hero as seen so far, the sites, and the way to the goal */
	void DrawWorldMapV2(const ANagaraMapGenerator* Map, const UNagaraRunSubsystem* Run, float RX);
	void DrawCombatText(const UNagaraCombatComponent* Combat, bool bShowCombatText, bool bShowMoveNames);
	void DrawMoves(const UNagaraCombatComponent* Combat, float Dt, int32 HintMode);
	void DrawWarnings(const UNagaraCombatComponent* Combat, float Dt, float EdgeScale);
	void DrawWhisper(const UNagaraRouteSubsystem* Route, bool bSpeakerNames);
	void DrawCompass(const UNagaraRouteSubsystem* Route);
	void DrawEnemyTellsAndPosture();
	void DrawInteractPrompt();
	/** Developer live location pin + surface/texture look-trace panel under top-right minimap ([F8] toggle, [F9] bookmark) */
	void DrawDevInspectPanel();

	UPROPERTY()
	TObjectPtr<UFont> RuntimeFont;

	/** Pixels per 1080p unit */
	float S = 1.f;
	float W = 1920.f;
	float H = 1080.f;
	float HudOpacityScale = 1.f;
	double Time = 0.0;

	// health bar animation
	float ShownHP = -1.f;      // smoothed fill
	float GhostHP = -1.f;      // slower "damage taken" trail
	float LastHP = -1.f;
	float HurtFlash = 0.f;
	float HealFlash = 0.f;

	// move list
	float MovesAlpha = 0.f;
	double FirstDrawTime = -1.0;

	// run minimap
	TWeakObjectPtr<ANagaraRunGenerator> Generator;
	TWeakObjectPtr<ANagaraMapGenerator> MapGenerator;
	bool bLookedForGenerator = false;
	TSet<int32> VisitedRooms;
	int32 CurrentRoom = INDEX_NONE;
	bool bDevPinToggledOff = false;
	bool bDevPinDrawn = false;
	double LastDevPinLogTime = -10.0;
};
