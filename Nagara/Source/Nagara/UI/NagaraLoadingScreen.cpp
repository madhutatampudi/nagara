// NAGARA - the loading screen. See the header.

#include "NagaraLoadingScreen.h"
#include "NagaraRunSubsystem.h"
#include "NagaraUIStyle.h"
#include "NagaraWorlds.h"
#include "Nagara.h"
#include "Engine/GameInstance.h"
#include "Engine/Texture2D.h"
#include "MoviePlayer.h"
#include "Styling/CoreStyle.h"
#include "Widgets/Images/SImage.h"
#include "Widgets/Images/SThrobber.h"
#include "Widgets/Layout/SBorder.h"
#include "Widgets/SBoxPanel.h"
#include "Widgets/SOverlay.h"
#include "Widgets/Text/STextBlock.h"

#define LOCTEXT_NAMESPACE "NagaraLoading"

namespace
{
	/** Everything the loading thread draws is captured as plain values when the widget is built */
	class SNagaraLoadingScreen : public SCompoundWidget
	{
	public:
		SLATE_BEGIN_ARGS(SNagaraLoadingScreen) {}
			SLATE_ARGUMENT(const FSlateBrush*, Backdrop)
			SLATE_ARGUMENT(FText, Destination)
			SLATE_ARGUMENT(FText, Tip)
		SLATE_END_ARGS()

		void Construct(const FArguments& Args)
		{
			const FLinearColor LoadGold = NagaraUI::Gold();
			const FLinearColor LoadParchment = NagaraUI::Parchment();
			const FLinearColor Muted = NagaraUI::Muted();
			ChildSlot
			[
				SNew(SOverlay)
				+ SOverlay::Slot()
				[
					SNew(SBorder).BorderImage(FCoreStyle::Get().GetBrush("WhiteBrush")).BorderBackgroundColor(FLinearColor(0.012f, 0.018f, 0.016f, 1.f))
				]
				+ SOverlay::Slot()
				[
					SNew(SImage).Image(Args._Backdrop).ColorAndOpacity(FLinearColor(0.55f, 0.55f, 0.55f, Args._Backdrop ? 1.f : 0.f))
				]
				+ SOverlay::Slot().HAlign(HAlign_Center).VAlign(VAlign_Center)
				[
					SNew(SVerticalBox)
					+ SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Center)
					[
						SNew(STextBlock).Text(LOCTEXT("Name", "NAGARA")).Font(FCoreStyle::GetDefaultFontStyle("Bold", 64)).ColorAndOpacity(LoadGold)
					]
					+ SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Center).Padding(0.f, 6.f, 0.f, 0.f)
					[
						SNew(STextBlock).Text(LOCTEXT("Subtitle", "THE FORGOTTEN YUGA")).Font(FCoreStyle::GetDefaultFontStyle("Regular", 16)).ColorAndOpacity(Muted)
					]
					+ SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Center).Padding(0.f, 48.f, 0.f, 18.f)
					[
						SNew(STextBlock).Text(Args._Destination).Font(FCoreStyle::GetDefaultFontStyle("Bold", 22)).ColorAndOpacity(LoadParchment)
					]
					+ SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Center)
					[
						SNew(SCircularThrobber).Radius(18.f)
					]
				]
				+ SOverlay::Slot().HAlign(HAlign_Center).VAlign(VAlign_Bottom).Padding(0.f, 0.f, 0.f, 56.f)
				[
					SNew(STextBlock).Text(Args._Tip).Font(FCoreStyle::GetDefaultFontStyle("Regular", 15)).ColorAndOpacity(LoadParchment)
				]
			];
		}
	};
}

void UNagaraLoadingScreenSubsystem::Initialize(FSubsystemCollectionBase& Collection)
{
	Super::Initialize(Collection);
	if (IsRunningDedicatedServer() || GIsEditor)
	{
		return; // the movie player runs only in the game (packaged, or the editor binary with -game)
	}
	Backdrop = LoadObject<UTexture2D>(nullptr, TEXT("/Game/UI/Textures/T_UI_Backdrop.T_UI_Backdrop"));
	PreLoadHandle = FCoreUObjectDelegates::PreLoadMap.AddUObject(this, &UNagaraLoadingScreenSubsystem::OnPreLoadMap);
}

void UNagaraLoadingScreenSubsystem::Deinitialize()
{
	FCoreUObjectDelegates::PreLoadMap.Remove(PreLoadHandle);
	Super::Deinitialize();
}

FText UNagaraLoadingScreenSubsystem::DestinationText(const FString& MapName, int32 WorldIndex)
{
	if (MapName.Contains(TEXT("Lvl_Title")))
	{
		return LOCTEXT("ToTitle", "Returning to the title");
	}
	if (MapName.Contains(TEXT("Lvl_Mission1")))
	{
		return LOCTEXT("ToChapter1", "Chapter I  ·  The Ruins");
	}
	if (MapName.Contains(TEXT("Lvl_ForgottenForest")))
	{
		return LOCTEXT("ToChapter2", "Chapter II  ·  The Forgotten Forest");
	}
	if (WorldIndex > 0)
	{
		// world names are PLACEHOLDER working labels (NagaraWorlds)
		return FText::Format(LOCTEXT("ToWorld", "World {0}  ·  {1}"), FText::AsNumber(WorldIndex), FText::FromString(NagaraWorlds::Get(WorldIndex).Name));
	}
	return LOCTEXT("ToForest", "Entering the forest");
}

FText UNagaraLoadingScreenSubsystem::TipText(uint32 Seed)
{
	// controls as bound today (the in-game controls panel); gameplay tips only, no lore
	static const FText Tips[] = {
		LOCTEXT("Tip1", "Hold Left Mouse for a charged heavy attack."),
		LOCTEXT("Tip2", "Block with Right Mouse just before a hit for a perfect block."),
		LOCTEXT("Tip3", "Dodge with Ctrl to slip through an attack."),
		LOCTEXT("Tip4", "Press 1-4 to pick an Astra, then F to call it."),
		LOCTEXT("Tip5", "Raiders sleep in their camps: creep close, strike first."),
		LOCTEXT("Tip6", "Press Tab to see your moves and combos."),
		LOCTEXT("Tip7", "Every world keeps its land; camps and loot change each run."),
	};
	return Tips[Seed % UE_ARRAY_COUNT(Tips)];
}

void UNagaraLoadingScreenSubsystem::OnPreLoadMap(const FString& MapName)
{
	if (!IsMoviePlayerEnabled() || !GetMoviePlayer())
	{
		return;
	}
	int32 WorldIndex = 0;
	if (const UNagaraRunSubsystem* Run = GetGameInstance() ? GetGameInstance()->GetSubsystem<UNagaraRunSubsystem>() : nullptr)
	{
		WorldIndex = Run->GetWorldIndex();
	}
	static FSlateBrush BackdropBrush;
	BackdropBrush = FSlateBrush();
	if (Backdrop)
	{
		BackdropBrush.SetResourceObject(Backdrop);
		BackdropBrush.ImageSize = FVector2D(Backdrop->GetSizeX(), Backdrop->GetSizeY());
		BackdropBrush.DrawAs = ESlateBrushDrawType::Image;
	}
	FLoadingScreenAttributes Screen;
	Screen.bAutoCompleteWhenLoadingCompletes = true; // never a manual stop: that would deadlock the load (see header)
	Screen.bMoviesAreSkippable = false;
	Screen.MinimumLoadingScreenDisplayTime = 1.5f;
	Screen.WidgetLoadingScreen = SNew(SNagaraLoadingScreen)
		.Backdrop(Backdrop ? &BackdropBrush : nullptr)
		.Destination(DestinationText(MapName, WorldIndex))
		.Tip(TipText(uint32(FPlatformTime::Cycles()) + Loads++));
	GetMoviePlayer()->SetupLoadingScreen(Screen);
	UE_LOG(LogNagara, Display, TEXT("NAGARA_UI loading screen for %s: %s"), *MapName, *DestinationText(MapName, WorldIndex).ToString());
}

#undef LOCTEXT_NAMESPACE
