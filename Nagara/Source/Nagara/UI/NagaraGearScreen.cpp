// NAGARA - the gear screen (see NagaraGearScreen.h).

#include "NagaraGearScreen.h"
#include "NagaraCharacter.h"
#include "NagaraCombatComponent.h"
#include "NagaraProfileSave.h"
#include "NagaraUIManager.h"
#include "NagaraUIStyle.h"
#include "Blueprint/WidgetTree.h"
#include "Components/Border.h"
#include "Components/HorizontalBox.h"
#include "Components/HorizontalBoxSlot.h"
#include "Components/Overlay.h"
#include "Components/OverlaySlot.h"
#include "Components/SafeZone.h"
#include "Components/ScrollBox.h"
#include "Components/SizeBox.h"
#include "Components/TextBlock.h"
#include "Components/VerticalBox.h"
#include "Components/VerticalBoxSlot.h"
#include "Engine/GameInstance.h"
#include "GameFramework/PlayerController.h"
#include "Kismet/GameplayStatics.h"

#define LOCTEXT_NAMESPACE "NagaraGear"

DEFINE_LOG_CATEGORY_STATIC(LogNagaraGear, Log, All);

namespace
{
	/** Detail card lines (main stats, affixes, power, set, comparison) */
	constexpr int32 GearDetailLines = 16;
	/** Better / worse in the comparison: soft green and soft red (the words BETTER / WORSE carry it too, not colour alone) */
	FLinearColor GearBetter() { return FLinearColor(0.55f, 0.92f, 0.55f); }
	FLinearColor GearWorse() { return FLinearColor(0.95f, 0.45f, 0.38f); }
	/** Tier marks before each row: shape, not colour alone (Common .. Set) */
	const TCHAR* GearMark(ENagaraGearTier T)
	{
		static const TCHAR* Marks[] = { TEXT("o"), TEXT("+"), TEXT("*"), TEXT("#"), TEXT("@") };
		return Marks[FMath::Clamp(int32(T), 0, 4)];
	}

	TWeakObjectPtr<UNagaraGearScreen> GOpenGearScreen;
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
		static_cast<UNagaraGearScreen&>(S).Mode = InMode;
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

UTextBlock* UNagaraGearScreen::MakeRowText(const FText& Text, float Size, const FLinearColor& Colour)
{
	UTextBlock* T = WidgetTree->ConstructWidget<UTextBlock>(UTextBlock::StaticClass());
	T->SetText(Text);
	T->SetAutoWrapText(true);
	T->SetFont(NagaraUI::Font(Size, true, GetTextScale()));
	T->SetColorAndOpacity(FSlateColor(Colour));
	return T;
}

void UNagaraGearScreen::BuildTree()
{
	UOverlay* Root = WidgetTree->ConstructWidget<UOverlay>(UOverlay::StaticClass());
	WidgetTree->RootWidget = Root;

	UBorder* Bg = WidgetTree->ConstructWidget<UBorder>(UBorder::StaticClass());
	Bg->SetBrushColor(NagaraUI::Obsidian(0.88f));
	if (UOverlaySlot* S = Root->AddChildToOverlay(Bg)) { S->SetHorizontalAlignment(HAlign_Fill); S->SetVerticalAlignment(VAlign_Fill); }

	USafeZone* Safe = WidgetTree->ConstructWidget<USafeZone>(USafeZone::StaticClass());
	if (UOverlaySlot* S = Root->AddChildToOverlay(Safe)) { S->SetHorizontalAlignment(HAlign_Fill); S->SetVerticalAlignment(VAlign_Fill); }

	UVerticalBox* Main = WidgetTree->ConstructWidget<UVerticalBox>(UVerticalBox::StaticClass());
	Safe->AddChild(Main);

	TitleText = MakeText(FText::GetEmpty(), 34.f, NagaraUI::Gold(), true, 320);
	if (UVerticalBoxSlot* S = Main->AddChildToVerticalBox(TitleText))
	{
		S->SetHorizontalAlignment(HAlign_Center);
		S->SetPadding(FMargin(24.f, 44.f, 24.f, 4.f));
	}
	SubText = MakeText(FText::GetEmpty(), 12.f, NagaraUI::Muted(), true, 120);
	if (UVerticalBoxSlot* S = Main->AddChildToVerticalBox(SubText))
	{
		S->SetHorizontalAlignment(HAlign_Center);
		S->SetPadding(FMargin(24.f, 0.f, 24.f, 22.f));
	}

	UHorizontalBox* Cols = WidgetTree->ConstructWidget<UHorizontalBox>(UHorizontalBox::StaticClass());
	if (UVerticalBoxSlot* S = Main->AddChildToVerticalBox(Cols))
	{
		S->SetHorizontalAlignment(HAlign_Center);
		S->SetSize(FSlateChildSize(ESlateSizeRule::Fill));
	}

	auto MakeCard = [&](float Width, UWidget*& OutCard) -> UVerticalBox*
	{
		USizeBox* Size = WidgetTree->ConstructWidget<USizeBox>(USizeBox::StaticClass());
		Size->SetWidthOverride(Width);
		Size->SetHeightOverride(470.f);
		if (UHorizontalBoxSlot* S = Cols->AddChildToHorizontalBox(Size)) { S->SetPadding(FMargin(10.f, 0.f)); }
		UBorder* Frame = WidgetTree->ConstructWidget<UBorder>(UBorder::StaticClass());
		Frame->SetBrushColor(NagaraUI::Charcoal(0.96f));
		Frame->SetPadding(FMargin(18.f, 16.f));
		Size->AddChild(Frame);
		UVerticalBox* Col = WidgetTree->ConstructWidget<UVerticalBox>(UVerticalBox::StaticClass());
		Frame->SetContent(Col);
		OutCard = Size;
		return Col;
	};
	auto MakeList = [&](UVerticalBox* Card, UTextBlock*& OutHeading, UScrollBox*& OutScroll, UVerticalBox*& OutList)
	{
		OutHeading = MakeText(FText::GetEmpty(), 15.f, NagaraUI::GoldDim(), true, 200);
		if (UVerticalBoxSlot* S = Card->AddChildToVerticalBox(OutHeading)) { S->SetPadding(FMargin(0.f, 0.f, 0.f, 10.f)); }
		OutScroll = WidgetTree->ConstructWidget<UScrollBox>(UScrollBox::StaticClass());
		OutScroll->SetScrollbarThickness(FVector2D(6.f, 6.f));
		if (UVerticalBoxSlot* S = Card->AddChildToVerticalBox(OutScroll)) { S->SetSize(FSlateChildSize(ESlateSizeRule::Fill)); }
		OutList = WidgetTree->ConstructWidget<UVerticalBox>(UVerticalBox::StaticClass());
		OutScroll->AddChild(OutList);
	};

	// ---- left card: what is worn (gear mode) or the stash (stash mode); hidden for the death pick
	UWidget* Card = nullptr;
	UVerticalBox* LeftCol = MakeCard(350.f, Card);
	LeftCard = Card;
	UVerticalBox* Worn = WidgetTree->ConstructWidget<UVerticalBox>(UVerticalBox::StaticClass());
	LeftCol->AddChildToVerticalBox(Worn);
	WornBox = Worn;
	if (UVerticalBoxSlot* S = Worn->AddChildToVerticalBox(MakeText(LOCTEXT("Worn", "WORN"), 15.f, NagaraUI::GoldDim(), true, 200)))
	{
		S->SetPadding(FMargin(0.f, 0.f, 0.f, 10.f));
	}
	WornNames.Reset();
	for (int32 s = 0; s < NagaraLoot::SlotCount; ++s)
	{
		if (UVerticalBoxSlot* S = Worn->AddChildToVerticalBox(MakeText(FText::FromString(NagaraLoot::SlotName(ENagaraGearSlot(s))), 11.f,
			NagaraUI::Muted(), true, 160)))
		{
			S->SetPadding(FMargin(0.f, 6.f, 0.f, 0.f));
		}
		UTextBlock* Name = MakeText(FText::GetEmpty(), 15.f, NagaraUI::Parchment(), true);
		Worn->AddChildToVerticalBox(Name);
		WornNames.Add(Name);
	}
	if (UVerticalBoxSlot* S = Worn->AddChildToVerticalBox(MakeText(LOCTEXT("Totals", "ALL WORN GEAR"), 11.f, NagaraUI::GoldDim(), true, 160)))
	{
		S->SetPadding(FMargin(0.f, 18.f, 0.f, 4.f));
	}
	TotalText = MakeText(FText::GetEmpty(), 13.f, NagaraUI::Parchment());
	TotalText->SetAutoWrapText(true);
	Worn->AddChildToVerticalBox(TotalText);

	UVerticalBox* Stash = WidgetTree->ConstructWidget<UVerticalBox>(UVerticalBox::StaticClass());
	if (UVerticalBoxSlot* S = LeftCol->AddChildToVerticalBox(Stash)) { S->SetSize(FSlateChildSize(ESlateSizeRule::Fill)); }
	StashBox = Stash;
	{
		UTextBlock* H = nullptr; UScrollBox* Sc = nullptr; UVerticalBox* L = nullptr;
		MakeList(Stash, H, Sc, L);
		StashHeading = H; StashScroll = Sc; StashList = L;
	}

	// ---- middle card: the bag (or the death pick list)
	UVerticalBox* BagCol = MakeCard(380.f, Card);
	{
		UTextBlock* H = nullptr; UScrollBox* Sc = nullptr; UVerticalBox* L = nullptr;
		MakeList(BagCol, H, Sc, L);
		BagHeading = H; BagScroll = Sc; BagList = L;
	}

	// ---- right card: the focused piece (against the worn one)
	UVerticalBox* DetailCol = MakeCard(430.f, Card);
	DetailName = MakeText(FText::GetEmpty(), 20.f, NagaraUI::Parchment(), true);
	DetailName->SetAutoWrapText(true);
	DetailCol->AddChildToVerticalBox(DetailName);
	DetailSub = MakeText(FText::GetEmpty(), 12.f, NagaraUI::Muted(), true, 100);
	if (UVerticalBoxSlot* S = DetailCol->AddChildToVerticalBox(DetailSub)) { S->SetPadding(FMargin(0.f, 2.f, 0.f, 12.f)); }
	DetailLines.Reset();
	for (int32 i = 0; i < GearDetailLines; ++i)
	{
		UTextBlock* L = MakeText(FText::GetEmpty(), 14.f, NagaraUI::Parchment());
		L->SetAutoWrapText(true);
		if (UVerticalBoxSlot* S = DetailCol->AddChildToVerticalBox(L)) { S->SetPadding(FMargin(0.f, 1.f)); }
		DetailLines.Add(L);
	}

	PromptText = MakeText(FText::GetEmpty(), 15.f, NagaraUI::Muted());
	if (UVerticalBoxSlot* S = Main->AddChildToVerticalBox(PromptText))
	{
		S->SetHorizontalAlignment(HAlign_Center);
		S->SetPadding(FMargin(0.f, 16.f, 0.f, 30.f));
	}
}

void UNagaraGearScreen::OnScreenActivated()
{
	GOpenGearScreen = this;
	Notice = FText::GetEmpty();
	Refresh();
}

void UNagaraGearScreen::NativeOnDeactivated()
{
	if (GOpenGearScreen.Get() == this)
	{
		GOpenGearScreen.Reset();
	}
	Super::NativeOnDeactivated();
}

void UNagaraGearScreen::OnBack()
{
	if (Mode == ENagaraGearMode::DeathPick)
	{
		return;   // a piece must be kept first (both the CommonUI back action and the plain-key fallback land here)
	}
	Super::OnBack();
}

FNagaraGearItem UNagaraGearScreen::RowItem(const FRowRef& Row) const
{
	const UNagaraProfileSave* Profile = GetProfile();
	if (!Profile) { return FNagaraGearItem(); }
	if (Row.List == FRowRef::Stash) { return Profile->Stash.IsValidIndex(Row.Index) ? Profile->Stash[Row.Index] : FNagaraGearItem(); }
	if (Row.List == FRowRef::Pick)
	{
		const TArray<FNagaraGearItem> Pick = NagaraProfile::DeathPickList(*Profile);
		return Pick.IsValidIndex(Row.Index) ? Pick[Row.Index] : FNagaraGearItem();
	}
	return Profile->Bag.IsValidIndex(Row.Index) ? Profile->Bag[Row.Index] : FNagaraGearItem();
}

void UNagaraGearScreen::AddRow(UVerticalBox* List, const FNagaraGearItem& I, const FRowRef& Ref, bool bWorn)
{
	UHorizontalBox* Row = WidgetTree->ConstructWidget<UHorizontalBox>(UHorizontalBox::StaticClass());
	List->AddChildToVerticalBox(Row);
	if (UHorizontalBoxSlot* S = Row->AddChildToHorizontalBox(MakeRowText(FText::FromString(GearMark(I.Tier)), 16.f, NagaraLoot::TierColour(I.Tier))))
	{
		S->SetVerticalAlignment(VAlign_Center);
		S->SetPadding(FMargin(0.f, 0.f, 2.f, 0.f));
	}
	// the list shows tier and slot; the legendary's name and power are on the detail card
	const FText Name = FText::FromString(FString::Printf(TEXT("%s %s"), NagaraLoot::TierName(I.Tier), NagaraLoot::SlotName(I.Slot)));
	const int32 Item = AddItem(Row, ENagaraButtonKind::Word, bWorn ? FText::Format(LOCTEXT("RowWorn", "{0}  (WORN)"), Name) : Name, 16.f);
	if (UNagaraButton* B = GetItem(Item))
	{
		B->SetLabelRestColor(NagaraLoot::TierColour(I.Tier));
		if (UHorizontalBoxSlot* S = Cast<UHorizontalBoxSlot>(B->Slot)) { S->SetVerticalAlignment(VAlign_Center); S->SetPadding(FMargin(4.f, 0.f)); }
	}
	Rows.Add(Ref);
}

void UNagaraGearScreen::Refresh()
{
	const UNagaraProfileSave* Profile = GetProfile();
	if (!BagList || !Profile) { return; }

	// mode: title, line under it, which cards show
	switch (Mode)
	{
	case ENagaraGearMode::Stash:
		TitleText->SetText(LOCTEXT("StashTitle", "STASH"));
		SubText->SetText(LOCTEXT("StashSub", "THE STASH IS SAFE WHEN YOU FALL. WORN AND CARRIED GEAR IS NOT."));
		break;
	case ENagaraGearMode::DeathPick:
		TitleText->SetText(LOCTEXT("PickTitle", "KEEP ONE PIECE"));
		SubText->SetText(LOCTEXT("PickSub", "IT GOES TO THE STASH. EVERYTHING ELSE YOU WORE AND CARRIED IS LOST."));
		break;
	default:
		TitleText->SetText(LOCTEXT("Title", "GEAR"));
		SubText->SetText(LOCTEXT("NotYet", "WORN GEAR DOES NOT CHANGE COMBAT YET (NEXT LOOT STEP)"));
		break;
	}
	if (!Notice.IsEmpty())
	{
		SubText->SetText(Notice);
		SubText->SetColorAndOpacity(FSlateColor(GearWorse()));
	}
	else
	{
		SubText->SetColorAndOpacity(FSlateColor(NagaraUI::Muted()));
	}
	LeftCard->SetVisibility(Mode == ENagaraGearMode::DeathPick ? ESlateVisibility::Collapsed : ESlateVisibility::SelfHitTestInvisible);
	WornBox->SetVisibility(Mode == ENagaraGearMode::Gear ? ESlateVisibility::SelfHitTestInvisible : ESlateVisibility::Collapsed);
	StashBox->SetVisibility(Mode == ENagaraGearMode::Stash ? ESlateVisibility::SelfHitTestInvisible : ESlateVisibility::Collapsed);

	// worn column and totals (gear mode)
	for (int32 s = 0; s < WornNames.Num(); ++s)
	{
		const FNagaraGearItem* W = Profile->Worn.IsValidIndex(s) && Profile->Worn[s].IsValid() ? &Profile->Worn[s] : nullptr;
		WornNames[s]->SetText(W ? FText::FromString(NagaraLoot::ItemName(*W)) : LOCTEXT("EmptySlot", "-  empty  -"));
		WornNames[s]->SetColorAndOpacity(FSlateColor(W ? NagaraLoot::TierColour(W->Tier) : NagaraUI::Muted()));
	}
	const FNagaraGearStats Sum = NagaraLoot::SumStats(NagaraProfile::WornList(*Profile), FNagaraLootTuning());
	FString Totals;
	for (int32 a = 0; a < NagaraLoot::AffixCountAll; ++a)
	{
		const float V = Sum.Get(ENagaraAffix(a));
		if (!FMath::IsNearlyZero(V, 0.05f))
		{
			Totals += (Totals.IsEmpty() ? TEXT("") : TEXT("\n")) + NagaraLoot::FormatAffix(ENagaraAffix(a), V);
		}
	}
	TotalText->SetText(Totals.IsEmpty() ? LOCTEXT("NoTotals", "Nothing worn yet.") : FText::FromString(Totals));

	// the lists: bag rows first, then stash rows (stash mode); the death pick has one list, worn first
	const int32 Keep = FocusIndex;
	ClearItems();
	BagList->ClearChildren();
	StashList->ClearChildren();
	Rows.Reset();
	int32 NumBag = 0;
	if (Mode == ENagaraGearMode::DeathPick)
	{
		const TArray<FNagaraGearItem> Pick = NagaraProfile::DeathPickList(*Profile);
		const int32 NumWorn = NagaraProfile::WornList(*Profile).Num();
		BagHeading->SetText(FText::Format(LOCTEXT("PickFmt", "WORN AND CARRIED  {0}"), FText::AsNumber(Pick.Num())));
		for (int32 i = 0; i < Pick.Num(); ++i)
		{
			AddRow(BagList, Pick[i], { FRowRef::Pick, i }, i < NumWorn);
		}
		NumBag = Pick.Num();
	}
	else
	{
		BagHeading->SetText(FText::Format(LOCTEXT("BagFmt", "BAG  {0} / {1}"), FText::AsNumber(Profile->Bag.Num()),
			FText::AsNumber(UNagaraProfileSave::BagSize)));
		for (int32 b = 0; b < Profile->Bag.Num(); ++b)
		{
			AddRow(BagList, Profile->Bag[b], { FRowRef::Bag, b }, false);
		}
		NumBag = Profile->Bag.Num();
		if (NumBag == 0)
		{
			BagList->AddChildToVerticalBox(MakeRowText(LOCTEXT("BagEmpty", "The bag is empty. Gear drops from raiders: walk over a beam."), 13.f,
				NagaraUI::Muted()));
		}
	}
	if (Mode == ENagaraGearMode::Stash)
	{
		StashHeading->SetText(FText::Format(LOCTEXT("StashFmt", "STASH  {0} / {1}"), FText::AsNumber(Profile->Stash.Num()),
			FText::AsNumber(UNagaraProfileSave::StashSize)));
		for (int32 s = 0; s < Profile->Stash.Num(); ++s)
		{
			AddRow(StashList, Profile->Stash[s], { FRowRef::Stash, s }, false);
		}
		if (Profile->Stash.Num() == 0)
		{
			StashList->AddChildToVerticalBox(MakeRowText(LOCTEXT("StashEmpty", "Empty. Pieces here are safe when you fall."), 13.f, NagaraUI::Muted()));
		}
	}

	// navigation: up / down inside each list (wrapping); left / right across the two lists in stash mode
	const int32 NumStash = NumItems() - NumBag;
	auto Chain = [&](int32 First, int32 Count)
	{
		for (int32 i = 0; i < Count; ++i)
		{
			if (UNagaraButton* B = GetItem(First + i))
			{
				B->SetNavigationRuleExplicit(EUINavigation::Up, GetItem(First + (i + Count - 1) % Count));
				B->SetNavigationRuleExplicit(EUINavigation::Down, GetItem(First + (i + 1) % Count));
			}
		}
	};
	Chain(0, NumBag);
	Chain(NumBag, NumStash);
	if (NumBag > 0 && NumStash > 0)
	{
		for (int32 i = 0; i < NumBag; ++i)
		{
			GetItem(i)->SetNavigationRuleExplicit(EUINavigation::Left, GetItem(NumBag + FMath::Min(i, NumStash - 1)));
		}
		for (int32 i = 0; i < NumStash; ++i)
		{
			GetItem(NumBag + i)->SetNavigationRuleExplicit(EUINavigation::Right, GetItem(FMath::Min(i, NumBag - 1)));
		}
	}

	FocusIndex = FMath::Clamp(Keep, 0, FMath::Max(NumItems() - 1, 0));
	if (NumItems() > 0 && IsActivated())
	{
		SetFocusIndex(FocusIndex);
	}
	ShowDetail(NumItems() > 0 ? FocusIndex : INDEX_NONE);
}

void UNagaraGearScreen::ShowDetail(int32 RowIndex)
{
	const UNagaraProfileSave* Profile = GetProfile();
	int32 Line = 0;
	auto Add = [&](const FText& Text, const FLinearColor& Colour)
	{
		if (DetailLines.IsValidIndex(Line))
		{
			DetailLines[Line]->SetText(Text);
			DetailLines[Line]->SetColorAndOpacity(FSlateColor(Colour));
			DetailLines[Line]->SetVisibility(ESlateVisibility::HitTestInvisible);
			++Line;
		}
	};
	const FNagaraGearItem I = Rows.IsValidIndex(RowIndex) ? RowItem(Rows[RowIndex]) : FNagaraGearItem();
	if (!Profile || !I.IsValid())
	{
		DetailName->SetText(FText::GetEmpty());
		DetailSub->SetText(FText::GetEmpty());
	}
	else
	{
		const int32 S = FMath::Clamp(int32(I.Slot), 0, NagaraLoot::SlotCount - 1);
		const FNagaraGearItem Worn = Profile->Worn.IsValidIndex(S) ? Profile->Worn[S] : FNagaraGearItem();
		DetailName->SetText(FText::FromString(NagaraLoot::ItemName(I)));
		DetailName->SetColorAndOpacity(FSlateColor(NagaraLoot::TierColour(I.Tier)));
		// item, affix and legendary words come from NagaraLoot as plain strings (localising them is owed: OpenChecks C86)
		DetailSub->SetText(FText::Format(LOCTEXT("ItemLevel", "ITEM LEVEL {0}  -  {1}"), FText::AsNumber(I.ItemLevel),
			FText::FromString(NagaraLoot::SlotName(I.Slot))));
		for (const FNagaraAffixRoll& R : I.Main) { Add(FText::FromString(NagaraLoot::FormatAffix(R.Affix, R.Value)), NagaraUI::GoldBright()); }
		for (const FNagaraAffixRoll& R : I.Affixes) { Add(FText::FromString(NagaraLoot::FormatAffix(R.Affix, R.Value)), NagaraUI::Parchment()); }
		if (I.Legendary != ENagaraLegendary::None) { Add(FText::FromString(NagaraLoot::LegendaryText(I.Legendary)), NagaraLoot::TierColour(I.Tier)); }
		Add(FText::FromString(NagaraLoot::MakerName(I.Maker)), NagaraUI::Muted());
		if (const FString LineText = NagaraLoot::StoryLine(I); !LineText.IsEmpty())
		{
			Add(FText::FromString(LineText), NagaraUI::Parchment());
		}
		if (I.Tier == ENagaraGearTier::Set && I.SetId >= 0)
		{
			// set names are PLACEHOLDER (Docs/Decisions.md): the bonuses come with loot task 6
			Add(FText::Format(LOCTEXT("SetPiece", "SET: {0}, PIECE {1} OF {2}"), I.SetId == 0 ? LOCTEXT("SetGuardian", "GUARDIAN")
				: LOCTEXT("SetWeaver", "ASTRA-WEAVER"), FText::AsNumber(I.SetPiece + 1), FText::AsNumber(NagaraLoot::PiecesPerSet)),
				NagaraLoot::TierColour(I.Tier));
		}
		Add(FText::FromString(TEXT(" ")), NagaraUI::Muted());
		if (Mode == ENagaraGearMode::DeathPick)
		{
			Add(LOCTEXT("KeepThis", "KEEP THIS ONE: IT WAITS IN THE STASH."), NagaraUI::GoldDim());
		}
		else if (Worn.IsValid() && Worn.Id == I.Id)
		{
			Add(LOCTEXT("WornNow", "WORN NOW."), NagaraUI::GoldDim());
		}
		else
		{
			Add(Worn.IsValid() ? FText::Format(LOCTEXT("AgainstWorn", "AGAINST WORN {0}"), FText::FromString(NagaraLoot::ItemName(Worn)))
				: LOCTEXT("SlotEmpty", "SLOT EMPTY: ALL GAIN"), NagaraUI::GoldDim());
			const TArray<FNagaraAffixRoll> Diff = NagaraLoot::CompareItems(I, Worn);
			for (const FNagaraAffixRoll& D : Diff)
			{
				Add(FText::Format(D.Value > 0.f ? LOCTEXT("Better", "BETTER  {0}") : LOCTEXT("Worse", "WORSE  {0}"),
					FText::FromString(NagaraLoot::FormatAffix(D.Affix, D.Value))), D.Value > 0.f ? GearBetter() : GearWorse());
			}
			if (Diff.Num() == 0) { Add(LOCTEXT("SameStats", "The same stats."), NagaraUI::Muted()); }
		}
	}
	for (; Line < DetailLines.Num(); ++Line)
	{
		DetailLines[Line]->SetVisibility(ESlateVisibility::Collapsed);
	}
}

void UNagaraGearScreen::OnFocusChanged(int32 NewIndex)
{
	if (Rows.IsValidIndex(NewIndex))
	{
		UScrollBox* Scroll = Rows[NewIndex].List == FRowRef::Stash ? StashScroll.Get() : BagScroll.Get();
		if (Scroll && GetItem(NewIndex)) { Scroll->ScrollWidgetIntoView(GetItem(NewIndex), true, EDescendantScrollDestination::IntoView); }
	}
	ShowDetail(NewIndex);
}

void UNagaraGearScreen::OnActivateItem(int32 Index)
{
	if (!Rows.IsValidIndex(Index)) { return; }
	const FRowRef Row = Rows[Index];
	switch (Mode)
	{
	case ENagaraGearMode::Stash:
		if (Row.List == FRowRef::Stash) { UnstashItem(Row.Index); } else { StashBagItem(Row.Index); }
		break;
	case ENagaraGearMode::DeathPick:
		if (GetScreenTime() >= DeathPickLockSeconds) { KeepDeathPick(Row.Index); }   // mash-lock (the check calls KeepDeathPick itself)
		break;
	default:
		EquipBagItem(Row.Index);
		break;
	}
}

bool UNagaraGearScreen::EquipBagItem(int32 BagIndex)
{
	UNagaraProfileSave* Profile = GetProfile();
	if (Mode != ENagaraGearMode::Gear || !Profile || !NagaraProfile::Equip(*Profile, BagIndex))
	{
		return false;
	}
	SaveProfile();
	Notice = FText::GetEmpty();
	Refresh();
	if (APawn* Pawn = GetOwningPlayerPawn())
	{
		if (ANagaraCharacter* Hero = Cast<ANagaraCharacter>(Pawn))
		{
			if (UNagaraCombatComponent* Combat = Hero->GetCombat()) { Combat->RefreshWornGear(); }
		}
	}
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
	Refresh();
	if (bMoved && IsActivated())
	{
		// stay in the stash list where the piece was taken from
		const int32 NumBag = Profile->Bag.Num();
		if (NumItems() > NumBag) { SetFocusIndex(FMath::Min(NumBag + StashIndex, NumItems() - 1)); }
	}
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
	if (Key == EKeys::I && Mode == ENagaraGearMode::Gear)
	{
		CloseScreen();
		return true;
	}
	return false;
}

FText UNagaraGearScreen::GetPromptText(ECommonInputType InputType) const
{
	const bool bPad = InputType == ECommonInputType::Gamepad;
	switch (Mode)
	{
	case ENagaraGearMode::Stash:
		if (InputType == ECommonInputType::Touch) { return LOCTEXT("StashTouch", "Tap a piece to move it across"); }
		return bPad ? LOCTEXT("StashPad", "Up / Down / Left / Right  Choose     (A) Move across     (B) Back")
			: LOCTEXT("StashKeys", "Arrows  Choose     Enter  Move across     Esc  Back");
	case ENagaraGearMode::DeathPick:
		if (InputType == ECommonInputType::Touch) { return LOCTEXT("PickTouch", "Tap the piece to keep"); }
		return bPad ? LOCTEXT("PickPad", "Up / Down  Choose     (A) Keep this piece") : LOCTEXT("PickKeys", "Up / Down  Choose     Enter  Keep this piece");
	default:
		if (InputType == ECommonInputType::Touch) { return LOCTEXT("GearTouch", "Tap a piece to wear it"); }
		return bPad ? LOCTEXT("GearPad", "Up / Down  Choose     (A) Wear     (B) Back")
			: LOCTEXT("GearKeys", "Up / Down  Choose     Enter  Wear     I / Esc  Back");
	}
}

#undef LOCTEXT_NAMESPACE
