// NAGARA - title map controller (CommonUI). See the header.

#include "NagaraMenuPlayerController.h"
#include "NagaraGameUserSettings.h"
#include "NagaraTitleScreen.h"
#include "NagaraUIManager.h"
#include "Nagara.h"
#include "NagaraModeScreen.h"
#include "NagaraSettingsScreen.h"
#include "Engine/World.h"
#include "HAL/FileManager.h"
#include "Kismet/KismetSystemLibrary.h"
#include "Misc/CommandLine.h"
#include "Misc/Paths.h"
#include "TimerManager.h"
#include "UnrealClient.h"

ANagaraMenuPlayerController::ANagaraMenuPlayerController()
{
	FirstScreenClass = UNagaraTitleScreen::StaticClass();
	bShowMouseCursor = true;
}

void ANagaraMenuPlayerController::BeginPlay()
{
	Super::BeginPlay();
	if (!IsLocalPlayerController())
	{
		return;
	}
	if (UNagaraGameUserSettings* Settings = UNagaraGameUserSettings::Get())
	{
		// once at boot: make sure the saved quality, frame cap and vsync are live on the title too (harmless if the
		// engine already applied them), then the Nagara extras
		Settings->ApplyNonResolutionSettings();
		Settings->ApplyRuntime(GetWorld());
	}
	else
	{
		UE_LOG(LogNagara, Warning, TEXT("NAGARA_UI settings class is not UNagaraGameUserSettings (DefaultEngine.ini GameUserSettingsClassName); Settings will show a notice"));
	}
	if (UNagaraUIManager* UI = UNagaraUIManager::Get(this))
	{
		UI->ClearAll(false);
		if (!UI->PushScreen(FirstScreenClass))
		{
			UE_LOG(LogNagara, Error, TEXT("NAGARA_UI could not open the title menu"));
			return;
		}
		UE_LOG(LogNagara, Display, TEXT("NAGARA_UI title menu opened"));

		// -NagaraUIShot: the menus drive themselves and save screenshots to Saved/Screenshots/UI (a look-at-it check
		// that needs no key presses), then the game quits
		if (FParse::Param(FCommandLine::Get(), TEXT("NagaraUIShot")))
		{
			const FString Dir = FPaths::ConvertRelativePathToFull(FPaths::ProjectSavedDir() / TEXT("Screenshots/UI"));
			IFileManager::Get().MakeDirectory(*Dir, true);
			TWeakObjectPtr<ANagaraMenuPlayerController> Weak(this);
			auto Shot = [Weak, Dir](const TCHAR* Name)
			{
				if (Weak.IsValid()) { FScreenshotRequest::RequestScreenshot(Dir / (FString(Name) + TEXT(".png")), true, false); }
			};
			FTimerHandle H1, H2, H3, H4, H5, H6;
			GetWorldTimerManager().SetTimer(H1, FTimerDelegate::CreateLambda([Shot]() { Shot(TEXT("1_title")); }), 6.f, false);
			GetWorldTimerManager().SetTimer(H2, FTimerDelegate::CreateLambda([Weak]() { if (Weak.IsValid()) { if (UNagaraUIManager* M = UNagaraUIManager::Get(Weak.Get())) { M->PushScreen(UNagaraModeScreen::StaticClass()); } } }), 8.f, false);
			GetWorldTimerManager().SetTimer(H3, FTimerDelegate::CreateLambda([Shot]() { Shot(TEXT("2_mode")); }), 10.f, false);
			GetWorldTimerManager().SetTimer(H4, FTimerDelegate::CreateLambda([Weak]() { if (Weak.IsValid()) { if (UNagaraUIManager* M = UNagaraUIManager::Get(Weak.Get())) { M->PushScreen(UNagaraSettingsScreen::StaticClass()); } } }), 12.f, false);
			GetWorldTimerManager().SetTimer(H5, FTimerDelegate::CreateLambda([Shot]() { Shot(TEXT("3_settings")); }), 14.f, false);
			GetWorldTimerManager().SetTimer(H6, FTimerDelegate::CreateLambda([Weak]() { if (Weak.IsValid()) { UKismetSystemLibrary::QuitGame(Weak.Get(), Weak.Get(), EQuitPreference::Quit, false); } }), 16.f, false);
		}
	}
}
