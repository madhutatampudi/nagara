// NAGARA - prototype HUD.

#include "NagaraHUD.h"
#include "NagaraCombatComponent.h"
#include "Engine/Canvas.h"
#include "Engine/Engine.h"
#include "Engine/Font.h"
#include "GameFramework/Pawn.h"
#include "HAL/IConsoleManager.h"

static TAutoConsoleVariable<int32> CVarShowControls(
	TEXT("nagara.HUD.ShowControls"), 1,
	TEXT("1 = show the combat controls line at the top of the screen"));

void ANagaraHUD::DrawHUD()
{
	Super::DrawHUD();

	const APawn* Pawn = GetOwningPawn();
	const UNagaraCombatComponent* Combat = Pawn ? Pawn->FindComponentByClass<UNagaraCombatComponent>() : nullptr;
	if (!Combat || !Canvas)
	{
		return;
	}

	const float Scale = Canvas->ClipY / 1080.f;
	UFont* Font = GEngine->GetMediumFont();
	const FLinearColor Gold(0.83f, 0.62f, 0.18f);

	// health bar, bottom left
	const float X = 40.f * Scale;
	const float Y = Canvas->ClipY - 90.f * Scale;
	const float W = 360.f * Scale;
	const float H = 18.f * Scale;
	const float Pct = Combat->GetMaxHP() > 0.f ? Combat->GetHP() / Combat->GetMaxHP() : 0.f;
	DrawRect(FLinearColor(0.f, 0.f, 0.f, 0.6f), X - 3.f, Y - 3.f, W + 6.f, H + 6.f);
	DrawRect(FLinearColor(0.35f, 0.04f, 0.03f, 1.f), X, Y, W, H);
	DrawRect(Gold, X, Y, W * Pct, H);
	DrawText(FString::Printf(TEXT("%.0f / %.0f"), Combat->GetHP(), Combat->GetMaxHP()), FLinearColor::White, X + 8.f * Scale, Y - 1.f, Font, Scale * 0.9f);

	// Astra cooldown
	const float CD = Combat->GetAstraCooldownRemaining();
	const FString Astra = CD > 0.f ? FString::Printf(TEXT("AGNI ASTRA  %.1fs"), CD) : TEXT("AGNI ASTRA  READY  [E]");
	DrawText(Astra, CD > 0.f ? FLinearColor(0.6f, 0.6f, 0.6f) : FLinearColor(1.f, 0.5f, 0.1f), X, Y + H + 10.f * Scale, Font, Scale);

	// state (helps while tuning)
	if (Combat->GetState() != ENagaraCombatState::Idle)
	{
		FString StateName = UEnum::GetDisplayValueAsText(Combat->GetState()).ToString().ToUpper();
		const FName Step = Combat->GetCurrentStepName();
		if (!Step.IsNone())
		{
			StateName += TEXT("  ") + Step.ToString();
		}
		DrawText(StateName, Gold, X, Y - 34.f * Scale, Font, Scale);
	}

	if (CVarShowControls.GetValueOnGameThread() > 0)
	{
		DrawText(TEXT("LMB light   F heavy (hold = charge)   RMB block   Ctrl dodge   E Astra   Shift sprint   Space jump"),
			FLinearColor(0.9f, 0.85f, 0.7f, 0.8f), 40.f * Scale, 30.f * Scale, Font, Scale);
	}
}
