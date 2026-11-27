// NAGARA - UI manager over CommonUI. See the header.

#include "NagaraUIManager.h"
#include "NagaraRootLayout.h"
#include "NagaraScreen.h"
#include "Nagara.h"
#include "Blueprint/UserWidget.h"
#include "CommonActivatableWidget.h"
#include "Engine/LocalPlayer.h"
#include "Engine/World.h"
#include "GameFramework/PlayerController.h"
#include "Input/CommonUIActionRouterBase.h"
#include "Kismet/GameplayStatics.h"
#include "NagaraCharacter.h"
#include "NagaraCombatComponent.h"
#include "Widgets/CommonActivatableWidgetContainer.h"

UNagaraUIManager* UNagaraUIManager::Get(const APlayerController* PC)
{
	const ULocalPlayer* LP = PC ? PC->GetLocalPlayer() : nullptr;
	return LP ? LP->GetSubsystem<UNagaraUIManager>() : nullptr;
}

APlayerController* UNagaraUIManager::GetPlayerController() const
{
	const ULocalPlayer* LP = GetLocalPlayer();
	return (LP && LP->GetWorld()) ? LP->GetPlayerController(LP->GetWorld()) : nullptr;
}

UNagaraRootLayout* UNagaraUIManager::EnsureLayout()
{
	UNagaraRootLayout* L = Layout.Get();
	APlayerController* PC = GetPlayerController();
	// a layout from an earlier map is gone with that map's viewport; make a new one for this controller
	if (L && (L->GetOwningPlayer() != PC || !L->IsInViewport()))
	{
		L->RemoveFromParent();
		L = nullptr;
	}
	if (!L && PC)
	{
		L = CreateWidget<UNagaraRootLayout>(PC, UNagaraRootLayout::StaticClass());
		if (L)
		{
			L->EnsureBuilt();
			if (UCommonActivatableWidgetStack* MS = L->GetMenuStack())
			{
				MS->OnDisplayedWidgetChanged().AddUObject(this, &UNagaraUIManager::HandleStackDisplayedChanged);
			}
			if (UCommonActivatableWidgetStack* DS = L->GetModalStack())
			{
				DS->OnDisplayedWidgetChanged().AddUObject(this, &UNagaraUIManager::HandleStackDisplayedChanged);
			}
			L->AddToPlayerScreen(100);
			Layout = L;
		}
	}
	if (PC)
	{
		PC->SetShowMouseCursor(true);
	}
	return L;
}

UNagaraScreen* UNagaraUIManager::PushScreen(TSubclassOf<UNagaraScreen> ScreenClass)
{
	UNagaraRootLayout* L = EnsureLayout();
	UCommonActivatableWidgetStack* Stack = L ? L->GetMenuStack() : nullptr;
	if (!Stack || !ScreenClass)
	{
		UE_LOG(LogNagara, Error, TEXT("NAGARA_UI cannot open a screen (no player controller or layout)"));
		return nullptr;
	}
	return Stack->AddWidget<UNagaraScreen>(ScreenClass);
}

UNagaraScreen* UNagaraUIManager::PushScreen(TSubclassOf<UNagaraScreen> ScreenClass, TFunctionRef<void(UNagaraScreen&)> Init)
{
	UNagaraRootLayout* L = EnsureLayout();
	UCommonActivatableWidgetStack* Stack = L ? L->GetMenuStack() : nullptr;
	if (!Stack || !ScreenClass)
	{
		UE_LOG(LogNagara, Error, TEXT("NAGARA_UI cannot open a screen (no player controller or layout)"));
		return nullptr;
	}
	return Stack->AddWidget<UNagaraScreen>(ScreenClass, Init);
}

UNagaraScreen* UNagaraUIManager::PushDialog(TSubclassOf<UNagaraScreen> DialogClass, TFunctionRef<void(UNagaraScreen&)> Init)
{
	UNagaraRootLayout* L = EnsureLayout();
	UCommonActivatableWidgetStack* Stack = L ? L->GetModalStack() : nullptr;
	if (!Stack || !DialogClass)
	{
		UE_LOG(LogNagara, Error, TEXT("NAGARA_UI cannot open a dialog (no player controller or layout)"));
		return nullptr;
	}
	return Stack->AddWidget<UNagaraScreen>(DialogClass, Init);
}

void UNagaraUIManager::NotifyDialogClosed()
{
	UNagaraRootLayout* L = Layout.Get();
	if (!L)
	{
		return;
	}
	if (UCommonActivatableWidgetStack* Modal = L->GetModalStack())
	{
		UNagaraScreen* Dialog = Cast<UNagaraScreen>(Modal->GetActiveWidget());
		if (Dialog && Dialog->IsActivated())
		{
			Dialog->RestoreFocus(); // another dialog is still open
			return;
		}
	}
	if (UCommonActivatableWidgetStack* Menus = L->GetMenuStack())
	{
		if (UNagaraScreen* Screen = Cast<UNagaraScreen>(Menus->GetActiveWidget()))
		{
			Screen->RestoreFocus();
		}
	}
}

bool UNagaraUIManager::HasActiveUI() const
{
	const UNagaraRootLayout* L = Layout.Get();
	if (!L)
	{
		return false;
	}
	UNagaraRootLayout* Mut = const_cast<UNagaraRootLayout*>(L);
	const bool bMenu = Mut->GetMenuStack() && Mut->GetMenuStack()->GetActiveWidget() != nullptr;
	const bool bModal = Mut->GetModalStack() && Mut->GetModalStack()->GetActiveWidget() != nullptr;
	return bMenu || bModal;
}

void UNagaraUIManager::HandleStackDisplayedChanged(UCommonActivatableWidget* NewActive)
{
	if (bClearing || !bAutoRestoreOnEmpty || NewActive != nullptr || HasActiveUI())
	{
		return;
	}
	ClearAll(true);
	if (APlayerController* PC = GetPlayerController())
	{
		if (UWorld* World = PC->GetWorld())
		{
			UGameplayStatics::SetGamePaused(World, false);
		}
		if (ANagaraCharacter* Hero = Cast<ANagaraCharacter>(PC->GetPawn()))
		{
			if (UNagaraCombatComponent* Combat = Hero->GetCombat())
			{
				Combat->ResetHeldInputs();
			}
		}
	}
}

void UNagaraUIManager::ClearAll(bool bRestoreGameInput)
{
	bClearing = true;
	bAutoRestoreOnEmpty = false;
	if (UNagaraRootLayout* L = Layout.Get())
	{
		if (UCommonActivatableWidgetStack* Modal = L->GetModalStack()) { Modal->ClearWidgets(); }
		if (UCommonActivatableWidgetStack* Menus = L->GetMenuStack()) { Menus->ClearWidgets(); }
		if (bRestoreGameInput)
		{
			L->RemoveFromParent();
			Layout.Reset();
		}
	}
	bClearing = false;
	if (!bRestoreGameInput)
	{
		return;
	}
	ULocalPlayer* LP = GetLocalPlayer();
	if (UCommonUIActionRouterBase* Router = LP ? LP->GetSubsystem<UCommonUIActionRouterBase>() : nullptr)
	{
		Router->SetActiveUIInputConfig(FUIInputConfig(ECommonInputMode::Game, EMouseCaptureMode::CapturePermanently_IncludingInitialMouseDown, true));
	}
	if (APlayerController* PC = GetPlayerController())
	{
		PC->SetInputMode(FInputModeGameOnly());
		PC->SetShowMouseCursor(false);
	}
}
