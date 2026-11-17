// NAGARA - UI root with the menu and dialog stacks. See the header.

#include "NagaraRootLayout.h"
#include "Blueprint/WidgetTree.h"
#include "Components/Overlay.h"
#include "Components/OverlaySlot.h"
#include "Widgets/CommonActivatableWidgetContainer.h"

void UNagaraRootLayout::EnsureBuilt()
{
	if (MenuStack || !WidgetTree)
	{
		return;
	}
	UOverlay* Root = WidgetTree->ConstructWidget<UOverlay>(UOverlay::StaticClass());
	WidgetTree->RootWidget = Root;

	MenuStack = WidgetTree->ConstructWidget<UCommonActivatableWidgetStack>(UCommonActivatableWidgetStack::StaticClass(), TEXT("MenuStack"));
	ModalStack = WidgetTree->ConstructWidget<UCommonActivatableWidgetStack>(UCommonActivatableWidgetStack::StaticClass(), TEXT("ModalStack"));
	for (UCommonActivatableWidgetStack* Stack : { MenuStack.Get(), ModalStack.Get() })
	{
		Stack->SetTransitionDuration(0.f);
		if (UOverlaySlot* S = Root->AddChildToOverlay(Stack))
		{
			S->SetHorizontalAlignment(HAlign_Fill);
			S->SetVerticalAlignment(VAlign_Fill);
		}
	}
}

TSharedRef<SWidget> UNagaraRootLayout::RebuildWidget()
{
	EnsureBuilt();
	return Super::RebuildWidget();
}
