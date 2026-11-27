// NAGARA - title / main menu (design S3), CommonUI, animated.
//
// Layout "Beneath the Great Tree" (own design from the Story Bible; see INTEGRATION.md sec. 5):
//  - The Nagara is built around an ancient giant tree, the Tree of Life (Bible sec. 2A.4 decisions 6-7, 20). Its trunk
//    is a dark vertical column near the left edge, threaded with two gold veins.
//  - The menu grows out of the trunk: every entry is a branch (a gold line from a joint on the trunk to its word).
//    The focused branch reaches further and its joint and word light emerald (owner decision: emerald focus).
//  - Title and subtitle hang beside the trunk above the branches. No box, no frame: the screen is the forest night.
//  - Seed-lights rise from the roots and drift through the canopy haze.
// Items (design S3): Continue (hidden until Phase 6 saves), New Run, Settings, Credits, Quit (PC only).
// Title wording is the working title and PLACEHOLDER (Bible sec. 17.2).
//
// Motion (C++ only, in NativeTick; no animation assets, so nothing can fail to load):
//  - Intro (~1.4 s): the trunk grows up from the ground, the title fades in, then the branches grow out one by one.
//    Any key, click or tap finishes it. No intro again when coming back from Settings / Credits.
//  - Ambient: up to NagaraUI::MaxMotes() seed-lights (24 PC, 12 Android) rise from the roots and fade; canopy and
//    ground mist drift slowly and shift a little with the mouse (parallax); the trunk's veins and the title breathe.
//  - Story flavour (PROPOSED, not canon): every ~14 s the seed-lights slow, hang and sink back for a moment before
//    rising again: time turning back (Bible sec. 2.4 death is a time loop). No text, no lore claim.
//  - Settings > Accessibility > Reduce motion: no motes, drift, parallax or breathing; the intro is a short fade.

#pragma once

#include "CoreMinimal.h"
#include "NagaraScreen.h"
#include "NagaraTitleScreen.generated.h"

class UCanvasPanel;
class UImage;
class UTextBlock;
class UWidget;

UCLASS(Config=Game)
class UNagaraTitleScreen : public UNagaraScreen
{
	GENERATED_BODY()

public:

	/** Level that New Run opens (owner decision 2026-11-17: Lvl_ForestWorldV2). Also set in DefaultGame.ini
	 *  [/Script/Nagara.NagaraTitleScreen] NewRunMap, so it can change without code. */
	UPROPERTY(Config)
	FString NewRunMap = TEXT("/Game/Maps/Lvl_ForestWorldV2");

	UPROPERTY(Config)
	FString StoryModeMap = TEXT("/Game/Maps/Lvl_Mission1");

	UPROPERTY(Config)
	FString StoryAct2Map = TEXT("/Game/Maps/Lvl_ForgottenForest");

	virtual void OnBack() override;

protected:

	virtual void BuildTree() override;
	virtual void OnScreenActivated() override;
	virtual void OnActivateItem(int32 Index) override;
	virtual FText GetPromptText(ECommonInputType InputType) const override;
	virtual void NativeTick(const FGeometry& MyGeometry, float InDeltaTime) override;
	virtual FReply NativeOnPreviewKeyDown(const FGeometry& InGeometry, const FKeyEvent& InKeyEvent) override;
	virtual FReply NativeOnPreviewMouseButtonDown(const FGeometry& InGeometry, const FPointerEvent& InMouseEvent) override;
	virtual FReply NativeOnTouchStarted(const FGeometry& InGeometry, const FPointerEvent& InGestureEvent) override;

private:

	enum class EEntry : uint8 { Start, Settings, Credits, Quit };

	struct FMote
	{
		FVector2D Pos = FVector2D::ZeroVector;
		float Speed = 30.f;
		float Size = 3.f;
		float Phase = 0.f;
		float Life = 0.f;
		float MaxLife = 8.f;
		bool bLive = false;
	};

	void OpenModes();
	void OpenSettings();
	void OpenCredits();
	void AskQuit();

	void TickIntro(float UiDt, bool bCalm);
	void TickAmbient(const FVector2D& Size, const FVector2D& LocalCursor, float UiDt, bool bCalm);
	void RespawnMote(int32 Index, const FVector2D& Size, bool bAnywhere);
	void SkipIntro() { IntroTime = 10.f; }
	float TrunkX() const;

	TArray<EEntry> Entries;

	UPROPERTY() TObjectPtr<UWidget> Trunk = nullptr;
	UPROPERTY() TArray<TObjectPtr<UImage>> Veins;
	UPROPERTY() TObjectPtr<UWidget> TitleBlock = nullptr;
	UPROPERTY() TObjectPtr<UTextBlock> TitleText = nullptr;
	UPROPERTY() TObjectPtr<UWidget> Footer = nullptr;
	UPROPERTY() TObjectPtr<UCanvasPanel> Ambient = nullptr;
	UPROPERTY() TArray<TObjectPtr<UImage>> MoteImages;
	UPROPERTY() TArray<TObjectPtr<UImage>> HazeImages;

	TArray<FMote> Motes;
	TArray<FVector2D> HazeBase;   // centre as a fraction of the screen
	TArray<FVector2D> HazeSize;
	TArray<float> HazeDepth;      // parallax strength
	FVector2D Parallax = FVector2D::ZeroVector;
	FVector2D LastSize = FVector2D::ZeroVector;
	FRandomStream Rng;
	float IntroTime = 0.f;
	float LoopClock = 0.f;
	bool bIntroDone = false;
	bool bLaidOut = false;
};
