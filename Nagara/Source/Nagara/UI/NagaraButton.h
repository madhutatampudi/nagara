// NAGARA - the one button class every menu uses (CommonUI).
//
// UNagaraButton is a UCommonButtonBase whose whole look is built in C++ (no Blueprint, no texture needed), so a
// missing asset can never leave a blank button. Its CommonUI style (UNagaraButtonStyle) is fully transparent: the
// emerald focus glow, the gold lines and the motion are drawn by the button itself and eased in NativeTick.
//
// Kinds:
//   Branch  - title menu: a gold branch grows out of the Great Tree to the label; focus lengthens the branch, lights
//             the joint and the label emerald.
//   Rail    - settings tabs on the trunk rail: a joint and a label; the active tab is lit.
//   Row     - settings ledger row: label left, change mark, value right; focus fills the row with emerald.
//   Plate   - start menu button cut from the owner's reference art: a dark gilded plate that turns emerald on focus.
//   Tab     - settings tab (same art language); the active tab is emerald.
//   BackPlate - the emerald BACK button.
//   Cell    - inventory cell: a picture on a dark tile, its edge and glow in the item's tier colour; focus lights it emerald.
//   Word    - plain word buttons (footer, dialog, value arrows): a gold underline that grows and turns emerald on focus.
//
// Mouse hover moves keyboard focus to the button, so mouse, keyboard, gamepad and touch share one highlight.
// Left / Right navigation on a Row is turned into a value change (keys, D-pad and stick alike) instead of moving.
// With Settings > Accessibility > Reduce motion, states snap and nothing scales or pulses.

#pragma once

#include "CoreMinimal.h"
#include "CommonButtonBase.h"
#include "NagaraButton.generated.h"

class UImage;
class UOverlay;
class USizeBox;
class UTextBlock;
class UNagaraScreen;

UENUM()
enum class ENagaraButtonKind : uint8 { Branch, Rail, Row, Word, Plate, Tab, BackPlate, Cell };

/** Transparent CommonUI button style: Nagara buttons draw their own states */
UCLASS()
class UNagaraButtonStyle : public UCommonButtonStyle
{
	GENERATED_BODY()
public:
	UNagaraButtonStyle();
};

UCLASS()
class UNagaraButton : public UCommonButtonBase
{
	GENERATED_BODY()

public:

	/** Builds the look. Call once, right after CreateWidget. Focus stops take keyboard / gamepad focus; the others
	 *  (tabs, footer, value arrows) are mouse / touch targets with their own hotkeys. */
	void Setup(UNagaraScreen* InOwner, ENagaraButtonKind InKind, const FText& InLabel, float InTextSize, int32 InId, bool bFocusStop);

	void SetLabel(const FText& InLabel);
	void SetValueText(const FText& InValue);
	void SetChangedMark(bool bChanged);
	/** Rail tabs: the selected tab stays lit */
	void SetActive(bool bInActive);
	/** Word buttons: BACK and other "main way out" buttons rest in emerald text */
	void SetAccent(bool bInAccent);
	/** Settings rows: resting stripe colour */
	void SetRestColor(const FLinearColor& InColor);
	/** Gear rows: the label rests in this colour (the item's tier) instead of the kind's own; focus still lights it */
	void SetLabelRestColor(const FLinearColor& InColor) { LabelRest = InColor; bLabelRest = true; ApplyVisuals(true); }
	/** Cell: its size, picture and edge colour. bFaint draws the picture as a dark outline (an empty slot). */
	void SetCell(const FVector2D& Size, const FSlateBrush& Picture, const FLinearColor& Edge, bool bFaint = false);
	/** Cell: one bright pulse (the piece just went on) */
	void Flash() { FlashLeft = 1.f; }
	/** Re-applies fonts (text size setting) */
	void RefreshFonts(float TextScale);

	ENagaraButtonKind GetKind() const { return Kind; }
	int32 GetId() const { return Id; }
	/** Item index on the owning screen (focus stops only), INDEX_NONE otherwise */
	int32 ItemIndex = INDEX_NONE;

	/** Lit = focused or hovered (eased 0..1); intro and the screen read it */
	float GetLit() const { return Lit; }
	/** True when this button (or its inner CommonUI button) has keyboard / gamepad focus */
	bool IsFocusedNow() const;

	/** Intro reveal (0 hidden .. 1 in place); driven by the title screen */
	void SetReveal(float Amount);

protected:

	virtual bool Initialize() override;
	virtual void NativeTick(const FGeometry& MyGeometry, float InDeltaTime) override;
	virtual void NativeOnHovered() override;
	virtual void NativeOnClicked() override;
	virtual FReply NativeOnKeyDown(const FGeometry& InGeometry, const FKeyEvent& InKeyEvent) override;
	virtual FNavigationReply NativeOnNavigation(const FGeometry& MyGeometry, const FNavigationEvent& InNavigationEvent, const FNavigationReply& InDefaultReply) override;

private:

	void BuildFrame();
	void ApplyVisuals(bool bForce);
	bool IsReduceMotion() const;

	TWeakObjectPtr<UNagaraScreen> Owner;
	ENagaraButtonKind Kind = ENagaraButtonKind::Word;
	int32 Id = 0;
	float TextSize = 20.f;
	bool bActive = false;
	bool bAccent = false;
	bool bWasFocused = false;
	FLinearColor RestColor = FLinearColor(0.f, 0.f, 0.f, 0.f);
	FLinearColor LabelRest = FLinearColor::White;
	bool bLabelRest = false;

	float Lit = 0.f;
	float Press = 0.f;
	float FlashLeft = 0.f;
	float Reveal = 1.f;
	float Time = 0.f;
	bool bDirty = true;

	// built in Initialize (before CommonUI wraps the tree in its internal button), configured in Setup
	UPROPERTY() TObjectPtr<USizeBox> Box = nullptr;
	UPROPERTY() TObjectPtr<UOverlay> Content = nullptr;
	UPROPERTY() TObjectPtr<UImage> Fill = nullptr;     // Row: stripe / emerald fill
	UPROPERTY() TObjectPtr<UImage> ImgIdle = nullptr;  // Plate / Tab / BackPlate: resting art
	UPROPERTY() TObjectPtr<UImage> ImgLit = nullptr;   // Plate / Tab: emerald art, faded in by focus
	UPROPERTY() TObjectPtr<UImage> Pic = nullptr;      // Cell: the item's picture
	UPROPERTY() TObjectPtr<UImage> Glow = nullptr;     // soft emerald glow behind the label
	UPROPERTY() TObjectPtr<UImage> Joint = nullptr;    // Branch / Rail: diamond where the branch meets the trunk
	UPROPERTY() TObjectPtr<UImage> Line = nullptr;     // Branch: the branch; Word: the underline
	UPROPERTY() TObjectPtr<UTextBlock> Label = nullptr;
	UPROPERTY() TObjectPtr<UTextBlock> Value = nullptr;
	UPROPERTY() TObjectPtr<UTextBlock> Mark = nullptr;
};
