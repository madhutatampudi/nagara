// NAGARA - the gear screen (loot core task 5, 2026-11-30), in three modes:
//  - Gear (I, or pause > GEAR): what the hero wears, the bag, and the focused bag piece compared with the worn piece it would
//    replace (BETTER in green, WORSE in red). Enter / (A) wears it; the piece it replaces goes back in the bag.
//  - Stash (the PLACEHOLDER stash chest at the world start): stash and bag side by side; Enter moves a piece across.
//  - Death pick (owner's option C, on top of the death screen in open world): worn and bag in one list; the player keeps one
//    piece, which goes to the stash; the rest is lost. Back does nothing until a piece is kept.
// Every change is saved to the profile at once. Gear stats are not applied in combat yet (loot task 4); the screen says so.

#pragma once

#include "CoreMinimal.h"
#include "NagaraScreen.h"
#include "NagaraLoot.h"
#include "NagaraGearScreen.generated.h"

class UScrollBox;
class UTextBlock;
class UVerticalBox;
class UNagaraProfileSave;

UENUM()
enum class ENagaraGearMode : uint8 { Gear, Stash, DeathPick };

UCLASS()
class UNagaraGearScreen : public UNagaraScreen
{
	GENERATED_BODY()

public:

	/** Gear mode, when no other menu is up. bPause: the game pauses under it (scripted checks keep it running). */
	static UNagaraGearScreen* Open(APlayerController* PC, bool bPause = true);
	/** Gear mode on top of another menu (pause > GEAR); the game is already paused */
	static UNagaraGearScreen* OpenFromMenu(APlayerController* PC);
	/** Stash mode (the stash chest), when no other menu is up */
	static UNagaraGearScreen* OpenStash(APlayerController* PC, bool bPause = true);
	/** Death pick on top of whatever is up (the death screen); nothing when there is nothing to keep */
	static UNagaraGearScreen* OpenDeathPick(APlayerController* PC);
	/** The gear screen that is up, if any (for the scripted checks) */
	static UNagaraGearScreen* GetOpen();

	/** Gear mode: wear bag piece BagIndex. Stash mode: bag piece into the stash / stash piece into the bag.
	 *  Death pick: keep entry PickIndex (then the screen closes). All save the profile; false when nothing changed. */
	bool EquipBagItem(int32 BagIndex);
	bool StashBagItem(int32 BagIndex);
	bool UnstashItem(int32 StashIndex);
	bool KeepDeathPick(int32 PickIndex);

	/** Back / Esc / B: does nothing in the death pick (a piece must be kept first); otherwise closes */
	virtual void OnBack() override;

	/** The death pick ignores accept presses for this long after it opens (s): the player is likely still mashing attack
	 *  when they fall, and the pick is permanent (the death and boon screens lock 0.35-0.40 s for the same reason) */
	UPROPERTY(EditAnywhere, Category="Gear") float DeathPickLockSeconds = 0.45f;

	/** How many rows the lists show (for the checks) */
	int32 NumBagRows() const { return NumItems(); }
	ENagaraGearMode GetMode() const { return Mode; }

protected:

	virtual void BuildTree() override;
	virtual void OnScreenActivated() override;
	virtual void NativeOnDeactivated() override;
	virtual void OnActivateItem(int32 Index) override;
	virtual void OnFocusChanged(int32 NewIndex) override;
	virtual bool HandleExtraKey(const FKey& Key) override;
	virtual FText GetPromptText(ECommonInputType InputType) const override;

private:

	/** Which list a row belongs to, and its index there */
	struct FRowRef
	{
		enum EList : uint8 { Bag, Stash, Pick } List = Bag;
		int32 Index = 0;
	};

	static UNagaraGearScreen* OpenMode(APlayerController* PC, ENagaraGearMode InMode, bool bPause, bool bOnTop);
	UNagaraProfileSave* GetProfile() const;
	bool SaveProfile() const;
	/** The piece a row stands for (empty when out of range) */
	FNagaraGearItem RowItem(const FRowRef& Row) const;
	/** Rebuilds headings, lists and totals from the profile, for the current mode */
	void Refresh();
	void AddRow(UVerticalBox* List, const FNagaraGearItem& Item, const FRowRef& Ref, bool bWorn);
	/** Fills the detail card for a row (or clears it) */
	void ShowDetail(int32 RowIndex);
	/** A plain text block that is not scaled with the menu text setting (rebuilt rows) */
	UTextBlock* MakeRowText(const FText& Text, float Size, const FLinearColor& Colour);

	UPROPERTY() TObjectPtr<UTextBlock> TitleText = nullptr;
	UPROPERTY() TObjectPtr<UTextBlock> SubText = nullptr;
	UPROPERTY() TObjectPtr<UWidget> LeftCard = nullptr;
	UPROPERTY() TObjectPtr<UWidget> WornBox = nullptr;
	UPROPERTY() TObjectPtr<UWidget> StashBox = nullptr;
	UPROPERTY() TObjectPtr<UScrollBox> StashScroll = nullptr;
	UPROPERTY() TObjectPtr<UVerticalBox> StashList = nullptr;
	UPROPERTY() TObjectPtr<UTextBlock> StashHeading = nullptr;
	UPROPERTY() TObjectPtr<UScrollBox> BagScroll = nullptr;
	UPROPERTY() TObjectPtr<UVerticalBox> BagList = nullptr;
	UPROPERTY() TObjectPtr<UTextBlock> BagHeading = nullptr;
	UPROPERTY() TArray<TObjectPtr<UTextBlock>> WornNames;
	UPROPERTY() TObjectPtr<UTextBlock> TotalText = nullptr;
	UPROPERTY() TObjectPtr<UTextBlock> DetailName = nullptr;
	UPROPERTY() TObjectPtr<UTextBlock> DetailSub = nullptr;
	UPROPERTY() TArray<TObjectPtr<UTextBlock>> DetailLines;

	ENagaraGearMode Mode = ENagaraGearMode::Gear;
	TArray<FRowRef> Rows;
	/** A one-off line under the title (BAG FULL, STASH FULL), cleared on the next refresh */
	FText Notice;
};
