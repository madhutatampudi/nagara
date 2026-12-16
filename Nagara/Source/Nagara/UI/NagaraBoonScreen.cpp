// NAGARA - Specialist Boon selection screen implementation.

#include "NagaraBoonScreen.h"
#include "NagaraCharacter.h"
#include "NagaraCombatComponent.h"
#include "NagaraStorySubsystem.h"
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
#include "Components/SizeBox.h"
#include "Components/TextBlock.h"
#include "Components/VerticalBox.h"
#include "Components/VerticalBoxSlot.h"
#include "Engine/GameInstance.h"
#include "GameFramework/PlayerController.h"
#include "Kismet/GameplayStatics.h"

#define LOCTEXT_NAMESPACE "NagaraMenu"

void UNagaraBoonScreen::OpenDraft(APlayerController* PC, const TArray<FName>& InChoices, const FText& InSourceTitle, bool bSaveToStory)
{
	if (!PC || InChoices.Num() == 0) { return; }
	TArray<FName> ValidChoices;
	for (const FName Id : InChoices)
	{
		if (NagaraBoonRules::FindDef(Id)) { ValidChoices.AddUnique(Id); }
		if (ValidChoices.Num() == 3) { break; }
	}
	if (ValidChoices.IsEmpty()) { return; }
	UNagaraUIManager* UI = UNagaraUIManager::Get(PC);
	if (!UI || UI->HasActiveUI()) { return; }

	if (ANagaraCharacter* Hero = Cast<ANagaraCharacter>(PC->GetPawn()))
	{
		if (UNagaraCombatComponent* Combat = Hero->GetCombat())
		{
			Combat->ResetHeldInputs();
		}
	}
	UGameplayStatics::SetGamePaused(PC->GetWorld(), true);
	UI->SetAutoRestoreOnEmpty(true);
	UI->PushScreen(UNagaraBoonScreen::StaticClass(), [&](UNagaraScreen& S)
	{
		UNagaraBoonScreen& Boon = static_cast<UNagaraBoonScreen&>(S);
		Boon.Choices = ValidChoices;
		Boon.SourceTitle = InSourceTitle;
		Boon.bPersistStory = bSaveToStory;
	});
}

void UNagaraBoonScreen::BuildTree()
{
	UOverlay* Root = WidgetTree->ConstructWidget<UOverlay>(UOverlay::StaticClass());
	WidgetTree->RootWidget = Root;

	AddGloom(Root, 0.84f);

	USafeZone* Safe = WidgetTree->ConstructWidget<USafeZone>(USafeZone::StaticClass());
	if (UOverlaySlot* S = Root->AddChildToOverlay(Safe)) { S->SetHorizontalAlignment(HAlign_Fill); S->SetVerticalAlignment(VAlign_Fill); }

	UVerticalBox* Main = WidgetTree->ConstructWidget<UVerticalBox>(UVerticalBox::StaticClass());
	UScaleBox* Fit = WidgetTree->ConstructWidget<UScaleBox>(UScaleBox::StaticClass());
	Fit->SetStretch(EStretch::ScaleToFit);
	Fit->SetStretchDirection(EStretchDirection::DownOnly);
	Safe->AddChild(Fit);
	Fit->AddChild(Main);

	Heading = MakeText(FText::GetEmpty(), 44.f, NagaraUI::GoldBright(), true, 520);
	if (UVerticalBoxSlot* S = Main->AddChildToVerticalBox(Heading))
	{
		S->SetHorizontalAlignment(HAlign_Center);
		S->SetPadding(FMargin(24.f, 18.f, 24.f, 8.f));
	}
	UTextBlock* Sub = MakeText(LOCTEXT("BoonSub", "CHOOSE ONE TECHNIQUE"), 15.f, NagaraUI::Muted(), true, 420);
	if (UVerticalBoxSlot* S = Main->AddChildToVerticalBox(MakeRule(1000.f))) { S->SetHorizontalAlignment(HAlign_Center); S->SetPadding(FMargin(0.f, 0.f, 0.f, 10.f)); }
	if (UVerticalBoxSlot* S = Main->AddChildToVerticalBox(Sub))
	{
		S->SetHorizontalAlignment(HAlign_Center);
		S->SetPadding(FMargin(24.f, 0.f, 24.f, 24.f));
	}

	UHorizontalBox* CardsRow = WidgetTree->ConstructWidget<UHorizontalBox>(UHorizontalBox::StaticClass());
	if (UVerticalBoxSlot* S = Main->AddChildToVerticalBox(CardsRow))
	{
		S->SetHorizontalAlignment(HAlign_Center);
		S->SetPadding(FMargin(24.f, 0.f, 24.f, 16.f));
	}

	// CommonUI pools the screen. Build stable focus stops once, then rebind all labels on every activation.
	for (int32 i = 0; i < 3; ++i)
	{
		USizeBox* Card = WidgetTree->ConstructWidget<USizeBox>(USizeBox::StaticClass());
		Card->SetWidthOverride(390.f);
		Card->SetMinDesiredHeight(560.f);
		Card->SetClipping(EWidgetClipping::ClipToBounds);
		if (UHorizontalBoxSlot* S = CardsRow->AddChildToHorizontalBox(Card))
		{
			S->SetVerticalAlignment(VAlign_Fill);
			S->SetPadding(FMargin(14.f, 0.f));
		}
		UOverlay* Stack = WidgetTree->ConstructWidget<UOverlay>(UOverlay::StaticClass());
		Card->AddChild(Stack);
		auto Layer = [&](const FSlateBrush& Brush, EVerticalAlignment V = VAlign_Fill, const FMargin& Pad = FMargin(0.f))
		{
			UImage* Img = WidgetTree->ConstructWidget<UImage>(UImage::StaticClass());
			Img->SetBrush(Brush);
			Img->SetVisibility(ESlateVisibility::HitTestInvisible);
			if (UOverlaySlot* S = Stack->AddChildToOverlay(Img)) { S->SetHorizontalAlignment(HAlign_Fill); S->SetVerticalAlignment(V); S->SetPadding(Pad); }
			return Img;
		};
		Layer(NagaraUI::SolidBrush(NagaraUI::Obsidian(0.66f)));
		FSlateBrush Wisp = NagaraUI::ArtBrush(TEXT("T_HUD_SmokeB"));
		Wisp.ImageSize = FVector2D(8.f, 8.f);
		Wisp.TintColor = FSlateColor(NagaraUI::Emerald());
		UImage* Glow = Layer(Wisp, VAlign_Fill, FMargin(-260.f, -120.f)); // wider than the slab so it can drift; the slab clips it
		UImage* Edge = Layer(NagaraUI::RuleBrush(390.f), VAlign_Top);
		Layer(NagaraUI::RuleBrush(390.f), VAlign_Bottom);
		UVerticalBox* Col = WidgetTree->ConstructWidget<UVerticalBox>(UVerticalBox::StaticClass());
		if (UOverlaySlot* S = Stack->AddChildToOverlay(Col))
		{
			S->SetHorizontalAlignment(HAlign_Fill);
			S->SetVerticalAlignment(VAlign_Fill);
			S->SetPadding(FMargin(34.f, 44.f, 34.f, 30.f));
		}
		UImage* Gem = WidgetTree->ConstructWidget<UImage>(UImage::StaticClass()); // the branch's mark, set in RefreshDraft
		Gem->SetVisibility(ESlateVisibility::HitTestInvisible);
		if (UVerticalBoxSlot* S = Col->AddChildToVerticalBox(Gem)) { S->SetHorizontalAlignment(HAlign_Center); S->SetPadding(FMargin(0.f, 0.f, 0.f, 30.f)); }
		auto AddLabel = [&](float Size, FLinearColor Color, bool bBold, int32 Tracking, float Gap)
		{
			UTextBlock* Label = MakeText(FText::GetEmpty(), Size, Color, bBold, Tracking);
			Label->SetWrapTextAt(322.f);
			Label->SetJustification(ETextJustify::Center);
			if (UVerticalBoxSlot* SlotBox = Col->AddChildToVerticalBox(Label))
			{
				SlotBox->SetHorizontalAlignment(HAlign_Center);
				SlotBox->SetPadding(FMargin(0.f, 0.f, 0.f, Gap));
			}
			return Label;
		};
		Cards.Add(Card);
		Edges.Add(Edge);
		Glows.Add(Glow);
		Gems.Add(Gem);
		Highlights.Add(-1.f);
		Titles.Add(AddLabel(26.f, NagaraUI::GoldBright(), true, 140, 4.f));
		Tags.Add(AddLabel(13.f, NagaraUI::Gold(), true, 200, 26.f));
		UTextBlock* Description = AddLabel(16.f, NagaraUI::Parchment(), false, 0, 8.f);
		Descriptions.Add(Description);
		if (UVerticalBoxSlot* Body = Cast<UVerticalBoxSlot>(Description->Slot))
		{
			Body->SetSize(FSlateChildSize(ESlateSizeRule::Fill));
		}
		Ranks.Add(AddLabel(13.f, NagaraUI::EmeraldBright(), true, 70, 2.f));

		// The whole card takes the mouse (NativeOnMouseMove / ButtonDown); this word is the keyboard and gamepad focus stop.
		const int32 Index = AddItem(Col, ENagaraButtonKind::Word, LOCTEXT("TakeBoon", "CHOOSE"), 18.f);
		if (UNagaraButton* Choice = GetItem(Index))
		{
			if (UVerticalBoxSlot* Action = Cast<UVerticalBoxSlot>(Choice->Slot))
			{
				Action->SetHorizontalAlignment(HAlign_Fill);
			}
		}
	}
	RefreshDraft();

	PromptText = MakeText(FText::GetEmpty(), 15.f, NagaraUI::Muted());
	if (UVerticalBoxSlot* S = Main->AddChildToVerticalBox(PromptText))
	{
		S->SetHorizontalAlignment(HAlign_Center);
		S->SetPadding(FMargin(0.f, 18.f, 0.f, 0.f));
	}
}

void UNagaraBoonScreen::RefreshDraft()
{
	if (!Heading) { return; }
	Heading->SetText(SourceTitle.IsEmpty() ? LOCTEXT("BoonTitleDef", "SPECIALIST BOON") : SourceTitle);
	const APlayerController* PC = GetOwningPlayer();
	const ANagaraCharacter* Hero = PC ? Cast<ANagaraCharacter>(PC->GetPawn()) : nullptr;
	const UNagaraCombatComponent* Combat = Hero ? Hero->GetCombat() : nullptr;
	const int32 N = FMath::Min(Choices.Num(), Cards.Num());
	for (int32 i = 0; i < Cards.Num(); ++i)
	{
		const FNagaraBoonDef* Def = i < N ? NagaraBoonRules::FindDef(Choices[i]) : nullptr;
		Cards[i]->SetVisibility(Def ? ESlateVisibility::SelfHitTestInvisible : ESlateVisibility::Collapsed);
		SetItemVisible(i, Def != nullptr);
		if (!Def) { continue; }
		const int32 Cur = Combat ? Combat->GetBoonRank(Def->Id) : 0;
		static const TCHAR* Marks[] = { TEXT("T_HUD_Sigil_Protector"), TEXT("T_HUD_Sigil_Scout"), TEXT("T_HUD_Sigil_Worker"), TEXT("T_HUD_Sigil_Scholar") };
		FSlateBrush Mark = NagaraUI::ArtBrush(Marks[FMath::Clamp(int32(Def->Branch), 0, 3)]);
		Mark.ImageSize = FVector2D(176.f, 176.f);
		Gems[i]->SetBrush(Mark);
		Tags[i]->SetText(FText::Format(LOCTEXT("DraftTag", "{0}"), Def->TagLine));
		Titles[i]->SetText(Def->Title);
		Ranks[i]->SetText(FText::Format(Cur == 0 ? LOCTEXT("NewRank", "NEW   ·   RANK {1} / {2}")
			: LOCTEXT("UpgradeRank", "RANK {0} → {1} / {2}"), FText::AsNumber(Cur),
			FText::AsNumber(FMath::Min(Cur + 1, Def->MaxRank)), FText::AsNumber(Def->MaxRank)));
		Descriptions[i]->SetText(Def->Description);
		Highlights[i] = -1.f;
		Cards[i]->SetRenderTranslation(FVector2D::ZeroVector);
		if (UNagaraButton* Btn = GetItem(i))
		{
			Btn->SetNavigationRuleExplicit(EUINavigation::Left, GetItem((i + N - 1) % N));
			Btn->SetNavigationRuleExplicit(EUINavigation::Right, GetItem((i + 1) % N));
		}
	}
}

void UNagaraBoonScreen::OnScreenActivated()
{
	MashLockTimer = 0.40f;
	FocusIndex = 0;
	RefreshDraft();
}

void UNagaraBoonScreen::NativeTick(const FGeometry& MyGeometry, float InDeltaTime)
{
	Super::NativeTick(MyGeometry, InDeltaTime);
	const bool bCalm = IsReduceMotion();
	for (int32 i = 0; i < Cards.Num(); ++i)
	{
		const UNagaraButton* Btn = GetItem(i);
		if (!Btn || !Choices.IsValidIndex(i)) { continue; }
		const float Lit = bCalm ? (FocusIndex == i ? 1.f : 0.f) : Btn->GetLit();
		// the cards rise in one after another, 60 ms apart; picking does not wait for it
		const float In = bCalm ? 1.f : NagaraUI::EaseOutCubic((GetScreenTime() - 0.06f * i) / 0.45f);
		if (!bCalm)
		{
			Glows[i]->SetRenderOpacity(In * (0.10f + 0.75f * Lit));
			Glows[i]->SetRenderTranslation(FVector2D(150.f * FMath::Sin(GetScreenTime() * 0.11f + i * 2.f), 100.f * FMath::Sin(GetScreenTime() * 0.17f + i)));
		}
		if (Highlights[i] == Lit + In) { continue; }
		Highlights[i] = Lit + In;
		Cards[i]->SetRenderOpacity(In);
		if (bCalm) { Glows[i]->SetRenderOpacity(0.5f * Lit); }
		Edges[i]->SetColorAndOpacity(FMath::Lerp(FLinearColor(0.5f, 0.5f, 0.5f), FLinearColor(1.6f, 1.6f, 1.5f), Lit));
		Gems[i]->SetColorAndOpacity(FMath::Lerp(NagaraUI::GoldDim(), NagaraUI::EmeraldBright(), Lit));
		Titles[i]->SetColorAndOpacity(FSlateColor(FMath::Lerp(NagaraUI::GoldBright(), NagaraUI::EmeraldBright(), Lit)));
		Cards[i]->SetRenderTranslation(FVector2D(0.f, bCalm ? 0.f : 18.f * (1.f - In)));
	}
	if (MashLockTimer > 0.f)
	{
		MashLockTimer = FMath::Max(0.f, MashLockTimer - FMath::Clamp(InDeltaTime, 0.f, 0.1f));
	}
}

int32 UNagaraBoonScreen::CardUnder(const FPointerEvent& Event) const
{
	for (int32 i = 0; i < Cards.Num() && i < Choices.Num(); ++i)
	{
		if (Cards[i]->GetCachedGeometry().IsUnderLocation(Event.GetScreenSpacePosition())) { return i; }
	}
	return INDEX_NONE;
}

FReply UNagaraBoonScreen::NativeOnMouseMove(const FGeometry& InGeometry, const FPointerEvent& InMouseEvent)
{
	if (const int32 Card = CardUnder(InMouseEvent); Card != INDEX_NONE && Card != FocusIndex) { SetFocusIndex(Card); }
	return Super::NativeOnMouseMove(InGeometry, InMouseEvent);
}

FReply UNagaraBoonScreen::NativeOnMouseButtonDown(const FGeometry& InGeometry, const FPointerEvent& InMouseEvent)
{
	const int32 Card = CardUnder(InMouseEvent);
	if (Card != INDEX_NONE && InMouseEvent.GetEffectingButton() == EKeys::LeftMouseButton)
	{
		OnActivateItem(Card);
		return FReply::Handled();
	}
	return Super::NativeOnMouseButtonDown(InGeometry, InMouseEvent);
}

bool UNagaraBoonScreen::NativeOnHandleBackAction()
{
	return true; // drafting requires selecting one boon
}

bool UNagaraBoonScreen::HandleExtraKey(const FKey& Key)
{
	if (MashLockTimer > 0.f) { return true; }
	if (Key == EKeys::One && Choices.IsValidIndex(0)) { CommitChoice(0); return true; }
	if (Key == EKeys::Two && Choices.IsValidIndex(1)) { CommitChoice(1); return true; }
	if (Key == EKeys::Three && Choices.IsValidIndex(2)) { CommitChoice(2); return true; }
	return false;
}

void UNagaraBoonScreen::OnActivateItem(int32 Index)
{
	if (MashLockTimer > 0.f) { return; }
	CommitChoice(Index);
}

void UNagaraBoonScreen::CommitChoice(int32 Index)
{
	if (!Choices.IsValidIndex(Index)) { return; }
	const FName PickedId = Choices[Index];
	APlayerController* PC = GetOwningPlayer();
	if (ANagaraCharacter* Hero = PC ? Cast<ANagaraCharacter>(PC->GetPawn()) : nullptr)
	{
		if (UNagaraCombatComponent* Combat = Hero->GetCombat())
		{
			Combat->ApplyBoon(PickedId);
		}
	}
	if (bPersistStory)
	{
		if (UNagaraStorySubsystem* Story = GetGameInstance() ? GetGameInstance()->GetSubsystem<UNagaraStorySubsystem>() : nullptr)
		{
			Story->AddStoryBoon(PickedId);
		}
	}
	CloseScreen();
}

FText UNagaraBoonScreen::GetPromptText(ECommonInputType InputType) const
{
	if (InputType == ECommonInputType::Touch) { return FText::GetEmpty(); }
	return InputType == ECommonInputType::Gamepad
		? LOCTEXT("BoonPad", "Left / Right  Choose     (A) Accept")
		: LOCTEXT("BoonKeys", "Click a card, or press 1 - 3");
}

#undef LOCTEXT_NAMESPACE
