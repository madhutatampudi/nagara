// NAGARA - the player's inventory (rebuilt 2026-12-16 to the owner's layout pictures), in three modes:
//  - Gear (I, or pause > GEAR), pages (Q / E, LB / RB):
//      EQUIPMENT  the hero in the middle, the five slots around them, what the worn gear adds up to
//      BAG        a grid of 20 cells with slot filters and sorting, and the potions carried
//      ASTRAS     the four Astras and the boons of this run
//      SWORD      World 1 appearance options. Focus previews, confirm saves.
//    The flow: a slot on EQUIPMENT opens the bag on the pieces that fit it; wearing one goes back to that slot.
//  - Stash (the PLACEHOLDER stash chest at the world start): stash and bag side by side; Enter moves a piece across.
//  - Death pick (owner's option C, on top of the death screen in open world): worn and bag in one grid; the player keeps one
//    piece, which goes to the stash; the rest is lost. Back does nothing until a piece is kept.
// Every change is saved to the profile at once. The card on the right always shows the focused thing.
// Not here because the game has none: weight, crafting, selling, salvage. Gear has no meshes on the hero yet.

#pragma once

#include "CoreMinimal.h"
#include "NagaraScreen.h"
#include "NagaraLoot.h"
#include "NagaraGearScreen.generated.h"

class ANagaraHeroPreview;
class UImage;
class UOverlay;
class UScrollBox;
class UTextBlock;
class UUniformGridPanel;
class UVerticalBox;
class UNagaraCombatComponent;
class UNagaraProfileSave;
enum class ENagaraItem : uint8;
enum class ENagaraAstraType : uint8;

UENUM()
enum class ENagaraGearMode : uint8 { Gear, Stash, DeathPick };

/** The pages of gear mode */
UENUM()
enum class ENagaraGearPage : uint8 { Equipment, Bag, Astras, Sword, Count UMETA(Hidden) };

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

	/** How many pieces the bag grid (or the death pick) shows, for the checks */
	int32 NumBagRows() const;
	ENagaraGearMode GetMode() const { return Mode; }
	/** Turns to a page of gear mode; the bag shows every piece */
	void ShowPage(ENagaraGearPage NewPage);
	ENagaraGearPage GetPage() const { return Page; }

protected:

	virtual void BuildTree() override;
	virtual void OnScreenActivated() override;
	virtual void NativeOnDeactivated() override;
	virtual void NativeTick(const FGeometry& MyGeometry, float InDeltaTime) override;
	virtual FReply NativeOnMouseMove(const FGeometry& InGeometry, const FPointerEvent& InMouseEvent) override;
	virtual FReply NativeOnAnalogValueChanged(const FGeometry& InGeometry, const FAnalogInputEvent& InAnalogEvent) override;
	virtual void OnActivateItem(int32 Index) override;
	virtual void OnButtonClicked(int32 Id) override;
	virtual void OnFocusChanged(int32 NewIndex) override;
	virtual bool HandleExtraKey(const FKey& Key) override;
	virtual FText GetPromptText(ECommonInputType InputType) const override;

private:

	/** What a focus stop stands for, and its index there (a filter's index is the slot, -1 for all) */
	struct FRowRef
	{
		enum EList : uint8 { Bag, Stash, Pick, Worn, Filter, Potion, Astra, Boon, Appearance } List = Bag;
		int32 Index = 0;
		bool operator==(const FRowRef& O) const { return List == O.List && Index == O.Index; }
	};

	static UNagaraGearScreen* OpenMode(APlayerController* PC, ENagaraGearMode InMode, bool bPause, bool bOnTop);
	UNagaraProfileSave* GetProfile() const;
	UNagaraCombatComponent* GetCombat() const;
	bool SaveProfile() const;
	FNagaraGearItem RowItem(const FRowRef& Row) const;
	/** Rebuilds the page from the profile and puts the focus on Want (or the nearest stop to where it was) */
	void Refresh(const FRowRef* Want = nullptr);
	/** Turns the page with a short slide */
	void SetPage(ENagaraGearPage NewPage, const FRowRef* Want = nullptr);

	void BuildEquipment();
	void BuildBag();
	void BuildAstras();
	void BuildSword();
	void ShowSwordDetail(int32 Option);
	void AddPreview(bool bSword);
	int32 PageCount() const;
	void BuildStash();
	void BuildPick();
	/** The bag as it is shown: filtered and sorted, as indices into the profile's bag */
	TArray<int32> BagOrder() const;

	/** One picture cell in a grid; returns its item index */
	int32 AddCell(UUniformGridPanel* Grid, int32 At, int32 Cols, const FVector2D& Size, const FRowRef& Ref, const FSlateBrush& Picture,
		const FLinearColor& Edge, const FText& Label, const FText& Badge, bool bFaint = false);
	int32 AddGearCell(UUniformGridPanel* Grid, int32 At, int32 Cols, float Size, const FRowRef& Ref, const FNagaraGearItem& Item, const FText& Badge);
	/** Empty cells after the pieces, so the grid keeps its shape */
	void AddEmptyCells(UUniformGridPanel* Grid, int32 From, int32 To, int32 Cols, float Size);
	/** Arrow keys inside a grid, and where each edge leads (INDEX_NONE: stays) */
	void LinkGrid(int32 First, int32 Count, int32 Cols, int32 Left, int32 Right, int32 Up, int32 Down);

	void ShowDetail(int32 Index);
	void DetailText(const FText& Text, float Size, const FLinearColor& Colour, float Above = 0.f, bool bBold = false);
	void DetailPicture(const FSlateBrush& Picture, const FVector2D& Size, const FLinearColor& Edge);
	/** A stat line with the gain or loss against the worn piece and a bar that shows both */
	void DetailStat(ENagaraAffix Affix, float New, float Worn, int32 ItemLevel, bool bCompare);
	void DetailAction(const FText& What);
	/** A plain text block that is not scaled with the menu text setting (rebuilt parts) */
	UTextBlock* MakeRowText(const FText& Text, float Size, const FLinearColor& Colour, bool bBold = false);
	UWidget* MakeMeter(float Width, float Value, const FLinearColor& Colour);
	void RefreshHeader();

	UPROPERTY() TObjectPtr<UWidget> Tabs = nullptr;
	UPROPERTY() TArray<TObjectPtr<UNagaraButton>> TabButtons;
	UPROPERTY() TArray<TObjectPtr<UTextBlock>> TabKeys;
	UPROPERTY() TObjectPtr<UTextBlock> TitleText = nullptr;
	UPROPERTY() TObjectPtr<UTextBlock> SubText = nullptr;
	UPROPERTY() TObjectPtr<UTextBlock> LevelText = nullptr;
	UPROPERTY() TObjectPtr<UTextBlock> GoldText = nullptr;
	UPROPERTY() TObjectPtr<UOverlay> PageHost = nullptr;
	UPROPERTY() TObjectPtr<UVerticalBox> DetailBox = nullptr;
	UPROPERTY() TObjectPtr<UScrollBox> DetailScroll = nullptr;
	UPROPERTY() TObjectPtr<UVerticalBox> Actions = nullptr;
	UPROPERTY() TObjectPtr<UImage> HeroImage = nullptr;
	TWeakObjectPtr<ANagaraHeroPreview> Preview;

	ENagaraGearMode Mode = ENagaraGearMode::Gear;
	ENagaraGearPage Page = ENagaraGearPage::Equipment;
	TArray<FRowRef> Rows;
	/** Bag filter: a gear slot, or -1 for everything */
	int32 Filter = -1;
	bool bSortByTier = false;
	/** The bag was opened from this slot on EQUIPMENT: wearing a piece, or Back, goes back to it (-1: opened by itself) */
	int32 FromSlot = -1;
	/** What the last change of gear did to the worn totals, indexed by ENagaraAffix */
	TArray<float> WornDelta;
	/** A one-off line under the title (THE STASH IS FULL), cleared on the next refresh */
	FText Notice;
	float PageTime = 1.f;
	float PageDir = 1.f;
	float DetailTime = 1.f;
	ECommonInputType LastInput = ECommonInputType::Count;
};
