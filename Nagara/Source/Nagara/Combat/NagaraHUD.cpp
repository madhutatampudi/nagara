// NAGARA - prototype HUD.

#include "NagaraHUD.h"
#include "NagaraCombatComponent.h"
#include "NagaraRouteSubsystem.h"
#include "Engine/Canvas.h"
#include "Engine/Engine.h"
#include "Engine/Font.h"
#include "GameFramework/Pawn.h"
#include "HAL/IConsoleManager.h"

static TAutoConsoleVariable<int32> CVarShowControls(
	TEXT("nagara.HUD.ShowControls"), 1,
	TEXT("1 = show the combat controls line at the top of the screen"));

static TAutoConsoleVariable<int32> CVarShowCombos(
	TEXT("nagara.HUD.ShowCombos"), 1,
	TEXT("1 = show the combo list on the right of the screen"));

namespace
{
	struct FComboLine { const TCHAR* Input; const TCHAR* Name; const TCHAR* Step; };
	// Step = the attack that lights the line up while it plays
	const FComboLine ComboLines[] = {
		{ TEXT("L  L  L"),          TEXT("Light string"),            TEXT("Light3") },
		{ TEXT("L  L  H  L"),       TEXT("Finisher"),                TEXT("Finisher") },
		{ TEXT("L  H  L"),          TEXT("Rising Slash > Skyfall"),  TEXT("Skyfall") },
		{ TEXT("H  H  H"),          TEXT("Cleave > Earthshaker"),    TEXT("Earthshaker") },
		{ TEXT("hold H"),           TEXT("Charged heavy (guard break)"), TEXT("ChargedHeavy") },
		{ TEXT("Sprint + L"),       TEXT("Dash Strike"),             TEXT("DashStrike") },
		{ TEXT("Dodge, then L"),    TEXT("Evasive Slash"),           TEXT("EvasiveSlash") },
		{ TEXT("Perfect block, L"), TEXT("Riposte"),                 TEXT("Riposte") },
	};
}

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

	// combat feedback, centre screen, fades out
	const float Age = Combat->GetFeedbackAge();
	if (!Combat->GetFeedbackText().IsEmpty() && Age < 1.2f)
	{
		FLinearColor Col = Combat->GetFeedbackColor();
		Col.A = FMath::Clamp(1.f - (Age - 0.7f) / 0.5f, 0.f, 1.f);
		float TW = 0.f, TH = 0.f;
		GetTextSize(Combat->GetFeedbackText(), TW, TH, Font, Scale * 1.4f);
		DrawText(Combat->GetFeedbackText(), Col, (Canvas->ClipX - TW) * 0.5f, Canvas->ClipY * 0.32f, Font, Scale * 1.4f);
	}

	if (CVarShowCombos.GetValueOnGameThread() > 0)
	{
		const float CX = Canvas->ClipX - 360.f * Scale;
		float CY = 90.f * Scale;
		DrawText(TEXT("COMBOS  (L = LMB, H = F)"), Gold, CX, CY, Font, Scale);
		CY += 26.f * Scale;
		const FName Current = Combat->GetCurrentStepName();
		for (const FComboLine& Line : ComboLines)
		{
			const bool bActive = !Current.IsNone() && Current == FName(Line.Step);
			const FLinearColor Col = bActive ? FLinearColor(1.f, 0.55f, 0.1f) : FLinearColor(0.9f, 0.85f, 0.7f, 0.85f);
			DrawText(Line.Input, Col, CX, CY, Font, Scale * 0.9f);
			DrawText(Line.Name, Col, CX + 140.f * Scale, CY, Font, Scale * 0.9f);
			CY += 22.f * Scale;
		}
	}

	if (CVarShowControls.GetValueOnGameThread() > 0)
	{
		DrawText(TEXT("LMB light   F heavy (hold = charge)   RMB block   Ctrl dodge   E Astra   Shift sprint   Space jump"),
			FLinearColor(0.9f, 0.85f, 0.7f, 0.8f), 40.f * Scale, 30.f * Scale, Font, Scale);
	}

	DrawRoute(Scale, Font, Gold);
}

void ANagaraHUD::DrawRoute(float Scale, UFont* Font, const FLinearColor& Gold)
{
	const UNagaraRouteSubsystem* Route = GetWorld() ? GetWorld()->GetSubsystem<UNagaraRouteSubsystem>() : nullptr;
	if (!Route)
	{
		return;
	}

	// objective, top left under the controls line
	if (!Route->GetObjective().IsEmpty())
	{
		DrawText(TEXT("OBJECTIVE"), Gold, 40.f * Scale, 70.f * Scale, Font, Scale * 0.8f);
		DrawText(Route->GetObjective().ToString(), FLinearColor::White, 40.f * Scale, 92.f * Scale, Font, Scale * 1.1f);
	}

	// banner: fades in, holds, fades out
	const float Age = Route->GetBannerAge();
	const float Dur = Route->GetBannerDuration();
	if (!Route->GetBannerTitle().IsEmpty() && Age >= 0.f && Age < Dur)
	{
		const float Alpha = FMath::Clamp(FMath::Min(Age / 0.35f, (Dur - Age) / 0.6f), 0.f, 1.f);
		const FString Title = Route->GetBannerTitle().ToString();
		const FString Sub = Route->GetBannerSubtitle().ToString();
		float TW = 0.f, TH = 0.f;
		const float TitleScale = Scale * 2.4f;
		GetTextSize(Title, TW, TH, Font, TitleScale);
		const float BY = Canvas->ClipY * 0.16f;
		DrawRect(FLinearColor(0.f, 0.f, 0.f, 0.45f * Alpha), 0.f, BY - 14.f * Scale, Canvas->ClipX, TH + 56.f * Scale);
		FLinearColor TitleCol = Gold;
		TitleCol.A = Alpha;
		DrawText(Title, TitleCol, (Canvas->ClipX - TW) * 0.5f, BY, Font, TitleScale);
		if (!Sub.IsEmpty())
		{
			float SW = 0.f, SH = 0.f;
			GetTextSize(Sub, SW, SH, Font, Scale * 1.1f);
			DrawText(Sub, FLinearColor(0.95f, 0.92f, 0.85f, Alpha), (Canvas->ClipX - SW) * 0.5f, BY + TH + 4.f * Scale, Font, Scale * 1.1f);
		}
	}
}
