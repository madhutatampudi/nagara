// NAGARA - prototype HUD drawn with the canvas: player health, Astra cooldown, combat state and controls help.
// Placeholder until a UMG HUD is designed.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/HUD.h"
#include "NagaraHUD.generated.h"

UCLASS()
class ANagaraHUD : public AHUD
{
	GENERATED_BODY()

public:

	virtual void DrawHUD() override;

private:

	/** Route banner (room names, ambush, victory) and objective line */
	void DrawRoute(float Scale, UFont* Font, const FLinearColor& Gold);
};
