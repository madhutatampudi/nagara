// NAGARA - Settings screen (CommonUI). See the header for behaviour and layout; option list follows Docs/Design/2026-11-17-game-shell-ux-design.md sec. 2
// with the owner's answers of 2026-11-17 (sec. 6). Rows the design lists but that need a hook in reserved files
// (field of view, camera distance, rebinding) are left out here and listed in INTEGRATION.md.

#include "NagaraSettingsScreen.h"
#include "NagaraConfirmDialog.h"
#include "NagaraUIManager.h"
#include "NagaraUIStyle.h"
#include "Nagara.h"
#include "Blueprint/WidgetTree.h"
#include "Components/Border.h"
#include "Components/HorizontalBox.h"
#include "Components/HorizontalBoxSlot.h"
#include "Components/Image.h"
#include "Components/Overlay.h"
#include "Components/OverlaySlot.h"
#include "Components/ScrollBox.h"
#include "Components/SizeBox.h"
#include "Components/TextBlock.h"
#include "Components/VerticalBox.h"
#include "Components/VerticalBoxSlot.h"
#include "GameFramework/PlayerController.h"
#include "InputCoreTypes.h"
#include "Kismet/KismetSystemLibrary.h"

#define LOCTEXT_NAMESPACE "NagaraSettings"

namespace
{
	constexpr int32 IdApply = 1001;
	constexpr int32 IdReset = 1002;
	constexpr int32 IdBack = 1003;
	constexpr int32 IdTabBase = 1100;
	constexpr int32 IdArrowBase = 2000; // + row * 2 (left), + row * 2 + 1 (right)

	FText TabName(int32 Tab)
	{
		switch (static_cast<ENagaraSettingsTab>(Tab))
		{
		case ENagaraSettingsTab::Graphics:      return LOCTEXT("TabGraphics", "GRAPHICS");
		case ENagaraSettingsTab::Audio:         return LOCTEXT("TabAudio", "AUDIO");
		case ENagaraSettingsTab::Controls:      return LOCTEXT("TabControls", "CONTROLS");
		case ENagaraSettingsTab::Gameplay:      return LOCTEXT("TabGameplay", "GAMEPLAY");
		case ENagaraSettingsTab::Accessibility: return LOCTEXT("TabAccess", "ACCESSIBILITY");
		default: return FText::GetEmpty();
		}
	}

	FText Percent(float V)
	{
		return FText::Format(LOCTEXT("PercentFmt", "{0}%"), FText::AsNumber(FMath::RoundToInt(V)));
	}

	FText TwoDecimals(float V)
	{
		FNumberFormattingOptions Opts;
		Opts.MinimumFractionalDigits = 2;
		Opts.MaximumFractionalDigits = 2;
		return FText::AsNumber(V, &Opts);
	}

	/** Rows whose consumer (HUD, hero, combat) is in a file reserved for the current build; listed in INTEGRATION.md */
	FText NotWiredText()
	{
		return LOCTEXT("NotWired", "Saved now. It takes effect once the HUD or hero reads it (follow-up hook).");
	}
}

// ======================================================================== build

void UNagaraSettingsScreen::BuildTree()
{
	Settings = UNagaraGameUserSettings::Get();

	UOverlay* Root = WidgetTree->ConstructWidget<UOverlay>(UOverlay::StaticClass());
	WidgetTree->RootWidget = Root;
	auto FillSlot = [](UOverlaySlot* S) { if (S) { S->SetHorizontalAlignment(HAlign_Fill); S->SetVerticalAlignment(VAlign_Fill); } };

	// backdrop: the same dark green mist as the title
	UImage* Bg = WidgetTree->ConstructWidget<UImage>(UImage::StaticClass());
	FSlateBrush BgBrush = NagaraUI::ArtBrush(TEXT("Backdrop"));
	if (BgBrush.DrawAs == ESlateBrushDrawType::NoDrawType) { BgBrush = NagaraUI::SolidBrush(NagaraUI::Backdrop()); }
	Bg->SetBrush(BgBrush);
	FillSlot(Root->AddChildToOverlay(Bg));
	AddGloom(Root, 0.6f);

	// the gilded settings frame (art cut from the reference image); content is laid out over it in its own units
	USizeBox* FrameBox = WidgetTree->ConstructWidget<USizeBox>(USizeBox::StaticClass());
	FrameBox->SetWidthOverride(1100.f);
	FrameBox->SetHeightOverride(712.f);
	UOverlay* FrameOv = WidgetTree->ConstructWidget<UOverlay>(UOverlay::StaticClass());
	FrameBox->AddChild(FrameOv);
	UImage* Frame = WidgetTree->ConstructWidget<UImage>(UImage::StaticClass());
	Frame->SetBrush(NagaraUI::SolidBrush(NagaraUI::Obsidian(0.5f)));
	Frame->SetVisibility(ESlateVisibility::HitTestInvisible);
	FillSlot(FrameOv->AddChildToOverlay(Frame));
	if (UOverlaySlot* S = Root->AddChildToOverlay(FrameBox)) { S->SetHorizontalAlignment(HAlign_Center); S->SetVerticalAlignment(VAlign_Center); S->SetPadding(FMargin(0.f, 0.f, 0.f, 20.f)); }

	UVerticalBox* Main = WidgetTree->ConstructWidget<UVerticalBox>(UVerticalBox::StaticClass());
	FillSlot(FrameOv->AddChildToOverlay(Main));

	UTextBlock* Heading = MakeText(LOCTEXT("Heading", "SETTINGS"), 40.f, NagaraUI::GoldBright(), true, 200);
	Heading->SetJustification(ETextJustify::Center);
	if (UVerticalBoxSlot* S = Main->AddChildToVerticalBox(Heading)) { S->SetHorizontalAlignment(HAlign_Center); S->SetPadding(FMargin(0.f, 20.f, 0.f, 0.f)); }

	if (!Settings.IsValid())
	{
		// fail-closed: without the Nagara settings class nothing here could be saved, so say so and offer Back only
		UE_LOG(LogNagara, Warning, TEXT("NAGARA_UI Settings opened without UNagaraGameUserSettings (GameUserSettingsClassName not switched)"));
		UTextBlock* Msg = MakeText(LOCTEXT("NoSettings", "Settings are not set up in this build yet. Nothing can be changed here."), 20.f, NagaraUI::Parchment());
		if (UVerticalBoxSlot* S = Main->AddChildToVerticalBox(Msg)) { S->SetPadding(FMargin(60.f, 60.f)); S->SetHorizontalAlignment(HAlign_Center); }
		if (UNagaraButton* Back = MakeButton(ENagaraButtonKind::BackPlate, LOCTEXT("Back", "BACK"), IdBack, 24.f))
		{
			if (UVerticalBoxSlot* S = Main->AddChildToVerticalBox(Back)) { S->SetHorizontalAlignment(HAlign_Center); }
		}
		PromptText = MakeText(FText::GetEmpty(), 15.f, NagaraUI::Muted());
		if (UOverlaySlot* S = Root->AddChildToOverlay(PromptText)) { S->SetHorizontalAlignment(HAlign_Center); S->SetVerticalAlignment(VAlign_Bottom); S->SetPadding(FMargin(0.f, 0.f, 0.f, 26.f)); }
		return;
	}

	AppliedSnapshot = Settings->CaptureGraphics();
	BuildResolutionList();

	// ---- tabs (mouse / touch targets; Q/E or LB/RB switch them)
	UHorizontalBox* Tabs = WidgetTree->ConstructWidget<UHorizontalBox>(UHorizontalBox::StaticClass());
	if (UVerticalBoxSlot* S = Main->AddChildToVerticalBox(Tabs)) { S->SetHorizontalAlignment(HAlign_Left); S->SetPadding(FMargin(47.f, 40.f, 0.f, 0.f)); }
	for (int32 t = 0; t < static_cast<int32>(ENagaraSettingsTab::Num); ++t)
	{
		if (UNagaraButton* Tab = MakeButton(ENagaraButtonKind::Tab, TabName(t), IdTabBase + t, 16.f))
		{
			if (UHorizontalBoxSlot* S = Tabs->AddChildToHorizontalBox(Tab)) { S->SetPadding(FMargin(0.f, 0.f, 6.f, 0.f)); }
			TabButtons.Add(Tab);
		}
	}

	// ---- the ledger: one dark ruled line per option, label left, value right, emerald scrollbar
	USizeBox* RowsSize = WidgetTree->ConstructWidget<USizeBox>(USizeBox::StaticClass());
	RowsSize->SetWidthOverride(1036.f);
	RowsSize->SetHeightOverride(NagaraUI::IsDesktop() ? 400.f : 380.f);
	RowsScroll = WidgetTree->ConstructWidget<UScrollBox>(UScrollBox::StaticClass());
	RowsScroll->SetScrollbarThickness(FVector2D(8.f, 8.f));
	{
		FScrollBarStyle Bar = RowsScroll->GetWidgetBarStyle();
		FSlateBrush Thumb;
		Thumb.DrawAs = ESlateBrushDrawType::RoundedBox;
		Thumb.OutlineSettings = FSlateBrushOutlineSettings(4.f);
		Thumb.TintColor = FSlateColor(FLinearColor(0.12f, 0.88f, 0.60f, 1.f));
		FSlateBrush Track = Thumb;
		Track.TintColor = FSlateColor(FLinearColor(0.f, 0.f, 0.f, 0.55f));
		Bar.NormalThumbImage = Thumb; Bar.HoveredThumbImage = Thumb; Bar.DraggedThumbImage = Thumb;
		Bar.VerticalBackgroundImage = Track; Bar.HorizontalBackgroundImage = Track;
		RowsScroll->SetWidgetBarStyle(Bar);
	}
	RowsSize->AddChild(RowsScroll);
	if (UVerticalBoxSlot* S = Main->AddChildToVerticalBox(RowsSize)) { S->SetHorizontalAlignment(HAlign_Left); S->SetPadding(FMargin(32.f, 14.f, 0.f, 0.f)); }
	RowsBox = WidgetTree->ConstructWidget<UVerticalBox>(UVerticalBox::StaticClass());
	RowsScroll->AddChild(RowsBox);
	WrapNavigation(RowsBox, true);

	// ---- footer inside the frame: APPLY (Graphics only) left, BACK centre, RESET TAB right
	UHorizontalBox* Footer = WidgetTree->ConstructWidget<UHorizontalBox>(UHorizontalBox::StaticClass());
	if (UVerticalBoxSlot* S = Main->AddChildToVerticalBox(Footer)) { S->SetHorizontalAlignment(HAlign_Fill); S->SetPadding(FMargin(40.f, 18.f, 40.f, 0.f)); }
	ApplyButton = MakeButton(ENagaraButtonKind::Word, LOCTEXT("Apply", "APPLY"), IdApply, 20.f);
	if (ApplyButton) { if (UHorizontalBoxSlot* S = Footer->AddChildToHorizontalBox(ApplyButton)) { S->SetSize(FSlateChildSize(ESlateSizeRule::Fill)); S->SetHorizontalAlignment(HAlign_Left); S->SetVerticalAlignment(VAlign_Center); } }
	if (UNagaraButton* Back = MakeButton(ENagaraButtonKind::BackPlate, LOCTEXT("Back", "BACK"), IdBack, 26.f))
	{
		Footer->AddChildToHorizontalBox(Back);
	}
	if (UNagaraButton* Reset = MakeButton(ENagaraButtonKind::Word, LOCTEXT("ResetTab", "RESET TAB"), IdReset, 20.f))
	{
		if (UHorizontalBoxSlot* S = Footer->AddChildToHorizontalBox(Reset)) { S->SetSize(FSlateChildSize(ESlateSizeRule::Fill)); S->SetHorizontalAlignment(HAlign_Right); S->SetVerticalAlignment(VAlign_Center); }
	}

	// ---- what the focused option does and costs: beside the frame on PC (the reference has none; it is useful)
	if (NagaraUI::IsDesktop())
	{
		USizeBox* DescWidth = WidgetTree->ConstructWidget<USizeBox>(USizeBox::StaticClass());
		DescWidth->SetWidthOverride(330.f);
		if (UOverlaySlot* S = Root->AddChildToOverlay(DescWidth)) { S->SetHorizontalAlignment(HAlign_Right); S->SetVerticalAlignment(VAlign_Center); S->SetPadding(FMargin(0.f, 0.f, 36.f, 20.f)); }
		UVerticalBox* DescCol = WidgetTree->ConstructWidget<UVerticalBox>(UVerticalBox::StaticClass());
		DescWidth->AddChild(DescCol);
		DescTitle = MakeText(FText::GetEmpty(), 22.f, NagaraUI::Gold(), true, 60);
		DescTitle->SetAutoWrapText(true);
		DescBody = MakeText(FText::GetEmpty(), NagaraUI::BodyTextSize, NagaraUI::Parchment());
		DescBody->SetAutoWrapText(true);
		DescCost = MakeText(FText::GetEmpty(), 14.f, NagaraUI::Parchment());
		DescApply = MakeText(FText::GetEmpty(), 14.f, NagaraUI::Muted());
		DescApply->SetAutoWrapText(true);
		DescCol->AddChildToVerticalBox(DescTitle);
		if (UVerticalBoxSlot* S = DescCol->AddChildToVerticalBox(DescBody)) { S->SetPadding(FMargin(0.f, 12.f)); }
		DescCol->AddChildToVerticalBox(DescCost);
		if (UVerticalBoxSlot* S = DescCol->AddChildToVerticalBox(DescApply)) { S->SetPadding(FMargin(0.f, 6.f, 0.f, 18.f)); }
		DescCol->AddChildToVerticalBox(MakeText(LOCTEXT("Legend", "\u25C6 = changed from default"), 12.f, NagaraUI::GoldDim()));
	}

	PromptText = MakeText(FText::GetEmpty(), 15.f, NagaraUI::Muted());
	if (UOverlaySlot* S = Root->AddChildToOverlay(PromptText)) { S->SetHorizontalAlignment(HAlign_Center); S->SetVerticalAlignment(VAlign_Bottom); S->SetPadding(FMargin(0.f, 0.f, 0.f, 24.f)); }

	RebuildRows();
}

void UNagaraSettingsScreen::OnScreenActivated()
{
	// re-opened (CommonUI may reuse a pooled instance): start from what is saved and applied now
	Settings = UNagaraGameUserSettings::Get();
	if (UNagaraGameUserSettings* S = Settings.Get())
	{
		AppliedSnapshot = S->CaptureGraphics();
		bGraphicsDirty = false;
		RefreshRows();
	}
}

void UNagaraSettingsScreen::BuildResolutionList()
{
	UNagaraGameUserSettings* S = Settings.Get();
	TArray<FIntPoint> Supported;
	UKismetSystemLibrary::GetSupportedFullscreenResolutions(Supported);
	for (const FIntPoint& R : Supported)
	{
		if (R.X >= 1280 && R.Y >= 720)
		{
			Resolutions.AddUnique(R);
		}
	}
	if (S)
	{
		Resolutions.AddUnique(S->GetScreenResolution());
		Resolutions.AddUnique(S->GetDesktopResolution());
	}
	if (Resolutions.Num() == 0)
	{
		Resolutions.Add(FIntPoint(1920, 1080)); // fail-closed: never an empty list
	}
	Resolutions.Sort([](const FIntPoint& A, const FIntPoint& B) { return A.X != B.X ? A.X < B.X : A.Y < B.Y; });
}

void UNagaraSettingsScreen::RebuildRows()
{
	if (!RowsBox)
	{
		return;
	}
	RowsBox->ClearChildren();
	ClearItems();
	ForgetButtons(IdArrowBase);
	Options.Empty();

	TArray<FNagaraSettingOption> All;
	BuildOptions(static_cast<ENagaraSettingsTab>(TabIndex), All);
	for (FNagaraSettingOption& O : All)
	{
		if (O.bPCOnly && !NagaraUI::IsDesktop())
		{
			continue;
		}
		Options.Add(MoveTemp(O));
	}

	for (int32 i = 0; i < Options.Num(); ++i)
	{
		UHorizontalBox* Line = WidgetTree->ConstructWidget<UHorizontalBox>(UHorizontalBox::StaticClass());
		if (UVerticalBoxSlot* S = RowsBox->AddChildToVerticalBox(Line)) { S->SetHorizontalAlignment(HAlign_Fill); }
		const int32 Index = AddItem(Line, ENagaraButtonKind::Row, Options[i].Label, 18.f);
		if (UNagaraButton* Row = GetItem(Index))
		{
			if (UHorizontalBoxSlot* S = Cast<UHorizontalBoxSlot>(Row->Slot)) { S->SetSize(FSlateChildSize(ESlateSizeRule::Fill)); S->SetPadding(FMargin(0.f)); }
			Row->SetRestColor(NagaraUI::RowStripe(i % 2 == 1));
		}
		// value arrows for mouse and touch (keys, D-pad and stick use Left / Right on the row)
		for (int32 Side = 0; Side < 2; ++Side)
		{
			if (UNagaraButton* Arrow = MakeButton(ENagaraButtonKind::Word, Side == 0 ? LOCTEXT("ArrowL", "<") : LOCTEXT("ArrowR", ">"), IdArrowBase + i * 2 + Side, 18.f))
			{
				if (UHorizontalBoxSlot* S = Line->AddChildToHorizontalBox(Arrow)) { S->SetVerticalAlignment(VAlign_Center); }
			}
		}
	}

	FocusIndex = 0;
	if (RowsScroll)
	{
		RowsScroll->ScrollToStart();
	}
	RefreshRows();
	UpdateTabBar();
	RefreshPrompt();
	UpdateDescription();
	if (IsActivated())
	{
		RestoreFocus();
	}
}

// ======================================================================== options

void UNagaraSettingsScreen::BuildOptions(ENagaraSettingsTab Tab, TArray<FNagaraSettingOption>& Out)
{
	UNagaraGameUserSettings* S = Settings.Get();
	if (!S)
	{
		return;
	}
	using namespace NagaraSettingsMath;

	const TArray<FText> OffOn = { LOCTEXT("Off", "Off"), LOCTEXT("On", "On") };
	const TArray<FText> Levels = { LOCTEXT("Low", "Low"), LOCTEXT("Medium", "Medium"), LOCTEXT("High", "High"), LOCTEXT("Epic", "Epic") };
	const TArray<FText> HoldToggle = { LOCTEXT("Hold", "Hold"), LOCTEXT("Toggle", "Toggle") };

	auto Choice = [](const FText& Label, const FText& Desc, const FText& Cost, const TArray<FText>& Choices, float Default,
		TFunction<float()> Get, TFunction<void(float)> Set)
	{
		FNagaraSettingOption O;
		O.Label = Label; O.Description = Desc; O.Cost = Cost; O.Choices = Choices; O.Default = Default;
		O.Get = MoveTemp(Get); O.Set = MoveTemp(Set);
		return O;
	};
	auto Slider = [](const FText& Label, const FText& Desc, const FText& Cost, float Min, float Max, float Step, float Fine, float Default,
		TFunction<float()> Get, TFunction<void(float)> Set, TFunction<FText(float)> Fmt)
	{
		FNagaraSettingOption O;
		O.Label = Label; O.Description = Desc; O.Cost = Cost;
		O.Min = Min; O.Max = Max; O.Step = Step; O.FineStep = Fine; O.Default = Default;
		O.Get = MoveTemp(Get); O.Set = MoveTemp(Set); O.Format = MoveTemp(Fmt);
		return O;
	};
	auto Toggle = [&](const FText& Label, const FText& Desc, bool bDefault, bool* Field)
	{
		return Choice(Label, Desc, FText::GetEmpty(), OffOn, bDefault ? 1.f : 0.f,
			[Field]() { return *Field ? 1.f : 0.f; }, [Field](float V) { *Field = V > 0.5f; });
	};
	auto Volume = [&](const FText& Label, const FText& Desc, float Default, float* Field)
	{
		return Slider(Label, Desc, FText::GetEmpty(), 0.f, 100.f, 5.f, 1.f, Default,
			[Field]() { return *Field; }, [Field](float V) { *Field = V; }, [](float V) { return FText::AsNumber(FMath::RoundToInt(V)); });
	};
	auto Quality = [&](const FText& Label, const FText& Desc, const FText& Cost, TFunction<int32()> G, TFunction<void(int32)> St)
	{
		FNagaraSettingOption O = Choice(Label, Desc, Cost, Levels, 2.f,
			[G]() { return static_cast<float>(FMath::Clamp(G(), 0, 3)); }, [St](float V) { St(FMath::RoundToInt(V)); });
		O.bStaged = true;
		return O;
	};

	const FText CostLarge = LOCTEXT("CostLarge", "Effect on frame rate: LARGE");
	const FText CostMedium = LOCTEXT("CostMedium", "Effect on frame rate: medium");
	const FText CostSmall = LOCTEXT("CostSmall", "Effect on frame rate: small");

	switch (Tab)
	{
	case ENagaraSettingsTab::Graphics:
	{
		{
			FNagaraSettingOption O = Choice(LOCTEXT("Preset", "Quality preset"),
				LOCTEXT("PresetDesc", "Sets every quality group below, the render resolution and the fog. Changing any group shows Custom."),
				CostLarge, Levels, static_cast<float>(NagaraDefaults::Preset),
				[S]() { const int32 L = S->GetOverallScalabilityLevel(); return L < 0 ? -1.f : static_cast<float>(FMath::Clamp(L, 0, 3)); },
				[S](float V)
				{
					const int32 L = FMath::Clamp(FMath::RoundToInt(V), 0, 3);
					S->SetOverallScalabilityLevel(L);
					S->SetRenderScalePercent(RenderScaleForPreset(L));
					S->FogQuality = FogForPreset(L);
				});
			O.bStaged = true;
			Out.Add(O);
		}
		{
			FNagaraSettingOption O = Choice(LOCTEXT("Display", "Display mode"),
				LOCTEXT("DisplayDesc", "Fullscreen, windowed fullscreen (borderless) or a window. After Apply you have 15 seconds to keep it, or it goes back."),
				FText::GetEmpty(), { LOCTEXT("Fullscreen", "Fullscreen"), LOCTEXT("Borderless", "Windowed fullscreen"), LOCTEXT("Windowed", "Windowed") },
				0.f,
				[S]() { return static_cast<float>(WindowModeToIndex(S->GetFullscreenMode())); },
				[S](float V) { S->SetFullscreenMode(IndexToWindowMode(FMath::RoundToInt(V))); });
			O.bStaged = true; O.bPCOnly = true;
			Out.Add(O);
		}
		{
			TArray<FText> Names;
			for (const FIntPoint& R : Resolutions)
			{
				Names.Add(FText::Format(LOCTEXT("ResFmt", "{0} x {1}"), FText::AsNumber(R.X, &FNumberFormattingOptions::DefaultNoGrouping()), FText::AsNumber(R.Y, &FNumberFormattingOptions::DefaultNoGrouping())));
			}
			const TArray<FIntPoint> Res = Resolutions;
			const int32 DesktopIndex = FMath::Max(0, Res.IndexOfByKey(S->GetDesktopResolution()));
			FNagaraSettingOption O = Choice(LOCTEXT("Resolution", "Resolution"),
				LOCTEXT("ResDesc", "Screen size. Greyed out in windowed fullscreen, which always uses the desktop size."),
				CostLarge, Names, static_cast<float>(DesktopIndex),
				[S, Res]() { return static_cast<float>(FMath::Max(0, Res.IndexOfByKey(S->GetScreenResolution()))); },
				[S, Res](float V) { const int32 I = FMath::Clamp(FMath::RoundToInt(V), 0, Res.Num() - 1); S->SetScreenResolution(Res[I]); });
			O.bStaged = true; O.bPCOnly = true; O.bWrap = false;
			O.IsEnabled = [S]() { return S->GetFullscreenMode() != EWindowMode::WindowedFullscreen; };
			Out.Add(O);
		}
		{
			FNagaraSettingOption O = Choice(LOCTEXT("FrameCap", "Frame rate limit"),
				LOCTEXT("FrameCapDesc", "The game is held to 30 FPS by default. Stronger machines may choose more. Scripted checks always run at 30."),
				CostLarge, { LOCTEXT("Fps30", "30"), LOCTEXT("Fps60", "60"), LOCTEXT("Fps120", "120"), LOCTEXT("FpsUncapped", "Uncapped") },
				0.f,
				[S]() { return static_cast<float>(FrameCapToIndex(S->GetFrameRateLimit())); },
				[S](float V) { S->SetFrameRateLimit(IndexToFrameCap(FMath::RoundToInt(V))); });
			O.bStaged = true; O.bPCOnly = true;
			Out.Add(O);
		}
		{
			FNagaraSettingOption O = Choice(LOCTEXT("VSync", "VSync"),
				LOCTEXT("VSyncDesc", "Waits for the screen to stop tearing. Can add input delay."), CostSmall, OffOn, 0.f,
				[S]() { return S->IsVSyncEnabled() ? 1.f : 0.f; }, [S](float V) { S->SetVSyncEnabled(V > 0.5f); });
			O.bStaged = true; O.bPCOnly = true;
			Out.Add(O);
		}
		{
			FNagaraSettingOption O = Slider(LOCTEXT("RenderRes", "Render resolution"),
				LOCTEXT("RenderResDesc", "Share of the screen the world is drawn at; the engine's upscaler (TSR) fills in the rest. 100% is native."),
				CostLarge, 50.f, 100.f, 5.f, 1.f, 100.f,
				[S]() { return S->GetRenderScalePercent(); }, [S](float V) { S->SetRenderScalePercent(V); }, &Percent);
			O.bStaged = true;
			Out.Add(O);
		}
		Out.Add(Quality(LOCTEXT("GI", "Global illumination"), LOCTEXT("GIDesc", "The forest's light shafts and darkness depend on this. Low uses the non-Lumen fallback."), CostLarge,
			[S]() { return S->GetGlobalIlluminationQuality(); }, [S](int32 V) { S->SetGlobalIlluminationQuality(V); }));
		Out.Add(Quality(LOCTEXT("Shadows", "Shadows"), LOCTEXT("ShadowsDesc", "Shadow detail and distance."), CostLarge,
			[S]() { return S->GetShadowQuality(); }, [S](int32 V) { S->SetShadowQuality(V); }));
		{
			FNagaraSettingOption O = Choice(LOCTEXT("Fog", "Fog and light shafts"),
				LOCTEXT("FogDesc", "The misty light that falls through the trees. Low keeps plain height fog only."),
				CostLarge, { LOCTEXT("Low", "Low"), LOCTEXT("Medium", "Medium"), LOCTEXT("High", "High") }, static_cast<float>(NagaraDefaults::Fog),
				[S]() { return static_cast<float>(S->FogQuality); }, [S](float V) { S->FogQuality = FMath::Clamp(FMath::RoundToInt(V), 0, 2); });
			O.bStaged = true;
			Out.Add(O);
		}
		Out.Add(Quality(LOCTEXT("ViewDist", "View distance"), LOCTEXT("ViewDistDesc", "How far detail is kept."), CostMedium,
			[S]() { return S->GetViewDistanceQuality(); }, [S](int32 V) { S->SetViewDistanceQuality(V); }));
		Out.Add(Quality(LOCTEXT("Foliage", "Foliage"), LOCTEXT("FoliageDesc", "Density of grass and undergrowth."), CostLarge,
			[S]() { return S->GetFoliageQuality(); }, [S](int32 V) { S->SetFoliageQuality(V); }));
		Out.Add(Quality(LOCTEXT("Textures", "Textures"), LOCTEXT("TexturesDesc", "Texture sharpness. Higher settings need more video memory (the dev laptop's card has 4 GB)."), CostMedium,
			[S]() { return S->GetTextureQuality(); }, [S](int32 V) { S->SetTextureQuality(V); }));
		Out.Add(Quality(LOCTEXT("Effects", "Effects"), LOCTEXT("EffectsDesc", "Particle and effect detail."), CostMedium,
			[S]() { return S->GetVisualEffectQuality(); }, [S](int32 V) { S->SetVisualEffectQuality(V); }));
		Out.Add(Quality(LOCTEXT("PostFx", "Post-processing"), LOCTEXT("PostFxDesc", "Bloom, depth of field and colour effects."), CostMedium,
			[S]() { return S->GetPostProcessingQuality(); }, [S](int32 V) { S->SetPostProcessingQuality(V); }));
		Out.Add(Quality(LOCTEXT("AA", "Anti-aliasing quality"), LOCTEXT("AADesc", "Smooths jagged edges."), CostSmall,
			[S]() { return S->GetAntiAliasingQuality(); }, [S](int32 V) { S->SetAntiAliasingQuality(V); }));
		Out.Add(Choice(LOCTEXT("MotionBlur", "Motion blur"), LOCTEXT("MotionBlurDesc", "Off by default: it smears at 30 FPS. Reduce motion turns it off."), CostSmall,
			{ LOCTEXT("Off", "Off"), LOCTEXT("Low", "Low"), LOCTEXT("High", "High") }, static_cast<float>(NagaraDefaults::MotionBlur),
			[S]() { return static_cast<float>(S->MotionBlurQuality); }, [S](float V) { S->MotionBlurQuality = FMath::Clamp(FMath::RoundToInt(V), 0, 2); }));
		Out.Add(Slider(LOCTEXT("Brightness", "Brightness"), LOCTEXT("BrightnessDesc", "Display gamma. 50 is neutral. Set it so the darkest forest shadows are just visible."), FText::GetEmpty(),
			0.f, 100.f, 5.f, 1.f, NagaraDefaults::Brightness,
			[S]() { return S->Brightness; }, [S](float V) { S->Brightness = V; }, [](float V) { return FText::AsNumber(FMath::RoundToInt(V)); }));
		break;
	}

	case ENagaraSettingsTab::Audio:
	{
		Out.Add(Volume(LOCTEXT("VolMaster", "Master volume"), LOCTEXT("VolMasterDesc", "Everything the game plays."), NagaraDefaults::VolMaster, &S->VolumeMaster));
		Out.Add(Volume(LOCTEXT("VolMusic", "Music"), LOCTEXT("VolMusicDesc", "Score and title music."), NagaraDefaults::VolMusic, &S->VolumeMusic));
		Out.Add(Volume(LOCTEXT("VolFx", "Sound effects"), LOCTEXT("VolFxDesc", "Combat, footsteps and the world's sounds."), NagaraDefaults::VolEffects, &S->VolumeEffects));
		Out.Add(Volume(LOCTEXT("VolAmb", "Ambience"), LOCTEXT("VolAmbDesc", "Forest, water and wind."), NagaraDefaults::VolAmbience, &S->VolumeAmbience));
		Out.Add(Volume(LOCTEXT("VolVoice", "Voice"), LOCTEXT("VolVoiceDesc", "Spoken lines, when voiced lines exist."), NagaraDefaults::VolVoice, &S->VolumeVoice));
		Out.Add(Volume(LOCTEXT("VolUI", "Interface sounds"), LOCTEXT("VolUIDesc", "Menu ticks and confirms."), NagaraDefaults::VolInterface, &S->VolumeInterface));
		FNagaraSettingOption Mute = Toggle(LOCTEXT("MuteBg", "Mute when the game is in the background"), LOCTEXT("MuteBgDesc", "Silences the game when its window loses focus."),
			NagaraDefaults::bMuteInBackground, &S->bMuteInBackground);
		Mute.bPCOnly = true;
		Out.Add(Mute);
		break;
	}

	case ENagaraSettingsTab::Controls:
	{
		FNagaraSettingOption Mouse = Slider(LOCTEXT("MouseSens", "Mouse sensitivity"), LOCTEXT("MouseSensDesc", "How far the camera turns per mouse movement."), FText::GetEmpty(),
			0.1f, 3.f, 0.1f, 0.01f, NagaraDefaults::MouseSensitivity,
			[S]() { return S->MouseSensitivity; }, [S](float V) { S->MouseSensitivity = V; }, &TwoDecimals);
		Mouse.bPCOnly = true;
		Out.Add(Mouse);
		Out.Add(Slider(LOCTEXT("PadLook", "Gamepad look speed"), LOCTEXT("PadLookDesc", "How fast the right stick turns the camera (both directions for now)."), FText::GetEmpty(),
			0.1f, 3.f, 0.1f, 0.01f, NagaraDefaults::GamepadLookSpeed,
			[S]() { return S->GamepadLookSpeed; }, [S](float V) { S->GamepadLookSpeed = V; }, &TwoDecimals));
		Out.Add(Toggle(LOCTEXT("InvertY", "Invert camera Y"), LOCTEXT("InvertYDesc", "Up looks down. Applies to mouse and gamepad together for now."), NagaraDefaults::bInvertLookY, &S->bInvertLookY));
		Out.Add(Slider(LOCTEXT("Vibration", "Vibration"), LOCTEXT("VibrationDesc", "Controller rumble strength. 0 turns it off."), FText::GetEmpty(),
			0.f, 100.f, 10.f, 1.f, NagaraDefaults::Vibration,
			[S]() { return S->Vibration; }, [S](float V) { S->Vibration = V; },
			[](float V) { return V <= 0.f ? LOCTEXT("VibOff", "Off") : Percent(V); }));
		break;
	}

	case ENagaraSettingsTab::Gameplay:
	{
		{
			FNagaraSettingOption O = Choice(LOCTEXT("Difficulty", "Difficulty"),
				FText::Format(LOCTEXT("DifficultyDesc", "Story, Normal or Hard. Preset values are PROPOSED and tuned in playtest. {0}"), NotWiredText()),
				FText::GetEmpty(), { LOCTEXT("Story", "Story"), LOCTEXT("Normal", "Normal"), LOCTEXT("Hard", "Hard") }, static_cast<float>(NagaraDefaults::Difficulty),
				[S]() { return static_cast<float>(S->Difficulty); }, [S](float V) { S->Difficulty = FMath::Clamp(FMath::RoundToInt(V), 0, 2); });
			Out.Add(O);
		}
		Out.Add(Slider(LOCTEXT("Shake", "Camera shake"), FText::Format(LOCTEXT("ShakeDesc", "Strength of hit and impact shakes. {0}"), NotWiredText()), FText::GetEmpty(),
			0.f, 100.f, 10.f, 1.f, NagaraDefaults::CameraShake, [S]() { return S->CameraShake; }, [S](float V) { S->CameraShake = V; }, &Percent));
		Out.Add(Slider(LOCTEXT("HudOpacity", "HUD opacity"), FText::Format(LOCTEXT("HudOpacityDesc", "How solid the on-screen panels are. {0}"), NotWiredText()), FText::GetEmpty(),
			25.f, 100.f, 5.f, 1.f, NagaraDefaults::HudOpacity, [S]() { return S->HudOpacity; }, [S](float V) { S->HudOpacity = V; }, &Percent));
		Out.Add(Slider(LOCTEXT("HudScale", "HUD scale"), FText::Format(LOCTEXT("HudScaleDesc", "Size of the on-screen panels. {0}"), NotWiredText()), FText::GetEmpty(),
			75.f, 125.f, 5.f, 1.f, NagaraDefaults::HudScale, [S]() { return S->HudScale; }, [S](float V) { S->HudScale = V; }, &Percent));
		Out.Add(Toggle(LOCTEXT("ShowMap", "Show minimap and world map panel"), NotWiredText(), true, &S->bShowMap));
		Out.Add(Toggle(LOCTEXT("ShowObjective", "Show objective"), NotWiredText(), true, &S->bShowObjective));
		Out.Add(Toggle(LOCTEXT("CombatText", "Combat feedback text"), NotWiredText(), true, &S->bCombatText));
		Out.Add(Toggle(LOCTEXT("DamageNumbers", "Damage numbers"), NotWiredText(), true, &S->bDamageNumbers));
		Out.Add(Toggle(LOCTEXT("MoveNames", "Move name under the hero"), NotWiredText(), true, &S->bMoveNames));
		Out.Add(Toggle(LOCTEXT("Blood", "Blood"), LOCTEXT("BloodDesc", "Droplets and splats when a blow lands on an enemy."), true, &S->bBlood));
		Out.Add(Choice(LOCTEXT("Hints", "Control hints"), FText::Format(LOCTEXT("HintsDesc", "Automatic shows them in the first loop only. {0}"), NotWiredText()), FText::GetEmpty(),
			{ LOCTEXT("Always", "Always"), LOCTEXT("Automatic", "Automatic"), LOCTEXT("Never", "Never") }, static_cast<float>(NagaraDefaults::ControlHints),
			[S]() { return static_cast<float>(S->ControlHints); }, [S](float V) { S->ControlHints = FMath::Clamp(FMath::RoundToInt(V), 0, 2); }));
		break;
	}

	case ENagaraSettingsTab::Accessibility:
	{
		Out.Add(Toggle(LOCTEXT("Subs", "Subtitles"), LOCTEXT("SubsDesc", "Takes effect when dialogue exists; banners and tips are already text."), true, &S->bSubtitles));
		Out.Add(Choice(LOCTEXT("SubSize", "Subtitle size"), NotWiredText(), FText::GetEmpty(),
			{ LOCTEXT("Small", "Small"), LOCTEXT("Medium", "Medium"), LOCTEXT("Large", "Large"), LOCTEXT("XLarge", "Extra large") }, static_cast<float>(NagaraDefaults::SubtitleSize),
			[S]() { return static_cast<float>(S->SubtitleSize); }, [S](float V) { S->SubtitleSize = FMath::Clamp(FMath::RoundToInt(V), 0, 3); }));
		Out.Add(Slider(LOCTEXT("SubBg", "Subtitle background"), NotWiredText(), FText::GetEmpty(), 0.f, 100.f, 10.f, 1.f, NagaraDefaults::SubtitleBackground,
			[S]() { return S->SubtitleBackground; }, [S](float V) { S->SubtitleBackground = V; }, &Percent));
		Out.Add(Toggle(LOCTEXT("Speaker", "Speaker names"), NotWiredText(), true, &S->bSpeakerNames));
		Out.Add(Choice(LOCTEXT("TextSize", "Menu and HUD text size"), LOCTEXT("TextSizeDesc", "Menus change at once. The HUD follows once it reads this setting."), FText::GetEmpty(),
			{ LOCTEXT("T100", "100%"), LOCTEXT("T125", "125%"), LOCTEXT("T150", "150%") }, static_cast<float>(NagaraDefaults::TextSize),
			[S]() { return static_cast<float>(S->TextSizeIndex); }, [S](float V) { S->TextSizeIndex = FMath::Clamp(FMath::RoundToInt(V), 0, 2); }));
		Out.Add(Choice(LOCTEXT("ColourBlind", "Colour-blind filter"),
			LOCTEXT("ColourBlindDesc", "The engine's colour vision filter. The pair it protects: emerald (you, Astra) against red (enemy attacks)."), FText::GetEmpty(),
			{ LOCTEXT("Off", "Off"), LOCTEXT("Protanopia", "Protanopia"), LOCTEXT("Deuteranopia", "Deuteranopia"), LOCTEXT("Tritanopia", "Tritanopia") },
			static_cast<float>(NagaraDefaults::ColourBlindType),
			[S]() { return static_cast<float>(S->ColourBlindType); }, [S](float V) { S->ColourBlindType = FMath::Clamp(FMath::RoundToInt(V), 0, 3); }));
		{
			FNagaraSettingOption O = Slider(LOCTEXT("CBStrength", "Filter strength"), LOCTEXT("CBStrengthDesc", "How strongly the colour filter corrects."), FText::GetEmpty(),
				0.f, 100.f, 10.f, 1.f, NagaraDefaults::ColourBlindStrength,
				[S]() { return S->ColourBlindStrength; }, [S](float V) { S->ColourBlindStrength = V; }, &Percent);
			O.IsEnabled = [S]() { return S->ColourBlindType != 0; };
			Out.Add(O);
		}
		Out.Add(Toggle(LOCTEXT("ReduceFlash", "Reduce flashing"), FText::Format(LOCTEXT("ReduceFlashDesc", "Softens hurt flashes, Astra bursts and bloom spikes. {0}"), NotWiredText()), false, &S->bReduceFlashing));
		Out.Add(Toggle(LOCTEXT("ReduceMotion", "Reduce motion"), LOCTEXT("ReduceMotionDesc", "Stills the menus (no embers, drifting haze, glow pulses or button scaling) and turns motion blur off. Camera shake goes to 0 once the camera reads it."), false, &S->bReduceMotion));
		Out.Add(Slider(LOCTEXT("EdgeGlow", "Damage edge glow strength"), NotWiredText(), FText::GetEmpty(), 0.f, 150.f, 10.f, 1.f, NagaraDefaults::DamageEdgeGlow,
			[S]() { return S->DamageEdgeGlow; }, [S](float V) { S->DamageEdgeGlow = V; }, &Percent));
		Out.Add(Choice(LOCTEXT("Sprint", "Sprint"), NotWiredText(), FText::GetEmpty(), HoldToggle, 0.f,
			[S]() { return S->bToggleSprint ? 1.f : 0.f; }, [S](float V) { S->bToggleSprint = V > 0.5f; }));
		Out.Add(Choice(LOCTEXT("Block", "Block"), NotWiredText(), FText::GetEmpty(), HoldToggle, 0.f,
			[S]() { return S->bToggleBlock ? 1.f : 0.f; }, [S](float V) { S->bToggleBlock = V > 0.5f; }));
		break;
	}

	default:
		break;
	}
}

// ======================================================================== refresh

FText UNagaraSettingsScreen::FormatValue(const FNagaraSettingOption& O, float V) const
{
	if (O.Choices.Num() > 0)
	{
		const int32 I = FMath::RoundToInt(V);
		if (I < 0)
		{
			return LOCTEXT("Custom", "Custom");
		}
		return O.Choices.IsValidIndex(I) ? O.Choices[I] : FText::GetEmpty();
	}
	return O.Format ? O.Format(V) : FText::AsNumber(FMath::RoundToInt(V));
}

void UNagaraSettingsScreen::RefreshRows()
{
	for (int32 i = 0; i < Options.Num(); ++i)
	{
		const FNagaraSettingOption& O = Options[i];
		const float V = O.Get ? O.Get() : 0.f;
		if (UNagaraButton* Row = GetItem(i))
		{
			Row->SetValueText(FormatValue(O, V));
			Row->SetChangedMark(!FMath::IsNearlyEqual(V, O.Default, 0.001f));
		}
		SetItemEnabled(i, !O.IsEnabled || O.IsEnabled());
	}
	if (ApplyButton)
	{
		ApplyButton->SetVisibility(IsGraphicsTab() ? ESlateVisibility::Visible : ESlateVisibility::Collapsed);
		ApplyButton->SetIsEnabled(bGraphicsDirty);
	}
}

void UNagaraSettingsScreen::UpdateTabBar()
{
	for (int32 t = 0; t < TabButtons.Num(); ++t)
	{
		if (TabButtons[t])
		{
			TabButtons[t]->SetActive(t == TabIndex);
		}
	}
}

void UNagaraSettingsScreen::UpdateDescription()
{
	if (!DescTitle)
	{
		return;
	}
	if (!Options.IsValidIndex(FocusIndex))
	{
		DescTitle->SetText(FText::GetEmpty());
		DescBody->SetText(FText::GetEmpty());
		DescCost->SetText(FText::GetEmpty());
		DescApply->SetText(FText::GetEmpty());
		return;
	}
	const FNagaraSettingOption& O = Options[FocusIndex];
	DescTitle->SetText(O.Label);
	DescBody->SetText(O.Description);
	DescCost->SetText(O.Cost);
	FText Apply = O.bStaged ? LOCTEXT("ApplyStaged", "Applies when you press Apply.") : LOCTEXT("ApplyLive", "Applies at once.");
	DescApply->SetText(FText::Format(LOCTEXT("ApplyFmt", "{0}  Restart needed: {1}"), Apply, O.bRestart ? LOCTEXT("Yes", "Yes") : LOCTEXT("No", "No")));
}

void UNagaraSettingsScreen::OnFocusChanged(int32 NewIndex)
{
	if (RowsScroll && GetItem(NewIndex))
	{
		RowsScroll->ScrollWidgetIntoView(GetItem(NewIndex), true, EDescendantScrollDestination::IntoView);
	}
	UpdateDescription();
}

FText UNagaraSettingsScreen::GetPromptText(ECommonInputType InputType) const
{
	if (InputType == ECommonInputType::Touch)
	{
		return FText::GetEmpty();
	}
	if (InputType == ECommonInputType::Gamepad)
	{
		return IsGraphicsTab()
			? LOCTEXT("SetPadGfx", "(D-pad) Change   (X) Apply   (Y) Reset tab   (B) Back")
			: LOCTEXT("SetPad", "(D-pad) Change   (Y) Reset tab   (B) Back");
	}
	return IsGraphicsTab()
		? LOCTEXT("SetKeysGfx", "Left/Right  Change    F  Apply    R  Reset tab    Esc  Back")
		: LOCTEXT("SetKeys", "Left/Right  Change    R  Reset tab    Esc  Back");
}

// ======================================================================== input

void UNagaraSettingsScreen::OnAdjustItem(int32 Index, int32 Direction, bool bFine)
{
	ChangeValue(Index, Direction, bFine, false);
}

void UNagaraSettingsScreen::OnActivateItem(int32 Index)
{
	// Confirm, click or tap on a list steps it forward (wrapping); sliders use Left / Right or their arrows
	if (Options.IsValidIndex(Index) && Options[Index].Choices.Num() > 0)
	{
		ChangeValue(Index, +1, false, true);
	}
}

void UNagaraSettingsScreen::ChangeValue(int32 Index, int32 Direction, bool bFine, bool bForceWrap)
{
	UNagaraGameUserSettings* S = Settings.Get();
	if (!S || !Options.IsValidIndex(Index) || !IsItemUsable(Index))
	{
		return;
	}
	const FNagaraSettingOption& O = Options[Index];
	if (!O.Get || !O.Set)
	{
		return;
	}
	const float Old = O.Get();
	float New = Old;
	if (O.Choices.Num() > 0)
	{
		const int32 N = O.Choices.Num();
		const int32 Cur = FMath::RoundToInt(Old);
		if (Cur < 0)
		{
			New = static_cast<float>(NagaraDefaults::Preset); // from "Custom", the first step lands on the default preset
		}
		else if (O.bWrap || bForceWrap)
		{
			New = static_cast<float>((Cur + Direction + N) % N);
		}
		else
		{
			New = static_cast<float>(FMath::Clamp(Cur + Direction, 0, N - 1));
		}
	}
	else
	{
		New = NagaraSettingsMath::StepValue(Old, Direction, bFine ? O.FineStep : O.Step, O.Min, O.Max, false);
	}
	if (FMath::IsNearlyEqual(New, Old))
	{
		return;
	}
	O.Set(New);
	if (O.bStaged)
	{
		bGraphicsDirty = true;
	}
	else
	{
		S->ApplyRuntime(GetWorld());
	}
	RefreshRows();
	UpdateDescription();
}

bool UNagaraSettingsScreen::HandleExtraKey(const FKey& Key)
{
	if (!Settings.IsValid())
	{
		return false;
	}
	if (Key == EKeys::Q || Key == EKeys::Gamepad_LeftShoulder)
	{
		SwitchTab(-1);
		return true;
	}
	if (Key == EKeys::E || Key == EKeys::Gamepad_RightShoulder)
	{
		SwitchTab(+1);
		return true;
	}
	if (Key == EKeys::F || Key == EKeys::Gamepad_FaceButton_Left)
	{
		if (IsGraphicsTab() && bGraphicsDirty)
		{
			ApplyGraphicsNow(nullptr);
		}
		return true;
	}
	if (Key == EKeys::R || Key == EKeys::Gamepad_FaceButton_Top)
	{
		AskResetTab();
		return true;
	}
	return false;
}

void UNagaraSettingsScreen::OnButtonClicked(int32 Id)
{
	if (Id == IdBack)
	{
		OnBack();
	}
	else if (Id == IdApply)
	{
		if (IsGraphicsTab() && bGraphicsDirty)
		{
			ApplyGraphicsNow(nullptr);
		}
	}
	else if (Id == IdReset)
	{
		AskResetTab();
	}
	else if (Id >= IdTabBase && Id < IdTabBase + static_cast<int32>(ENagaraSettingsTab::Num))
	{
		SwitchTabTo(Id - IdTabBase);
	}
	else if (Id >= IdArrowBase)
	{
		const int32 Row = (Id - IdArrowBase) / 2;
		const int32 Dir = ((Id - IdArrowBase) % 2 == 0) ? -1 : +1;
		if (IsItemUsable(Row))
		{
			SetFocusIndex(Row);
			ChangeValue(Row, Dir, false, false);
		}
	}
}

// ======================================================================== tabs, apply, reset, back

void UNagaraSettingsScreen::SwitchTab(int32 Delta)
{
	const int32 Num = static_cast<int32>(ENagaraSettingsTab::Num);
	SwitchTabTo((TabIndex + Delta + Num) % Num); // tabs wrap at the ends (design sec. 4.6)
}

void UNagaraSettingsScreen::SwitchTabTo(int32 NewTab)
{
	if (NewTab == TabIndex)
	{
		return;
	}
	TWeakObjectPtr<UNagaraSettingsScreen> Self(this);
	LeaveGraphicsThen([Self, NewTab]()
	{
		if (UNagaraSettingsScreen* Me = Self.Get())
		{
			Me->SaveLive();
			Me->TabIndex = NewTab;
			Me->RebuildRows();
		}
	});
}

void UNagaraSettingsScreen::LeaveGraphicsThen(TFunction<void()> Next)
{
	if (!(IsGraphicsTab() && bGraphicsDirty))
	{
		Next();
		return;
	}
	TWeakObjectPtr<UNagaraSettingsScreen> Self(this);
	UNagaraConfirmDialog::Open(GetOwningPlayer(), LOCTEXT("ApplyQTitle", "Apply changes?"),
		LOCTEXT("ApplyQBody", "Some graphics changes are not applied yet."),
		LOCTEXT("ApplyQYes", "APPLY"), LOCTEXT("ApplyQNo", "DISCARD"),
		[Self, Next]() { if (UNagaraSettingsScreen* Me = Self.Get()) { Me->ApplyGraphicsNow(Next); } },
		[Self, Next]() { if (UNagaraSettingsScreen* Me = Self.Get()) { Me->DiscardGraphics(); Next(); } },
		[]() { /* Cancel: stay on the tab */ });
}

void UNagaraSettingsScreen::ApplyGraphicsNow(TFunction<void()> Then)
{
	UNagaraGameUserSettings* S = Settings.Get();
	if (!S)
	{
		return;
	}
	const FNagaraGraphicsSnapshot Before = AppliedSnapshot;
	S->ApplyGraphics();
	bGraphicsDirty = false;
	const FNagaraGraphicsSnapshot After = S->CaptureGraphics();
	const bool bDisplayChanged = Before.WindowMode != After.WindowMode || Before.Resolution != After.Resolution;

	if (!bDisplayChanged || !NagaraUI::IsDesktop())
	{
		AppliedSnapshot = After;
		RefreshRows();
		if (Then) { Then(); }
		return;
	}

	// display-mode safety: keep within 15 s or it goes back (running out counts as Revert)
	TWeakObjectPtr<UNagaraSettingsScreen> Self(this);
	UNagaraConfirmDialog::Open(GetOwningPlayer(), LOCTEXT("KeepTitle", "Keep these display settings?"), LOCTEXT("KeepBody", "The display mode or resolution changed."),
		LOCTEXT("Keep", "KEEP"), LOCTEXT("Revert", "REVERT"),
		[Self, After, Then]()
		{
			if (UNagaraSettingsScreen* Me = Self.Get())
			{
				Me->AppliedSnapshot = After;
				if (UNagaraGameUserSettings* St = Me->Settings.Get()) { St->SaveSettings(); }
				Me->RefreshRows();
			}
			if (Then) { Then(); }
		},
		[Self, Before, Then]()
		{
			if (UNagaraSettingsScreen* Me = Self.Get())
			{
				if (UNagaraGameUserSettings* St = Me->Settings.Get())
				{
					St->SetFullscreenMode(NagaraSettingsMath::IndexToWindowMode(Before.WindowMode));
					St->SetScreenResolution(Before.Resolution);
					St->ApplyResolutionSettings(false);
					St->SaveSettings();
					Me->AppliedSnapshot = St->CaptureGraphics();
				}
				Me->RefreshRows();
			}
			if (Then) { Then(); }
		},
		nullptr, 15.f);
}

void UNagaraSettingsScreen::DiscardGraphics()
{
	if (UNagaraGameUserSettings* S = Settings.Get())
	{
		S->RestoreGraphics(AppliedSnapshot);
	}
	bGraphicsDirty = false;
	RefreshRows();
}

void UNagaraSettingsScreen::AskResetTab()
{
	TWeakObjectPtr<UNagaraSettingsScreen> Self(this);
	UNagaraConfirmDialog::Open(GetOwningPlayer(), LOCTEXT("ResetTitle", "Reset this tab?"),
		FText::Format(LOCTEXT("ResetBody", "Every option on {0} goes back to its default."), TabName(TabIndex)),
		LOCTEXT("ResetYes", "RESET"), LOCTEXT("ResetNo", "CANCEL"),
		[Self]() { if (UNagaraSettingsScreen* Me = Self.Get()) { Me->ResetTab(); } });
}

void UNagaraSettingsScreen::ResetTab()
{
	UNagaraGameUserSettings* S = Settings.Get();
	if (!S)
	{
		return;
	}
	// in list order: the preset comes first, so the single groups below land on the same defaults
	for (const FNagaraSettingOption& O : Options)
	{
		if (O.Set)
		{
			O.Set(O.Default);
		}
	}
	if (IsGraphicsTab())
	{
		bGraphicsDirty = true;
	}
	else
	{
		S->ApplyRuntime(GetWorld());
		SaveLive();
	}
	RefreshRows();
	UpdateDescription();
}

void UNagaraSettingsScreen::SaveLive()
{
	if (UNagaraGameUserSettings* S = Settings.Get())
	{
		S->SaveSettings();
	}
}

void UNagaraSettingsScreen::OnBack()
{
	TWeakObjectPtr<UNagaraSettingsScreen> Self(this);
	LeaveGraphicsThen([Self]()
	{
		if (UNagaraSettingsScreen* Me = Self.Get())
		{
			Me->SaveLive();
			Me->CloseScreen();
		}
	});
}

#undef LOCTEXT_NAMESPACE
