// NAGARA - the player's inventory (see NagaraGearScreen.h).

#include "NagaraGearScreen.h"
#include "NagaraAstraTypes.h"
#include "NagaraCharacter.h"
#include "NagaraCombatComponent.h"
#include "NagaraHeroPreview.h"
#include "NagaraItems.h"
#include "NagaraProfileSave.h"
#include "NagaraRunSubsystem.h"
#include "NagaraStoryTypes.h"
#include "NagaraUIManager.h"
#include "NagaraUIStyle.h"
#include "Blueprint/WidgetTree.h"
#include "Components/Border.h"
#include "Components/HorizontalBox.h"
#include "Components/HorizontalBoxSlot.h"
#include "Components/Image.h"
#include "Components/Overlay.h"
#include "Components/OverlaySlot.h"
#include "Components/SafeZone.h"
#include "Components/ScaleBox.h"
#include "Components/ScaleBoxSlot.h"
#include "Components/SizeBox.h"
#include "Components/TextBlock.h"
#include "Components/UniformGridPanel.h"
#include "Components/UniformGridSlot.h"
#include "Components/VerticalBox.h"
#include "Components/VerticalBoxSlot.h"
#include "Engine/GameInstance.h"
#include "GameFramework/PlayerController.h"
#include "Kismet/GameplayStatics.h"
#include "Materials/MaterialInstanceDynamic.h"

#define LOCTEXT_NAMESPACE "NagaraGear"

DEFINE_LOG_CATEGORY_STATIC(LogNagaraGear, Log, All);

namespace
{
	constexpr int32 TabId = 100;
	constexpr int32 SortId = 150;
	constexpr float PageWidth = 1120.f;
	constexpr float DetailWidth = 440.f;
	constexpr float BodyHeight = 760.f;

	/** Better / worse: the arrow carries it too, not colour alone */
	FLinearColor GearBetter() { return FLinearColor(0.36f, 0.72f, 0.38f); }
	FLinearColor GearWorse() { return FLinearColor(0.72f, 0.22f, 0.16f); }

	TWeakObjectPtr<UNagaraGearScreen> GOpenGearScreen;

	/** The slots as they stand around the hero: three left, two right */
	const ENagaraGearSlot GSlotLayout[] = { ENagaraGearSlot::Helm, ENagaraGearSlot::Armour, ENagaraGearSlot::Weapon, ENagaraGearSlot::Amulet, ENagaraGearSlot::Ring };

	FSlateBrush GearPicture(ENagaraGearSlot S, ENagaraGearMaker M)
	{
		static const TCHAR* Slots[] = { TEXT("weapon"), TEXT("armour"), TEXT("helm"), TEXT("amulet"), TEXT("ring") };
		static const TCHAR* Makers[] = { TEXT("kingdom"), TEXT("salt"), TEXT("ash"), TEXT("toll"), TEXT("root") };
		return NagaraUI::ArtBrush(*FString::Printf(TEXT("T_HUD_Gear_%s_%s"), Slots[FMath::Clamp(int32(S), 0, 4)], Makers[FMath::Clamp(int32(M), 0, 4)]));
	}

	FSlateBrush PotionPicture(int32 Item)
	{
		static const TCHAR* Art[] = { TEXT("T_HUD_Bag_HealthPotion"), TEXT("T_HUD_Bag_AstraElixir"), TEXT("T_HUD_Bag_HerbPouch"), TEXT("T_HUD_Bag_Ration") };
		return NagaraUI::ArtBrush(Art[FMath::Clamp(Item, 0, 3)]);
	}

	struct FAstraPage { const TCHAR* Art; FText Name; FText Text; };
	const FAstraPage& AstraPage(int32 i)
	{
		static const FAstraPage Pages[] = {
			{ TEXT("T_HUD_Astra_Breaker"), LOCTEXT("AstraBreaker", "VAJRA BREAKER"), LOCTEXT("AstraBreakerText", "Drives the sword into the ground. Cracks race out ahead and break any guard they reach.") },
			{ TEXT("T_HUD_Astra_Serpent"), LOCTEXT("AstraSerpent", "SERPENT'S REACH"), LOCTEXT("AstraSerpentText", "A long cut that leaves the blade. It passes through everyone in its way and knocks them aside.") },
			{ TEXT("T_HUD_Astra_Bastion"), LOCTEXT("AstraBastion", "DIVINE BASTION"), LOCTEXT("AstraBastionText", "A dome that takes blows for you and turns arrows back. It bursts when it ends.") },
			{ TEXT("T_HUD_Astra_Storm"), LOCTEXT("AstraStorm", "VAJRA STORM"), LOCTEXT("AstraStormText", "A shockwave, then lightning all around you. Your blows hit harder while it lasts.") },
		};
		return Pages[FMath::Clamp(i, 0, 3)];
	}

	FSlateBrush PanelBrush(float Alpha)
	{
		FSlateBrush B;
		B.DrawAs = ESlateBrushDrawType::RoundedBox;
		B.TintColor = FSlateColor(NagaraUI::Obsidian(Alpha));
		B.OutlineSettings = FSlateBrushOutlineSettings(FVector4(2.f, 2.f, 2.f, 2.f), FSlateColor(NagaraUI::GoldDim()), 1.f);
		B.OutlineSettings.RoundingType = ESlateBrushRoundingType::FixedRadius;
		B.OutlineSettings.bUseBrushTransparency = true;
		return B;
	}

	/** "+6.2%" out of "+6.2% DAMAGE" */
	FText StatValue(ENagaraAffix A, float V)
	{
		FString S = NagaraLoot::FormatAffix(A, V);
		S.RemoveFromEnd(NagaraLoot::AffixName(A));
		return FText::FromString(S.TrimEnd());
	}

	/** An up or down mark with the size of the change */
	FText StatChange(ENagaraAffix A, float V)
	{
		return FText::Format(V > 0.f ? LOCTEXT("Up", "▲ {0}") : LOCTEXT("Down", "▼ {0}"), StatValue(A, V));
	}

	template <typename T> T* Put(UVerticalBox* Box, T* W, const FMargin& Pad = FMargin(0.f), EHorizontalAlignment H = HAlign_Fill)
	{
		if (UVerticalBoxSlot* S = Box->AddChildToVerticalBox(W)) { S->SetPadding(Pad); S->SetHorizontalAlignment(H); }
		return W;
	}
	template <typename T> T* Put(UHorizontalBox* Box, T* W, const FMargin& Pad = FMargin(0.f), EVerticalAlignment V = VAlign_Top, bool bFill = false)
	{
		if (UHorizontalBoxSlot* S = Box->AddChildToHorizontalBox(W))
		{
			S->SetPadding(Pad);
			S->SetVerticalAlignment(V);
			if (bFill) { S->SetSize(FSlateChildSize(ESlateSizeRule::Fill)); }
		}
		return W;
	}
	template <typename T> T* Put(UOverlay* Box, T* W, EHorizontalAlignment H, EVerticalAlignment V, const FMargin& Pad = FMargin(0.f))
	{
		if (UOverlaySlot* S = Box->AddChildToOverlay(W)) { S->SetPadding(Pad); S->SetHorizontalAlignment(H); S->SetVerticalAlignment(V); }
		return W;
	}
}

UNagaraGearScreen* UNagaraGearScreen::OpenMode(APlayerController* PC, ENagaraGearMode InMode, bool bPause, bool bOnTop)
{
	if (!PC) { return nullptr; }
	UNagaraUIManager* UI = UNagaraUIManager::Get(PC);
	if (!UI || (!bOnTop && UI->HasActiveUI())) { return nullptr; }
	if (ANagaraCharacter* Hero = Cast<ANagaraCharacter>(PC->GetPawn()))
	{
		if (UNagaraCombatComponent* Combat = Hero->GetCombat())
		{
			if (InMode != ENagaraGearMode::DeathPick && !Combat->IsAlive()) { return nullptr; }
			Combat->ResetHeldInputs();
		}
	}
	if (bPause)
	{
		UGameplayStatics::SetGamePaused(PC->GetWorld(), true);
	}
	UI->SetAutoRestoreOnEmpty(true);
	return Cast<UNagaraGearScreen>(UI->PushScreen(UNagaraGearScreen::StaticClass(), [InMode](UNagaraScreen& S)
	{
		// the screen is pooled: every opening starts clean
		UNagaraGearScreen& G = static_cast<UNagaraGearScreen&>(S);
		G.Mode = InMode;
		G.Page = ENagaraGearPage::Equipment;
		G.Filter = -1;
		G.FromSlot = -1;
		G.bSortByTier = false;
		G.FocusIndex = 0;
		G.WornDelta.Reset();
		G.PageTime = 0.f;
	}));
}

UNagaraGearScreen* UNagaraGearScreen::Open(APlayerController* PC, bool bPause)
{
	return OpenMode(PC, ENagaraGearMode::Gear, bPause, false);
}

UNagaraGearScreen* UNagaraGearScreen::OpenFromMenu(APlayerController* PC)
{
	return OpenMode(PC, ENagaraGearMode::Gear, false, true);
}

UNagaraGearScreen* UNagaraGearScreen::OpenStash(APlayerController* PC, bool bPause)
{
	return OpenMode(PC, ENagaraGearMode::Stash, bPause, false);
}

UNagaraGearScreen* UNagaraGearScreen::OpenDeathPick(APlayerController* PC)
{
	const UNagaraProfileSubsystem* Profiles = PC && PC->GetGameInstance() ? PC->GetGameInstance()->GetSubsystem<UNagaraProfileSubsystem>() : nullptr;
	const UNagaraProfileSave* Profile = Profiles ? Profiles->GetProfile() : nullptr;
	if (!Profile || NagaraProfile::DeathPickList(*Profile).Num() == 0)
	{
		return nullptr;   // nothing worn or carried: nothing to choose
	}
	// on top of the death screen, which has already paused the game
	return OpenMode(PC, ENagaraGearMode::DeathPick, false, true);
}

UNagaraGearScreen* UNagaraGearScreen::GetOpen()
{
	return GOpenGearScreen.Get();
}

UNagaraProfileSave* UNagaraGearScreen::GetProfile() const
{
	const UNagaraProfileSubsystem* Profiles = GetGameInstance() ? GetGameInstance()->GetSubsystem<UNagaraProfileSubsystem>() : nullptr;
	return Profiles ? Profiles->GetProfile() : nullptr;
}

bool UNagaraGearScreen::SaveProfile() const
{
	UNagaraProfileSubsystem* Profiles = GetGameInstance() ? GetGameInstance()->GetSubsystem<UNagaraProfileSubsystem>() : nullptr;
	return Profiles && Profiles->Save();
}

UNagaraCombatComponent* UNagaraGearScreen::GetCombat() const
{
	const ANagaraCharacter* Hero = Cast<ANagaraCharacter>(GetOwningPlayerPawn());
	return Hero ? Hero->GetCombat() : nullptr;
}

int32 UNagaraGearScreen::NumBagRows() const
{
	return Rows.FilterByPredicate([](const FRowRef& R) { return R.List == FRowRef::Bag || R.List == FRowRef::Pick; }).Num();
}

// ======================================================================== the frame that stays: header, page, card

UTextBlock* UNagaraGearScreen::MakeRowText(const FText& Text, float Size, const FLinearColor& Colour, bool bBold)
{
	UTextBlock* T = WidgetTree->ConstructWidget<UTextBlock>(UTextBlock::StaticClass());
	T->SetText(Text);
	T->SetAutoWrapText(true);
	T->SetFont(NagaraUI::Font(Size, bBold, GetTextScale(), bBold && Size < 18.f ? 120 : 0));
	T->SetColorAndOpacity(FSlateColor(Colour));
	T->SetVisibility(ESlateVisibility::HitTestInvisible);
	return T;
}

UWidget* UNagaraGearScreen::MakeMeter(float Width, float Value, const FLinearColor& Colour)
{
	UOverlay* O = WidgetTree->ConstructWidget<UOverlay>(UOverlay::StaticClass());
	auto Bar = [&](float W, const FLinearColor& C)
	{
		UImage* I = WidgetTree->ConstructWidget<UImage>(UImage::StaticClass());
		I->SetBrush(NagaraUI::SolidBrush(C, FVector2D(FMath::Max(W, 1.f), 4.f)));
		Put(O, I, HAlign_Left, VAlign_Center);
	};
	Bar(Width, FLinearColor(0.02f, 0.028f, 0.025f));
	Bar(Width * FMath::Clamp(Value, 0.f, 1.f), Colour);
	return O;
}

void UNagaraGearScreen::BuildTree()
{
	UOverlay* Root = WidgetTree->ConstructWidget<UOverlay>(UOverlay::StaticClass());
	WidgetTree->RootWidget = Root;
	AddGloom(Root, 0.86f);

	USafeZone* Safe = Put(Root, WidgetTree->ConstructWidget<USafeZone>(USafeZone::StaticClass()), HAlign_Fill, VAlign_Fill);
	// drawn at one size and shrunk to fit narrow screens (1280x800), never stretched
	UScaleBox* Fit = WidgetTree->ConstructWidget<UScaleBox>(UScaleBox::StaticClass());
	Fit->SetStretch(EStretch::ScaleToFit);
	Fit->SetStretchDirection(EStretchDirection::DownOnly);
	Safe->AddChild(Fit);
	USizeBox* Stage = WidgetTree->ConstructWidget<USizeBox>(USizeBox::StaticClass());
	Stage->SetWidthOverride(PageWidth + DetailWidth + 110.f);
	Stage->SetHeightOverride(1030.f);
	if (UScaleBoxSlot* S = Cast<UScaleBoxSlot>(Fit->AddChild(Stage))) { S->SetHorizontalAlignment(HAlign_Center); S->SetVerticalAlignment(VAlign_Center); }
	UVerticalBox* Main = WidgetTree->ConstructWidget<UVerticalBox>(UVerticalBox::StaticClass());
	Stage->AddChild(Main);

	// ---- header: level and loop, the pages, the gold
	UOverlay* Header = Put(Main, WidgetTree->ConstructWidget<UOverlay>(UOverlay::StaticClass()), FMargin(40.f, 34.f, 40.f, 0.f));
	LevelText = Put(Header, MakeText(FText::GetEmpty(), 14.f, NagaraUI::Muted(), true, 160), HAlign_Left, VAlign_Center);
	GoldText = Put(Header, MakeText(FText::GetEmpty(), 16.f, NagaraUI::GoldBright(), true, 160), HAlign_Right, VAlign_Center);
	TitleText = Put(Header, MakeText(FText::GetEmpty(), 32.f, NagaraUI::GoldBright(), true, 320), HAlign_Center, VAlign_Center);
	UHorizontalBox* TabRow = Put(Header, WidgetTree->ConstructWidget<UHorizontalBox>(UHorizontalBox::StaticClass()), HAlign_Center, VAlign_Center);
	Tabs = TabRow;
	const FText Names[] = { LOCTEXT("TabEquipment", "EQUIPMENT"), LOCTEXT("TabBag", "BAG"), LOCTEXT("TabAstras", "ASTRAS") };
	TabButtons.Reset();
	TabKeys.Reset();
	TabKeys.Add(Put(TabRow, MakeText(FText::GetEmpty(), 14.f, NagaraUI::Gold(), true), FMargin(0.f, 0.f, 18.f, 0.f), VAlign_Center));
	for (int32 i = 0; i < int32(ENagaraGearPage::Count); ++i)
	{
		TabButtons.Add(Put(TabRow, MakeButton(ENagaraButtonKind::Tab, Names[i], TabId + i, 17.f), FMargin(6.f, 0.f), VAlign_Center));
	}
	TabKeys.Add(Put(TabRow, MakeText(FText::GetEmpty(), 14.f, NagaraUI::Gold(), true), FMargin(18.f, 0.f, 0.f, 0.f), VAlign_Center));
	Put(Main, MakeRule(1300.f), FMargin(0.f, 6.f, 0.f, 0.f), HAlign_Center);
	SubText = Put(Main, MakeText(FText::GetEmpty(), 13.f, NagaraUI::Muted(), true, 120), FMargin(0.f, 4.f, 0.f, 14.f), HAlign_Center);

	// ---- body: the page on the left, the card of the focused thing on the right
	UHorizontalBox* Body = Put(Main, WidgetTree->ConstructWidget<UHorizontalBox>(UHorizontalBox::StaticClass()), FMargin(40.f, 0.f));
	USizeBox* PageSize = Put(Body, WidgetTree->ConstructWidget<USizeBox>(USizeBox::StaticClass()));
	PageSize->SetWidthOverride(PageWidth);
	PageSize->SetHeightOverride(BodyHeight);
	PageHost = WidgetTree->ConstructWidget<UOverlay>(UOverlay::StaticClass());
	PageSize->AddChild(PageHost);
	USizeBox* CardSize = Put(Body, WidgetTree->ConstructWidget<USizeBox>(USizeBox::StaticClass()), FMargin(30.f, 0.f, 0.f, 0.f));
	CardSize->SetWidthOverride(DetailWidth);
	CardSize->SetHeightOverride(BodyHeight);
	UBorder* Card = WidgetTree->ConstructWidget<UBorder>(UBorder::StaticClass());
	Card->SetBrush(PanelBrush(0.72f));
	Card->SetPadding(FMargin(26.f, 22.f));
	CardSize->AddChild(Card);
	DetailBox = WidgetTree->ConstructWidget<UVerticalBox>(UVerticalBox::StaticClass());
	Card->SetContent(DetailBox);

	PromptText = Put(Main, MakeText(FText::GetEmpty(), 15.f, NagaraUI::Muted()), FMargin(0.f, 20.f, 0.f, 0.f), HAlign_Center);

	HeroImage = WidgetTree->ConstructWidget<UImage>(UImage::StaticClass());
	HeroImage->SetVisibility(ESlateVisibility::HitTestInvisible);
}

void UNagaraGearScreen::OnScreenActivated()
{
	GOpenGearScreen = this;
	Notice = FText::GetEmpty();
	LastInput = ECommonInputType::Count;
	Refresh();
}

void UNagaraGearScreen::NativeOnDeactivated()
{
	if (GOpenGearScreen.Get() == this)
	{
		GOpenGearScreen.Reset();
	}
	if (ANagaraHeroPreview* P = Preview.Get()) { P->Destroy(); }
	Preview.Reset();
	Super::NativeOnDeactivated();
}

void UNagaraGearScreen::OnBack()
{
	if (Mode == ENagaraGearMode::DeathPick)
	{
		return;   // a piece must be kept first (both the CommonUI back action and the plain-key fallback land here)
	}
	if (Mode == ENagaraGearMode::Gear && Page == ENagaraGearPage::Bag && FromSlot >= 0)
	{
		const FRowRef Want{ FRowRef::Worn, FromSlot };   // back to the slot the bag was opened from
		SetPage(ENagaraGearPage::Equipment, &Want);
		return;
	}
	Super::OnBack();
}

void UNagaraGearScreen::ShowPage(ENagaraGearPage NewPage)
{
	Filter = -1;
	FromSlot = -1;
	SetPage(NewPage);
}

void UNagaraGearScreen::SetPage(ENagaraGearPage NewPage, const FRowRef* Want)
{
	if (Mode != ENagaraGearMode::Gear) { return; }
	PageDir = int32(NewPage) >= int32(Page) ? 1.f : -1.f;
	Page = NewPage;
	PageTime = 0.f;
	Notice = FText::GetEmpty();
	FocusIndex = 0;
	if (NewPage != ENagaraGearPage::Bag) { FromSlot = -1; Filter = -1; }
	Refresh(Want);
	if (NewPage == ENagaraGearPage::Bag)
	{
		// start on the first piece; with none, on the filter that is on
		const int32 First = Rows.IndexOfByPredicate([](const FRowRef& R) { return R.List == FRowRef::Bag; });
		SetFocusIndex(First != INDEX_NONE ? First : Filter + 1);
	}
	RefreshPrompt();
}

void UNagaraGearScreen::RefreshHeader()
{
	const bool bGear = Mode == ENagaraGearMode::Gear;
	Tabs->SetVisibility(bGear ? ESlateVisibility::SelfHitTestInvisible : ESlateVisibility::Collapsed);
	TitleText->SetVisibility(bGear ? ESlateVisibility::Collapsed : ESlateVisibility::HitTestInvisible);
	TitleText->SetText(Mode == ENagaraGearMode::Stash ? LOCTEXT("StashTitle", "STASH") : LOCTEXT("PickTitle", "KEEP ONE PIECE"));
	for (int32 i = 0; i < TabButtons.Num(); ++i) { TabButtons[i]->SetActive(i == int32(Page)); }

	const FText Line = Mode == ENagaraGearMode::Stash ? LOCTEXT("StashSub", "THE STASH IS SAFE WHEN YOU FALL. WORN AND CARRIED GEAR IS NOT.")
		: Mode == ENagaraGearMode::DeathPick ? LOCTEXT("PickSub", "IT GOES TO THE STASH. EVERYTHING ELSE YOU WORE AND CARRIED IS LOST.") : FText::FromString(TEXT(" "));
	SubText->SetText(Notice.IsEmpty() ? Line : Notice);
	SubText->SetColorAndOpacity(FSlateColor(Notice.IsEmpty() ? NagaraUI::Muted() : GearWorse()));

	const UNagaraRunSubsystem* Run = GetGameInstance() ? GetGameInstance()->GetSubsystem<UNagaraRunSubsystem>() : nullptr;
	LevelText->SetText(Run && Run->IsRunActive() ? FText::Format(LOCTEXT("LevelLoop", "LEVEL {0}   LOOP {1}"), FText::AsNumber(Run->GetLevel()),
		FText::AsNumber(Run->GetLoop())) : FText::GetEmpty());
	const UNagaraProfileSave* Profile = GetProfile();
	GoldText->SetText(FText::Format(LOCTEXT("GoldFmt", "GOLD  {0}"), FText::AsNumber(Profile ? Profile->Gold : 0)));
}

// ======================================================================== cells

int32 UNagaraGearScreen::AddCell(UUniformGridPanel* Grid, int32 At, int32 Cols, const FVector2D& Size, const FRowRef& Ref, const FSlateBrush& Picture,
	const FLinearColor& Edge, const FText& Label, const FText& Badge, bool bFaint)
{
	const int32 Index = AddItem(Grid, ENagaraButtonKind::Cell, Label, 12.f);
	if (UNagaraButton* B = GetItem(Index))
	{
		B->SetCell(Size, Picture, Edge, bFaint);
		B->SetValueText(Badge);
		if (UUniformGridSlot* S = Cast<UUniformGridSlot>(B->Slot)) { S->SetColumn(At % Cols); S->SetRow(At / Cols); }
	}
	Rows.Add(Ref);
	return Index;
}

int32 UNagaraGearScreen::AddGearCell(UUniformGridPanel* Grid, int32 At, int32 Cols, float Size, const FRowRef& Ref, const FNagaraGearItem& I, const FText& Badge)
{
	const FSlateBrush Picture = GearPicture(I.Slot, I.Maker);
	// the slot's name stands in when its picture is missing
	return AddCell(Grid, At, Cols, FVector2D(Size, Size), Ref, Picture, NagaraLoot::TierColour(I.Tier),
		Picture.GetResourceObject() ? FText::GetEmpty() : FText::FromString(NagaraLoot::SlotName(I.Slot)), Badge);
}

void UNagaraGearScreen::AddEmptyCells(UUniformGridPanel* Grid, int32 From, int32 To, int32 Cols, float Size)
{
	for (int32 i = From; i < To; ++i)
	{
		USizeBox* Box = WidgetTree->ConstructWidget<USizeBox>(USizeBox::StaticClass());
		Box->SetWidthOverride(Size);
		Box->SetHeightOverride(Size);
		UImage* Tile = WidgetTree->ConstructWidget<UImage>(UImage::StaticClass());
		Tile->SetBrush(PanelBrush(0.45f));
		Tile->SetRenderOpacity(0.45f);
		Tile->SetVisibility(ESlateVisibility::HitTestInvisible);
		Box->AddChild(Tile);
		Grid->AddChildToUniformGrid(Box, i / Cols, i % Cols);
	}
}

void UNagaraGearScreen::LinkGrid(int32 First, int32 Count, int32 Cols, int32 Left, int32 Right, int32 Up, int32 Down)
{
	auto Go = [this](UNagaraButton* B, EUINavigation Dir, int32 To)
	{
		if (UNagaraButton* T = GetItem(To)) { B->SetNavigationRuleExplicit(Dir, T); }
		else { B->SetNavigationRuleBase(Dir, EUINavigationRule::Stop); }
	};
	for (int32 i = 0; i < Count; ++i)
	{
		UNagaraButton* B = GetItem(First + i);
		if (!B) { continue; }
		const int32 Col = i % Cols;
		Go(B, EUINavigation::Left, Col > 0 ? First + i - 1 : Left);
		Go(B, EUINavigation::Right, Col < Cols - 1 && i + 1 < Count ? First + i + 1 : Right);
		Go(B, EUINavigation::Up, i >= Cols ? First + i - Cols : Up);
		// a short last row: down lands on its last piece
		Go(B, EUINavigation::Down, i + Cols < Count ? First + i + Cols : (i / Cols < (Count - 1) / Cols ? First + Count - 1 : Down));
	}
}

// ======================================================================== pages

TArray<int32> UNagaraGearScreen::BagOrder() const
{
	TArray<int32> Order;
	const UNagaraProfileSave* Profile = GetProfile();
	if (!Profile) { return Order; }
	for (int32 i = 0; i < Profile->Bag.Num(); ++i)
	{
		if (Filter < 0 || int32(Profile->Bag[i].Slot) == Filter) { Order.Add(i); }
	}
	if (bSortByTier)
	{
		Order.StableSort([Profile](int32 A, int32 B)
		{
			const FNagaraGearItem& X = Profile->Bag[A];
			const FNagaraGearItem& Y = Profile->Bag[B];
			return X.Tier != Y.Tier ? X.Tier > Y.Tier : X.ItemLevel > Y.ItemLevel;
		});
	}
	return Order;
}

void UNagaraGearScreen::BuildEquipment()
{
	const UNagaraProfileSave* Profile = GetProfile();
	const UNagaraCombatComponent* Combat = GetCombat();

	// ---- the hero, with the slots around them
	if (!Preview.IsValid()) { Preview = ANagaraHeroPreview::Spawn(Cast<ANagaraCharacter>(GetOwningPlayerPawn())); }
	if (ANagaraHeroPreview* P = Preview.Get())
	{
		FSlateBrush Film;
		Film.SetResourceObject(P->GetPicture());
		Film.ImageSize = FVector2D(507.f, 760.f);
		HeroImage->SetBrush(Film);
		Put(PageHost.Get(), HeroImage.Get(), HAlign_Center, VAlign_Center, FMargin(176.f, 0.f, 0.f, 0.f));   // midway between the slots: a centred slot moves by its whole padding
	}

	// ---- left: what the hero is now
	USizeBox* StatSize = Put(PageHost.Get(), WidgetTree->ConstructWidget<USizeBox>(USizeBox::StaticClass()), HAlign_Left, VAlign_Fill);
	StatSize->SetWidthOverride(320.f);
	UBorder* StatCard = WidgetTree->ConstructWidget<UBorder>(UBorder::StaticClass());
	StatCard->SetBrush(PanelBrush(0.6f));
	StatCard->SetPadding(FMargin(20.f, 22.f));
	StatSize->AddChild(StatCard);
	UVerticalBox* Stats = WidgetTree->ConstructWidget<UVerticalBox>(UVerticalBox::StaticClass());
	StatCard->SetContent(Stats);
	if (Combat)
	{
		auto Meter = [&](const FText& Name, float V, float Max, const FLinearColor& C)
		{
			UHorizontalBox* Line = Put(Stats, WidgetTree->ConstructWidget<UHorizontalBox>(UHorizontalBox::StaticClass()), FMargin(0.f, 0.f, 0.f, 5.f));
			Put(Line, MakeRowText(Name, 13.f, NagaraUI::Gold(), true), FMargin(0.f), VAlign_Center, true);
			UTextBlock* N = MakeRowText(FText::Format(LOCTEXT("OutOf", "{0} / {1}"), FText::AsNumber(FMath::RoundToInt(V)), FText::AsNumber(FMath::RoundToInt(Max))), 15.f, NagaraUI::Parchment());
			N->SetAutoWrapText(false);
			Put(Line, N, FMargin(0.f), VAlign_Center);
			Put(Stats, MakeMeter(278.f, Max > 0.f ? V / Max : 0.f, C), FMargin(0.f, 0.f, 0.f, 14.f), HAlign_Left);
		};
		Meter(LOCTEXT("Vitality", "VITALITY"), Combat->GetHP(), Combat->GetMaxHP(), FLinearColor(0.34f, 0.025f, 0.02f));
		Meter(LOCTEXT("AstraEnergy", "ASTRA"), Combat->GetAstraEnergy(), Combat->GetMaxAstraEnergy(), FLinearColor(0.05f, 0.30f, 0.18f));
		Meter(LOCTEXT("Breath", "BREATH"), Combat->GetBreath(), Combat->GetMaxBreath(), NagaraUI::GoldDim());
	}
	Put(Stats, MakeRule(270.f), FMargin(0.f, 4.f, 0.f, 10.f), HAlign_Left);
	Put(Stats, MakeRowText(LOCTEXT("FromGear", "FROM WORN GEAR"), 13.f, NagaraUI::Gold(), true), FMargin(0.f, 0.f, 0.f, 8.f));
	const FNagaraGearStats Sum = NagaraLoot::SumStats(NagaraProfile::WornList(*Profile), FNagaraLootTuning());
	bool bAny = false;
	for (int32 a = 0; a < NagaraLoot::AffixCountAll; ++a)
	{
		const ENagaraAffix A = ENagaraAffix(a);
		const float V = Sum.Get(A);
		const float D = WornDelta.IsValidIndex(a) ? WornDelta[a] : 0.f;
		if (FMath::IsNearlyZero(V, 0.05f) && FMath::IsNearlyZero(D, 0.05f)) { continue; }
		bAny = true;
		UHorizontalBox* Line = Put(Stats, WidgetTree->ConstructWidget<UHorizontalBox>(UHorizontalBox::StaticClass()), FMargin(0.f, 3.f));
		Put(Line, MakeRowText(FText::FromString(NagaraLoot::AffixName(A)), 12.f, NagaraUI::Parchment()), FMargin(0.f), VAlign_Center, true);
		if (!FMath::IsNearlyZero(D, 0.05f))
		{
			UTextBlock* Change = MakeRowText(StatChange(A, D), 12.f, D > 0.f ? GearBetter() : GearWorse());
			Change->SetAutoWrapText(false);
			Put(Line, Change, FMargin(0.f, 0.f, 10.f, 0.f), VAlign_Center);
		}
		UTextBlock* N = MakeRowText(StatValue(A, V), 14.f, NagaraUI::GoldBright());
		N->SetAutoWrapText(false);
		Put(Line, N, FMargin(0.f), VAlign_Center);
	}
	if (!bAny) { Put(Stats, MakeRowText(LOCTEXT("NoTotals", "Nothing worn yet."), 14.f, NagaraUI::Muted())); }

	// ---- slots: helm, armour, weapon on the left; amulet, ring on the right
	auto Column = [&](EHorizontalAlignment H, const FMargin& Pad)
	{
		UUniformGridPanel* G = Put(PageHost.Get(), WidgetTree->ConstructWidget<UUniformGridPanel>(UUniformGridPanel::StaticClass()), H, VAlign_Center, Pad);
		G->SetSlotPadding(FMargin(0.f, 14.f));
		return G;
	};
	UUniformGridPanel* LeftCol = Column(HAlign_Left, FMargin(352.f, 0.f, 0.f, 0.f));
	UUniformGridPanel* RightCol = Column(HAlign_Right, FMargin(0.f));
	for (int32 i = 0; i < 5; ++i)
	{
		const int32 S = int32(GSlotLayout[i]);
		const FNagaraGearItem W = Profile->Worn.IsValidIndex(S) ? Profile->Worn[S] : FNagaraGearItem();
		AddCell(i < 3 ? LeftCol : RightCol, i < 3 ? i : i - 3, 1, FVector2D(150.f, 150.f), { FRowRef::Worn, S },
			GearPicture(GSlotLayout[i], W.IsValid() ? W.Maker : ENagaraGearMaker::Kingdom), W.IsValid() ? NagaraLoot::TierColour(W.Tier) : NagaraUI::GoldDim(),
			FText::FromString(NagaraLoot::SlotName(GSlotLayout[i])), FText::GetEmpty(), !W.IsValid());
	}
	LinkGrid(0, 3, 1, INDEX_NONE, 3, 2, 0);
	LinkGrid(3, 2, 1, 0, INDEX_NONE, 4, 3);
	GetItem(2)->SetNavigationRuleExplicit(EUINavigation::Right, GetItem(4));
	GetItem(4)->SetNavigationRuleExplicit(EUINavigation::Left, GetItem(2));
}

void UNagaraGearScreen::BuildBag()
{
	const UNagaraProfileSave* Profile = GetProfile();
	const TArray<int32> Order = BagOrder();

	// ---- filters
	UVerticalBox* Side = Put(PageHost.Get(), WidgetTree->ConstructWidget<UVerticalBox>(UVerticalBox::StaticClass()), HAlign_Left, VAlign_Top, FMargin(20.f, 34.f, 0.f, 0.f));
	for (int32 f = -1; f < NagaraLoot::SlotCount; ++f)
	{
		int32 N = 0;
		for (const FNagaraGearItem& I : Profile->Bag) { N += f < 0 || int32(I.Slot) == f ? 1 : 0; }
		const FText Name = f < 0 ? LOCTEXT("FilterAll", "ALL") : FText::FromString(NagaraLoot::SlotName(ENagaraGearSlot(f)));
		const int32 Item = AddItem(Side, ENagaraButtonKind::Rail, FText::Format(LOCTEXT("FilterFmt", "{0}  {1}"), Name, FText::AsNumber(N)), 16.f);
		Rows.Add({ FRowRef::Filter, f });
		if (UNagaraButton* B = GetItem(Item)) { B->SetActive(f == Filter); }
	}
	const int32 NumFilters = NumItems();
	Put(Side, MakeButton(ENagaraButtonKind::Word, bSortByTier ? LOCTEXT("SortTier", "SORT: TIER") : LOCTEXT("SortFound", "SORT: FOUND"), SortId, 13.f),
		FMargin(0.f, 22.f, 0.f, 0.f), HAlign_Left);

	// ---- the bag
	const float Cell = 126.f;
	UVerticalBox* Mid = Put(PageHost.Get(), WidgetTree->ConstructWidget<UVerticalBox>(UVerticalBox::StaticClass()), HAlign_Left, VAlign_Top, FMargin(300.f, 0.f, 0.f, 0.f));
	Put(Mid, MakeRowText(FText::Format(LOCTEXT("BagFmt", "BAG  {0} / {1}"), FText::AsNumber(Profile->Bag.Num()), FText::AsNumber(UNagaraProfileSave::BagSize)), 14.f,
		Profile->Bag.Num() >= UNagaraProfileSave::BagSize ? GearWorse() : NagaraUI::Gold(), true), FMargin(4.f, 0.f, 0.f, 8.f));
	UOverlay* Stack = Put(Mid, WidgetTree->ConstructWidget<UOverlay>(UOverlay::StaticClass()), FMargin(0.f), HAlign_Left);
	UUniformGridPanel* Grid = Put(Stack, WidgetTree->ConstructWidget<UUniformGridPanel>(UUniformGridPanel::StaticClass()), HAlign_Left, VAlign_Top);
	Grid->SetSlotPadding(FMargin(4.f));
	const int32 FirstBag = NumItems();
	for (int32 i = 0; i < Order.Num(); ++i)
	{
		AddGearCell(Grid, i, 5, Cell, { FRowRef::Bag, Order[i] }, Profile->Bag[Order[i]], FText::GetEmpty());
	}
	AddEmptyCells(Grid, Order.Num(), UNagaraProfileSave::BagSize, 5, Cell);
	if (Order.Num() == 0)
	{
		Put(Stack, MakeRowText(Filter < 0 ? LOCTEXT("BagEmpty", "The bag is empty. Raiders drop gear: walk over the light.")
			: LOCTEXT("FilterEmpty", "Nothing in the bag fits this slot."), 16.f, NagaraUI::Parchment()), HAlign_Center, VAlign_Center);
	}

	// ---- potions
	Put(Mid, MakeRowText(LOCTEXT("Potions", "CARRIED"), 14.f, NagaraUI::Gold(), true), FMargin(4.f, 14.f, 0.f, 6.f));
	UUniformGridPanel* Belt = Put(Mid, WidgetTree->ConstructWidget<UUniformGridPanel>(UUniformGridPanel::StaticClass()), FMargin(0.f), HAlign_Left);
	Belt->SetSlotPadding(FMargin(4.f));
	const UNagaraRunSubsystem* Run = GetGameInstance() ? GetGameInstance()->GetSubsystem<UNagaraRunSubsystem>() : nullptr;
	const int32 FirstPotion = NumItems();
	for (int32 i = 0; i < NagaraItems::Count; ++i)
	{
		const int32 N = Run ? Run->GetItemCount(ENagaraItem(i)) : 0;
		const bool bReady = Run && Run->GetSelectedItemSlot() == i;
		AddCell(Belt, i, NagaraItems::Count, FVector2D(108.f, 108.f), { FRowRef::Potion, i }, PotionPicture(i), bReady ? NagaraUI::Emerald() : NagaraUI::GoldDim(),
			bReady ? LOCTEXT("Ready", "READY") : FText::GetEmpty(), FText::AsNumber(N), N == 0);
	}

	const int32 FilterItem = Filter + 1;
	LinkGrid(0, NumFilters, 1, INDEX_NONE, Order.Num() > 0 ? FirstBag : FirstPotion, NumFilters - 1, 0);
	LinkGrid(FirstBag, Order.Num(), 5, FilterItem, INDEX_NONE, INDEX_NONE, FirstPotion);
	LinkGrid(FirstPotion, NagaraItems::Count, NagaraItems::Count, FilterItem, INDEX_NONE, Order.Num() > 0 ? FirstBag + ((Order.Num() - 1) / 5) * 5 : FilterItem, INDEX_NONE);
}

void UNagaraGearScreen::BuildAstras()
{
	const UNagaraCombatComponent* Combat = GetCombat();
	if (!Combat) { return; }
	UVerticalBox* Col = Put(PageHost.Get(), WidgetTree->ConstructWidget<UVerticalBox>(UVerticalBox::StaticClass()), HAlign_Center, VAlign_Top);
	UUniformGridPanel* Cards = Put(Col, WidgetTree->ConstructWidget<UUniformGridPanel>(UUniformGridPanel::StaticClass()), FMargin(0.f), HAlign_Center);
	Cards->SetSlotPadding(FMargin(9.f));
	for (int32 i = 0; i < int32(ENagaraAstraType::Count); ++i)
	{
		const FAstraPage& A = AstraPage(i);
		const bool bReady = int32(Combat->GetSelectedAstra()) == i;
		AddCell(Cards, i, 4, FVector2D(250.f, 372.f), { FRowRef::Astra, i }, NagaraUI::ArtBrush(A.Art), bReady ? NagaraUI::Emerald() : NagaraUI::GoldDim(), A.Name,
			bReady ? LOCTEXT("Ready", "READY") : FText::GetEmpty());
	}

	// ---- boons of this run
	Put(Col, MakeRowText(LOCTEXT("BoonsHdr", "BOONS OF THIS RUN"), 14.f, NagaraUI::Gold(), true), FMargin(10.f, 30.f, 0.f, 8.f));
	UUniformGridPanel* Boons = Put(Col, WidgetTree->ConstructWidget<UUniformGridPanel>(UUniformGridPanel::StaticClass()), FMargin(4.f, 0.f), HAlign_Left);
	Boons->SetSlotPadding(FMargin(5.f));
	static const TCHAR* Marks[] = { TEXT("T_HUD_Sigil_Protector"), TEXT("T_HUD_Sigil_Scout"), TEXT("T_HUD_Sigil_Worker"), TEXT("T_HUD_Sigil_Scholar") };
	const int32 FirstBoon = NumItems();
	const TArray<FNagaraBoonDef>& Pool = NagaraBoonRules::DefaultPool();
	for (int32 b = 0; b < Pool.Num(); ++b)
	{
		const int32 Rank = Combat->GetBoonRank(Pool[b].Id);
		if (Rank <= 0) { continue; }
		AddCell(Boons, NumItems() - FirstBoon, 10, FVector2D(98.f, 98.f), { FRowRef::Boon, b }, NagaraUI::ArtBrush(Marks[FMath::Clamp(int32(Pool[b].Branch), 0, 3)]),
			NagaraUI::Gold(), FText::GetEmpty(), FText::AsNumber(Rank));
	}
	const int32 NumBoons = NumItems() - FirstBoon;
	if (NumBoons == 0) { Put(Col, MakeRowText(LOCTEXT("NoBoons", "None yet."), 15.f, NagaraUI::Muted()), FMargin(10.f, 0.f)); }
	LinkGrid(0, FirstBoon, 4, FirstBoon - 1, 0, INDEX_NONE, NumBoons > 0 ? FirstBoon : INDEX_NONE);
	LinkGrid(FirstBoon, NumBoons, 10, INDEX_NONE, INDEX_NONE, 0, INDEX_NONE);
}

void UNagaraGearScreen::BuildStash()
{
	const UNagaraProfileSave* Profile = GetProfile();
	const float Cell = 78.f;
	auto Half = [&](const FText& Heading, EHorizontalAlignment H)
	{
		UVerticalBox* V = Put(PageHost.Get(), WidgetTree->ConstructWidget<UVerticalBox>(UVerticalBox::StaticClass()), H, VAlign_Top);
		Put(V, MakeRowText(Heading, 14.f, NagaraUI::Gold(), true), FMargin(4.f, 0.f, 0.f, 8.f));
		UUniformGridPanel* G = Put(V, WidgetTree->ConstructWidget<UUniformGridPanel>(UUniformGridPanel::StaticClass()));
		G->SetSlotPadding(FMargin(3.f));
		return G;
	};
	UUniformGridPanel* BagGrid = Half(FText::Format(LOCTEXT("BagFmt", "BAG  {0} / {1}"), FText::AsNumber(Profile->Bag.Num()), FText::AsNumber(UNagaraProfileSave::BagSize)), HAlign_Right);
	const int32 NumBag = Profile->Bag.Num();
	for (int32 b = 0; b < NumBag; ++b) { AddGearCell(BagGrid, b, 4, Cell, { FRowRef::Bag, b }, Profile->Bag[b], FText::GetEmpty()); }
	AddEmptyCells(BagGrid, NumBag, UNagaraProfileSave::BagSize, 4, Cell);

	UUniformGridPanel* StashGrid = Half(FText::Format(LOCTEXT("StashFmt", "STASH  {0} / {1}"), FText::AsNumber(Profile->Stash.Num()), FText::AsNumber(UNagaraProfileSave::StashSize)), HAlign_Left);
	const int32 NumStash = Profile->Stash.Num();
	for (int32 s = 0; s < NumStash; ++s) { AddGearCell(StashGrid, s, 8, Cell, { FRowRef::Stash, s }, Profile->Stash[s], FText::GetEmpty()); }
	AddEmptyCells(StashGrid, NumStash, UNagaraProfileSave::StashSize, 8, Cell);

	LinkGrid(0, NumBag, 4, NumStash > 0 ? NumBag : INDEX_NONE, INDEX_NONE, INDEX_NONE, INDEX_NONE);
	LinkGrid(NumBag, NumStash, 8, INDEX_NONE, NumBag > 0 ? 0 : INDEX_NONE, INDEX_NONE, INDEX_NONE);
}

void UNagaraGearScreen::BuildPick()
{
	const UNagaraProfileSave* Profile = GetProfile();
	const TArray<FNagaraGearItem> Pick = NagaraProfile::DeathPickList(*Profile);
	const int32 NumWorn = NagaraProfile::WornList(*Profile).Num();
	UUniformGridPanel* Grid = Put(PageHost.Get(), WidgetTree->ConstructWidget<UUniformGridPanel>(UUniformGridPanel::StaticClass()), HAlign_Center, VAlign_Top, FMargin(0.f, 20.f));
	Grid->SetSlotPadding(FMargin(5.f));
	for (int32 i = 0; i < Pick.Num(); ++i)
	{
		const int32 Item = AddGearCell(Grid, i, 7, 132.f, { FRowRef::Pick, i }, Pick[i], FText::GetEmpty());
		if (i < NumWorn && GetItem(Item)) { GetItem(Item)->SetLabel(LOCTEXT("WornTag", "WORN")); }
	}
	LinkGrid(0, Pick.Num(), 7, INDEX_NONE, INDEX_NONE, INDEX_NONE, INDEX_NONE);
}

void UNagaraGearScreen::Refresh(const FRowRef* Want)
{
	if (!PageHost || !GetProfile()) { return; }
	RefreshHeader();
	const int32 Keep = FocusIndex;
	ClearItems();
	ForgetButtons(SortId);   // the sort word is rebuilt with the bag
	PageHost->ClearChildren();
	Rows.Reset();
	if (Mode == ENagaraGearMode::Stash) { BuildStash(); }
	else if (Mode == ENagaraGearMode::DeathPick) { BuildPick(); }
	else if (Page == ENagaraGearPage::Bag) { BuildBag(); }
	else if (Page == ENagaraGearPage::Astras) { BuildAstras(); }
	else { BuildEquipment(); }

	const int32 Found = Want ? Rows.IndexOfByKey(*Want) : INDEX_NONE;
	FocusIndex = Found != INDEX_NONE ? Found : FMath::Clamp(Keep, 0, FMath::Max(NumItems() - 1, 0));
	if (NumItems() > 0 && IsActivated())
	{
		SetFocusIndex(FocusIndex);   // shows its card too
	}
	else
	{
		if (IsActivated()) { SetFocus(); }   // nothing to choose: the screen keeps the keys
		ShowDetail(FocusIndex);
	}
}

// ======================================================================== motion

void UNagaraGearScreen::NativeTick(const FGeometry& MyGeometry, float InDeltaTime)
{
	Super::NativeTick(MyGeometry, InDeltaTime);
	if (!PageHost) { return; }
	const bool bCalm = IsReduceMotion();
	const float Dt = FMath::Min(InDeltaTime, 0.1f);
	if (PageTime < 1.f)
	{
		// the page slides in and its cells rise one after another, about 0.3 s in all; input works from the first frame
		PageTime = bCalm ? 1.f : PageTime + Dt;
		const float In = NagaraUI::EaseOutCubic(PageTime / 0.2f);
		PageHost->SetRenderTranslation(FVector2D(48.f * PageDir * (1.f - In), 0.f));
		PageHost->SetRenderOpacity(In);
		for (int32 i = 0; i < NumItems(); ++i)
		{
			if (UNagaraButton* B = GetItem(i)) { B->SetReveal(NagaraUI::EaseOutCubic((PageTime - FMath::Min(0.008f * i, 0.16f)) / 0.16f)); }
		}
	}
	if (DetailTime < 1.f)
	{
		DetailTime = bCalm ? 1.f : DetailTime + Dt;
		const float In = NagaraUI::EaseOutCubic(DetailTime / 0.14f);
		DetailBox->SetRenderOpacity(0.25f + 0.75f * In);
		DetailBox->SetRenderTranslation(FVector2D(0.f, 10.f * (1.f - In)));
	}
	if (Mode == ENagaraGearMode::Gear && Page == ENagaraGearPage::Equipment && Preview.IsValid()) { Preview->Frame(Dt); }

	const ECommonInputType Input = GetInputType();
	if (Input != LastInput && TabKeys.Num() == 2)
	{
		LastInput = Input;
		const bool bPad = Input == ECommonInputType::Gamepad;
		TabKeys[0]->SetText(Input == ECommonInputType::Touch ? FText::GetEmpty() : bPad ? LOCTEXT("KeyLB", "(LB)") : LOCTEXT("KeyQ", "Q"));
		TabKeys[1]->SetText(Input == ECommonInputType::Touch ? FText::GetEmpty() : bPad ? LOCTEXT("KeyRB", "(RB)") : LOCTEXT("KeyE", "E"));
		ShowDetail(FocusIndex);   // its action line names the key
	}
}

FReply UNagaraGearScreen::NativeOnMouseMove(const FGeometry& InGeometry, const FPointerEvent& InMouseEvent)
{
	if (Preview.IsValid() && Page == ENagaraGearPage::Equipment && InMouseEvent.IsMouseButtonDown(EKeys::LeftMouseButton))
	{
		Preview->Turn(-0.4f * InMouseEvent.GetCursorDelta().X);
		return FReply::Handled();
	}
	return Super::NativeOnMouseMove(InGeometry, InMouseEvent);
}

FReply UNagaraGearScreen::NativeOnAnalogValueChanged(const FGeometry& InGeometry, const FAnalogInputEvent& InAnalogEvent)
{
	if (InAnalogEvent.GetKey() == EKeys::Gamepad_RightX && Preview.IsValid())
	{
		const float V = InAnalogEvent.GetAnalogValue();
		Preview->SetSpin(FMath::Abs(V) > 0.2f ? -140.f * V : 0.f);
		return FReply::Handled();
	}
	return Super::NativeOnAnalogValueChanged(InGeometry, InAnalogEvent);
}

// ======================================================================== the card on the right

void UNagaraGearScreen::DetailText(const FText& Text, float Size, const FLinearColor& Colour, float Above, bool bBold)
{
	Put(DetailBox.Get(), MakeRowText(Text, Size, Colour, bBold), FMargin(0.f, Above, 0.f, 0.f));
}

void UNagaraGearScreen::DetailPicture(const FSlateBrush& Picture, const FVector2D& Size, const FLinearColor& Edge)
{
	if (!Picture.GetResourceObject()) { return; }
	UOverlay* O = Put(DetailBox.Get(), WidgetTree->ConstructWidget<UOverlay>(UOverlay::StaticClass()), FMargin(0.f, 0.f, 0.f, 10.f), HAlign_Center);
	auto Layer = [&](FSlateBrush B, const FVector2D& LayerSize)
	{
		UImage* I = WidgetTree->ConstructWidget<UImage>(UImage::StaticClass());
		B.ImageSize = LayerSize;
		I->SetBrush(B);
		Put(O, I, HAlign_Center, VAlign_Center);
	};
	Layer(NagaraUI::SoftBrush(FLinearColor(Edge.R, Edge.G, Edge.B, 0.30f)), FVector2D(Size.X * 1.6f, Size.Y));
	Layer(Picture, Size);
}

void UNagaraGearScreen::DetailStat(ENagaraAffix A, float New, float Worn, int32 ItemLevel, bool bCompare)
{
	const float D = New - Worn;
	const bool bChange = bCompare && !FMath::IsNearlyZero(D, 0.05f);
	UHorizontalBox* Line = Put(DetailBox.Get(), WidgetTree->ConstructWidget<UHorizontalBox>(UHorizontalBox::StaticClass()), FMargin(0.f, 7.f, 0.f, 3.f));
	Put(Line, MakeRowText(FText::FromString(NagaraLoot::AffixName(A)), 13.f, New > 0.f ? NagaraUI::Parchment() : NagaraUI::Muted()), FMargin(0.f), VAlign_Center, true);
	if (bChange)
	{
		UTextBlock* C = MakeRowText(StatChange(A, D), 13.f, D > 0.f ? GearBetter() : GearWorse());
		C->SetAutoWrapText(false);
		Put(Line, C, FMargin(0.f, 0.f, 12.f, 0.f), VAlign_Center);
	}
	UTextBlock* N = MakeRowText(New > 0.f ? StatValue(A, New) : LOCTEXT("NoStat", "-"), 16.f, NagaraUI::GoldBright());
	N->SetAutoWrapText(false);
	Put(Line, N, FMargin(0.f), VAlign_Center);

	// the bar: what both give in gold, then the gain in green or the loss in red
	const float Width = DetailWidth - 52.f;
	const float Top = FMath::Max3(float(NagaraLoot::AffixRange(A, ItemLevel, FNagaraLootTuning()).Y), New, Worn);
	UOverlay* Bar = Put(DetailBox.Get(), WidgetTree->ConstructWidget<UOverlay>(UOverlay::StaticClass()), FMargin(0.f), HAlign_Left);
	Put(Bar, MakeMeter(Width, bChange ? FMath::Max(New, Worn) / Top : 0.f, D > 0.f ? GearBetter() : GearWorse()), HAlign_Left, VAlign_Center);
	UImage* Both = WidgetTree->ConstructWidget<UImage>(UImage::StaticClass());
	Both->SetBrush(NagaraUI::SolidBrush(NagaraUI::Gold(), FVector2D(FMath::Max(1.f, Width * (bCompare ? FMath::Min(New, Worn) : New) / Top), 4.f)));
	Put(Bar, Both, HAlign_Left, VAlign_Center);
}

void UNagaraGearScreen::DetailAction(const FText& What)
{
	Put(DetailBox.Get(), MakeRule(380.f), FMargin(0.f, 16.f, 0.f, 8.f), HAlign_Center);
	const ECommonInputType Input = GetInputType();
	const FText Key = Input == ECommonInputType::Gamepad ? LOCTEXT("ActPad", "(A)") : Input == ECommonInputType::Touch ? LOCTEXT("ActTouch", "Tap") : LOCTEXT("ActKey", "Enter");
	UTextBlock* T = MakeRowText(FText::Format(LOCTEXT("ActFmt", "{0}   {1}"), Key, What), 16.f, NagaraUI::EmeraldBright(), true);
	T->SetJustification(ETextJustify::Center);
	Put(DetailBox.Get(), T);
}

void UNagaraGearScreen::ShowDetail(int32 Index)
{
	const UNagaraProfileSave* Profile = GetProfile();
	if (!DetailBox || !Profile) { return; }
	DetailBox->ClearChildren();
	DetailTime = 0.f;
	const FRowRef Row = Rows.IsValidIndex(Index) ? Rows[Index] : FRowRef{ FRowRef::Filter, -1 };
	const UNagaraCombatComponent* Combat = GetCombat();
	const bool bPad = GetInputType() == ECommonInputType::Gamepad;

	if (Row.List == FRowRef::Potion)
	{
		const UNagaraRunSubsystem* Run = GetGameInstance()->GetSubsystem<UNagaraRunSubsystem>();
		const ENagaraItem Item = ENagaraItem(Row.Index);
		DetailPicture(PotionPicture(Row.Index), FVector2D(170.f, 170.f), NagaraUI::Gold());
		DetailText(FText::FromString(NagaraItems::Name(Item)), 22.f, NagaraUI::GoldBright(), 0.f, true);
		DetailText(FText::Format(LOCTEXT("CarriedFmt", "CARRIED  {0}"), FText::AsNumber(Run ? Run->GetItemCount(Item) : 0)), 12.f, NagaraUI::Muted(), 4.f, true);
		DetailText(FText::FromString(NagaraItems::Effect(Item)), 16.f, NagaraUI::Parchment(), 16.f);
		if (Run && Run->GetSelectedItemSlot() == Row.Index)
		{
			DetailText(bPad ? LOCTEXT("PotionReadyPad", "Ready. The right trigger uses it.") : LOCTEXT("PotionReady", "Ready. G uses it."), 15.f, NagaraUI::Emerald(), 16.f);
		}
		else { DetailAction(LOCTEXT("MakeReady", "MAKE READY")); }
		return;
	}
	if (Row.List == FRowRef::Boon)
	{
		const TArray<FNagaraBoonDef>& Pool = NagaraBoonRules::DefaultPool();
		if (!Pool.IsValidIndex(Row.Index) || !Combat) { return; }
		const FNagaraBoonDef& B = Pool[Row.Index];
		DetailText(B.Title, 22.f, NagaraUI::GoldBright(), 0.f, true);
		DetailText(B.TagLine, 12.f, NagaraUI::Muted(), 4.f, true);
		DetailText(FText::Format(LOCTEXT("RankFmt", "RANK {0} OF {1}"), FText::AsNumber(Combat->GetBoonRank(B.Id)), FText::AsNumber(B.MaxRank)), 14.f, NagaraUI::Gold(), 14.f, true);
		DetailText(B.Description, 16.f, NagaraUI::Parchment(), 10.f);
		DetailText(LOCTEXT("BoonLost", "Lost when you fall."), 14.f, NagaraUI::Muted(), 16.f);
		return;
	}
	if (Row.List == FRowRef::Astra)
	{
		const FNagaraAstraSpec* Spec = Combat ? Combat->FindAstraSpec(ENagaraAstraType(Row.Index)) : nullptr;
		if (!Spec) { return; }
		const FAstraPage& A = AstraPage(Row.Index);
		DetailText(A.Name, 24.f, NagaraUI::GoldBright(), 0.f, true);
		DetailText(FText::Format(LOCTEXT("AstraLevel", "LEVEL {0} OF 3"), FText::AsNumber(Spec->Level)), 13.f, NagaraUI::Emerald(), 4.f, true);
		DetailText(A.Text, 17.f, NagaraUI::Parchment(), 18.f);
		Put(DetailBox.Get(), MakeRule(380.f), FMargin(0.f, 18.f, 0.f, 8.f), HAlign_Center);
		auto Line = [&](const FText& Name, float V, float Of, const FText& Value)
		{
			UHorizontalBox* L = Put(DetailBox.Get(), WidgetTree->ConstructWidget<UHorizontalBox>(UHorizontalBox::StaticClass()), FMargin(0.f, 9.f, 0.f, 4.f));
			Put(L, MakeRowText(Name, 14.f, NagaraUI::Parchment()), FMargin(0.f), VAlign_Center, true);
			UTextBlock* N = MakeRowText(Value, 16.f, NagaraUI::GoldBright());
			N->SetAutoWrapText(false);
			Put(L, N, FMargin(0.f), VAlign_Center);
			Put(DetailBox.Get(), MakeMeter(DetailWidth - 52.f, V / Of, NagaraUI::Gold()), FMargin(0.f), HAlign_Left);
		};
		Line(LOCTEXT("AstraCost", "ENERGY"), Spec->EnergyCost, 100.f, FText::AsNumber(FMath::RoundToInt(Spec->EnergyCost)));
		Line(LOCTEXT("AstraWait", "RECHARGE"), Spec->Cooldown, 30.f, FText::Format(LOCTEXT("SecondsFmt", "{0} S"), FText::AsNumber(FMath::RoundToInt(Spec->Cooldown))));
		Line(LOCTEXT("AstraHit", "DAMAGE"), Spec->Damage, 60.f, FText::AsNumber(FMath::RoundToInt(Spec->Damage)));
		Line(LOCTEXT("AstraPoise", "POSTURE DAMAGE"), Spec->PoiseDamage, 100.f, FText::AsNumber(FMath::RoundToInt(Spec->PoiseDamage)));
		const float Bonus = NagaraLoot::SumStats(NagaraProfile::WornList(*Profile), FNagaraLootTuning()).Get(ENagaraAffix::AstraDamage);
		if (Bonus > 0.05f) { DetailText(FText::Format(LOCTEXT("AstraGear", "Worn gear: {0} damage."), StatValue(ENagaraAffix::AstraDamage, Bonus)), 14.f, GearBetter(), 14.f); }
		if (int32(Combat->GetSelectedAstra()) == Row.Index) { DetailText(LOCTEXT("AstraReady", "Ready to cast."), 15.f, NagaraUI::Emerald(), 16.f); }
		else { DetailAction(LOCTEXT("MakeReady", "MAKE READY")); }
		return;
	}

	// ---- a piece of gear, or an empty slot
	const FNagaraGearItem I = RowItem(Row);
	int32 Fits = 0;
	for (const FNagaraGearItem& B : Profile->Bag) { Fits += int32(B.Slot) == Row.Index ? 1 : 0; }
	if (!I.IsValid())
	{
		const bool bSlot = Row.Index >= 0 && Row.Index < NagaraLoot::SlotCount && (Row.List == FRowRef::Worn || Row.List == FRowRef::Filter);
		DetailText(bSlot ? FText::FromString(NagaraLoot::SlotName(ENagaraGearSlot(Row.Index))) : LOCTEXT("BagWord", "BAG"), 22.f, NagaraUI::GoldBright(), 0.f, true);
		DetailText(bSlot ? LOCTEXT("NothingWorn", "Nothing worn here.") : LOCTEXT("PickOne", "Choose a piece to see it against what you wear."), 16.f, NagaraUI::Muted(), 12.f);
		if (bSlot && Row.List == FRowRef::Worn)
		{
			DetailText(FText::Format(LOCTEXT("FitsFmt", "Pieces in the bag that fit: {0}"), FText::AsNumber(Fits)), 16.f, NagaraUI::Parchment(), 8.f);
			if (Fits > 0) { DetailAction(LOCTEXT("ChoosePiece", "CHOOSE A PIECE")); }
		}
		return;
	}
	const int32 S = FMath::Clamp(int32(I.Slot), 0, NagaraLoot::SlotCount - 1);
	const FNagaraGearItem Worn = Profile->Worn.IsValidIndex(S) ? Profile->Worn[S] : FNagaraGearItem();
	const FLinearColor Tier = NagaraLoot::TierColour(I.Tier);
	// item, affix and legendary words come from NagaraLoot as plain strings (localising them is owed: OpenChecks C86)
	DetailPicture(GearPicture(I.Slot, I.Maker), FVector2D(190.f, 190.f), Tier);
	DetailText(FText::FromString(I.Legendary != ENagaraLegendary::None ? FString(NagaraLoot::LegendaryName(I.Legendary)) : NagaraLoot::ItemName(I)), 22.f, Tier, 0.f, true);
	DetailText(FText::Format(LOCTEXT("ItemLevel", "{0} {1}   LEVEL {2}   {3}"), FText::FromString(NagaraLoot::TierName(I.Tier)), FText::FromString(NagaraLoot::SlotName(I.Slot)),
		FText::AsNumber(I.ItemLevel), FText::FromString(NagaraLoot::MakerName(I.Maker))), 12.f, NagaraUI::Muted(), 3.f, true);
	if (const FString Story = NagaraLoot::StoryLine(I); !Story.IsEmpty()) { DetailText(FText::FromString(Story), 15.f, NagaraUI::Parchment(), 8.f); }
	Put(DetailBox.Get(), MakeRule(380.f), FMargin(0.f, 8.f, 0.f, 2.f), HAlign_Center);

	const bool bIsWorn = Worn.IsValid() && Worn.Id == I.Id;
	const bool bCompare = !bIsWorn && Mode != ENagaraGearMode::DeathPick;
	const TArray<float> New = NagaraLoot::ItemStats(I);
	const TArray<float> Old = NagaraLoot::ItemStats(bCompare ? Worn : FNagaraGearItem());
	for (int32 a = 0; a < NagaraLoot::AffixCountAll; ++a)
	{
		if (New[a] > 0.05f || Old[a] > 0.05f) { DetailStat(ENagaraAffix(a), New[a], Old[a], I.ItemLevel, bCompare); }
	}
	if (I.Legendary != ENagaraLegendary::None) { DetailText(FText::FromString(NagaraLoot::LegendaryText(I.Legendary)), 15.f, Tier, 12.f); }
	if (I.Tier == ENagaraGearTier::Set && I.SetId >= 0)
	{
		// set names are PLACEHOLDER (Docs/Decisions.md): the bonuses come with loot task 6
		DetailText(FText::Format(LOCTEXT("SetPiece", "SET: {0}, PIECE {1} OF {2}"), I.SetId == 0 ? LOCTEXT("SetGuardian", "GUARDIAN")
			: LOCTEXT("SetWeaver", "ASTRA-WEAVER"), FText::AsNumber(I.SetPiece + 1), FText::AsNumber(NagaraLoot::PiecesPerSet)), 13.f, Tier, 12.f, true);
	}
	if (bCompare)
	{
		DetailText(Worn.IsValid() ? FText::Format(LOCTEXT("AgainstWorn", "Against the worn {0}."), FText::FromString(NagaraLoot::ItemName(Worn).ToLower()))
			: LOCTEXT("SlotEmpty", "That slot is empty."), 13.f, NagaraUI::Muted(), 12.f);
	}
	if (Mode == ENagaraGearMode::DeathPick) { DetailAction(LOCTEXT("ActKeep", "KEEP THIS ONE")); }
	else if (Row.List == FRowRef::Stash) { DetailAction(LOCTEXT("ActTake", "TAKE INTO THE BAG")); }
	else if (Mode == ENagaraGearMode::Stash) { DetailAction(LOCTEXT("ActStore", "PUT IN THE STASH")); }
	else if (Row.List == FRowRef::Bag) { DetailAction(LOCTEXT("ActWear", "WEAR")); }
	else if (Row.List == FRowRef::Worn && Fits > 0) { DetailAction(FText::Format(LOCTEXT("ActChange", "CHANGE  ({0} IN THE BAG)"), FText::AsNumber(Fits))); }
}

// ======================================================================== input

FNagaraGearItem UNagaraGearScreen::RowItem(const FRowRef& Row) const
{
	const UNagaraProfileSave* Profile = GetProfile();
	if (!Profile) { return FNagaraGearItem(); }
	if (Row.List == FRowRef::Stash) { return Profile->Stash.IsValidIndex(Row.Index) ? Profile->Stash[Row.Index] : FNagaraGearItem(); }
	if (Row.List == FRowRef::Worn || Row.List == FRowRef::Filter)   // a filter shows what is worn in its slot
	{
		return Profile->Worn.IsValidIndex(Row.Index) ? Profile->Worn[Row.Index] : FNagaraGearItem();
	}
	if (Row.List == FRowRef::Pick)
	{
		const TArray<FNagaraGearItem> Pick = NagaraProfile::DeathPickList(*Profile);
		return Pick.IsValidIndex(Row.Index) ? Pick[Row.Index] : FNagaraGearItem();
	}
	return Profile->Bag.IsValidIndex(Row.Index) ? Profile->Bag[Row.Index] : FNagaraGearItem();
}

void UNagaraGearScreen::OnFocusChanged(int32 NewIndex)
{
	ShowDetail(NewIndex);
}

void UNagaraGearScreen::OnActivateItem(int32 Index)
{
	if (!Rows.IsValidIndex(Index)) { return; }
	const FRowRef Row = Rows[Index];
	switch (Row.List)
	{
	case FRowRef::Stash:
		UnstashItem(Row.Index);
		break;
	case FRowRef::Pick:
		if (GetScreenTime() >= DeathPickLockSeconds) { KeepDeathPick(Row.Index); }   // mash-lock (the check calls KeepDeathPick itself)
		break;
	case FRowRef::Worn:
	{
		// the bag, on the pieces that fit this slot
		Filter = FromSlot = Row.Index;
		SetPage(ENagaraGearPage::Bag);
		break;
	}
	case FRowRef::Filter:
		Filter = Row.Index;
		FromSlot = -1;
		Refresh(&Row);
		break;
	case FRowRef::Potion:
		if (UNagaraRunSubsystem* Run = GetGameInstance()->GetSubsystem<UNagaraRunSubsystem>())
		{
			for (int32 i = 0; i < NagaraItems::Count && Run->GetSelectedItemSlot() != Row.Index; ++i) { Run->CycleItemSlot(1); }
			Refresh(&Row);
		}
		break;
	case FRowRef::Astra:
		if (UNagaraCombatComponent* Combat = GetCombat())
		{
			Combat->SelectAstra(ENagaraAstraType(Row.Index));
			Refresh(&Row);
		}
		break;
	case FRowRef::Boon:
		break;
	default:
		if (Mode == ENagaraGearMode::Stash) { StashBagItem(Row.Index); break; }
		{
			const int32 Back = FromSlot;
			if (!EquipBagItem(Row.Index)) { break; }
			int32 Flashed = Index;
			if (Back >= 0)
			{
				const FRowRef Want{ FRowRef::Worn, Back };   // back to the hero, on the slot that changed
				SetPage(ENagaraGearPage::Equipment, &Want);
				Flashed = Rows.IndexOfByKey(Want);
			}
			if (UNagaraButton* B = GetItem(Flashed)) { B->Flash(); }
		}
		break;
	}
}

void UNagaraGearScreen::OnButtonClicked(int32 Id)
{
	if (Id >= TabId && Id < TabId + int32(ENagaraGearPage::Count)) { ShowPage(ENagaraGearPage(Id - TabId)); }
	else if (Id == SortId) { HandleExtraKey(EKeys::X); }
}

bool UNagaraGearScreen::EquipBagItem(int32 BagIndex)
{
	UNagaraProfileSave* Profile = GetProfile();
	if (Mode != ENagaraGearMode::Gear || !Profile) { return false; }
	const FNagaraGearStats Before = NagaraLoot::SumStats(NagaraProfile::WornList(*Profile), FNagaraLootTuning());
	if (!NagaraProfile::Equip(*Profile, BagIndex)) { return false; }
	const FNagaraGearStats After = NagaraLoot::SumStats(NagaraProfile::WornList(*Profile), FNagaraLootTuning());
	WornDelta.SetNum(NagaraLoot::AffixCountAll);
	for (int32 a = 0; a < WornDelta.Num(); ++a) { WornDelta[a] = After.Get(ENagaraAffix(a)) - Before.Get(ENagaraAffix(a)); }
	SaveProfile();
	if (UNagaraCombatComponent* Combat = GetCombat()) { Combat->RefreshWornGear(); }
	Notice = FText::GetEmpty();
	Refresh();
	return true;
}

bool UNagaraGearScreen::StashBagItem(int32 BagIndex)
{
	UNagaraProfileSave* Profile = GetProfile();
	if (Mode != ENagaraGearMode::Stash || !Profile) { return false; }
	const bool bMoved = NagaraProfile::MoveToStash(*Profile, BagIndex);
	Notice = bMoved ? FText::GetEmpty() : LOCTEXT("StashFull", "THE STASH IS FULL");
	if (bMoved) { SaveProfile(); }
	Refresh();
	return bMoved;
}

bool UNagaraGearScreen::UnstashItem(int32 StashIndex)
{
	UNagaraProfileSave* Profile = GetProfile();
	if (Mode != ENagaraGearMode::Stash || !Profile) { return false; }
	const bool bMoved = NagaraProfile::MoveToBag(*Profile, StashIndex);
	Notice = bMoved ? FText::GetEmpty() : LOCTEXT("BagFull", "THE BAG IS FULL");
	if (bMoved) { SaveProfile(); }
	// stay in the stash, where the piece was taken from
	const FRowRef Want{ FRowRef::Stash, FMath::Min(StashIndex, Profile->Stash.Num() - 1) };
	Refresh(&Want);
	return bMoved;
}

bool UNagaraGearScreen::KeepDeathPick(int32 PickIndex)
{
	UNagaraProfileSave* Profile = GetProfile();
	if (Mode != ENagaraGearMode::DeathPick || !Profile) { return false; }
	const FNagaraGearItem Kept = NagaraProfile::KeepOnDeath(*Profile, PickIndex);
	if (!Kept.IsValid()) { return false; }
	SaveProfile();
	UE_LOG(LogNagaraGear, Display, TEXT("NAGARA_LOOT kept on death: %s (id %d); stash %d, bag %d"), *NagaraLoot::ItemName(Kept), Kept.Id,
		Profile->Stash.Num(), Profile->Bag.Num());
	CloseScreen();
	if (APawn* Pawn = GetOwningPlayerPawn())
	{
		if (ANagaraCharacter* Hero = Cast<ANagaraCharacter>(Pawn))
		{
			if (UNagaraCombatComponent* Combat = Hero->GetCombat()) { Combat->RefreshWornGear(); }
		}
	}
	return true;
}

bool UNagaraGearScreen::HandleExtraKey(const FKey& Key)
{
	if (Mode != ENagaraGearMode::Gear) { return false; }
	if (Key == EKeys::I)
	{
		CloseScreen();
		return true;
	}
	const int32 Pages = int32(ENagaraGearPage::Count);
	if (Key == EKeys::Q || Key == EKeys::Gamepad_LeftShoulder)
	{
		ShowPage(ENagaraGearPage((int32(Page) + Pages - 1) % Pages));
		return true;
	}
	if (Key == EKeys::E || Key == EKeys::Gamepad_RightShoulder)
	{
		ShowPage(ENagaraGearPage((int32(Page) + 1) % Pages));
		return true;
	}
	if (Page == ENagaraGearPage::Bag && (Key == EKeys::X || Key == EKeys::Gamepad_FaceButton_Left))
	{
		const FRowRef Keep = Rows.IsValidIndex(FocusIndex) ? Rows[FocusIndex] : FRowRef();
		bSortByTier = !bSortByTier;
		Refresh(&Keep);   // the same piece stays chosen
		return true;
	}
	return false;
}

FText UNagaraGearScreen::GetPromptText(ECommonInputType InputType) const
{
	const bool bPad = InputType == ECommonInputType::Gamepad;
	const bool bTouch = InputType == ECommonInputType::Touch;
	if (Mode == ENagaraGearMode::Stash)
	{
		if (bTouch) { return LOCTEXT("StashTouch", "Tap a piece to move it across"); }
		return bPad ? LOCTEXT("StashPad", "(A) Move across     (B) Back") : LOCTEXT("StashKeys", "Enter  Move across     Esc  Back");
	}
	if (Mode == ENagaraGearMode::DeathPick)
	{
		if (bTouch) { return LOCTEXT("PickTouch", "Tap the piece to keep"); }
		return bPad ? LOCTEXT("PickPad", "(A) Keep this piece") : LOCTEXT("PickKeys", "Enter  Keep this piece");
	}
	if (Page == ENagaraGearPage::Bag)
	{
		if (bTouch) { return LOCTEXT("GearTouch", "Tap a piece to wear it"); }
		return bPad ? LOCTEXT("BagPad", "(A) Wear     (X) Sort     (LB) (RB) Pages     (B) Back")
			: LOCTEXT("BagKeys", "Enter  Wear     X  Sort     Q  E  Pages     Esc  Back");
	}
	if (Page == ENagaraGearPage::Astras)
	{
		if (bTouch) { return LOCTEXT("AstraTouch", "Tap an Astra to make it ready"); }
		return bPad ? LOCTEXT("AstraPad", "(A) Make ready     (LB) (RB) Pages     (B) Back")
			: LOCTEXT("AstraKeys", "Enter  Make ready     Q  E  Pages     Esc  Back");
	}
	if (bTouch) { return LOCTEXT("EquipTouch", "Tap a slot to change it"); }
	return bPad ? LOCTEXT("EquipPad", "(A) Change     Right stick  Turn     (LB) (RB) Pages     (B) Back")
		: LOCTEXT("EquipKeys", "Enter  Change     Drag  Turn     Q  E  Pages     I / Esc  Back");
}

#undef LOCTEXT_NAMESPACE
