// NAGARA - the menus' living background. See the header.

#include "NagaraGloom.h"
#include "NagaraGameUserSettings.h"
#include "NagaraUIStyle.h"
#include "Rendering/DrawElements.h"
#include "Widgets/SLeafWidget.h"

class SNagaraGloom : public SLeafWidget
{
public:

	SLATE_BEGIN_ARGS(SNagaraGloom) : _Dark(0.8f) {}
		SLATE_ARGUMENT(float, Dark)
	SLATE_END_ARGS()

	void Construct(const FArguments& InArgs)
	{
		Dark = InArgs._Dark;
		Flat = NagaraUI::SolidBrush(FLinearColor::White);
		Spark = NagaraUI::ArtBrush(TEXT("T_HUD_Glow"));
		SmokeA = NagaraUI::ArtBrush(TEXT("T_HUD_SmokeA"));
		SmokeB = NagaraUI::ArtBrush(TEXT("T_HUD_SmokeB"));
		SmokeA.Tiling = SmokeB.Tiling = ESlateBrushTileType::Both;
		SetCanTick(false);
		ForceVolatile(true); // repaints every frame, also while the game is paused
	}

	virtual FVector2D ComputeDesiredSize(float) const override { return FVector2D::ZeroVector; }

	virtual int32 OnPaint(const FPaintArgs& Args, const FGeometry& Geo, const FSlateRect& Cull, FSlateWindowElementList& Out, int32 Layer, const FWidgetStyle& Style, bool bParentEnabled) const override
	{
		const FVector2f Size = Geo.GetLocalSize();
		const float Fade = Style.GetColorAndOpacityTint().A;
		const UNagaraGameUserSettings* Settings = UNagaraGameUserSettings::Get();
		const bool bCalm = Settings && Settings->bReduceMotion;
		const double T = bCalm ? 40.0 : Args.GetCurrentTime();
		auto Box = [&](const FSlateBrush& Brush, const FVector2f& At, const FVector2f& BoxSize, float Scale, FLinearColor Tint)
		{
			Tint.A *= Fade;
			FSlateDrawElement::MakeBox(Out, Layer, Geo.ToPaintGeometry(BoxSize / Scale, FSlateLayoutTransform(Scale, At)), &Brush, ESlateDrawEffect::None, Tint);
		};

		Box(Flat, FVector2f::ZeroVector, Size, 1.f, FLinearColor(0.0012f, 0.0016f, 0.0016f, Dark));
		++Layer;

		// two sheets sliding over each other: where they cross, the smoke seems to curl
		auto Smoke = [&](const FSlateBrush& Brush, float Tile, float SpeedX, float SpeedY, const FLinearColor& Tint)
		{
			if (!Brush.GetResourceObject()) { return; }
			const FVector2f At(-float(FMath::Frac(T * SpeedX / Tile)) * Tile, -float(FMath::Frac(T * SpeedY / Tile)) * Tile);
			Box(Brush, At, Size + FVector2f(Tile, Tile), Tile / float(Brush.ImageSize.X), Tint);
			++Layer;
		};
		Smoke(SmokeA, 2100.f, -11.f, 5.f, FLinearColor(0.10f, 0.125f, 0.12f, 0.42f));
		Smoke(SmokeB, 1650.f, 17.f, 13.f, FLinearColor(0.17f, 0.20f, 0.185f, 0.50f));

		// black from the top and the sides; the smoke is left alive low on the screen
		const FPaintGeometry Full = Geo.ToPaintGeometry();
		auto Shade = [&](float Alpha) { return FLinearColor(0.f, 0.f, 0.f, Alpha * Fade); };
		TArray<FSlateGradientStop> Down;
		Down.Emplace(FVector2f(0.f, 0.f), Shade(0.92f));
		Down.Emplace(FVector2f(0.f, Size.Y * 0.45f), Shade(0.45f));
		Down.Emplace(FVector2f(0.f, Size.Y * 0.80f), Shade(0.06f));
		Down.Emplace(FVector2f(0.f, Size.Y), Shade(0.60f));
		FSlateDrawElement::MakeGradient(Out, Layer, Full, Down, Orient_Horizontal);
		TArray<FSlateGradientStop> Across;
		Across.Emplace(FVector2f(0.f, 0.f), Shade(0.85f));
		Across.Emplace(FVector2f(Size.X * 0.28f, 0.f), Shade(0.f));
		Across.Emplace(FVector2f(Size.X * 0.72f, 0.f), Shade(0.f));
		Across.Emplace(FVector2f(Size.X, 0.f), Shade(0.85f));
		FSlateDrawElement::MakeGradient(Out, Layer + 1, Full, Across, Orient_Vertical);
		Layer += 2;

		if (bCalm) { return Layer; }
		auto Hash = [](float N) { return FMath::Frac(FMath::Sin(N * 12.9898f) * 43758.5453f); };
		const int32 Embers = NagaraUI::IsDesktop() ? 44 : 16;
		for (int32 i = 0; i < Embers; ++i)
		{
			const float Seed = Hash(i + 1.f);
			const double Life = T / (6.0 + 9.0 * Seed) + Hash(i + 77.f);
			const float U = float(FMath::Frac(Life));
			const float Run = float(FMath::Fmod(FMath::FloorToDouble(Life), 997.0)); // a new path each time it is reborn
			const float X = Size.X * Hash(i * 3.1f + Run) + FMath::Sin(U * 9.f + Seed * 30.f) * 34.f + U * 120.f * (Seed - 0.3f);
			const float Y = Size.Y * (1.04f - U * (0.35f + 0.55f * Seed));
			const float Heat = FMath::Pow(FMath::Sin(PI * U), 0.7f) * (0.65f + 0.35f * FMath::Sin(float(T) * (5.f + 7.f * Seed) + i));
			const float Core = 1.3f + 2.2f * Hash(i + 211.f);
			const FVector2f At(X, Y);
			Box(Spark, At - FVector2f(Core * 6.f, Core * 6.f), FVector2f(Core * 12.f, Core * 12.f), 1.f, FLinearColor(0.9f, 0.20f, 0.03f, 0.30f * Heat));
			Box(Spark, At - FVector2f(Core, Core), FVector2f(Core * 2.f, Core * 2.f), 1.f, FLinearColor(1.f, 0.62f, 0.26f, Heat));
		}
		return Layer + 1;
	}

private:

	float Dark = 0.8f;
	FSlateBrush Flat, Spark, SmokeA, SmokeB;
};

TSharedRef<SWidget> UNagaraGloom::RebuildWidget()
{
	return SNew(SNagaraGloom).Dark(Dark).Visibility(EVisibility::HitTestInvisible);
}
