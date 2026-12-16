// NAGARA - in-game HUD.

#include "NagaraHUD.h"
#include "NagaraHUDPalette.h"
#include "NagaraCharacter.h"
#include "NagaraCombatComponent.h"
#include "NagaraEnemy.h"
#include "NagaraBoss.h"
#include "NagaraEnemyCoordinatorSubsystem.h"
#include "NagaraEnemyRules.h"
#include "NagaraGameUserSettings.h"
#include "NagaraBoonDraft.h"
#include "NagaraBoonScreen.h"
#include "NagaraGearScreen.h"
#include "NagaraProfileSave.h"
#include "NagaraPauseScreen.h"
#include "NagaraPlayerController.h"
#include "NagaraUIManager.h"
#include "UnrealClient.h"
#include "Engine/Engine.h"
#include "Engine/GameViewportClient.h"
#include "Widgets/SViewport.h"
#include "NagaraInteractable.h"
#include "NagaraRouteSubsystem.h"
#include "NagaraMapGenerator.h"
#include "NagaraRunGenerator.h"
#include "NagaraRunSubsystem.h"
#include "NagaraStorySubsystem.h"
#include "NagaraConfirmDialog.h"
#include "NagaraDeathScreen.h"
#include "NagaraModeScreen.h"
#include "NagaraTitleScreen.h"
#include "NagaraSettingsScreen.h"
#include "NagaraMovesScreen.h"
#include "NagaraSideMission.h"
#include "NagaraTerrainActor.h"
#include "Camera/PlayerCameraManager.h"
#include "CanvasItem.h"
#include "Engine/Canvas.h"
#include "Engine/GameInstance.h"
#include "Engine/Texture2D.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "Fonts/FontMeasure.h"
#include "Framework/Application/SlateApplication.h"
#include "GameFramework/Pawn.h"
#include "GameFramework/PlayerController.h"
#include "HAL/IConsoleManager.h"
#include "InputCoreTypes.h"
#include "RenderUtils.h"
#include "Rendering/SlateRenderer.h"
#include "Styling/CoreStyle.h"
#include "TextureResource.h"
#include "Engine/Font.h"
#include "UObject/ConstructorHelpers.h"
#include "NagaraBiome.h"
#include "NagaraCLI.h"
#include "NagaraMapLayout.h"
#include "NagaraTerrain.h"
#include "Components/InstancedStaticMeshComponent.h"
#include "Components/PrimitiveComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "Engine/Texture.h"
#include "Materials/MaterialInstance.h"
#include "Materials/MaterialInterface.h"
#include "Misc/PackageName.h"

DEFINE_LOG_CATEGORY_STATIC(LogNagaraDevPin, Log, All);

static TAutoConsoleVariable<int32> CVarDevPin(
	TEXT("nagara.HUD.DevPin"), -1,
	TEXT("Top-right developer location/surface trace card: -1 = on in live play (off in automated checks), 0 = off, 1 = force on"));

static TAutoConsoleVariable<int32> CVarShowMoves(
	TEXT("nagara.HUD.ShowMoves"), 0,
	TEXT("1 = always show the controls and move list (otherwise hold H)"));

static TAutoConsoleVariable<int32> CVarShowHUD(
	TEXT("nagara.HUD.Show"), 1,
	TEXT("0 = hide the whole HUD (clean screenshots)"));

// palette: obsidian, royal gold, emerald, parchment for body text (shared with NagaraHUDArt.cpp)
using namespace NagaraHUDPalette;

namespace
{
	struct FMoveLine { const TCHAR* Input; const TCHAR* Name; const TCHAR* Step; };
	// Step = the attack that lights the line up while it plays
	const FMoveLine MoveLines[] = {
		{ TEXT("L  L  L"),          TEXT("Light string"),                TEXT("Light3") },
		{ TEXT("L  L  H  L"),       TEXT("Finisher"),                    TEXT("Finisher") },
		{ TEXT("L  H  L"),          TEXT("Rising Slash > Skyfall"),      TEXT("Skyfall") },
		{ TEXT("H  H  H"),          TEXT("Cleave > Earthshaker"),        TEXT("Earthshaker") },
		{ TEXT("hold H"),           TEXT("Charged heavy (breaks guard)"), TEXT("ChargedHeavy") },
		{ TEXT("Sprint + L"),       TEXT("Dash Strike"),                 TEXT("DashStrike") },
		{ TEXT("Dodge, then L"),    TEXT("Evasive Slash"),               TEXT("EvasiveSlash") },
		{ TEXT("Crimson mark, L"),  TEXT("Execution (parry / break)"),   TEXT("Execution") },
	};

	struct FControlLine { const TCHAR* Key; const TCHAR* Action; };
	const FControlLine ControlLines[] = {
		{ TEXT("LMB"), TEXT("Light attack  (L)") },
		{ TEXT("F"), TEXT("Heavy attack  (H), hold to charge") },
		{ TEXT("RMB"), TEXT("Block  (tap just before a hit: perfect block)") },
		{ TEXT("Ctrl"), TEXT("Dodge") },
		{ TEXT("E"), TEXT("Astra (selected)") },
		{ TEXT("1-4"), TEXT("Breaker / Serpent / Bastion / Storm  (D-pad)") },
		{ TEXT("Shift"), TEXT("Sprint") },
		{ TEXT("Space"), TEXT("Jump") },
		{ TEXT("Q / G"), TEXT("Pick / use item  (LB / RT)") },
		{ TEXT("Tab"), TEXT("Map  (drag, wheel to zoom)") },
	};

	FLinearColor BuffColor(const FString& Name)
	{
		if (Name == TEXT("Might")) { return FLinearColor(1.f, 0.45f, 0.08f); }
		if (Name == TEXT("Swiftness")) { return FLinearColor(0.25f, 0.65f, 1.f); }
		return Gold; // Ward
	}
}

ANagaraHUD::ANagaraHUD()
{
	static ConstructorHelpers::FObjectFinder<UFont> Roboto(TEXT("/Engine/EngineFonts/Roboto.Roboto"));
	RuntimeFont = Roboto.Object;
}

// ------------------------------------------------------------------ helpers

FSlateFontInfo ANagaraHUD::Font(float Size, bool bBold) const
{
	return FCoreStyle::GetDefaultFontStyle(bBold ? "BoldCondensed" : "Regular", FMath::Max(6, FMath::RoundToInt(Size * S)));
}

FVector2D ANagaraHUD::Measure(const FString& Text, const FSlateFontInfo& InFont) const
{
	if (!FSlateApplication::IsInitialized() || S <= 0.f)
	{
		return FVector2D::ZeroVector;
	}
	const FVector2D Px = FSlateApplication::Get().GetRenderer()->GetFontMeasureService()->Measure(Text, InFont);
	return Px / S;
}

void ANagaraHUD::Label(const FString& Text, float X, float Y, const FSlateFontInfo& InFont, FLinearColor Color, EAlign Align)
{
	Color.A *= HudOpacityScale;
	if (Text.IsEmpty() || Color.A <= 0.01f || !RuntimeFont)
	{
		return;
	}
	if (Align != EAlign::Left)
	{
		const float TextW = Measure(Text, InFont).X;
		X -= Align == EAlign::Center ? TextW * 0.5f : TextW;
	}
	FCanvasTextItem Item(FVector2D(X * S, Y * S), FText::FromString(Text), InFont, Color);
	Item.Font = RuntimeFont; // the canvas only takes the crisp Slate path when a runtime-cached font is attached
	Item.BlendMode = SE_BLEND_Translucent;
	Item.EnableShadow(FLinearColor(0.f, 0.f, 0.f, Color.A * 0.85f), FVector2D(1.f, 1.f) * FMath::Max(1.f, S));
	Canvas->DrawItem(Item);
}

void ANagaraHUD::Box(float X, float Y, float BoxW, float BoxH, const FLinearColor& Color)
{
	FLinearColor C = Color;
	C.A *= HudOpacityScale;
	if (BoxW > 0.f && BoxH > 0.f && C.A > 0.003f)
	{
		DrawRect(C, X * S, Y * S, BoxW * S, BoxH * S);
	}
}

void ANagaraHUD::Frame(float X, float Y, float BoxW, float BoxH, const FLinearColor& Color, float Thickness)
{
	Box(X, Y, BoxW, Thickness, Color);
	Box(X, Y + BoxH - Thickness, BoxW, Thickness, Color);
	Box(X, Y + Thickness, Thickness, BoxH - 2.f * Thickness, Color);
	Box(X + BoxW - Thickness, Y + Thickness, Thickness, BoxH - 2.f * Thickness, Color);
}

void ANagaraHUD::Panel(float X, float Y, float PanelW, float PanelH, float Corner)
{
	UTexture2D* Art = HudTex(TEXT("T_HUD_Panel"));
	if (!Art)
	{
		Box(X, Y, PanelW, PanelH, NagaraHUDPalette::A(Obsidian, 0.96f));
		Frame(X, Y, PanelW, PanelH, GoldDim);
		return;
	}
	const float C = FMath::Min3(Corner, PanelW * 0.5f, PanelH * 0.5f);
	const float Xs[] = { X, X + C, X + PanelW - C, X + PanelW }, Ys[] = { Y, Y + C, Y + PanelH - C, Y + PanelH };
	constexpr float UV[] = { 0.f, 0.375f, 0.625f, 1.f };
	for (int32 Row = 0; Row < 3; ++Row)
	{
		for (int32 Col = 0; Col < 3; ++Col)
		{
			Tex(Art, Xs[Col], Ys[Row], Xs[Col + 1] - Xs[Col], Ys[Row + 1] - Ys[Row], FLinearColor::White, UV[Col], UV[Row], UV[Col + 1], UV[Row + 1]);
		}
	}
}

void ANagaraHUD::Diamond(float CX, float CY, float Radius, const FLinearColor& Color)
{
	FLinearColor C = Color;
	C.A *= HudOpacityScale;
	if (Radius <= 0.f || C.A <= 0.003f)
	{
		return;
	}
	const FVector2D Top((CX) * S, (CY - Radius) * S);
	const FVector2D Bottom((CX) * S, (CY + Radius) * S);
	const FVector2D Left((CX - Radius) * S, CY * S);
	const FVector2D Right((CX + Radius) * S, CY * S);
	FCanvasTriangleItem Upper(Left, Top, Right, GWhiteTexture);
	Upper.SetColor(C);
	Upper.BlendMode = SE_BLEND_Translucent;
	Canvas->DrawItem(Upper);
	FCanvasTriangleItem Lower(Left, Right, Bottom, GWhiteTexture);
	Lower.SetColor(C);
	Lower.BlendMode = SE_BLEND_Translucent;
	Canvas->DrawItem(Lower);
}

// ------------------------------------------------------------------ frame

void ANagaraHUD::DrawHUD()
{
	Super::DrawHUD();

	const APawn* Pawn = GetOwningPawn();
	const UNagaraCombatComponent* Combat = Pawn ? Pawn->FindComponentByClass<UNagaraCombatComponent>() : nullptr;
	if (!Combat || !Canvas || !GetWorld() || CVarShowHUD.GetValueOnGameThread() == 0)
	{
		return;
	}

	// the Storm's cut-scene has the screen to itself, between two black bars
	if (const ANagaraCharacter* Hero = Cast<ANagaraCharacter>(Pawn); Hero && Hero->GetAstraCineWeight() > 0.f)
	{
		const float Bar = Canvas->ClipY * 0.11f * Hero->GetAstraCineWeight();
		DrawRect(FLinearColor::Black, 0.f, 0.f, Canvas->ClipX, Bar);
		DrawRect(FLinearColor::Black, 0.f, Canvas->ClipY - Bar, Canvas->ClipX, Bar);
		if (Hero->GetAstraCineWeight() > 0.5f) { return; }
	}

	const UNagaraGameUserSettings* Settings = UNagaraGameUserSettings::Get();
	HudOpacityScale = Settings ? FMath::Clamp(Settings->HudOpacity / 100.f, 0.f, 1.f) : 1.f;
	const float UserScale = Settings ? FMath::Clamp(Settings->HudScale / 100.f, 0.7f, 1.4f) : 1.f;
	const bool bShowObj = !Settings || Settings->bShowObjective;
	const bool bShowCombatText = !Settings || Settings->bCombatText;
	const bool bShowMoveNames = !Settings || Settings->bMoveNames;
	const bool bSpeakerNames = !Settings || Settings->bSpeakerNames;
	const int32 HintMode = Settings ? Settings->ControlHints : NagaraDefaults::ControlHints;
	const float EdgeScale = Settings
		? ((Settings->bReduceFlashing ? 0.35f : 1.f) * FMath::Clamp(Settings->DamageEdgeGlow / 100.f, 0.f, 1.5f))
		: 1.f;

	S = (Canvas->ClipY / 1080.f) * UserScale;
	W = Canvas->ClipX / FMath::Max(S, 0.01f);
	H = 1080.f / UserScale;
	Time = GetWorld()->GetTimeSeconds();
	const float Dt = FMath::Min(GetWorld()->GetDeltaSeconds(), 0.1f);
	if (FirstDrawTime < 0.0)
	{
		FirstDrawTime = Time;
	}
	const UNagaraRouteSubsystem* Route = GetWorld()->GetSubsystem<UNagaraRouteSubsystem>();

	if (bWaypoint && FVector::DistSquared2D(Waypoint, Pawn->GetActorLocation()) < FMath::Square(800.f)) { bWaypoint = false; }

	static const bool bTour = FParse::Param(FCommandLine::Get(), TEXT("NagaraUITour"));
	if (bTour) { TickUITour(); }
	// a menu has the screen to itself, and so does the map (which keeps the damage warnings: the fight goes on behind it)
	const ANagaraPlayerController* NPC = Cast<ANagaraPlayerController>(GetOwningPlayerController());
	if (const UNagaraUIManager* UI = NPC ? UNagaraUIManager::Get(NPC) : nullptr; UI && UI->HasActiveUI()) { return; }
	if (NPC && NPC->IsFullMapOpen())
	{
		DrawFullMap(MapGenerator.Get());
		DrawWarnings(Combat, Dt, EdgeScale);
		DrawVitals(Combat, Dt);
		return;
	}
	DrawWarnings(Combat, Dt, EdgeScale);
	DrawEnemyTellsAndPosture();
	DrawBossBar();
	if (Route)
	{
		DrawBanner(Route);
		if (bShowObj)
		{
			DrawObjective(Route);
			DrawCompass(Route);
		}
		if (!Route->IsForestDraft() || !Settings || Settings->bSubtitles) { DrawWhisper(Route, bSpeakerNames); }
	}
	DrawRunPanel(Combat);
	DrawDevInspectPanel();
	DrawVitals(Combat, Dt);
	DrawBreath(Combat, Dt);
	DrawCombatText(Combat, bShowCombatText, bShowMoveNames);
	DrawInteractPrompt();
	DrawMoves(Combat, Dt, HintMode);
	DrawFullMap(MapGenerator.Get()); // shut: lets go of the drag
}

static int32 TourEnter = 0;

void ANagaraHUD::TickUITour()
{
	const double Now = FPlatformTime::Seconds(); // real time: the menus pause the world
	if (TourStart < 0.0) { TourStart = Now + 12.0; }
	ANagaraCharacter* Hero = Cast<ANagaraCharacter>(GetOwningPawn());
	ANagaraPlayerController* PC = Cast<ANagaraPlayerController>(GetOwningPlayerController());
	if (!Hero || !PC) { return; }
	UNagaraCombatComponent* Combat = Hero->GetCombat();
	auto Shot = [](const TCHAR* Name)
	{
		FString Dir;
		if (!FParse::Value(FCommandLine::Get(), TEXT("NagaraShotDir="), Dir)) { Dir = FPaths::ProjectSavedDir() / TEXT("Screenshots"); }
		FScreenshotRequest::RequestScreenshot(Dir / (FString(TEXT("UI_")) + Name + TEXT(".png")), true, false);
	};
	auto CloseMenus = [PC]() { if (UNagaraUIManager* UI = UNagaraUIManager::Get(PC)) { UI->ClearAll(true); } PC->SetPause(false); };
	auto Hit = [Hero, Combat](float Share)
	{
		FNagaraHit H;
		H.Damage = Combat->GetMaxHP() * Share;
		H.Origin = Hero->GetActorLocation() + FVector(100.f, 0.f, 0.f);
		Hero->ReceiveCombatHit(H);
	};
	// a real mouse event at a share of the viewport, through Slate, the way the player's mouse arrives
	auto Mouse = [](float FX, float FY, int32 Button) // 0 move, 1 press, 2 release
	{
		const TSharedPtr<SViewport> View = GEngine->GameViewport ? GEngine->GameViewport->GetGameViewportWidget() : nullptr;
		if (!View) { return; }
		static FVector2D Last = FVector2D::ZeroVector;
		const FVector2D At = View->GetCachedGeometry().LocalToAbsolute(View->GetCachedGeometry().GetLocalSize() * FVector2D(FX, FY));
		FSlateApplication& App = FSlateApplication::Get();
		const TSet<FKey> Held = Button == 1 ? TSet<FKey>{ EKeys::LeftMouseButton } : TSet<FKey>();
		const FPointerEvent Event(0, At, Last, Held, Button == 0 ? EKeys::Invalid : EKeys::LeftMouseButton, 0.f, FModifierKeysState());
		Last = At;
		if (Button == 0) { App.ProcessMouseMoveEvent(Event); }
		else if (Button == 1) { App.ProcessMouseButtonDownEvent(nullptr, Event); }
		else { App.ProcessMouseButtonUpEvent(Event); }
	};
	// the real cursor takes over again every frame, so a hover is re-sent until it is let go
	static FVector2D Hold(-1.0, -1.0);
	if (Hold.X >= 0.0) { Mouse(float(Hold.X), float(Hold.Y), 0); }
	auto Key = [](const FKey& K)
	{
		const FKeyEvent E(K, FModifierKeysState(), 0, false, 0, 0);
		FSlateApplication::Get().ProcessKeyDownEvent(E);
		FSlateApplication::Get().ProcessKeyUpEvent(E);
	};
	auto LookAt = [Hero, PC](const FVector& At) { PC->SetControlRotation(FRotator(-2.f, (At - Hero->GetActorLocation()).Rotation().Yaw, 0.f)); };
	const double At = Now - TourStart;
	if ((At > 4.0 && At < 5.4) || (At > 9.0 && At < 9.8))
	{
		UE_LOG(LogTemp, Display, TEXT("NAGARA_UITOUR t=%.2f health shown %.3f trail %.3f, astra shown %.3f trail %.3f"), At, ShownHP, GhostHP, ShownEnergy, GhostEnergy);
	}
	struct FStep { float At; TFunction<void()> Do; };
	const FStep Steps[] = {
		{ 0.f, [&]() { Combat->Heal(1.0e6f); Combat->AddAstraEnergy(1.0e6f); } },
		{ 3.f, [&]() { Shot(TEXT("01_Full")); } },
		{ 4.f, [&]() { Hit(0.45f); } },
		{ 4.2f, [&]() { Shot(TEXT("02_Hurt")); } },
		{ 6.f, [&]() { Hit(0.35f); Combat->AddAstraEnergy(-0.6f * Combat->GetMaxAstraEnergy()); } },
		{ 8.f, [&]() { Shot(TEXT("03_Low")); } },
		{ 9.f, [&]() { Combat->Heal(0.5f * Combat->GetMaxHP()); Combat->AddAstraEnergy(0.4f * Combat->GetMaxAstraEnergy()); } },
		{ 9.1f, [&]() { Shot(TEXT("04_Heal")); } },
		{ 11.f, [&]() { PC->ToggleFullMap(); } },
		{ 13.f, [&]() { Shot(TEXT("05_Map")); } },
		{ 14.f, [&]() { for (int32 i = 0; i < 4; ++i) { PC->MapZoomIn(); } } },
		{ 14.8f, [&]() { Shot(TEXT("06_MapZoom")); } },
		{ 15.f, [&]() { for (int32 i = 0; i < 12; ++i) { PC->MapZoomOut(); } } },
		{ 15.5f, [&]() { Hold = FVector2D(0.5, 0.45); } },
		{ 15.6f, [&]() { Mouse(0.5f, 0.45f, 1); } },
		{ 15.7f, [&]() { Mouse(0.5f, 0.45f, 2); } },
		{ 15.9f, [&]() { UE_LOG(LogTemp, Display, TEXT("NAGARA_UITOUR [%s] a click on the map sets a mark"), bWaypoint ? TEXT("PASS") : TEXT("FAIL")); Hold = FVector2D(0.88, 0.24); } },
		{ 16.1f, [&]() { Shot(TEXT("06b_MapMark")); } },
		{ 16.4f, [&]() { Hold.X = -1.0; PC->ToggleFullMap(); } },
		{ 16.8f, [&]() { Shot(TEXT("06c_HudMark")); } },
		{ 17.f, [&]() { UNagaraBoonScreen::OpenDraft(PC, NagaraBoonRules::RollOpening(7, 1, Combat->GetActiveBoons()), NSLOCTEXT("NagaraBoon", "OpeningTitle", "OPENING BOON"), false); } },
		{ 18.5f, [&]() { Shot(TEXT("07_Boon")); } },
		{ 19.f, [&]() { Mouse(0.5f, 0.47f, 0); } },
		{ 19.5f, [&]() { Shot(TEXT("07b_BoonHover")); } },
		{ 19.8f, [&]() { Mouse(0.5f, 0.47f, 1); } },
		{ 19.9f, [&]() { Mouse(0.5f, 0.47f, 2); } },
		{ 20.2f, [&]()
		{
			const UNagaraUIManager* UI = UNagaraUIManager::Get(PC);
			const bool bTaken = Combat->GetActiveBoons().Num() > 0 && UI && !UI->HasActiveUI();
			UE_LOG(LogTemp, Display, TEXT("NAGARA_UITOUR [%s] a click on a card's body takes the boon"), bTaken ? TEXT("PASS") : TEXT("FAIL"));
			CloseMenus();
		} },
		{ 21.f, [&]() { UNagaraPauseScreen::Open(PC); } },
		{ 23.f, [&]() { Shot(TEXT("08_Pause")); } },
		{ 23.3f, [&]()
		{
			TourEnter = 0;
			UNagaraConfirmDialog::Open(PC, INVTEXT("TOUR"), INVTEXT("Enter must answer once."), INVTEXT("YES"), INVTEXT("NO"), []() { TourEnter += 1; }, []() { TourEnter += 100; });
		} },
		{ 23.7f, [&]() { Key(EKeys::Enter); } },
		{ 23.9f, [&]() { UE_LOG(LogTemp, Display, TEXT("NAGARA_UITOUR [%s] Enter answers the confirm box once (%d)"), TourEnter == 1 || TourEnter == 100 ? TEXT("PASS") : TEXT("FAIL"), TourEnter); } },
		{ 24.f, CloseMenus },
		{ 25.f, [&]() { UNagaraGearScreen::Open(PC); } },
		{ 27.f, [&]() { Shot(TEXT("09_Gear")); } },
		{ 28.f, CloseMenus },
		{ 28.5f, [&]() { if (UNagaraUIManager* UI = UNagaraUIManager::Get(PC)) { UI->PushScreen(UNagaraMovesScreen::StaticClass()); } } },
		{ 30.5f, [&]() { Shot(TEXT("10_Moves")); } },
		{ 31.f, CloseMenus },
		{ 31.5f, [&]() { if (UNagaraUIManager* UI = UNagaraUIManager::Get(PC)) { UI->PushScreen(UNagaraSettingsScreen::StaticClass()); } } },
		{ 33.5f, [&]() { Shot(TEXT("11_Settings")); } },
		{ 34.f, CloseMenus },
		{ 34.5f, [&]() { if (UNagaraUIManager* UI = UNagaraUIManager::Get(PC)) { UI->PushScreen(UNagaraTitleScreen::StaticClass()); } } },
		{ 38.f, [&]() { Shot(TEXT("12_Title")); } },
		{ 38.5f, [&]() { if (UNagaraUIManager* UI = UNagaraUIManager::Get(PC)) { UI->PushScreen(UNagaraModeScreen::StaticClass()); } } },
		{ 40.5f, [&]() { Shot(TEXT("13_Modes")); } },
		{ 41.f, CloseMenus },
		{ 41.5f, [&]() { if (UNagaraUIManager* UI = UNagaraUIManager::Get(PC)) { UI->PushScreen(UNagaraDeathScreen::StaticClass()); } } },
		{ 44.f, [&]() { Shot(TEXT("14_Death")); } },
		// the inventory, walked with real keys: slot -> the pieces that fit -> wear -> back on the hero; then its other pages
		{ 45.f, [&]()
		{
			CloseMenus();
			Combat->Heal(1.0e6f);
			UNagaraProfileSave* Profile = GetGameInstance()->GetSubsystem<UNagaraProfileSubsystem>()->GetProfile();   // the tour never saves it
			FRandomStream Rng(11);
			for (int32 i = 0; i < 14; ++i)
			{
				NagaraProfile::AddToBag(*Profile, NagaraLoot::RollItem(ENagaraGearTier(i % 5), 3, Profile->OwnedSetMask, Profile->NextItemId, Rng, FNagaraLootTuning(),
					ENagaraDropSource(i % 5)));
			}
			UNagaraRunSubsystem* Bag = GetGameInstance()->GetSubsystem<UNagaraRunSubsystem>();
			Bag->AddItem(ENagaraItem(0), 3, 9);
			Bag->AddItem(ENagaraItem(1), 1, 9);
			Bag->AddItem(ENagaraItem(3), 2, 9);
			UNagaraGearScreen::Open(PC);
		} },
		{ 46.5f, [&]() { Shot(TEXT("15_Inv_Empty")); } },
		{ 47.f, [&]() { Key(EKeys::Enter); } },
		{ 48.f, [&]() { Shot(TEXT("16_Inv_Choose")); } },
		{ 48.5f, [&]() { Key(EKeys::Enter); } },
		{ 48.7f, [&]() { Shot(TEXT("17_Inv_Flash")); } },
		{ 49.5f, [&]()
		{
			const UNagaraGearScreen* G = UNagaraGearScreen::GetOpen();
			const UNagaraProfileSave* Profile = GetGameInstance()->GetSubsystem<UNagaraProfileSubsystem>()->GetProfile();
			const bool bWorn = NagaraProfile::WornList(*Profile).Num() == 1 && Profile->Worn[int32(ENagaraGearSlot::Helm)].IsValid();
			UE_LOG(LogTemp, Display, TEXT("NAGARA_UITOUR [%s] helm slot -> bag -> wear -> back on the hero"),
				G && G->GetPage() == ENagaraGearPage::Equipment && bWorn ? TEXT("PASS") : TEXT("FAIL"));
			for (int32 i = Profile->Bag.Num() - 1; i >= 0; --i) { UNagaraGearScreen::GetOpen()->EquipBagItem(i); }
		} },
		{ 50.5f, [&]() { Shot(TEXT("18_Inv_Worn")); } },
		{ 51.f, [&]() { Key(EKeys::E); } },
		{ 51.1f, [&]() { Shot(TEXT("19_Inv_BagMoving")); } },
		{ 52.f, [&]() { Key(EKeys::Right); } },
		{ 52.3f, [&]() { Key(EKeys::Right); } },
		{ 52.6f, [&]() { Key(EKeys::Down); } },
		{ 53.5f, [&]() { Shot(TEXT("20_Inv_Bag")); } },
		{ 54.f, [&]() { Key(EKeys::X); } },
		{ 55.f, [&]() { Shot(TEXT("21_Inv_BagByTier")); } },
		{ 55.5f, [&]() { Key(EKeys::Gamepad_RightShoulder); } },   // this page with the gamepad
		{ 56.5f, [&]() { Key(EKeys::Gamepad_DPad_Right); } },
		{ 57.f, [&]() { Key(EKeys::Gamepad_FaceButton_Bottom); } },
		{ 58.f, [&]() { Shot(TEXT("22_Inv_Astras")); } },
		{ 58.5f, [&]()
		{
			const UNagaraGearScreen* G = UNagaraGearScreen::GetOpen();
			UE_LOG(LogTemp, Display, TEXT("NAGARA_UITOUR [%s] gamepad: RB turns the page, D-pad and A make the second Astra ready"),
				G && G->GetPage() == ENagaraGearPage::Astras && Combat->GetSelectedAstra() == ENagaraAstraType::SerpentsReach ? TEXT("PASS") : TEXT("FAIL"));
			CloseMenus();
		} },
		{ 59.f, [&]() { UNagaraGearScreen::OpenStash(PC); } },
		{ 60.5f, [&]() { Shot(TEXT("23_Inv_Stash")); } },
		{ 61.f, CloseMenus },
		{ 61.5f, [&]() { UNagaraGearScreen::OpenDeathPick(PC); } },
		{ 63.f, [&]() { Shot(TEXT("24_Inv_DeathPick")); } },
		{ 64.f, CloseMenus },
		{ 64.5f, [&]() { UNagaraGearScreen::Open(PC); } },
		{ 65.f, [&]() { Key(EKeys::V); } },
		{ 65.6f, [&]() { Key(EKeys::Down); } },
		{ 66.f, [&]() { Key(EKeys::Right); } },
		{ 67.f, [&]()
		{
			const UNagaraGearScreen* G = UNagaraGearScreen::GetOpen();
			UE_LOG(LogTemp, Display, TEXT("NAGARA_UITOUR [%s] Sword preview without committing the player's choice"),
				G && G->GetPage() == ENagaraGearPage::Sword ? TEXT("PASS") : TEXT("FAIL"));
			Shot(TEXT("25_Inv_Sword"));
		} },
		{ 67.5f, [&]() { Key(EKeys::V); } },
		{ 68.5f, []() { FPlatformMisc::RequestExit(false, TEXT("NagaraUITour")); } },
	};
	if (TourStep < int32(UE_ARRAY_COUNT(Steps)) && Now - TourStart >= Steps[TourStep].At)
	{
		Steps[TourStep++].Do();
	}
}

// ------------------------------------------------------------------ vitals (bottom left)

// DrawVitals: NagaraHUDArt.cpp (owner's HUD art, 2026-11-28)

// DrawAstraSlots: NagaraHUDArt.cpp (owner's diamond art, 2026-11-28)

void ANagaraHUD::DrawBuffs(float X, float Y)
{
	const UNagaraRunSubsystem* Run = GetGameInstance() ? GetGameInstance()->GetSubsystem<UNagaraRunSubsystem>() : nullptr;
	if (!Run || !Run->IsRunActive())
	{
		return;
	}
	TArray<TPair<FString, int32>> Buffs;
	Run->GetBuffs(Buffs);
	const FSlateFontInfo Small = Font(10.f, true);
	for (const TPair<FString, int32>& Buff : Buffs)
	{
		const FString Text = Buff.Value > 1 ? FString::Printf(TEXT("%s  x%d"), *Buff.Key.ToUpper(), Buff.Value) : Buff.Key.ToUpper();
		const float ChipW = Measure(Text, Small).X + 20.f;
		const FLinearColor Color = BuffColor(Buff.Key);
		Box(X, Y, ChipW, 20.f, A(Obsidian, 0.7f));
		Box(X, Y, 3.f, 20.f, Color);
		Label(Text, X + 11.f, Y + 3.f, Small, Color);
		X += ChipW + 8.f;
	}
}

// ------------------------------------------------------------------ objective (top left) and banner

// DrawObjective: NagaraHUDArt.cpp

void ANagaraHUD::DrawBanner(const UNagaraRouteSubsystem* Route)
{
	const float Age = Route->GetBannerAge();
	const float Dur = Route->GetBannerDuration();
	const FString Title = Route->GetBannerTitle().ToString();
	if (Title.IsEmpty() || Age < 0.f || Age >= Dur)
	{
		return;
	}
	const float Alpha = FMath::Clamp(FMath::Min(Age / 0.35f, (Dur - Age) / 0.6f), 0.f, 1.f);
	const float CX = W * 0.5f;
	const float Y = 176.f + (1.f - FMath::Clamp(Age / 0.35f, 0.f, 1.f)) * 10.f; // settles into place
	const FString Sub = Route->GetBannerSubtitle().ToString();

	// soft dark band instead of a hard bar
	for (int32 i = 0; i < 4; ++i)
	{
		Box(0.f, Y - 22.f - i * 9.f, W, (Sub.IsEmpty() ? 84.f : 116.f) + i * 18.f, A(Obsidian, 0.13f * Alpha));
	}
	const FSlateFontInfo TitleFont = Font(34.f, true);
	const float TitleW = Measure(Title, TitleFont).X;
	Label(Title, CX, Y, TitleFont, A(Gold, Alpha), EAlign::Center);
	// gold rules with diamond ends either side of the title
	for (float Side : { -1.f, 1.f })
	{
		const float Inner = CX + Side * (TitleW * 0.5f + 28.f);
		const float Outer = Inner + Side * 150.f;
		Box(FMath::Min(Inner, Outer), Y + 29.f, 150.f, 2.f, A(Gold, Alpha * 0.85f));
		Diamond(Inner, Y + 30.f, 6.f, A(Gold, Alpha));
		Diamond(Outer, Y + 30.f, 3.f, A(Gold, Alpha * 0.8f));
	}
	Label(Sub, CX, Y + 62.f, Font(15.f), A(Parchment, Alpha), EAlign::Center);
}

// ------------------------------------------------------------------ run panel and room map (top right)

void ANagaraHUD::DrawRunPanel(const UNagaraCombatComponent* Combat)
{
	const UNagaraStorySubsystem* Story = GetGameInstance() ? GetGameInstance()->GetSubsystem<UNagaraStorySubsystem>() : nullptr;
	if (Story && Story->IsStoryActive())
	{
		return; // Story Mode suppresses Open World loop/seed counters cleanly
	}
	const UNagaraRunSubsystem* Run = GetGameInstance() ? GetGameInstance()->GetSubsystem<UNagaraRunSubsystem>() : nullptr;
	if (!Run || !Run->IsRunActive())
	{
		return;
	}
	const UNagaraGameUserSettings* Settings = UNagaraGameUserSettings::Get();
	const bool bShowMinimap = !Settings || Settings->bShowMap;
	if (!bLookedForGenerator)
	{
		bLookedForGenerator = true;
		for (TActorIterator<ANagaraRunGenerator> It(GetWorld()); It; ++It)
		{
			Generator = *It;
		}
		for (TActorIterator<ANagaraMapGenerator> It(GetWorld()); It; ++It)
		{
			MapGenerator = *It;
		}
	}
	if (const ANagaraMapGenerator* Map = MapGenerator.Get())
	{
		DrawMapPanel(Map, Run);
		return;
	}
	const ANagaraRunGenerator* Gen = Generator.Get();
	if (!Gen || Gen->GetNumRooms() == 0)
	{
		return;
	}
	const FNagaraRunLayout& Layout = Gen->GetLayout();
	if (const APawn* Pawn = GetOwningPawn())
	{
		const int32 Here = Gen->FindRoomIndexAt(Pawn->GetActorLocation());
		if (Here != INDEX_NONE)
		{
			CurrentRoom = Here;
			VisitedRooms.Add(Here);
		}
	}

	const float RX = W - 56.f;
	Label(FString::Printf(TEXT("LOOP %d"), Run->GetLoop()), RX, 40.f, Font(22.f, true), Gold, EAlign::Right);
	if (!bShowMinimap)
	{
		return;
	}
	FString Where = TEXT("");
	if (Layout.Rooms.IsValidIndex(CurrentRoom))
	{
		Where = Layout.Rooms[CurrentRoom].MainIndex != INDEX_NONE
			? FString::Printf(TEXT("ROOM  %d / %d"), Layout.Rooms[CurrentRoom].MainIndex + 1, Layout.NumMain) : FString(TEXT("SIDE ROOM"));
	}
	Label(Where, RX, 74.f, Font(12.f, true), A(Parchment, 0.85f), EAlign::Right);

	// ---- room map: rooms you have been in, plus outlines of rooms you have seen a doorway to
	TSet<int32> Known = VisitedRooms;
	for (int32 Index : VisitedRooms)
	{
		for (int32 Dir = 0; Dir < NagaraRun::NumDirs; ++Dir)
		{
			if (Layout.Rooms[Index].HasDoor(Dir))
			{
				const int32 Other = Layout.FindRoomAt(Layout.Rooms[Index].Cell + NagaraRun::DirOffset(Dir));
				if (Other != INDEX_NONE) { Known.Add(Other); }
			}
		}
	}
	if (Known.Num() == 0)
	{
		return;
	}
	FIntPoint Min(MAX_int32, MAX_int32);
	FIntPoint Max(MIN_int32, MIN_int32);
	for (int32 Index : Known)
	{
		Min = Min.ComponentMin(Layout.Rooms[Index].Cell);
		Max = Max.ComponentMax(Layout.Rooms[Index].Cell);
	}
	const float Cell = 20.f;
	const float Step = 27.f;
	const float MapW = (Max.X - Min.X) * Step + Cell;
	const float MapH = (Max.Y - Min.Y) * Step + Cell;
	const float MX = RX - MapW;
	const float MY = 108.f;
	Box(MX - 12.f, MY - 12.f, MapW + 24.f, MapH + 24.f, A(Obsidian, 0.45f));
	Box(MX - 12.f, MY - 12.f, MapW + 24.f, 2.f, A(Gold, 0.8f));
	auto CellPos = [&](const FIntPoint& C) { return FVector2D(MX + (C.X - Min.X) * Step, MY + (Max.Y - C.Y) * Step); };

	// links between visited rooms and what lies beyond their doorways
	for (int32 Index : VisitedRooms)
	{
		const FVector2D P = CellPos(Layout.Rooms[Index].Cell);
		for (int32 Dir = 0; Dir < NagaraRun::NumDirs; ++Dir)
		{
			if (!Layout.Rooms[Index].HasDoor(Dir))
			{
				continue;
			}
			const FIntPoint O = NagaraRun::DirOffset(Dir);
			const float LX = P.X + Cell * 0.5f - 2.f + O.X * (Step * 0.5f);
			const float LY = P.Y + Cell * 0.5f - 2.f - O.Y * (Step * 0.5f);
			Box(O.X != 0 ? LX - 2.f : LX, O.Y != 0 ? LY - 2.f : LY, O.X != 0 ? 8.f : 4.f, O.Y != 0 ? 8.f : 4.f, A(Parchment, 0.55f));
		}
	}
	for (int32 Index : Known)
	{
		const FNagaraRunRoom& Room = Layout.Rooms[Index];
		const FVector2D P = CellPos(Room.Cell);
		if (!VisitedRooms.Contains(Index))
		{
			Frame(P.X, P.Y, Cell, Cell, A(Parchment, 0.4f), 1.5f);
			continue;
		}
		const bool bHere = Index == CurrentRoom;
		FLinearColor Fill = A(Parchment, 0.8f);
		if (Room.Type == ENagaraRoomType::Combat || Room.Type == ENagaraRoomType::Elite) { Fill = FLinearColor(0.75f, 0.3f, 0.22f, 0.9f); }
		else if (Room.Type == ENagaraRoomType::Secret || Room.Type == ENagaraRoomType::Treasure || Room.Type == ENagaraRoomType::Landmark) { Fill = A(Gold, 0.95f); }
		else if (Room.Type == ENagaraRoomType::TrapPuzzle) { Fill = FLinearColor(0.55f, 0.5f, 0.7f, 0.9f); }
		Box(P.X, P.Y, Cell, Cell, Fill);
		if (bHere)
		{
			Frame(P.X - 3.f, P.Y - 3.f, Cell + 6.f, Cell + 6.f, Emerald, 2.f);
			Diamond(P.X + Cell * 0.5f, P.Y + Cell * 0.5f, 5.f, Obsidian);
		}
	}
	Label(FString::Printf(TEXT("seed %d"), Run->GetSeed()), RX, MY + MapH + 18.f, Font(9.f), A(Parchment, 0.4f), EAlign::Right);
}

// ------------------------------------------------------------------ open level map (top right)

void ANagaraHUD::DrawMapPanel(const ANagaraMapGenerator* Map, const UNagaraRunSubsystem* Run)
{
	const FNagaraMapLayout& Layout = Map->GetLayout();
	const FIntPoint Here = Map->GetPlayerCell();
	if (Layout.Chunks.Num() == 0 || !Layout.IsInside(Here))
	{
		return;
	}
	const float RX = W - 56.f;
	Label(FString::Printf(TEXT("LEVEL %d"), Run->GetLevel()), RX, 40.f, Font(22.f, true), Gold, EAlign::Right);
	Label(FString::Printf(TEXT("LOOP %d"), Run->GetLoop()), RX, 74.f, Font(12.f, true), A(Parchment, 0.85f), EAlign::Right);
	if (const UNagaraGameUserSettings* Settings = UNagaraGameUserSettings::Get(); Settings && !Settings->bShowMap)
	{
		return;
	}
	if (Map->IsWorldV2())
	{
		DrawMinimapV2(Map); // the owner's round minimap, bottom right (2026-11-28); DrawWorldMapV2 is the older square one
		return;
	}

	// a window of the chunks around the hero: forward (toward the goal) is to the right
	const int32 HalfX = 6;
	const int32 HalfY = 4;
	const float Cell = 17.f;
	const float MapW = (HalfX * 2 + 1) * Cell;
	const float MapH = (HalfY * 2 + 1) * Cell;
	const float MX = RX - MapW;
	const float MY = 108.f;
	Box(MX - 8.f, MY - 8.f, MapW + 16.f, MapH + 16.f, A(Obsidian, 0.6f));
	Box(MX - 8.f, MY - 8.f, MapW + 16.f, 2.f, A(Gold, 0.8f));

	auto ScreenOf = [&](const FIntPoint& P) { return FVector2D(MX + (P.X - Here.X + HalfX) * Cell, MY + (HalfY - (P.Y - Here.Y)) * Cell); };
	auto Colour = [&](int32 Index)
	{
		const FNagaraChunk& C = Layout.Chunks[Index];
		const float Lift = 0.75f + 0.25f * C.Tier; // higher ground is brighter
		switch (C.Type)
		{
		case ENagaraChunkType::Blocked: return FLinearColor(0.30f, 0.30f, 0.30f, 0.95f);
		case ENagaraChunkType::DeepWater: return FLinearColor(0.04f, 0.16f, 0.32f, 0.95f);
		case ENagaraChunkType::Ford: return FLinearColor(0.15f, 0.42f, 0.60f, 0.95f);
		case ENagaraChunkType::Clearing: return FLinearColor(0.30f * Lift, 0.48f * Lift, 0.22f * Lift, 0.95f);
		case ENagaraChunkType::Ruin:
		case ENagaraChunkType::Secret: return A(Parchment, 0.75f); // a secret looks like any ruin until it is found
		case ENagaraChunkType::Camp: return Map->IsCampCleared(Index) ? FLinearColor(0.32f, 0.22f, 0.18f, 0.95f) : FLinearColor(0.75f, 0.22f, 0.16f, 0.95f);
		case ENagaraChunkType::Elite: return Map->IsCampCleared(Index) ? FLinearColor(0.32f, 0.22f, 0.18f, 0.95f) : FLinearColor(1.f, 0.25f, 0.12f, 1.f);
		case ENagaraChunkType::TrapGround: return FLinearColor(0.52f, 0.46f, 0.70f, 0.95f);
		case ENagaraChunkType::Cache:
		case ENagaraChunkType::Puzzle:
		case ENagaraChunkType::Start:
		case ENagaraChunkType::Goal: return A(Gold, 0.95f);
		default: return FLinearColor(0.09f * Lift, 0.27f * Lift, 0.11f * Lift, 0.95f);
		}
	};

	for (int32 DY = -HalfY; DY <= HalfY; ++DY)
	{
		for (int32 DX = -HalfX; DX <= HalfX; ++DX)
		{
			const FIntPoint P = Here + FIntPoint(DX, DY);
			if (!Layout.IsInside(P) || !Map->IsRevealed(Layout.Index(P)))
			{
				continue;
			}
			const FVector2D S0 = ScreenOf(P);
			Box(S0.X, S0.Y, Cell, Cell, Colour(Layout.Index(P)));
			// what cannot be walked across: ridges, cliffs, deep water and the edge of the level
			for (int32 Dir = 0; Dir < 4; ++Dir)
			{
				const ENagaraEdge Edge = Layout.GetEdge(P, Dir);
				if (Edge == ENagaraEdge::Open)
				{
					continue;
				}
				const bool bRamp = Edge == ENagaraEdge::Ramp;
				const FLinearColor Line = bRamp ? A(Gold, 0.9f) : A(Obsidian, 0.95f);
				const float T = bRamp ? 2.f : 2.5f;
				const float Inset = bRamp ? Cell * 0.3f : 0.f; // a ramp shows as a short gold step in the middle of the edge
				switch (Dir)
				{
				case 0: Box(S0.X + Cell - T, S0.Y + Inset, T, Cell - 2.f * Inset, Line); break;
				case 1: Box(S0.X + Inset, S0.Y, Cell - 2.f * Inset, T, Line); break;
				case 2: Box(S0.X, S0.Y + Inset, T, Cell - 2.f * Inset, Line); break;
				default: Box(S0.X + Inset, S0.Y + Cell - T, Cell - 2.f * Inset, T, Line); break;
				}
			}
		}
	}
	// the hero
	const FVector2D Me = ScreenOf(Here);
	Diamond(Me.X + Cell * 0.5f, Me.Y + Cell * 0.5f, 7.f, Obsidian);
	Diamond(Me.X + Cell * 0.5f, Me.Y + Cell * 0.5f, 5.f, Emerald);

	// the goal: marked on the map when in view, otherwise an arrow on the frame pointing toward it
	const FIntPoint ToGoal = Layout.Goal - Here;
	const float Metres = FMath::Sqrt(float(ToGoal.X * ToGoal.X + ToGoal.Y * ToGoal.Y)) * Map->ChunkSize / 100.f;
	if (FMath::Abs(ToGoal.X) > HalfX || FMath::Abs(ToGoal.Y) > HalfY)
	{
		const float Scale = FMath::Min(float(HalfX) / FMath::Max(FMath::Abs(float(ToGoal.X)), 0.01f), float(HalfY) / FMath::Max(FMath::Abs(float(ToGoal.Y)), 0.01f));
		const FVector2D Edge(MX + (ToGoal.X * Scale + HalfX + 0.5f) * Cell, MY + (HalfY - ToGoal.Y * Scale + 0.5f) * Cell);
		Diamond(Edge.X, Edge.Y, 8.f, Obsidian);
		Diamond(Edge.X, Edge.Y, 6.f, Gold);
	}
	else
	{
		const FVector2D G = ScreenOf(Layout.Goal);
		Frame(G.X - 2.f, G.Y - 2.f, Cell + 4.f, Cell + 4.f, Gold, 2.f);
	}
	Label(FString::Printf(TEXT("GOAL  %.0f m"), Metres), RX, MY + MapH + 14.f, Font(11.f, true), A(Gold, 0.95f), EAlign::Right);
	Label(FString::Printf(TEXT("seed %d"), Run->GetSeed()), RX, MY + MapH + 36.f, Font(9.f), A(Parchment, 0.4f), EAlign::Right);
}

// ------------------------------------------------------------------ Breath (bottom centre)

void ANagaraHUD::DrawBreath(const UNagaraCombatComponent* Combat, float Dt)
{
	const float MaxBreath = FMath::Max(Combat->GetMaxBreath(), 1.f);
	const float Frac = FMath::Clamp(Combat->GetBreath() / MaxBreath, 0.f, 1.f);
	const bool bEmpty = Combat->IsBreathEmpty();
	const bool bShort = !bEmpty && !Combat->HasBreathForDodge(); // some left, but less than a dodge costs
	const float SinceRefusal = Combat->GetSecondsSinceBreathRefusal();
	const float Flash = SinceRefusal < 0.4f ? 1.f - SinceRefusal / 0.4f : 0.f; // a dodge was just refused

	// shown while it is not full; fades out once full (quickly in, slowly out)
	const bool bShown = bEmpty || Frac < 0.999f || Flash > 0.f;
	BreathAlpha = FMath::FInterpConstantTo(BreathAlpha, bShown ? 1.f : 0.f, Dt, bShown ? 6.f : 1.2f);
	if (BreathAlpha <= 0.01f || !Combat->IsAlive())
	{
		return;
	}
	const float Al = BreathAlpha;
	const float BW = 240.f, BH = 8.f;
	const float X = (W - BW) * 0.5f;
	const float Y = H - 84.f;

	Box(X - 2.f, Y - 2.f, BW + 4.f, BH + 4.f, A(Obsidian, 0.7f * Al));
	const FLinearColor FillColour = bEmpty ? Blood : (bShort ? GoldDim : Gold);
	Box(X, Y, BW * Frac, BH, A(FillColour, 0.95f * Al));
	// a notch per dodge (shape, not colour): the bar reads as four dodges
	const float Step = MaxBreath > 0.f ? Combat->GetBreathDodgeCost() / MaxBreath : 0.25f;
	for (float N = Step; N < 0.999f; N += Step)
	{
		Box(X + BW * N - 1.f, Y - 2.f, 2.f, BH + 4.f, A(Obsidian, 0.95f * Al));
	}
	// the frame turns thick and red when out, and flashes parchment on a refused dodge
	const FLinearColor FrameColour = FMath::Lerp(bEmpty ? Blood : GoldDim, Parchment, Flash);
	Frame(X - 2.f, Y - 2.f, BW + 4.f, BH + 4.f, A(FrameColour, Al), bEmpty ? 2.f : 1.f);
	if (bEmpty)
	{
		Label(TEXT("OUT OF BREATH"), W * 0.5f, Y - 24.f, Font(11.f, true), A(Blood, Al), EAlign::Center);
	}
	else if (bShort)
	{
		Label(TEXT("RECOVERING"), W * 0.5f, Y - 24.f, Font(11.f, true), A(Parchment, 0.8f * Al), EAlign::Center);
	}
}

// ------------------------------------------------------------------ combat text

void ANagaraHUD::DrawCombatText(const UNagaraCombatComponent* Combat, bool bShowCombatText, bool bShowMoveNames)
{
	// what just happened ("PERFECT BLOCK!", "GUARD BROKEN"...), centre screen, fading
	const float Age = Combat->GetFeedbackAge();
	if (bShowCombatText && !Combat->GetFeedbackText().IsEmpty() && Age < 1.2f)
	{
		const float Alpha = FMath::Clamp(1.f - (Age - 0.7f) / 0.5f, 0.f, 1.f);
		const float Pop = 1.f + 0.25f * FMath::Clamp(1.f - Age / 0.12f, 0.f, 1.f); // quick pop on arrival
		Label(Combat->GetFeedbackText(), W * 0.5f, 215.f, Font(24.f * Pop, true), A(Combat->GetFeedbackColor(), Alpha), EAlign::Center);
	}

	// the move being performed, low and central so it sits near the hero
	const FName Step = Combat->GetCurrentStepName();
	if (bShowMoveNames && Combat->GetState() == ENagaraCombatState::Attacking && !Step.IsNone())
	{
		const FString Name = FName::NameToDisplayString(Step.ToString(), false).ToUpper();
		const FSlateFontInfo MoveFont = Font(14.f, true);
		const float TextW = Measure(Name, MoveFont).X;
		const float Y = H - 196.f;
		Diamond(W * 0.5f - TextW * 0.5f - 16.f, Y + 11.f, 4.f, Gold);
		Diamond(W * 0.5f + TextW * 0.5f + 16.f, Y + 11.f, 4.f, Gold);
		Label(Name, W * 0.5f, Y, MoveFont, Gold, EAlign::Center);
	}
}

// ------------------------------------------------------------------ controls and move list (hold H; Tab is the map since 2026-11-28)

void ANagaraHUD::DrawMoves(const UNagaraCombatComponent* Combat, float Dt, int32 HintMode)
{
	const APlayerController* PC = GetOwningPlayerController();
	const UNagaraRunSubsystem* Run = GetGameInstance() ? GetGameInstance()->GetSubsystem<UNagaraRunSubsystem>() : nullptr;
	const bool bFirstLoop = !Run || !Run->IsRunActive() || Run->GetLoop() <= 1;
	const bool bAutoWindow = (HintMode == 0) || (HintMode == 1 && bFirstLoop && Time - FirstDrawTime < 9.0);
	const bool bWanted = CVarShowMoves.GetValueOnGameThread() > 0 || (PC && PC->IsInputKeyDown(EKeys::H)) || bAutoWindow;
	MovesAlpha = FMath::FInterpTo(MovesAlpha, bWanted ? 1.f : 0.f, Dt, 10.f);

	if (HintMode != 2)
	{
		Label(TEXT("[H]  Moves"), W - 318.f, H - 30.f, Font(11.f, true), A(Parchment, 0.5f * (1.f - MovesAlpha)), EAlign::Right);
	}
	if (MovesAlpha < 0.02f)
	{
		return;
	}
	const float Al = MovesAlpha;
	const float PanelW = 470.f;
	// header 18 + title 32, rows of 27, gap 14 + title 32, bottom pad 19: grows with the lists (was a fixed 547 that left a new row outside)
	const float PanelH = 18.f + 32.f + 27.f * UE_ARRAY_COUNT(ControlLines) + 14.f + 32.f + 27.f * UE_ARRAY_COUNT(MoveLines) + 19.f;
	const float X = W - 56.f - PanelW;
	const float Y = bDevPinDrawn ? 448.f : 300.f;
	Box(X, Y, PanelW, PanelH, A(Obsidian, 0.78f * Al));
	Box(X, Y, PanelW, 2.f, A(Gold, Al));
	Box(X, Y + PanelH - 2.f, PanelW, 2.f, A(Gold, 0.5f * Al));

	float RowY = Y + 18.f;
	Diamond(X + 26.f, RowY + 10.f, 5.f, A(Gold, Al));
	Label(TEXT("CONTROLS"), X + 42.f, RowY, Font(12.f, true), A(Gold, Al));
	RowY += 32.f;
	for (const FControlLine& Line : ControlLines)
	{
		Box(X + 24.f, RowY - 2.f, 62.f, 22.f, A(Parchment, 0.12f * Al));
		Label(Line.Key, X + 55.f, RowY, Font(11.f, true), A(Parchment, Al), EAlign::Center);
		Label(Line.Action, X + 100.f, RowY, Font(11.f), A(Parchment, 0.85f * Al));
		RowY += 27.f;
	}

	RowY += 14.f;
	Diamond(X + 26.f, RowY + 10.f, 5.f, A(Gold, Al));
	Label(TEXT("COMBOS"), X + 42.f, RowY, Font(12.f, true), A(Gold, Al));
	RowY += 32.f;
	const FName Current = Combat->GetCurrentStepName();
	for (const FMoveLine& Line : MoveLines)
	{
		const bool bActive = !Current.IsNone() && Current == FName(Line.Step);
		if (bActive)
		{
			Box(X + 16.f, RowY - 3.f, PanelW - 32.f, 24.f, A(Gold, 0.22f * Al));
		}
		Label(Line.Input, X + 24.f, RowY, Font(11.f, true), A(bActive ? Gold : Parchment, Al));
		Label(Line.Name, X + 190.f, RowY, Font(11.f), A(bActive ? Gold : Parchment, (bActive ? 1.f : 0.85f) * Al));
		RowY += 27.f;
	}
}

// ------------------------------------------------------------------ warnings (screen edges)

void ANagaraHUD::DrawWarnings(const UNagaraCombatComponent* Combat, float Dt, float EdgeScale)
{
	const float MaxHP = FMath::Max(Combat->GetMaxHP(), 1.f);
	const bool bAlive = Combat->IsAlive();
	const bool bLow = bAlive && Combat->GetHP() / MaxHP < 0.3f;
	// red at the screen edges: a steady pulse when health is low, a quick flash on every hit
	const float Edge = FMath::Max(bLow ? 0.10f + 0.07f * FMath::Sin(float(Time) * 5.f) : 0.f, HurtFlash * 0.22f) * EdgeScale;
	if (Edge > 0.005f)
	{
		// many thin overlapping bands read as a soft gradient instead of visible steps
		for (int32 i = 1; i <= 16; ++i)
		{
			const float T = 7.f * i;
			const FLinearColor C = A(Blood, Edge * 0.16f);
			Box(0.f, 0.f, W, T, C);
			Box(0.f, H - T, W, T, C);
			Box(0.f, T, T, H - 2.f * T, C);
			Box(W - T, T, T, H - 2.f * T, C);
		}
	}
	if (!bAlive)
	{
		Box(0.f, 0.f, W, H, A(Obsidian, 0.55f));
	}
}

void ANagaraHUD::DrawWorldMapV2(const ANagaraMapGenerator* Map, const UNagaraRunSubsystem* Run, float RX)
{
	const ANagaraTerrain* TerrainActor = Map->GetTerrain();
	const APawn* Pawn = GetOwningPawn();
	if (!TerrainActor || !Pawn)
	{
		return;
	}
	const FNagaraTerrain& T = TerrainActor->GetTerrain();
	const FVector2D Me = TerrainActor->ToLocal(Pawn->GetActorLocation());

	// a window of 16 m squares around the hero (about 210 x 145 m): forward, toward the goal, is to the right
	const int32 HalfX = 6;
	const int32 HalfY = 4;
	const float Cell = 17.f;
	const float Metres = ANagaraMapGenerator::SeenCell;
	const float MapW = (HalfX * 2 + 1) * Cell;
	const float MapH = (HalfY * 2 + 1) * Cell;
	const float MX = RX - MapW;
	const float MY = 108.f;
	Box(MX - 8.f, MY - 8.f, MapW + 16.f, MapH + 16.f, A(Obsidian, 0.6f));
	Box(MX - 8.f, MY - 8.f, MapW + 16.f, 2.f, A(Gold, 0.8f));
	const float Rise = FMath::Max(T.Spec.RegionHeightMax - T.Spec.RegionHeightMin, 1.f);
	auto ScreenOf = [&](const FVector2D& L)
	{
		return FVector2D(MX + (L.X - Me.X) / Metres * Cell + (HalfX + 0.5f) * Cell, MY + (HalfY + 0.5f) * Cell - (L.Y - Me.Y) / Metres * Cell);
	};
	for (int32 DY = -HalfY; DY <= HalfY; ++DY)
	{
		for (int32 DX = -HalfX; DX <= HalfX; ++DX)
		{
			const FVector2D L = Me + FVector2D(DX, DY) * Metres;
			if (L.X < 0.f || L.X > T.SizeX || FMath::Abs(L.Y) > T.SizeY * 0.5f || !Map->IsSeenV2(L))
			{
				continue;
			}
			FLinearColor C;
			if (NagaraTerrain::SampleWaterDepth(T, L) > 0.f)
			{
				C = FLinearColor(0.08f, 0.28f, 0.48f, 0.95f);
			}
			else
			{
				// greener where the woods are thicker, brighter where the land is higher
				const int32 R = NagaraTerrain::RegionAt(T, L);
				const bool bWoods = T.Regions.IsValidIndex(R) && T.Regions[R].Type == ENagaraChunkType::Forest;
				const float Lift = 0.7f + 0.5f * FMath::Clamp((NagaraTerrain::SampleHeight(T, L) - T.Spec.RegionHeightMin) / Rise, 0.f, 1.f);
				C = bWoods ? FLinearColor(0.09f * Lift, 0.26f * Lift, 0.11f * Lift, 0.95f) : FLinearColor(0.26f * Lift, 0.34f * Lift, 0.16f * Lift, 0.95f);
			}
			Box(MX + (DX + HalfX) * Cell, MY + (HalfY - DY) * Cell, Cell, Cell, C);
		}
	}
	// sites seen so far; fights are diamonds, everything else squares (not colour alone)
	const FNagaraMapLayout& Layout = Map->GetLayout();
	for (int32 i = 0; i < T.Sites.Num() && i < Layout.Chunks.Num(); ++i)
	{
		const FVector2D SitePos = ScreenOf(T.Sites[i].Local);
		if (!Map->IsRevealed(i) || SitePos.X < MX || SitePos.Y < MY || SitePos.X > MX + MapW || SitePos.Y > MY + MapH)
		{
			continue;
		}
		const ENagaraChunkType Type = Layout.Chunks[i].Type;
		const bool bFight = Type == ENagaraChunkType::Camp || Type == ENagaraChunkType::Elite;
		if (bFight)
		{
			const FLinearColor Fill = Map->IsCampCleared(i) ? FLinearColor(0.32f, 0.22f, 0.18f, 0.95f) : FLinearColor(0.85f, 0.24f, 0.14f, 1.f);
			Diamond(SitePos.X, SitePos.Y, Type == ENagaraChunkType::Elite ? 7.f : 5.f, Fill);
		}
		else
		{
			const FLinearColor Fill = Type == ENagaraChunkType::TrapGround ? FLinearColor(0.52f, 0.46f, 0.70f, 0.95f)
				: (Type == ENagaraChunkType::Ruin || Type == ENagaraChunkType::Secret || Type == ENagaraChunkType::Clearing) ? A(Parchment, 0.8f) : A(Gold, 0.95f);
			Box(SitePos.X - 4.f, SitePos.Y - 4.f, 8.f, 8.f, Fill);
		}
	}
	// the hero
	const FVector2D Hero = ScreenOf(Me);
	Diamond(Hero.X, Hero.Y, 7.f, Obsidian);
	Diamond(Hero.X, Hero.Y, 5.f, Emerald);

	// the goal: on the map when in view, otherwise a marker on the frame pointing toward it
	const FVector2D GoalL = T.Sites.IsValidIndex(T.GoalSite) ? T.Sites[T.GoalSite].Local : Me;
	const FVector2D G = ScreenOf(GoalL);
	if (G.X < MX || G.Y < MY || G.X > MX + MapW || G.Y > MY + MapH)
	{
		const FVector2D D = G - Hero;
		const float Scale = FMath::Min((MapW * 0.5f) / FMath::Max(FMath::Abs(D.X), 0.01f), (MapH * 0.5f) / FMath::Max(FMath::Abs(D.Y), 0.01f));
		const FVector2D Edge = Hero + D * FMath::Min(Scale, 1.f);
		Diamond(Edge.X, Edge.Y, 8.f, Obsidian);
		Diamond(Edge.X, Edge.Y, 6.f, Gold);
	}
	else
	{
		Frame(G.X - 8.f, G.Y - 8.f, 16.f, 16.f, Gold, 2.f);
	}
	Label(FString::Printf(TEXT("GOAL  %.0f m"), FVector2D::Distance(Me, GoalL) / 100.f), RX, MY + MapH + 14.f, Font(11.f, true), A(Gold, 0.95f), EAlign::Right);
	Label(FString::Printf(TEXT("seed %d"), Run->GetSeed()), RX, MY + MapH + 36.f, Font(9.f), A(Parchment, 0.4f), EAlign::Right);
}

// ------------------------------------------------------------------ developer location & surface trace pin (top right under map)

namespace
{
	FString DevShortName(FString Name, int32 MaxLen = 24)
	{
		if (Name.Len() > MaxLen)
		{
			return Name.Left(MaxLen - 2) + TEXT("..");
		}
		return Name;
	}

	const TCHAR* DevChunkLabel(ENagaraChunkType Type)
	{
		switch (Type)
		{
		case ENagaraChunkType::Blocked:    return TEXT("Blocked");
		case ENagaraChunkType::DeepWater:  return TEXT("DeepWater");
		case ENagaraChunkType::Ford:       return TEXT("Ford");
		case ENagaraChunkType::Forest:     return TEXT("Forest");
		case ENagaraChunkType::Clearing:   return TEXT("Clearing");
		case ENagaraChunkType::Ruin:       return TEXT("Ruin");
		case ENagaraChunkType::Camp:       return TEXT("Camp");
		case ENagaraChunkType::TrapGround: return TEXT("Trap");
		case ENagaraChunkType::Cache:      return TEXT("Cache");
		case ENagaraChunkType::Secret:     return TEXT("Secret");
		case ENagaraChunkType::Puzzle:     return TEXT("Puzzle");
		case ENagaraChunkType::Elite:      return TEXT("Warden");
		case ENagaraChunkType::Start:      return TEXT("Start");
		case ENagaraChunkType::Goal:       return TEXT("Goal");
		default:                           return TEXT("Wild");
		}
	}

	FString DevPickPrimaryTexture(const UMaterialInterface* Mat)
	{
		if (!Mat)
		{
			return TEXT("NoTex");
		}
		const UTexture* FallbackTex = nullptr;
		const UTexture* BestTex = nullptr;
		int32 BestScore = -1;
		for (const UMaterialInterface* Cur = Mat; Cur; )
		{
			const UMaterialInstance* MI = Cast<UMaterialInstance>(Cur);
			if (!MI)
			{
				break;
			}
			for (const FTextureParameterValue& Param : MI->TextureParameterValues)
			{
				if (!Param.ParameterValue)
				{
					continue;
				}
				const FString PName = Param.ParameterInfo.Name.ToString();
				int32 Score = 1;
				if (PName.Contains(TEXT("Base")) || PName.Contains(TEXT("Albedo")) || PName.Contains(TEXT("Diffuse")) || PName.Contains(TEXT("Color")))
				{
					Score = 4;
				}
				else if (PName.Contains(TEXT("Grass")) || PName.Contains(TEXT("Rock")) || PName.Contains(TEXT("Ground")) || PName.Contains(TEXT("Main")))
				{
					Score = 3;
				}
				else if (PName.Contains(TEXT("Normal")))
				{
					Score = 0;
				}
				if (Score > BestScore)
				{
					BestScore = Score;
					BestTex = Param.ParameterValue;
				}
				if (!FallbackTex)
				{
					FallbackTex = Param.ParameterValue;
				}
			}
			Cur = MI->Parent;
		}
		if (!BestTex)
		{
			BestTex = FallbackTex;
		}
		if (!BestTex)
		{
			TArray<UTexture*> UsedTextures;
			Mat->GetUsedTextures(UsedTextures);
			for (const UTexture* T : UsedTextures)
			{
				if (!T)
				{
					continue;
				}
				const FString Path = T->GetPathName();
				if (Path.StartsWith(TEXT("/Engine/")))
				{
					if (!FallbackTex) { FallbackTex = T; }
					continue;
				}
				BestTex = T;
				break;
			}
			if (!BestTex)
			{
				BestTex = FallbackTex;
			}
		}
		return BestTex ? DevShortName(BestTex->GetName(), 24) : TEXT("NoTex");
	}

	const UMaterialInterface* DevResolveHitMaterial(const FHitResult& Hit, FString& OutMeshName)
	{
		const UPrimitiveComponent* Comp = Hit.GetComponent();
		if (!Comp)
		{
			OutMeshName = TEXT("Unknown");
			return nullptr;
		}
		int32 SectionIdx = 0;
		const UMaterialInterface* Mat = (Hit.FaceIndex != INDEX_NONE)
			? Comp->GetMaterialFromCollisionFaceIndex(Hit.FaceIndex, SectionIdx)
			: nullptr;
		if (!Mat)
		{
			Mat = Comp->GetMaterial(FMath::Max(0, SectionIdx));
		}
		if (!Mat)
		{
			Mat = Comp->GetMaterial(0);
		}
		if (const UStaticMeshComponent* SMC = Cast<UStaticMeshComponent>(Comp))
		{
			const UStaticMesh* SM = SMC->GetStaticMesh();
			OutMeshName = SM ? DevShortName(SM->GetName(), 24) : DevShortName(Comp->GetName(), 20);
			if (Hit.Item != INDEX_NONE)
			{
				OutMeshName += FString::Printf(TEXT("#%d"), Hit.Item);
			}
			if (!Mat && SM)
			{
				Mat = SM->GetMaterial(FMath::Max(0, SectionIdx));
			}
		}
		else
		{
			const AActor* Owner = Comp->GetOwner();
			OutMeshName = Owner ? DevShortName(Owner->GetName(), 20) : DevShortName(Comp->GetName(), 20);
		}
		return Mat;
	}
}

void ANagaraHUD::DrawDevInspectPanel()
{
	APlayerController* PC = GetOwningPlayerController();
	const APawn* Pawn = GetOwningPawn();
	UWorld* World = GetWorld();
	if (!PC || !Pawn || !World)
	{
		bDevPinDrawn = false;
		return;
	}

	if (PC->WasInputKeyJustPressed(EKeys::F8))
	{
		bDevPinToggledOff = !bDevPinToggledOff;
	}
	const int32 Mode = CVarDevPin.GetValueOnGameThread();
	const bool bShow = (Mode > 0) || (Mode < 0 && !NagaraCLI::IsAutomatedCheck() && !bDevPinToggledOff);
	bDevPinDrawn = bShow;
	if (!bShow)
	{
		return;
	}

	if (!bLookedForGenerator)
	{
		bLookedForGenerator = true;
		for (TActorIterator<ANagaraRunGenerator> It(World); It; ++It) { Generator = *It; break; }
		for (TActorIterator<ANagaraMapGenerator> It(World); It; ++It) { MapGenerator = *It; break; }
	}
	const ANagaraMapGenerator* Map = MapGenerator.Get();
	const ANagaraTerrain* Terrain = Map ? Map->GetTerrain() : nullptr;
	if (!Terrain)
	{
		for (TActorIterator<ANagaraTerrain> It(World); It; ++It) { Terrain = *It; break; }
	}

	// Map code for unambiguous screenshot communication
	FString MapShort = FPackageName::GetShortName(World->GetMapName());
	if (!World->StreamingLevelsPrefix.IsEmpty())
	{
		MapShort.RemoveFromStart(World->StreamingLevelsPrefix);
	}
	FString MapCode = TEXT("LVL");
	if (Map && Map->bStoryMode)               { MapCode = TEXT("ST"); }
	else if (Map && Map->IsWorldV2())         { MapCode = TEXT("V2"); }
	else if (MapShort.Contains(TEXT("V2")))   { MapCode = TEXT("V2"); }
	else if (MapShort.Contains(TEXT("Forgotten"))) { MapCode = TEXT("ST"); }
	else if (MapShort.Contains(TEXT("ForestWorld"))) { MapCode = TEXT("FW"); }
	else if (MapShort.Contains(TEXT("ForestRun")))   { MapCode = TEXT("FR"); }
	else if (MapShort.Contains(TEXT("Combat")))      { MapCode = TEXT("CA"); }
	else if (Terrain)                         { MapCode = TEXT("TR"); }

	const FVector PawnLoc = Pawn->GetActorLocation();
	const FString PinCode = FString::Printf(TEXT("%s:%d,%d,%d"), *MapCode,
		static_cast<int32>(FMath::RoundToInt(PawnLoc.X / 100.f)),
		static_cast<int32>(FMath::RoundToInt(PawnLoc.Y / 100.f)),
		static_cast<int32>(FMath::RoundToInt(PawnLoc.Z / 100.f)));

	FVector ViewLoc = PawnLoc;
	FRotator ViewRot = PC->GetControlRotation();
	PC->GetPlayerViewPoint(ViewLoc, ViewRot);
	const int32 YawDeg = FMath::RoundToInt(FRotator::ClampAxis(ViewRot.Yaw));
	const int32 PitDeg = FMath::RoundToInt(FRotator::NormalizeAxis(ViewRot.Pitch));

	const UNagaraRunSubsystem* Run = GetGameInstance() ? GetGameInstance()->GetSubsystem<UNagaraRunSubsystem>() : nullptr;
	int32 Seed = Run ? Run->GetSeed() : 0;
	const int32 Level = Run ? Run->GetLevel() : 1;
	FString ZoneInfo = MapShort;
	if (Terrain)
	{
		const FNagaraTerrain& T = Terrain->GetTerrain();
		if (Seed == 0 && T.Seed != 0)
		{
			Seed = T.Seed;
		}
		const FVector2D Local = Terrain->ToLocal(PawnLoc);
		const int32 Reg = NagaraTerrain::RegionAt(T, Local);
		const TCHAR* BiomeLabel = NagaraBiome::Profile(T.Biome).Name;
		FString NearSite;
		float BestDist = 6000.f;
		for (const FNagaraSite& Site : T.Sites)
		{
			const float Dist = FVector2D::Distance(Site.Local, Local);
			if (Dist < BestDist)
			{
				BestDist = Dist;
				NearSite = FString::Printf(TEXT(" %s(%.0fm)"), DevChunkLabel(Site.Chunk.Type), Dist / 100.f);
			}
		}
		ZoneInfo = FString::Printf(TEXT("%s R%d%s"), BiomeLabel, Reg, *NearSite);
	}
	else if (Map && !Map->IsWorldV2() && Map->GetLayout().Chunks.Num() > 0)
	{
		const FNagaraMapLayout& Layout = Map->GetLayout();
		const FIntPoint Cell = Map->GetPlayerCell();
		if (Layout.IsInside(Cell))
		{
			const FNagaraChunk& Ch = Layout.At(Cell);
			ZoneInfo = FString::Printf(TEXT("Cell %d,%d %s T%d"), Cell.X, Cell.Y, DevChunkLabel(Ch.Type), Ch.Tier);
		}
	}

	FCollisionQueryParams TraceParams(SCENE_QUERY_STAT(NagaraDevInspect), true);
	TraceParams.bReturnFaceIndex = true;
	TraceParams.AddIgnoredActor(Pawn);

	// 1) Ground surface directly under player's feet
	FHitResult FootHit;
	FString FootSummary = TEXT("FOOT (airborne)");
	if (World->LineTraceSingleByChannel(FootHit, PawnLoc + FVector(0.f, 0.f, 20.f), PawnLoc - FVector(0.f, 0.f, 280.f), ECC_Visibility, TraceParams))
	{
		FString FootMesh;
		const UMaterialInterface* FootMat = DevResolveHitMaterial(FootHit, FootMesh);
		const FString MatStr = FootMat ? DevShortName(FootMat->GetName(), 20) : TEXT("NoMat");
		if (const ANagaraTerrain* FootTerr = Cast<ANagaraTerrain>(FootHit.GetActor()))
		{
			const FVector2D L = FootTerr->ToLocal(FootHit.ImpactPoint);
			const int32 SlopeD = FMath::RoundToInt(NagaraTerrain::SlopeDegAt(FootTerr->GetTerrain(), L));
			const float WaterD = FootTerr->WaterDepthAt(FootHit.ImpactPoint);
			float MaskR = 0.f, MaskD = 0.f, MaskW = 0.f;
			FootTerr->SampleSurfaceMasks(FootHit.ImpactPoint, MaskR, MaskD, MaskW);
			const int32 GPct = FMath::RoundToInt(FMath::Clamp(1.f - MaskR - MaskD - MaskW, 0.f, 1.f) * 100.f);
			const int32 RPct = FMath::RoundToInt(MaskR * 100.f);
			const int32 DPct = FMath::RoundToInt(MaskD * 100.f);
			const int32 WPct = FMath::RoundToInt(MaskW * 100.f);
			FootSummary = FString::Printf(TEXT("FOOT Terrain %dd | G%d R%d D%d W%d | %s"), SlopeD, GPct, RPct, DPct, WPct, *MatStr);
			if (WaterD > 5.f)
			{
				FootSummary += FString::Printf(TEXT(" H2O:%.1fm"), WaterD / 100.f);
			}
		}
		else
		{
			const FString TexStr = DevPickPrimaryTexture(FootMat);
			FootSummary = FString::Printf(TEXT("FOOT %s | %s | %s"), *FootMesh, *MatStr, *TexStr);
		}
	}

	// 2) Subtle center aim ticks + 250m look-target trace
	const float CX = W * 0.5f;
	const float CY = H * 0.5f;
	const FLinearColor TickCol = A(Gold, 0.65f);
	Box(CX - 7.f, CY - 1.f, 4.f, 2.f, TickCol);
	Box(CX + 3.f, CY - 1.f, 4.f, 2.f, TickCol);
	Box(CX - 1.f, CY - 7.f, 2.f, 4.f, TickCol);
	Box(CX - 1.f, CY + 3.f, 2.f, 4.f, TickCol);

	FHitResult AimHit;
	FString AimSummary = FString::Printf(TEXT("AIM >250m  Sky / Horizon (Pitch %dd)"), PitDeg);
	if (World->LineTraceSingleByChannel(AimHit, ViewLoc, ViewLoc + ViewRot.Vector() * 25000.f, ECC_Visibility, TraceParams))
	{
		const float DistM = AimHit.Distance / 100.f;
		const int32 HitSlope = FMath::RoundToInt(FMath::RadiansToDegrees(FMath::Acos(FMath::Clamp(AimHit.ImpactNormal.Z, -1.f, 1.f))));
		FString AimMesh;
		const UMaterialInterface* AimMat = DevResolveHitMaterial(AimHit, AimMesh);
		const FString MatStr = AimMat ? DevShortName(AimMat->GetName(), 20) : TEXT("NoMat");
		const FString TexStr = DevPickPrimaryTexture(AimMat);
		if (const ANagaraTerrain* AimTerr = Cast<ANagaraTerrain>(AimHit.GetActor()))
		{
			float MaskR = 0.f, MaskD = 0.f, MaskW = 0.f;
			AimTerr->SampleSurfaceMasks(AimHit.ImpactPoint, MaskR, MaskD, MaskW);
			const int32 GPct = FMath::RoundToInt(FMath::Clamp(1.f - MaskR - MaskD - MaskW, 0.f, 1.f) * 100.f);
			const int32 RPct = FMath::RoundToInt(MaskR * 100.f);
			const int32 DPct = FMath::RoundToInt(MaskD * 100.f);
			AimSummary = FString::Printf(TEXT("AIM %.1fm Terrain %dd G%d R%d D%d | %s"), DistM, HitSlope, GPct, RPct, DPct, *MatStr);
		}
		else
		{
			AimSummary = FString::Printf(TEXT("AIM %.1fm %s | %s | %s"), DistM, *AimMesh, *MatStr, *TexStr);
		}
	}

	const FString LocSummary = FString::Printf(TEXT("LOC %.1f, %.1f, %.1fm | %s"),
		PawnLoc.X / 100.f, PawnLoc.Y / 100.f, PawnLoc.Z / 100.f, *ZoneInfo);

	if (PC->WasInputKeyJustPressed(EKeys::F9))
	{
		LastDevPinLogTime = Time;
		UE_LOG(LogNagaraDevPin, Display, TEXT("NAGARA_DEV_PIN %s | %s | Yaw=%d Pit=%d Seed=%d Lvl=%d | %s | %s"),
			*PinCode, *LocSummary, YawDeg, PitDeg, Seed, Level, *FootSummary, *AimSummary);
	}

	// Render panel right-aligned directly below the top-right minimap / seed readout
	const UNagaraStorySubsystem* Story = GetGameInstance() ? GetGameInstance()->GetSubsystem<UNagaraStorySubsystem>() : nullptr;
	const bool bHasMinimap = !(Story && Story->IsStoryActive()) && (MapGenerator.IsValid() || Generator.IsValid());
	const float RX = W - 56.f;
	const float PanelW = 468.f;
	const float X = RX - PanelW;
	const float Y = bHasMinimap ? 316.f : 108.f;
	const float PanelH = 122.f;

	Box(X, Y, PanelW, PanelH, A(Obsidian, 0.80f));
	Box(X, Y, PanelW, 2.f, A(Gold, 0.90f));
	Box(X, Y + PanelH - 2.f, PanelW, 2.f, A(Gold, 0.45f));

	Diamond(X + 16.f, Y + 19.f, 4.f, Gold);
	Label(FString::Printf(TEXT("PIN  %s"), *PinCode), X + 28.f, Y + 10.f, Font(11.f, true), Gold);
	const bool bJustLogged = (Time - LastDevPinLogTime) >= 0.0 && (Time - LastDevPinLogTime) < 2.5;
	const FString HeaderRight = bJustLogged
		? FString::Printf(TEXT("PINNED  Yaw:%d Pit:%d  S:%d L:%d"), YawDeg, PitDeg, Seed, Level)
		: FString::Printf(TEXT("Yaw:%d Pit:%d  S:%d L:%d  [F8/F9]"), YawDeg, PitDeg, Seed, Level);
	Label(HeaderRight, RX - 12.f, Y + 11.f, Font(9.f, bJustLogged), bJustLogged ? Emerald : A(Parchment, 0.65f), EAlign::Right);

	Label(LocSummary,  X + 14.f, Y + 37.f, Font(9.5f), A(Parchment, 0.90f));
	Label(FootSummary, X + 14.f, Y + 63.f, Font(9.5f), A(Parchment, 0.82f));
	Label(AimSummary,  X + 14.f, Y + 89.f, Font(9.5f), A(Gold, 0.95f));
}

void ANagaraHUD::DrawWhisper(const UNagaraRouteSubsystem* Route, bool bSpeakerNames)
{
	const float Age = Route->GetWhisperAge();
	const float Dur = Route->GetWhisperDuration();
	const FString Line = Route->GetWhisperLine().ToString();
	if (Line.IsEmpty() || Age < 0.f || Age >= Dur)
	{
		return;
	}
	const float Alpha = FMath::Clamp(FMath::Min(Age / 0.25f, (Dur - Age) / 0.5f), 0.f, 1.f);
	const FString Speaker = Route->GetWhisperSpeaker().ToString();
	const FSlateFontInfo LineFont = Font(16.f);
	const float BandW = FMath::Clamp(Measure(Line, LineFont).X + 90.f, 440.f, 880.f);
	const float BX = W * 0.5f - BandW * 0.5f;
	const float BY = H - 154.f;
	Box(BX, BY, BandW, (Speaker.IsEmpty() || !bSpeakerNames) ? 46.f : 68.f, A(Obsidian, 0.72f * Alpha));
	Box(BX, BY, BandW, 2.f, A(Gold, 0.85f * Alpha));
	float TextY = BY + 12.f;
	if (!Speaker.IsEmpty() && bSpeakerNames)
	{
		Label(Speaker.ToUpper(), W * 0.5f, TextY, Font(11.f, true), A(Gold, Alpha), EAlign::Center);
		TextY += 20.f;
	}
	Label(Line, W * 0.5f, TextY, LineFont, A(Parchment, Alpha), EAlign::Center);
}

// DrawCompass: NagaraHUDArt.cpp

void ANagaraHUD::DrawBossBar()
{
	UNagaraEnemyCoordinatorSubsystem* Coord = GetWorld() ? GetWorld()->GetSubsystem<UNagaraEnemyCoordinatorSubsystem>() : nullptr;
	if (!Coord)
	{
		return;
	}
	const ANagaraBoss* Boss = nullptr;
	for (const TWeakObjectPtr<ANagaraEnemy>& WeakEnemy : Coord->GetRegisteredEnemies())
	{
		const ANagaraBoss* B = Cast<ANagaraBoss>(WeakEnemy.Get());
		if (B && B->IsCombatAlive() && B->IsAwake())
		{
			Boss = B;
			break;
		}
	}
	if (!Boss)
	{
		return;
	}
	const float BarW = 760.f, X = (W - BarW) * 0.5f, Y = 62.f;
	Label(Boss->GetBossName().ToString(), W * 0.5f, Y - 34.f, Font(20.f, true), Gold, EAlign::Center);
	// health: dark well, gold fill, a tick where phase 2 starts
	Box(X - 3.f, Y - 3.f, BarW + 6.f, 20.f, A(Obsidian, 0.78f));
	Box(X, Y, BarW * Boss->GetHPFill(), 14.f, Gold);
	Box(X + BarW * 0.55f - 1.f, Y - 3.f, 2.f, 20.f, A(Parchment, 0.8f));
	Frame(X - 3.f, Y - 3.f, BarW + 6.f, 20.f, GoldDim, 1.f);
	// posture under it: thinner, parchment; full = broken open
	Box(X, Y + 20.f, BarW, 7.f, A(Obsidian, 0.7f));
	Box(X, Y + 20.f, BarW * Boss->GetPostureFill(), 7.f, Parchment);
}

void ANagaraHUD::DrawEnemyTellsAndPosture()
{
	const APlayerController* PC = GetOwningPlayerController();
	const APawn* Pawn = GetOwningPawn();
	UNagaraEnemyCoordinatorSubsystem* Coord = GetWorld() ? GetWorld()->GetSubsystem<UNagaraEnemyCoordinatorSubsystem>() : nullptr;
	if (!PC || !Pawn || !Coord)
	{
		return;
	}

	const float CamYawRad = FMath::DegreesToRadians(PC->GetControlRotation().Yaw);
	const FVector2D CamFwd2D(FMath::Cos(CamYawRad), FMath::Sin(CamYawRad));
	const FVector2D CamRight2D(-CamFwd2D.Y, CamFwd2D.X);
	const FVector2D HeroPos(Pawn->GetActorLocation().X, Pawn->GetActorLocation().Y);
	const FVector2D ScreenCenter1080(W * 0.5f, H * 0.5f);

	for (const TWeakObjectPtr<ANagaraEnemy>& WeakEnemy : Coord->GetRegisteredEnemies())
	{
		const ANagaraEnemy* E = WeakEnemy.Get();
		if (!E || !E->IsCombatAlive())
		{
			continue;
		}
		const FVector ELoc = E->GetActorLocation();
		const FVector2D ToE2D(ELoc.X - HeroPos.X, ELoc.Y - HeroPos.Y);
		const float DistCm = ToE2D.Size();
		// hard-lock marker: a gold bracket frame on the locked target's chest (shape, not only colour)
		if (const ANagaraCharacter* LockHero = Cast<ANagaraCharacter>(Pawn))
		{
			if (LockHero->GetCombat() && LockHero->GetCombat()->GetHardLockTarget() == E)
			{
				FVector2D ChestPx;
				if (PC->ProjectWorldLocationToScreen(LockHero->GetCombat()->GetHardLockChest(), ChestPx, true))
				{
					const float LX = ChestPx.X / FMath::Max(S, 0.01f);
					const float LY = ChestPx.Y / FMath::Max(S, 0.01f);
					Frame(LX - 22.f, LY - 22.f, 44.f, 44.f, Gold, 2.f);
					Diamond(LX, LY, 4.f, Gold);
				}
			}
		}
		if (DistCm > 1600.f)
		{
			continue;
		}

		const ENagaraEnemyTell Tell = E->GetActiveTell();
		const float TellProg = E->GetTellProgress();
		const bool bRed = (Tell == ENagaraEnemyTell::ChargedRed);

		if (Tell != ENagaraEnemyTell::None)
		{
			const FNagaraDangerArcSample Sample = NagaraHUDMath::ComputeOffscreenIndicator(
				CamFwd2D, CamRight2D, ToE2D, DistCm, TellProg, bRed, 46.f, ScreenCenter1080, FVector2D(260.f, 175.f));
			if (Sample.bVisible)
			{
				const FLinearColor WarnCol = bRed ? A(Blood, Sample.Alpha) : A(Gold, Sample.Alpha);
				const float R = 9.f * Sample.Scale;
				Diamond(Sample.ScreenPos1080.X, Sample.ScreenPos1080.Y, R + 2.f, A(Obsidian, Sample.Alpha * 0.85f));
				Diamond(Sample.ScreenPos1080.X, Sample.ScreenPos1080.Y, R, WarnCol);
				if (bRed)
				{
					// Shape cue for guard-break (double ring/diamond)
					Frame(Sample.ScreenPos1080.X - R * 1.4f, Sample.ScreenPos1080.Y - R * 1.4f, R * 2.8f, R * 2.8f, WarnCol, 2.f);
				}
			}
		}

		const float Posture = E->GetPostureFill();
		if (Posture > 0.04f || E->IsStaggered() || Tell != ENagaraEnemyTell::None)
		{
			FVector2D ProjPx;
			if (PC->ProjectWorldLocationToScreen(ELoc + FVector(0.f, 0.f, 118.f), ProjPx, true))
			{
				const float SX = ProjPx.X / FMath::Max(S, 0.01f);
				const float SY = ProjPx.Y / FMath::Max(S, 0.01f);
				if (SX > 40.f && SX < W - 40.f && SY > 30.f && SY < H - 40.f)
				{
					if (Posture > 0.04f || E->IsStaggered())
					{
						const float BarW = 64.f;
						const float Fill = E->IsStaggered() ? 1.f : Posture;
						const FLinearColor BarCol = E->IsStaggered() ? Emerald : Gold;
						Box(SX - BarW * 0.5f, SY, BarW, 4.f, A(Obsidian, 0.72f));
						Box(SX - BarW * 0.5f, SY, BarW * Fill, 4.f, BarCol);
					}
					if (E->IsOpenToFinisher())
					{
						// finisher mark: a pulsing crimson diamond inside a gold square (shape as well as colour), and the key
						// (keyboard name like the other prompts; swap for a glyph when gamepad glyphs arrive)
						const float MarkY = SY - 24.f;
						const float Pulse = 0.5f + 0.5f * FMath::Sin(float(GetWorld()->GetRealTimeSeconds()) * 9.f);
						Diamond(SX, MarkY, 13.f, A(Obsidian, 0.9f));
						Diamond(SX, MarkY, 9.f + 2.f * Pulse, Blood);
						Frame(SX - 16.f, MarkY - 16.f, 32.f, 32.f, Gold, 2.f);
						Label(TEXT("LMB  FINISH"), SX, MarkY - 36.f, Font(12.f, true), Parchment, EAlign::Center);
					}
					if (Tell != ENagaraEnemyTell::None)
					{
						const float FlashY = SY - 18.f;
						const FLinearColor FlashCol = bRed ? Blood : Gold;
						const float Radius = bRed ? 9.f : 7.f;
						Diamond(SX, FlashY, Radius + 2.f, A(Obsidian, 0.85f));
						Diamond(SX, FlashY, Radius, FlashCol);
						if (bRed)
						{
							Label(TEXT("!"), SX, FlashY - 12.f, Font(13.f, true), Parchment, EAlign::Center);
						}
					}
				}
			}
		}
	}
}

void ANagaraHUD::DrawInteractPrompt()
{
	const ANagaraCharacter* Hero = Cast<ANagaraCharacter>(GetOwningPawn());
	const ANagaraInteractable* Item = Hero ? Hero->GetNearestInteractable() : nullptr;
	if (!Item || !Item->CanInteractNow())
	{
		return;
	}
	const FString LabelTxt = Item->PromptLabel.IsEmpty() ? TEXT("Interact") : Item->PromptLabel.ToString();
	const FSlateFontInfo F = Font(17.f, true);
	const float PillW = Measure(LabelTxt, F).X + 72.f;
	const float X = W * 0.5f - PillW * 0.5f;
	const float Y = H - 246.f;
	// the key on a cap, then what it does, on a band that fades out to the right
	for (int32 i = 0; i < 12; ++i) { Box(X + PillW * i / 12.f, Y, PillW / 12.f, 36.f, A(Obsidian, 0.85f * (1.f - i / 14.f))); }
	Box(X, Y, 3.f, 36.f, Gold);
	Box(X + 12.f, Y + 5.f, 28.f, 26.f, GoldDim);
	Box(X + 13.5f, Y + 6.5f, 25.f, 21.f, Obsidian);
	Label(TEXT("R"), X + 26.f, Y + 6.f, Font(15.f, true), Parchment, EAlign::Center);
	Label(LabelTxt, X + 54.f, Y + 6.f, F, Gold);
}
