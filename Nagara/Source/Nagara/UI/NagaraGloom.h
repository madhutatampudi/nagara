// NAGARA - the menus' living background: darkness, two sheets of drifting smoke, rising embers and black edges.
// One leaf widget that paints itself; nothing to lay out and no state (every ember is a function of time).

#pragma once

#include "CoreMinimal.h"
#include "Components/Widget.h"
#include "NagaraGloom.generated.h"

UCLASS()
class UNagaraGloom : public UWidget
{
	GENERATED_BODY()

public:

	/** How much of what is behind is blacked out (0..1). Set before the widget is built. */
	float Dark = 0.8f;

protected:

	virtual TSharedRef<SWidget> RebuildWidget() override;
};
