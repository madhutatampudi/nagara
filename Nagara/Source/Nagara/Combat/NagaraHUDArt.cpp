// NAGARA - the HUD drawn with the owner's art (2026-11-28): objective banner, compass bar, vitals, quick-slot items,
// the round minimap and the Tab map. The art is cut from Docs/Concept/UI/04_Owner_HUD_Component_Sheet_2026-11-28.jpg
// by Tools/UIArt/src/hud_art.py (whose HUD_LAYOUT gives the texture-pixel rectangles used below) and imported to
// /Game/UI/Textures/HUD. Design: Docs/Design/2026-11-28-hud-and-items-design.md
//
// Owner (2026-11-28, second pass): "everything should look exactly the same as the HUD reference", with animation.
// So the bars use the sheet's own painted fills, there is no text the reference does not show (no health numbers,
// Astra names or key numbers), and the animations the sheet names are drawn: the chevrons' run, the compass shimmer,
// the minimap's spinning radar, the banner's sweep, the health tip's pulse.
// Owner override of the UI rule "emerald is reserved for Astra in the HUD": the health bar is the sheet's green.

#include "NagaraHUD.h"
#include "NagaraHUDPalette.h"
#include "NagaraCombatComponent.h"
#include "NagaraGameUserSettings.h"
#include "CommonInputSubsystem.h"
#include "Misc/App.h"
#include "NagaraItems.h"
#include "NagaraMapGenerator.h"
#include "NagaraPlayerController.h"
#include "NagaraRouteSubsystem.h"
#include "NagaraRunSubsystem.h"
#include "NagaraSideMission.h"
#include "NagaraInteractable.h"
#include "NagaraTerrain.h"
#include "NagaraTerrainActor.h"
#include "NagaraWorlds.h"
#include "Async/ParallelFor.h"
#include "CanvasItem.h"
#include "Engine/Canvas.h"
#include "Engine/GameInstance.h"
#include "Engine/Texture2D.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "GameFramework/Pawn.h"
#include "GameFramework/PlayerController.h"
#include "Rendering/Texture2DResource.h"
#include "TextureResource.h"

// the HUD palette, shared with NagaraHUD.cpp
using namespace NagaraHUDPalette;

namespace
{
	const FLinearColor Teal(0.35f, 0.95f, 0.88f);

	// texture sizes (pixels) and the rectangles the code draws into, from hud_art.py's HUD_LAYOUT
	constexpr float VitalsTexW = 544.f, VitalsTexH = 111.f;
	constexpr float VitalsCutU = 418.f;                       // up to the long bar's arrow tip; its three diamonds left out
	constexpr float MedalX = 57.f, MedalY = 59.f;
	constexpr float CompassTexW = 685.f, CompassTexH = 106.f;
	constexpr float BandX0 = 53.f, BandY0 = 53.f, BandX1 = 633.f, BandY1 = 74.f, CrestX = 347.f;
	constexpr float RingTex = 248.f, RingC = 124.f, RingHole = 76.f;
	constexpr float ObjTexW = 402.f, ObjTexH = 80.f;
	constexpr float ItemTexW = 107.f, ItemTexH = 110.f;
	constexpr int32 MinimapPx = 192;

	const TCHAR* ItemTex[NagaraItems::Count] = { TEXT("T_HUD_ItemHealthPotion"), TEXT("T_HUD_ItemAstraElixir"), TEXT("T_HUD_ItemHerbPouch"), TEXT("T_HUD_ItemRation") };

	/** Compass bearings: north is -Y (yaw -90), east +X (yaw 0, toward the goal), as on the maps */
	struct FBearing { float Yaw; const TCHAR* Text; bool bCardinal; };
	const FBearing Bearings[] = {
		{ -90.f, TEXT("N"), true }, { -45.f, TEXT("NE"), false }, { 0.f, TEXT("E"), true }, { 45.f, TEXT("SE"), false },
		{ 90.f, TEXT("S"), true }, { 135.f, TEXT("SW"), false }, { 180.f, TEXT("W"), true }, { -135.f, TEXT("NW"), false },
	};

	/** Unexplored land on the maps: dimmer, still readable as land */
	FLinearColor Unseen(const FLinearColor& C) { return FMath::Lerp(C, FLinearColor(0.10f, 0.15f, 0.15f), 0.56f); }

	/** One map sample in the owner's painted style (olive land, darker woods, slate water, pale trails), used by the
	 *  minimap and the Tab map; unseen land is darkened */
	FLinearColor MapColour(const FNagaraTerrain& T, const FVector2D& L, float Rise, bool bSeen)
	{
		FLinearColor C;
		if (!T.IsPlayable(L))
		{
			C = FLinearColor(0.13f, 0.14f, 0.09f);
		}
		else if (const float Depth = NagaraTerrain::SampleWaterDepth(T, L); Depth > 0.f)
		{
			C = FMath::Lerp(FLinearColor(0.32f, 0.63f, 0.63f), FLinearColor(0.10f, 0.34f, 0.42f), FMath::Clamp(Depth / 300.f, 0.f, 1.f));
		}
		else if (NagaraTerrain::SampleTrailEdgeDistance(T, L) < 0.f)
		{
			C = FLinearColor(0.95f, 0.84f, 0.57f);
		}
		else if (NagaraTerrain::SlopeDegAt(T, L) >= T.Spec.MaxWalkSlopeDeg)
		{
			C = FLinearColor(0.40f, 0.38f, 0.26f);
		}
		else
		{
			const int32 R = NagaraTerrain::RegionAt(T, L);
			const bool bWoods = T.Regions.IsValidIndex(R) && T.Regions[R].Type == ENagaraChunkType::Forest;
			const float Up = FMath::Clamp((NagaraTerrain::SampleHeight(T, L) - T.Spec.RegionHeightMin) / Rise, 0.f, 1.f);
			C = bWoods ? FMath::Lerp(FLinearColor(0.20f, 0.27f, 0.11f), FLinearColor(0.28f, 0.34f, 0.15f), Up)
				: FMath::Lerp(FLinearColor(0.44f, 0.45f, 0.22f), FLinearColor(0.60f, 0.58f, 0.33f), Up);
		}
		// a painted, uneven wash
		C *= 0.9f + 0.1f * FMath::PerlinNoise2D(L / 3500.f);
		return bSeen ? C : Unseen(C);
	}

	FColor ToBGRA(const FLinearColor& C, float Alpha)
	{
		// the palette is written as screen (sRGB) colours, matched by eye to the owner's sheet: no linear-to-sRGB lift
		return FLinearColor(C.R, C.G, C.B, Alpha).ToFColor(false);
	}
}

// ------------------------------------------------------------------ helpers

UTexture2D* ANagaraHUD::HudTex(const TCHAR* Name)
{
	const FName Key(Name);
	if (const TObjectPtr<UTexture2D>* Found = HudTextures.Find(Key))
	{
		return Found->Get();
	}
	UTexture2D* Loaded = LoadObject<UTexture2D>(nullptr, *FString::Printf(TEXT("/Game/UI/Textures/HUD/%s.%s"), Name, Name));
	HudTextures.Add(Key, Loaded);
	return Loaded;
}

void ANagaraHUD::Tex(UTexture2D* Texture, float X, float Y, float TW, float TH, const FLinearColor& Tint, float U0, float V0, float U1, float V1, float RotationDeg)
{
	if (!Texture || !Texture->GetResource() || TW <= 0.f || TH <= 0.f)
	{
		return;
	}
	FLinearColor C = Tint;
	C.A *= HudOpacityScale;
	FCanvasTileItem Item(FVector2D(X * S, Y * S), Texture->GetResource(), FVector2D(TW * S, TH * S), FVector2D(U0, V0), FVector2D(U1, V1), C);
	Item.BlendMode = SE_BLEND_Translucent;
	if (RotationDeg != 0.f)
	{
		Item.Rotation = FRotator(0.f, RotationDeg, 0.f);
		Item.PivotPoint = FVector2D(0.5f, 0.5f);
	}
	Canvas->DrawItem(Item);
}

namespace
{
	void Disc(UCanvas* Canvas, float S, float Opacity, float CX, float CY, float R, FLinearColor C)
	{
		C.A *= Opacity;
		if (R <= 0.f || C.A <= 0.003f)
		{
			return;
		}
		FCanvasNGonItem Item(FVector2D(CX * S, CY * S), FVector2D(R * S, R * S), 28, C);
		Item.BlendMode = SE_BLEND_Translucent;
		Canvas->DrawItem(Item);
	}

	/** An arc (or a whole circle) of radius R from StartDeg over SweepDeg (0 = up the screen, clockwise) */
	void Arc(UCanvas* Canvas, float S, float Opacity, float CX, float CY, float R, float StartDeg, float SweepDeg, float Thick, FLinearColor C)
	{
		C.A *= Opacity;
		const int32 Segs = FMath::Max(4, FMath::CeilToInt(FMath::Abs(SweepDeg) / 6.f));
		auto P = [&](float Deg) { const float Rad = FMath::DegreesToRadians(Deg); return FVector2D(CX + FMath::Sin(Rad) * R, CY - FMath::Cos(Rad) * R) * S; };
		for (int32 i = 0; i < Segs; ++i)
		{
			FCanvasLineItem Line(P(StartDeg + SweepDeg * i / Segs), P(StartDeg + SweepDeg * (i + 1) / Segs));
			Line.SetColor(C);
			Line.LineThickness = Thick * S;
			Line.BlendMode = SE_BLEND_Translucent;
			Canvas->DrawItem(Line);
		}
	}

	/** A small arrowhead pointing at AngleDeg (0 = up the screen, clockwise) */
	void Arrow(UCanvas* Canvas, float S, float Opacity, float CX, float CY, float Size, float AngleDeg, FLinearColor C)
	{
		C.A *= Opacity;
		const float Rad = FMath::DegreesToRadians(AngleDeg);
		const FVector2D Fwd(FMath::Sin(Rad), -FMath::Cos(Rad));
		const FVector2D Side(-Fwd.Y, Fwd.X);
		const FVector2D Ctr(CX, CY);
		const FVector2D Tip = (Ctr + Fwd * Size) * S;
		const FVector2D L = (Ctr - Fwd * Size * 0.7f + Side * Size * 0.75f) * S;
		const FVector2D R = (Ctr - Fwd * Size * 0.7f - Side * Size * 0.75f) * S;
		const FVector2D Notch = (Ctr - Fwd * Size * 0.3f) * S;
		for (const TPair<FVector2D, FVector2D>& Half : { TPair<FVector2D, FVector2D>(L, Notch), TPair<FVector2D, FVector2D>(Notch, R) })
		{
			FCanvasTriangleItem Tri(Tip, Half.Key, Half.Value, GWhiteTexture);
			Tri.SetColor(C);
			Tri.BlendMode = SE_BLEND_Translucent;
			Canvas->DrawItem(Tri);
		}
	}

	/** A stable pseudo-random 0..1 from an integer (for sparkles) */
	float Hash01(int32 N)
	{
		uint32 X = uint32(N) * 747796405u + 2891336453u;
		X = ((X >> ((X >> 28u) + 4u)) ^ X) * 277803737u;
		return float((X >> 22u) ^ X) / 4294967295.f;
	}
}

// ------------------------------------------------------------------ objective (top left)

bool ANagaraHUD::ObjectiveWorld(const UNagaraRouteSubsystem* Route, FVector& Out) const
{
	if (Route && Route->HasGuideTarget())
	{
		Out = Route->GetGuideTarget();
		return true;
	}
	const ANagaraMapGenerator* Map = MapGenerator.Get();
	const ANagaraTerrain* TerrainActor = Map && Map->IsWorldV2() ? Map->GetTerrain() : nullptr;
	if (!TerrainActor)
	{
		return false;
	}
	const FNagaraTerrain& T = TerrainActor->GetTerrain();
	if (!T.Sites.IsValidIndex(T.GoalSite))
	{
		return false;
	}
	Out = TerrainActor->ToWorld(T.Sites[T.GoalSite].Local, T.Sites[T.GoalSite].Height);
	return true;
}

void ANagaraHUD::DrawObjective(const UNagaraRouteSubsystem* Route)
{
	const FString Objective = Route->GetObjective().ToString();
	if (Objective.IsEmpty())
	{
		return;
	}
	const float X = 40.f;
	const float Y = 20.f;
	const FSlateFontInfo Body = Font(15.f);
	const float FrameW = FMath::Max(380.f, Measure(Objective, Body).X + 96.f);
	const float FrameH = 380.f * ObjTexH / ObjTexW;
	if (UTexture2D* Frame = HudTex(TEXT("T_HUD_ObjectiveFrame")))
	{
		Tex(Frame, X, Y, FrameW, FrameH);
	}
	else
	{
		Box(X, Y, FrameW, FrameH, A(Obsidian, 0.5f));
	}
	// a soft light passes over the banner every few seconds
	const float Sweep = FMath::Frac(float(Time) / 5.f);
	if (Sweep < 0.4f)
	{
		const float SX = X + 14.f + (FrameW - 60.f) * (Sweep / 0.4f);
		const float Fade = FMath::Sin(Sweep / 0.4f * PI);
		for (int32 k = -3; k <= 3; ++k)
		{
			Box(SX + k * 6.f, Y + 9.f, 6.f, FrameH - 18.f, FLinearColor(1.f, 0.95f, 0.8f, 0.035f * Fade * (4 - FMath::Abs(k))));
		}
	}
	Label(TEXT("OBJECTIVE"), X + 46.f, Y + 13.f, Font(10.f, true), A(Gold, 0.95f));
	Label(Objective, X + 46.f, Y + 31.f, Body, Parchment);

	// distance to where the objective points, with the owner's chevrons running toward it
	const APawn* Pawn = GetOwningPawn();
	FVector Target;
	if (!Pawn || !ObjectiveWorld(Route, Target))
	{
		return;
	}
	const float DistM = (Target - Pawn->GetActorLocation()).Size2D() / 100.f;
	if (DistM < 3.5f)
	{
		return;
	}
	const FString Dist = FString::Printf(TEXT("%.0f m"), DistM);
	const FSlateFontInfo DistFont = Font(15.f, true);
	const float DY = Y + FrameH + 8.f;
	Label(Dist, X + 18.f, DY + 6.f, DistFont, Parchment);
	if (UTexture2D* Chev = HudTex(TEXT("T_HUD_Chevrons")))
	{
		const float Phase = FMath::Frac(float(Time) * 0.8f);
		const float CW = 76.f;
		const float CH = CW * 66.f / 159.f;
		const float CX = X + 28.f + Measure(Dist, DistFont).X;
		// a faint trail behind, then the chevrons themselves pulsing forward
		Tex(Chev, CX - 10.f + 6.f * Phase, DY + 2.f, CW, CH, FLinearColor(1.f, 1.f, 1.f, 0.18f));
		Tex(Chev, CX + 6.f * Phase, DY + 2.f, CW, CH, FLinearColor(1.f, 1.f, 1.f, 0.65f + 0.35f * FMath::Sin(Phase * PI)));
	}
}

// ------------------------------------------------------------------ compass (top centre)

void ANagaraHUD::DrawCompass(const UNagaraRouteSubsystem* Route)
{
	const APlayerController* PC = GetOwningPlayerController();
	const APawn* Pawn = GetOwningPawn();
	if (!PC || !Pawn)
	{
		return;
	}
	const float BarW = 600.f;
	const float K = BarW / CompassTexW;
	const float BarH = CompassTexH * K;
	const float X0 = W * 0.5f - BarW * 0.5f;
	const float Y0 = 34.f; // the distance above the bar needs its own line on the screen
	const float CX = X0 + CrestX * K;
	const float BandMidY = Y0 + (BandY0 + BandY1) * 0.5f * K;
	// the live-tracking shimmer: a glow breathing under the crest and sparks rising from it (drawn behind the bar)
	const float Breath = 0.5f + 0.5f * FMath::Sin(float(Time) * 2.2f);
	Disc(Canvas, S, HudOpacityScale, CX, Y0 + 30.f, 34.f + 6.f * Breath, A(Teal, 0.06f + 0.06f * Breath));
	for (int32 i = 0; i < 10; ++i)
	{
		const float Life = FMath::Frac(float(Time) * (0.25f + 0.1f * Hash01(i)) + Hash01(i + 40));
		const float SX = CX + (Hash01(i + 7) - 0.5f) * 150.f;
		const float SY = Y0 + 30.f - Life * 30.f;
		Disc(Canvas, S, HudOpacityScale, SX, SY, 1.4f, A(Teal, 0.85f * FMath::Sin(Life * PI)));
	}
	UTexture2D* Bar = HudTex(TEXT("T_HUD_CompassBar"));
	if (Bar)
	{
		Tex(Bar, X0, Y0, BarW, BarH);
	}
	else
	{
		Box(X0, BandMidY, BarW, 2.f, A(GoldDim, 0.45f));
	}
	const float BandL = X0 + BandX0 * K + 16.f;
	const float BandR = X0 + BandX1 * K - 16.f;
	const float Half = FMath::Min(CX - BandL, BandR - CX);
	const float Heading = PC->GetControlRotation().Yaw;
	auto ScreenX = [&](float Yaw, float& OutAlpha)
	{
		const float Rel = FMath::FindDeltaAngleDegrees(Heading, Yaw); // -180..180, + = to the right
		OutAlpha = FMath::Clamp(1.f - FMath::Square(Rel / 90.f), 0.f, 1.f);
		return FMath::Abs(Rel) <= 90.f ? CX + Rel / 90.f * Half : -1.f;
	};
	// the band's teal light, brightest under the crest, breathing
	Box(CX - 90.f, BandMidY - 5.f, 180.f, 10.f, A(Teal, 0.05f + 0.05f * Breath));
	// the letters (serif-like spacing, as in the sheet) and the half-way marks slide under the crest as the camera turns
	for (const FBearing& B : Bearings)
	{
		float Alpha = 0.f;
		const float SX = ScreenX(B.Yaw, Alpha);
		if (SX < 0.f || FMath::Abs(SX - CX) < 22.f)
		{
			continue;
		}
		if (B.bCardinal)
		{
			Label(B.Text, SX, BandMidY - 9.f, Font(13.f), A(Parchment, 0.75f * Alpha), EAlign::Center);
		}
		else
		{
			Box(SX - 0.75f, BandMidY - 4.f, 1.5f, 8.f, A(Gold, 0.5f * Alpha));
		}
	}
	if (bWaypoint)
	{
		const FVector To = Waypoint - Pawn->GetActorLocation();
		const float WX = CX + FMath::Clamp(FMath::FindDeltaAngleDegrees(Heading, float(To.Rotation().Yaw)) / 90.f, -1.f, 1.f) * Half;
		Arrow(Canvas, S, HudOpacityScale, WX, BandMidY + 24.f, 8.f, 0.f, Obsidian);
		Arrow(Canvas, S, HudOpacityScale, WX, BandMidY + 24.f, 6.f, 0.f, Teal);
		Label(FString::Printf(TEXT("%.0f m"), To.Size2D() / 100.f), WX, BandMidY + 34.f, Font(15.f, true), Teal, EAlign::Center);
	}
	// the objective: a gold diamond on the band, its distance above the bar on a thin line
	FVector Target;
	if (!ObjectiveWorld(Route, Target))
	{
		return;
	}
	const FVector ToTarget = Target - Pawn->GetActorLocation();
	const float DistM = ToTarget.Size2D() / 100.f;
	if (DistM < 3.5f)
	{
		return;
	}
	const float TargetYaw = FMath::RadiansToDegrees(FMath::Atan2(ToTarget.Y, ToTarget.X));
	const float Rel = FMath::FindDeltaAngleDegrees(Heading, TargetYaw);
	const float MX = CX + FMath::Clamp(Rel / 90.f, -1.f, 1.f) * Half;
	const bool bOffBar = FMath::Abs(Rel) > 90.f;
	Box(CX - 130.f, Y0 - 6.f, 260.f, 1.f, A(Parchment, 0.35f));
	Diamond(MX, Y0 - 5.5f, 4.f, Gold);
	Diamond(MX, BandMidY, 8.f, Obsidian);
	Diamond(MX, BandMidY, 6.f * (1.f + 0.12f * Breath), bOffBar ? GoldDim : Gold);
	Label(FString::Printf(TEXT("%.0f m"), DistM), MX, Y0 - 24.f, Font(11.f), A(Parchment, 0.9f), EAlign::Center);
}

// ------------------------------------------------------------------ vitals (bottom left), Astra diamonds, quick slots

void ANagaraHUD::DrawVitals(const UNagaraCombatComponent* Combat, float Dt)
{
	const UNagaraGameUserSettings* Settings = UNagaraGameUserSettings::Get();
	const bool bMotion = !Settings || !Settings->bReduceMotion;
	const bool bGlow = bMotion && (!Settings || !Settings->bReduceFlashing);
	const float HP = FMath::Clamp(Combat->GetHP() / FMath::Max(Combat->GetMaxHP(), 1.f), 0.f, 1.f);
	const bool bLegacy = Combat->bUseLegacyAgniAstra;
	const float CD = Combat->GetAstraCooldownRemaining();
	const float Ready = bLegacy ? (Combat->AstraCooldown > 0.f ? 1.f - FMath::Clamp(CD / Combat->AstraCooldown, 0.f, 1.f) : 1.f)
		: FMath::Clamp(Combat->GetAstraEnergy() / FMath::Max(Combat->GetMaxAstraEnergy(), 1.f), 0.f, 1.f);
	const bool bReady = bLegacy ? CD <= 0.f : Combat->CanCastAstra(Combat->GetSelectedAstra());

	// Losses register immediately with a trailing chip. Gains ease up and settle exactly on the rail.
	auto Advance = [Dt, bMotion](float Value, float& Shown, float& Trail)
	{
		if (!bMotion || Shown < 0.f)
		{
			Shown = Trail = Value;
			return;
		}
		Shown = FMath::Min(Value, FMath::Lerp(Shown, Value, 1.f - FMath::Exp(-16.f * Dt)));
		if (Value - Shown < 0.001f) { Shown = Value; }
		Trail = FMath::Max(Shown, FMath::FInterpConstantTo(Trail, Shown, Dt, 0.85f));
	};
	Advance(HP, ShownHP, GhostHP);
	Advance(Ready, ShownEnergy, GhostEnergy);
	HurtFlash = HP < LastHP ? 1.f : FMath::Max(0.f, HurtFlash - Dt * 3.f);
	HealFlash = LastHP >= 0.f && HP > LastHP + 0.01f ? 1.f : FMath::Max(0.f, HealFlash - Dt * 1.6f);
	EnergyGlow = LastEnergy >= 0.f && ((bReady && !bWasAstraReady) || (Ready == 1.f && LastEnergy < 1.f))
		? 1.f : FMath::Max(0.f, EnergyGlow - Dt * 1.6f);
	LastHP = HP;
	LastEnergy = Ready;
	bWasAstraReady = bReady;
	const bool bLow = HP < 0.3f && Combat->IsAlive();
	const float Pulse = bGlow ? 0.5f + 0.5f * FMath::Sin(float(Time) * 5.f) : 0.f;
	const float X = 34.f;
	const float Y = H - 146.f;
	if (UTexture2D* Frame = HudTex(TEXT("T_HUD_VitalsFrame")))
	{
		Tex(Frame, X, Y, VitalsCutU, VitalsTexH, FLinearColor::White, 0.f, 0.f, VitalsCutU / VitalsTexW, 1.f);
	}

	// Pixel coordinates inside the 544x111 gold frame. The painted fills have their own dark trim, cropped by V0/V1.
	struct FRail { float StartX, TopY, FlatEnd, TipX, Height, V0, V1; };
	constexpr FRail AstraRail{99.f, 48.f, 393.f, 406.f, 24.f, 0.07f, 0.88f};
	constexpr FRail HealthRail{115.f, 82.f, 187.f, 193.f, 12.f, 0.14f, 0.77f};
	auto DrawRail = [&](const FRail& Rail, UTexture2D* Paint, float Share, float Trail, FLinearColor Tint,
		FLinearColor Chip, float Flash, bool bRound)
	{
		const float Length = Rail.TipX - Rail.StartX;
		const float End = Rail.StartX + Length * Share;
		const float FlatW = FMath::Min(End, Rail.FlatEnd) - Rail.StartX;
		const float Top = Y + Rail.TopY;
		const float Left = X + Rail.StartX;
		const float Height = Rail.Height;
		if (Trail > Share)
		{
			const float ChipEnd = FMath::Min(Rail.FlatEnd, Rail.StartX + Length * Trail);
			if (ChipEnd > End) { Box(X + End, Top + Height * 0.1f, ChipEnd - End, Height * 0.8f, Chip); }
		}
		if (Share <= 0.f || !Paint || !Paint->GetResource()) { return; }
		auto U = [&](float Px) { return 0.10f + 0.82f * (Px - Rail.StartX) / Length; };
		const float Bright = bGlow ? Flash : 0.f;
		Tint = FMath::Lerp(Tint, FLinearColor(1.5f, 1.5f, 1.3f), Bright * 0.7f);
		Tex(Paint, Left, Top, FlatW, Height, Tint, U(Rail.StartX), Rail.V0, U(Rail.StartX + FlatW), Rail.V1);
		if (End > Rail.FlatEnd)
		{
			// Clip the arrow or rounded cap at the live fill point, preserving the outer gold frame.
			auto Point = [&](float Px, float V) { return FVector2D(X + Px, Top + V * Height) * S; };
			auto UV = [&](float Px, float V) { return FVector2D(U(Px), FMath::Lerp(Rail.V0, Rail.V1, V)); };
			auto Triangle = [&](float A0, float A1, float B0, float B1, float C0, float C1)
			{
				FCanvasTriangleItem Tri(Point(A0,A1), Point(B0,B1), Point(C0,C1),
					UV(A0,A1), UV(B0,B1), UV(C0,C1), Paint->GetResource());
				FLinearColor TriColor = Tint;
				TriColor.A *= HudOpacityScale;
				Tri.SetColor(TriColor);
				Tri.BlendMode = SE_BLEND_Translucent;
				Canvas->DrawItem(Tri);
			};
			const int32 Steps = bRound ? 3 : 1;
			float PrevX = Rail.FlatEnd;
			float PrevInset = 0.f;
			for (int32 i = 1; i <= Steps; ++i)
			{
				const float NextX = FMath::Min(End, FMath::Lerp(Rail.FlatEnd, Rail.TipX, float(i) / Steps));
				const float T = (NextX - Rail.FlatEnd) / (Rail.TipX - Rail.FlatEnd);
				const float Inset = 0.5f * (bRound ? 1.f - FMath::Sqrt(FMath::Max(0.f, 1.f - T*T)) : T);
				Triangle(PrevX, PrevInset, NextX, Inset, PrevX, 1.f - PrevInset);
				if (Inset < 0.5f) { Triangle(NextX, Inset, NextX, 1.f - Inset, PrevX, 1.f - PrevInset); }
				if (NextX >= End) { break; }
				PrevX = NextX;
				PrevInset = Inset;
			}
		}
		// the live end glows: light gathering toward it over a short run, then one bright edge (the sheet's tip)
		constexpr int32 Slices = 16;
		const float TipWidth = FMath::Min(FlatW, Height * 2.4f);
		const float Shine = Share < 1.f ? 0.55f + 0.15f * Pulse : 0.f;
		const FLinearColor Light = FMath::Lerp(Tint, FLinearColor(0.85f, 1.f, 0.72f), 0.7f);
		for (int32 i = 0; i < Slices; ++i)
		{
			Box(Left + FlatW - TipWidth + TipWidth * i / Slices, Top, TipWidth / Slices, Height, A(Light, Shine * FMath::Square((i + 1.f) / Slices)));
		}
		if (Share < 1.f) { Box(Left + FlatW - 1.5f, Top - 1.f, 2.5f, Height + 2.f, A(FLinearColor(0.95f, 1.f, 0.86f), 0.9f)); }
		if (Bright > 0.f)
		{
			const float SweepW = FMath::Min(FlatW, Height * 3.f);
			for (int32 i = 0; i < Slices; ++i)
			{
				Box(Left + (FlatW - SweepW) * (1.f - Bright) + SweepW * i / Slices, Top, SweepW / Slices, Height,
					A(Light, 0.5f * FMath::Sin(PI * Bright) * FMath::Sin(PI * (i + 0.5f) / Slices)));
			}
		}
	};
	const FLinearColor HealthTint = bLow ? FLinearColor(1.f, 0.36f - 0.19f * Pulse, 0.24f) : FLinearColor::White;
	DrawRail(HealthRail, HudTex(TEXT("T_HUD_HealthFill")), ShownHP, GhostHP, HealthTint, A(Blood, 0.85f), HealFlash, true);
	DrawRail(AstraRail, HudTex(TEXT("T_HUD_SmallFill")), ShownEnergy, GhostEnergy, FLinearColor::White, A(Teal, 0.38f), EnergyGlow, false);
	if (Combat->GetState() == ENagaraCombatState::Staggered)
	{
		Label(TEXT("STAGGERED"), X + AstraRail.TipX, Y + 25.f, Font(11.f, true), Blood, EAlign::Right);
	}
	const float EX = X + MedalX;
	const float EY = Y + MedalY;
	const float OrbBreath = bGlow ? 0.5f + 0.5f * FMath::Sin(float(Time) * 3.f) : 0.f;
	Disc(Canvas, S, HudOpacityScale, EX, EY, 21.f, A(Obsidian, 0.5f * (1.f - Ready)));
	Disc(Canvas, S, HudOpacityScale, EX, EY, 26.f + 3.f * OrbBreath, A(Emerald, (bReady ? 0.16f : 0.05f) + 0.08f * OrbBreath));
	if (!bLegacy)
	{
		DrawAstraSlots(Combat, X + VitalsCutU + 28.f, Y + MedalY);
	}
	DrawBuffs(X + VitalsCutU + 6.f, Y + VitalsTexH - 2.f);
	if (!bFullMapWasOpen) { DrawQuickSlots(Combat, X + 84.f, Y - 84.f); }
}

void ANagaraHUD::DrawAstraSlots(const UNagaraCombatComponent* Combat, float X, float CY)
{
	// the sheet's diamonds, one per Astra: bright when it can be cast, dim while it recharges or the energy is short,
	// a gold glow behind the selected one; the ultimate (Storm) takes a gold tint
	UTexture2D* Gem = HudTex(TEXT("T_HUD_AstraDiamond"));
	const float Size = 36.f;
	const float Spacing = 42.f;
	const ENagaraAstraType Selected = Combat->GetSelectedAstra();
	for (int32 i = 0; i < int32(ENagaraAstraType::Count); ++i)
	{
		const ENagaraAstraType Type = ENagaraAstraType(i);
		if (!Combat->FindAstraSpec(Type))
		{
			continue;
		}
		const float CX = X + Spacing * i;
		const bool bSel = Type == Selected;
		const bool bCastable = Combat->CanCastAstra(Type);
		const float Recharge = 1.f - Combat->GetAstraSlotCooldownFraction(Type);
		if (bSel)
		{
			Diamond(CX, CY, Size * 0.62f, A(Gold, 0.22f + 0.1f * FMath::Sin(float(Time) * 3.f)));
		}
		FLinearColor Tint = bCastable ? FLinearColor::White : FLinearColor(0.42f, 0.45f, 0.44f, 0.85f);
		if (Type == ENagaraAstraType::VajraStorm && bCastable)
		{
			Tint = FLinearColor(1.f, 0.88f, 0.55f);
		}
		if (Gem)
		{
			Tex(Gem, CX - Size * 0.5f, CY - Size * 0.5f, Size, Size, Tint);
		}
		else
		{
			Diamond(CX, CY, Size * 0.45f, A(Emerald, Tint.A));
		}
		// recharging: the gem fills back from its middle
		if (!bCastable && Recharge > 0.f && Recharge < 1.f)
		{
			Diamond(CX, CY, Size * 0.28f * Recharge, A(Teal, 0.6f));
		}
	}
}

void ANagaraHUD::DrawQuickSlots(const UNagaraCombatComponent* Combat, float X, float Y)
{
	const UNagaraRunSubsystem* Run = GetGameInstance() ? GetGameInstance()->GetSubsystem<UNagaraRunSubsystem>() : nullptr;
	if (!Run || !Run->IsRunActive())
	{
		return;
	}
	const float Size = 62.f;
	const float SlotH = Size * ItemTexH / ItemTexW;
	const float Gap = 10.f;
	const int32 Selected = Run->GetSelectedItemSlot();
	for (int32 i = 0; i < NagaraItems::Count; ++i)
	{
		const ENagaraItem Item = ENagaraItem(i);
		const float SX = X + i * (Size + Gap);
		const int32 Held = Run->GetItemCount(Item);
		// the selected slot: a soft gold glow behind it and a little larger (Q moves it, G uses it)
		if (SlotSeen[i] >= 0 && (SlotSeen[i] != Held || (i == Selected && SlotSelected != Selected))) { SlotPop[i] = 1.f; }
		SlotSeen[i] = Held;
		SlotPop[i] = FMath::Max(0.f, SlotPop[i] - GetWorld()->GetDeltaSeconds() * 5.f);
		const UNagaraGameUserSettings* Calm = UNagaraGameUserSettings::Get();
		const float Grow = (i == Selected ? 4.f : 0.f) + (Calm && Calm->bReduceMotion ? 0.f : 7.f * SlotPop[i] * SlotPop[i]);
		if (i == Selected)
		{
			const float Glow = 0.5f + 0.5f * FMath::Sin(float(Time) * 3.f);
			for (int32 k = 3; k >= 1; --k)
			{
				Box(SX - 2.f * k - Grow, Y - 2.f * k - Grow, Size + 4.f * k + 2.f * Grow, SlotH + 4.f * k + 2.f * Grow, A(Gold, (0.05f + 0.04f * Glow) * (4 - k)));
			}
		}
		if (UTexture2D* Icon = HudTex(ItemTex[i]))
		{
			Tex(Icon, SX - Grow, Y - Grow, Size + 2.f * Grow, SlotH + 2.f * Grow, Held > 0 ? FLinearColor::White : FLinearColor(0.38f, 0.38f, 0.40f, 0.8f));
		}
		else
		{
			Box(SX, Y, Size, SlotH, A(Obsidian, 0.6f));
		}
		// the count, over the art's own badge (bottom right); an empty slot is dimmed and reads x0, not only by colour
		const float CX = SX + Size * 0.795f + Grow * 0.6f;
		const float CY = Y + SlotH * 0.83f + Grow * 0.6f;
		Disc(Canvas, S, HudOpacityScale, CX, CY, 11.5f, FLinearColor(0.03f, 0.03f, 0.035f, 0.95f));
		Disc(Canvas, S, HudOpacityScale, CX, CY, 10.f, FLinearColor(0.14f, 0.13f, 0.12f, 1.f));
		Label(FString::Printf(TEXT("x%d"), Held), CX, CY - 8.f, Font(11.f), Held > 0 ? Parchment : A(Parchment, 0.5f), EAlign::Center);
		// time left on an active Herb Pouch or Ration, under its slot
		const float Left = Item == ENagaraItem::HerbPouch ? Combat->GetHerbRemaining() : (Item == ENagaraItem::Ration ? Combat->GetRationRemaining() : 0.f);
		if (Left > 0.f)
		{
			Label(FString::Printf(TEXT("%.0fs"), FMath::CeilToFloat(Left)), SX + Size * 0.5f, Y + SlotH + 3.f, Font(10.f, true), A(Gold, 0.95f), EAlign::Center);
		}
	}
	SlotSelected = Selected;
}

// ------------------------------------------------------------------ the world's map colours, painted once (C72)

void ANagaraHUD::EnsureMapColourGrid(const FNagaraTerrain& T)
{
	if (MapColourGrid.Num() > 0 && MapGridSeed == T.Seed && MapGridLevel == T.Level && MapGridTrailSeed == T.Spec.Trails.Seed
		&& MapGridHeights == T.Height.GetData())
	{
		return;
	}
	const double T0 = FPlatformTime::Seconds();
	MapGridCell = FMath::Max(T.Spec.CellSize, 50.f);
	MapGridNX = FMath::CeilToInt(T.SizeX / MapGridCell) + 1;
	MapGridNY = FMath::CeilToInt(T.SizeY / MapGridCell) + 1;
	MapGridHalfY = T.SizeY * 0.5f;
	MapGridSeed = T.Seed;
	MapGridLevel = T.Level;
	MapGridTrailSeed = T.Spec.Trails.Seed;
	MapGridHeights = T.Height.GetData();
	MapColourGrid.SetNumUninitialized(MapGridNX * MapGridNY);
	const float Rise = FMath::Max(T.Spec.RegionHeightMax - T.Spec.RegionHeightMin, 1.f);
	const float Cell = MapGridCell;
	const int32 NX = MapGridNX;
	FColor* Out = MapColourGrid.GetData();
	// rows in parallel: the terrain samplers only read the terrain
	ParallelFor(MapGridNY, [&T, Rise, Cell, NX, Out](int32 Y)
	{
		for (int32 X = 0; X < NX; ++X)
		{
			const FVector2D L(X * Cell, Y * Cell - T.SizeY * 0.5f);
			const FLinearColor C = MapColour(T, L, Rise, true);
			// hill shade, light from the upper left: 1 cm of rise per cm across darkens by 1 (as the Tab map had it)
			const float H0 = NagaraTerrain::SampleHeight(T, L);
			const float Rel = ((NagaraTerrain::SampleHeight(T, L + FVector2D(Cell, 0.f)) - H0) + (NagaraTerrain::SampleHeight(T, L + FVector2D(0.f, Cell)) - H0)) / Cell;
			const float Shade = FMath::Clamp(1.f - Rel, 0.6f, 1.3f);
			Out[Y * NX + X] = ToBGRA(C, (Shade - 0.6f) / 0.7f);
		}
	});
	UE_LOG(LogTemp, Display, TEXT("NAGARA_HUD map colour grid %d x %d painted in %.1f ms"), MapGridNX, MapGridNY, (FPlatformTime::Seconds() - T0) * 1000.0);
}

FLinearColor ANagaraHUD::GridColour(const FVector2D& L, float& Shade) const
{
	const float GX = FMath::Clamp(L.X / MapGridCell, 0.f, float(MapGridNX - 1));
	const float GY = FMath::Clamp((L.Y + MapGridHalfY) / MapGridCell, 0.f, float(MapGridNY - 1));
	const int32 X0 = FMath::Min(int32(GX), MapGridNX - 2), Y0 = FMath::Min(int32(GY), MapGridNY - 2);
	const float FX = GX - X0, FY = GY - Y0;
	const FColor* Row0 = &MapColourGrid[Y0 * MapGridNX + X0];
	const FColor* Row1 = Row0 + MapGridNX;
	auto Mix = [FX](const FColor& P, const FColor& Q, auto Get) { return FMath::Lerp(float(Get(P)), float(Get(Q)), FX); };
	auto Chan = [&](auto Get) { return FMath::Lerp(Mix(Row0[0], Row0[1], Get), Mix(Row1[0], Row1[1], Get), FY) / 255.f; };
	Shade = 0.6f + 0.7f * Chan([](const FColor& P) { return P.A; });
	return FLinearColor(Chan([](const FColor& P) { return P.R; }), Chan([](const FColor& P) { return P.G; }), Chan([](const FColor& P) { return P.B; }), 1.f);
}

// ------------------------------------------------------------------ round minimap (bottom right)

void ANagaraHUD::PaintMinimap(const ANagaraMapGenerator* Map, const FVector2D& Centre, float CmPerPixel)
{
	const ANagaraTerrain* TerrainActor = Map ? Map->GetTerrain() : nullptr;
	if (!TerrainActor)
	{
		return;
	}
	const FNagaraTerrain& T = TerrainActor->GetTerrain();
	if (!MinimapTexture)
	{
		MinimapTexture = UTexture2D::CreateTransient(MinimapPx, MinimapPx, PF_B8G8R8A8);
		if (!MinimapTexture)
		{
			return;
		}
		MinimapTexture->SRGB = true;
		MinimapTexture->Filter = TF_Bilinear;
		MinimapTexture->UpdateResource();
	}
	EnsureMapColourGrid(T);
	if (MapGridNX < 2 || MapGridNY < 2)
	{
		return;
	}
	const float Half = MinimapPx * 0.5f;
	// per pixel: x = rim darkening, y = edge alpha; 0 alpha = outside the disc
	if (MinimapRadial.Num() != MinimapPx * MinimapPx)
	{
		MinimapRadial.SetNumUninitialized(MinimapPx * MinimapPx);
		for (int32 Y = 0; Y < MinimapPx; ++Y)
		{
			for (int32 X = 0; X < MinimapPx; ++X)
			{
				const float DX = X + 0.5f - Half, DY = Y + 0.5f - Half;
				const float R = FMath::Sqrt(DX * DX + DY * DY) / Half;
				MinimapRadial[Y * MinimapPx + X] = R > 1.f ? FVector2f(0.f, 0.f)
					: FVector2f(1.f - 0.5f * FMath::Pow(R, 2.5f), FMath::Clamp((1.f - R) * Half / 1.5f, 0.f, 1.f)); // darker toward the rim, as in the sheet
			}
		}
	}
	uint8* Data = new uint8[MinimapPx * MinimapPx * 4];
	const FVector2f* Radial = MinimapRadial.GetData();
	// rows in parallel: each reads the grid and the seen record and writes only its own row
	ParallelFor(MinimapPx, [this, Map, &T, Centre, CmPerPixel, Half, Radial, Data](int32 Y)
	{
		for (int32 X = 0; X < MinimapPx; ++X)
		{
			const FVector2f Rad = Radial[Y * MinimapPx + X];
			uint8* Out = &Data[(Y * MinimapPx + X) * 4];
			if (Rad.Y <= 0.f && Rad.X <= 0.f)
			{
				Out[0] = Out[1] = Out[2] = Out[3] = 0;
				continue;
			}
			// north-up: +X (east) to the right, +Y (south) down; turned to the camera when drawn
			const FVector2D L = Centre + FVector2D(X + 0.5f - Half, Y + 0.5f - Half) * CmPerPixel;
			FLinearColor C(0.12f, 0.13f, 0.09f);
			if (L.X >= 0.f && L.X <= T.SizeX && FMath::Abs(L.Y) <= T.SizeY * 0.5f)
			{
				float Shade;
				C = GridColour(L, Shade);
				if (!Map->IsSeenV2(L))
				{
					C = Unseen(C);
				}
			}
			C *= Rad.X;
			const FColor P = ToBGRA(C, Rad.Y);
			Out[0] = P.B; Out[1] = P.G; Out[2] = P.R; Out[3] = P.A;
		}
	});
	FUpdateTextureRegion2D* Region = new FUpdateTextureRegion2D(0, 0, 0, 0, MinimapPx, MinimapPx);
	MinimapTexture->UpdateTextureRegions(0, 1, Region, MinimapPx * 4, 4, Data,
		[](uint8* SrcData, const FUpdateTextureRegion2D* Regions) { delete[] SrcData; delete Regions; });
}

void ANagaraHUD::DrawMinimapV2(const ANagaraMapGenerator* Map)
{
	const ANagaraTerrain* TerrainActor = Map ? Map->GetTerrain() : nullptr;
	const APawn* Pawn = GetOwningPawn();
	const ANagaraPlayerController* PC = Cast<ANagaraPlayerController>(GetOwningPlayerController());
	if (!TerrainActor || !Pawn || !PC || PC->IsFullMapOpen())
	{
		return;
	}
	const FNagaraTerrain& T = TerrainActor->GetTerrain();
	const FVector2D Me = TerrainActor->ToLocal(Pawn->GetActorLocation());
	const float RingW = 272.f;
	const float K = RingW / RingTex;
	const float RX = W - RingW - 22.f;
	const float RY = H - RingW - 16.f;
	const float CX = RX + RingC * K;
	const float CY = RY + RingC * K;
	const float R = RingHole * K + 3.f;
	const float CmPerUnit = 11000.f / R; // the ring's radius covers 110 m
	const float CmPerPixel = CmPerUnit * (2.f * R) / MinimapPx;

	// repaint the disc round the hero ten times a second; it is turned with the camera every frame, so turning is smooth
	if (!MinimapTexture || Time < MinimapPaintedAt || Time - MinimapPaintedAt > 1.0
		|| (Time - MinimapPaintedAt > 0.1 && FVector2D::DistSquared(Me, LastDiscCentre) >= 2500.0))
	{
		EnsureMapColourGrid(T); // once per world, logged on its own line; not counted in the repaint time below
		const double T0 = FPlatformTime::Seconds();
		PaintMinimap(Map, Me, CmPerPixel);
		LastDiscCentre = Me;
		MinimapPaintedAt = Time;
		// its cost on the game thread, logged every 100 paints (C72)
		static double PaintMs = 0.0, PaintMax = 0.0;
		static int32 Paints = 0;
		const double Ms = (FPlatformTime::Seconds() - T0) * 1000.0;
		PaintMs += Ms;
		PaintMax = FMath::Max(PaintMax, Ms);
		if (++Paints == 100)
		{
			UE_LOG(LogTemp, Display, TEXT("NAGARA_HUD minimap repaint %.2f ms average, %.2f ms worst over 100 (%d px)"), PaintMs / Paints, PaintMax, MinimapPx);
			PaintMs = PaintMax = 0.0;
			Paints = 0;
		}
	}
	const float Yaw = PC->GetControlRotation().Yaw;
	const FVector2D Fwd(FMath::Cos(FMath::DegreesToRadians(Yaw)), FMath::Sin(FMath::DegreesToRadians(Yaw)));
	const FVector2D Right(-Fwd.Y, Fwd.X);
	auto ToScreen = [&](const FVector2D& L)
	{
		const FVector2D D = (L - Me) / CmPerUnit;
		return FVector2D(CX + FVector2D::DotProduct(D, Right), CY - FVector2D::DotProduct(D, Fwd));
	};

	// the ring's breathing glow behind it, then the painted land turned so the camera's view is up
	const float Breath = 0.5f + 0.5f * FMath::Sin(float(Time) * 1.8f);
	Disc(Canvas, S, HudOpacityScale, CX, CY, R + 34.f, A(Teal, 0.05f + 0.04f * Breath));
	Disc(Canvas, S, HudOpacityScale, CX, CY, R + 1.f, A(Obsidian, 0.9f));
	Tex(MinimapTexture, CX - R, CY - R, 2.f * R, 2.f * R, FLinearColor::White, 0.f, 0.f, 1.f, 1.f, -90.f - Yaw);

	// the radar: rings round the hero and two arrowed arcs sweeping round (the sheet's "spinning radar animation")
	const float Spin = float(Time) * 70.f;
	Arc(Canvas, S, HudOpacityScale, CX, CY, 25.f, 0.f, 360.f, 1.3f, A(Teal, 0.30f));
	for (int32 k = 0; k < 2; ++k)
	{
		const float Start = Spin + k * 180.f;
		Arc(Canvas, S, HudOpacityScale, CX, CY, 44.f, Start, 70.f, 1.6f, A(Teal, 0.38f));
		const float End = FMath::DegreesToRadians(Start + 70.f);
		Arrow(Canvas, S, HudOpacityScale, CX + FMath::Sin(End) * 44.f, CY - FMath::Cos(End) * 44.f, 5.f, Start + 70.f + 90.f, A(Teal, 0.9f));
	}

	// sites seen so far (fights are diamonds, everything else squares: not colour alone)
	const FNagaraMapLayout& Layout = Map->GetLayout();
	const float Inside = R - 8.f;
	for (int32 i = 0; i < T.Sites.Num() && i < Layout.Chunks.Num(); ++i)
	{
		const FVector2D P = ToScreen(T.Sites[i].Local);
		if (!Map->IsRevealed(i) || FVector2D::Distance(P, FVector2D(CX, CY)) > Inside)
		{
			continue;
		}
		const ENagaraChunkType Type = Layout.Chunks[i].Type;
		if (Type == ENagaraChunkType::Camp || Type == ENagaraChunkType::Elite)
		{
			Diamond(P.X, P.Y, 5.f, Map->IsCampCleared(i) ? FLinearColor(0.32f, 0.22f, 0.18f, 0.95f) : FLinearColor(0.85f, 0.24f, 0.14f, 1.f));
		}
		else
		{
			Box(P.X - 3.f, P.Y - 3.f, 6.f, 6.f, A(Parchment, 0.9f));
		}
	}
	// missions the hero has found (hollow, solid or dot triangles), only inside the ring
	RefreshMissions();
	for (const TWeakObjectPtr<ANagaraSideMission>& Mi : Missions)
	{
		if (!Mi.IsValid() || (Mi->GetMissionState() == ENagaraSideMissionState::Hidden && Mi->GetKind() != ENagaraMissionKind::ShrineTrial))
		{
			continue;
		}
		const FVector2D P = ToScreen(TerrainActor->ToLocal(Mi->GetSiteWorld()));
		if (FVector2D::Distance(P, FVector2D(CX, CY)) <= Inside)
		{
			if (Mi->GetKind() == ENagaraMissionKind::ShrineTrial && Mi->GetMissionState() != ENagaraSideMissionState::Done)
			{
				DrawShrinePin(P.X, P.Y, 0.85f, Gold);
			}
			else { DrawMissionMark(Mi.Get(), P.X, P.Y, 1.f); }
		}
	}
	auto MiniShrine = [&](const FVector& Location, FLinearColor Tint)
	{
		const FVector2D P = ToScreen(TerrainActor->ToLocal(Location));
		const FVector2D Offset = P - FVector2D(CX, CY);
		if (Offset.Size() > Inside) { return; }
		// The opening shrine is only a few metres away, so lift its symbol clear of the player.
		const FVector2D Pin = Offset.Size() >= 20.f ? P : FVector2D(CX, CY) +
			(Offset.IsNearlyZero() ? FVector2D(0.f, -1.f) : Offset.GetSafeNormal()) * 20.f;
		DrawShrinePin(Pin.X, Pin.Y, 0.86f, Tint);
	};
	for (const FVector& Location : Map->GetShrineLocations()) { MiniShrine(Location, Parchment); }
	if (MapBoonShrine.IsValid() && MapBoonShrine->CanInteractNow()) { MiniShrine(MapBoonShrine->GetActorLocation(), Teal); }
	// the objective: on the map in range, otherwise on the rim pointing toward it
	if (FVector Target; ObjectiveWorld(GetWorld()->GetSubsystem<UNagaraRouteSubsystem>(), Target))
	{
		FVector2D G = ToScreen(TerrainActor->ToLocal(Target));
		const FVector2D D = G - FVector2D(CX, CY);
		if (D.Size() > Inside)
		{
			G = FVector2D(CX, CY) + D.GetSafeNormal() * Inside;
		}
		Diamond(G.X, G.Y, 7.f, Obsidian);
		Diamond(G.X, G.Y, 5.f, Gold);
	}
	if (bWaypoint)
	{
		FVector2D G = ToScreen(TerrainActor->ToLocal(Waypoint));
		const FVector2D D = G - FVector2D(CX, CY);
		if (D.Size() > Inside) { G = FVector2D(CX, CY) + D.GetSafeNormal() * Inside; }
		Arrow(Canvas, S, HudOpacityScale, G.X, G.Y, 9.f, 180.f, Obsidian);
		Arrow(Canvas, S, HudOpacityScale, G.X, G.Y, 7.f, 180.f, Teal);
	}
	// the hero: a teal arrow for where they face, relative to the camera
	const float Facing = FMath::FindDeltaAngleDegrees(Yaw, Pawn->GetActorRotation().Yaw);
	Arrow(Canvas, S, HudOpacityScale, CX, CY, 9.f, Facing, Obsidian);
	Arrow(Canvas, S, HudOpacityScale, CX, CY, 7.f, Facing, Teal);

	// the owner's ring over it all, and its arrows circling outside (the sheet's outer arrows, turning slowly)
	if (UTexture2D* Ring = HudTex(TEXT("T_HUD_MinimapRing")))
	{
		Tex(Ring, RX, RY, RingW, RingW);
	}
	const float Outer = 108.f * K;
	const float Slow = float(Time) * 18.f;
	for (int32 k = 0; k < 4; ++k)
	{
		const float Start = Slow + 20.f + k * 90.f;
		Arc(Canvas, S, HudOpacityScale, CX, CY, Outer, Start, 42.f, 3.f, A(Teal, 0.7f));
		const float End = FMath::DegreesToRadians(Start + 42.f);
		Arrow(Canvas, S, HudOpacityScale, CX + FMath::Sin(End) * Outer, CY - FMath::Cos(End) * Outer, 8.f, Start + 42.f + 90.f, A(Teal, 0.85f));
	}
	// the Tab keycap beside the ring, as in the sheet (no N: the compass above shows the bearings)
	if (UTexture2D* KeyTab = HudTex(TEXT("T_HUD_KeyTab")))
	{
		Tex(KeyTab, RX - 34.f, CY + 8.f, 58.f, 58.f * 46.f / 64.f);
	}
}

// ------------------------------------------------------------------ side mission marks

void ANagaraHUD::RefreshMissions()
{
	if (Time - MissionsAt < 1.0 && Time >= MissionsAt)
	{
		return;
	}
	MissionsAt = Time;
	Missions.Reset();
	MapBoonShrine.Reset();
	for (TActorIterator<ANagaraInteractable> It(GetWorld()); It; ++It)
	{
		if (It->bRunShrine) { MapBoonShrine = *It; break; }
	}
	for (TActorIterator<ANagaraSideMission> It(GetWorld()); It; ++It)
	{
		Missions.Add(*It);
	}
}

// A stepped spire, shared by the legend and both maps. Numbers match nagara.GoShrine.
void ANagaraHUD::DrawShrinePin(float X, float Y, float Scale, FLinearColor Tint, int32 Number)
{
	Disc(Canvas, S, HudOpacityScale, X, Y, 12.f * Scale, Obsidian);
	Box(X - 7.f * Scale, Y + 5.f * Scale, 14.f * Scale, 2.f * Scale, Tint);
	Box(X - 5.f * Scale, Y + 1.f * Scale, 10.f * Scale, 2.5f * Scale, Tint);
	Diamond(X, Y - 4.f * Scale, 4.2f * Scale, Tint);
	if (Number > 0)
	{
		Disc(Canvas, S, HudOpacityScale, X + 14.f, Y - 10.f, 10.f, Obsidian);
		Label(FString::FromInt(Number), X + 14.f, Y - 19.f, Font(12.f, true), Tint, EAlign::Center);
	}
}

/** Missions use triangles (sites are squares, camps diamonds, landmarks rings): found = hollow, active = solid gold with a ring, done = a small dot */
void ANagaraHUD::DrawMissionMark(const ANagaraSideMission* M, float X, float Y, float Scale) const
{
	switch (M->GetMissionState())
	{
	case ENagaraSideMissionState::Found:
	case ENagaraSideMissionState::Failed:
		Arrow(Canvas, S, HudOpacityScale, X, Y, 7.f * Scale, 0.f, Parchment);
		Arrow(Canvas, S, HudOpacityScale, X, Y, 3.8f * Scale, 0.f, Obsidian);
		break;
	case ENagaraSideMissionState::Active:
		Arc(Canvas, S, HudOpacityScale, X, Y, 9.f * Scale, 0.f, 360.f, 1.5f, A(Gold, 0.6f + 0.4f * FMath::Sin(float(Time) * 5.f)));
		Arrow(Canvas, S, HudOpacityScale, X, Y, 8.f * Scale, 0.f, Obsidian);
		Arrow(Canvas, S, HudOpacityScale, X, Y, 6.f * Scale, 0.f, Gold);
		break;
	case ENagaraSideMissionState::Done:
		Disc(Canvas, S, HudOpacityScale, X, Y, 4.f * Scale, Obsidian);
		Disc(Canvas, S, HudOpacityScale, X, Y, 2.8f * Scale, FLinearColor(0.45f, 0.5f, 0.45f, 1.f));
		break;
	default:
		break;
	}
}

// ------------------------------------------------------------------ the Tab map

void ANagaraHUD::BuildFullMapTexture(const ANagaraMapGenerator* Map)
{
	const ANagaraTerrain* TerrainActor = Map ? Map->GetTerrain() : nullptr;
	if (!TerrainActor)
	{
		return;
	}
	const FNagaraTerrain& T = TerrainActor->GetTerrain();
	const int32 TW = 720;
	const int32 TH = FMath::Max(64, FMath::RoundToInt(TW * T.SizeY / FMath::Max(T.SizeX, 1.f)));
	EnsureMapColourGrid(T);
	if (MapGridNX < 2 || MapGridNY < 2)
	{
		return;
	}
	const float Step = T.SizeX / TW;
	// seen ground as a small blurred mask, so its edge is a soft glow of memory and not a staircase of squares
	constexpr int32 Div = 8;
	const int32 MW = TW / Div + 1, MH = TH / Div + 2;
	TArray<float> Seen, Tmp;
	Seen.SetNumZeroed(MW * MH);
	for (int32 Y = 0; Y < MH; ++Y)
	{
		for (int32 X = 0; X < MW; ++X) { Seen[Y * MW + X] = Map->IsSeenV2(FVector2D(X * Div * Step, Y * Div * Step - T.SizeY * 0.5f)) ? 1.f : 0.f; }
	}
	for (int32 Pass = 0; Pass < 3; ++Pass)
	{
		Tmp = Seen;
		for (int32 Y = 1; Y < MH - 1; ++Y)
		{
			for (int32 X = 1; X < MW - 1; ++X)
			{
				float Sum = 0.f;
				for (int32 DY = -1; DY <= 1; ++DY) { for (int32 DX = -1; DX <= 1; ++DX) { Sum += Tmp[(Y + DY) * MW + X + DX]; } }
				Seen[Y * MW + X] = Sum / 9.f;
			}
		}
	}
	TArray64<uint8> Pixels;
	Pixels.SetNumUninitialized(int64(TW) * TH * 4);
	for (int32 Y = 0; Y < TH; ++Y)
	{
		for (int32 X = 0; X < TW; ++X)
		{
			// north (-Y) at the top, east (+X, toward the goal) to the right
			const FVector2D L((X + 0.5f) * Step, (Y + 0.5f) * Step - T.SizeY * 0.5f);
			float Shade;
			FLinearColor C = GridColour(L, Shade);
			const int32 MX = X / Div, MY = Y / Div;
			const float FX = float(X % Div) / Div, FY = float(Y % Div) / Div;
			const float* M = &Seen[MY * MW + MX];
			C = FMath::Lerp(Unseen(C), C, FMath::Lerp(FMath::Lerp(M[0], M[1], FX), FMath::Lerp(M[MW], M[MW + 1], FX), FY));
			C *= Shade; // hill shade, light from the upper left
			const float Edge = FMath::Min(FMath::Min(X, TW - 1 - X) / (TW * 0.05f), FMath::Min(Y, TH - 1 - Y) / (TH * 0.16f));
			const float Fade = FMath::SmoothStep(0.f, 1.f, Edge);
			const FColor P = ToBGRA(C, 1.f);
			uint8* Out = &Pixels[(int64(Y) * TW + X) * 4];
			Out[0] = P.B; Out[1] = P.G; Out[2] = P.R; Out[3] = uint8(255.f * Fade);
		}
	}
	FullMapTexture = UTexture2D::CreateTransient(TW, TH, PF_B8G8R8A8, NAME_None, Pixels);
	if (FullMapTexture)
	{
		FullMapTexture->SRGB = true;
		FullMapTexture->Filter = TF_Bilinear;
		FullMapTexture->UpdateResource();
	}
}

void ANagaraHUD::DrawFullMap(const ANagaraMapGenerator* Map)
{
	ANagaraPlayerController* PC = Cast<ANagaraPlayerController>(GetOwningPlayerController());
	if (!Map && PC && PC->IsFullMapOpen())
	{
		// story mode never looks the generator up for the run panel
		for (TActorIterator<ANagaraMapGenerator> It(GetWorld()); It; ++It)
		{
			MapGenerator = *It;
		}
		Map = MapGenerator.Get();
	}
	const ANagaraTerrain* TerrainActor = Map ? Map->GetTerrain() : nullptr;
	const APawn* Pawn = GetOwningPawn();
	if (!PC || !PC->IsFullMapOpen() || !TerrainActor || !Map->IsWorldV2() || !Pawn)
	{
		bFullMapWasOpen = false;
		bMapDragging = false;
		bMapMouseDown = false;
		return;
	}
	const FNagaraTerrain& T = TerrainActor->GetTerrain();
	const FVector2D Me = TerrainActor->ToLocal(Pawn->GetActorLocation());
	if (!bFullMapWasOpen)
	{
		const double T0 = FPlatformTime::Seconds();
		BuildFullMapTexture(Map);
		UE_LOG(LogTemp, Display, TEXT("NAGARA_HUD Tab map painted in %.1f ms"), (FPlatformTime::Seconds() - T0) * 1000.0);
		MapZoom = MapZoomTarget = 1.f;
		MapCentre = FVector2D(T.SizeX * 0.5f, 0.f);
		bMapGliding = false;
		MapRow = INDEX_NONE;
		bFullMapWasOpen = true;
	}
	const TArray<FVector>& Shrines = Map->GetShrineLocations();
	const float PX = W * 0.04f, PY = 92.f;
	const float RailW = Shrines.IsEmpty() ? 0.f : FMath::Clamp(0.19f * W, 232.f, 330.f);
	const float PW = W - 2.f * PX - RailW, PH = H - PY - 176.f;
	const float RailX = PX + PW + 34.f, RailRight = W - PX;
	const float RowH = FMath::Min(60.f, (PH - 200.f) / FMath::Max(1, Shrines.Num()));
	const float BaseScale = FMath::Min(PW / T.SizeX, PH / T.SizeY);
	const UNagaraGameUserSettings* Settings = UNagaraGameUserSettings::Get();
	const bool bCalm = Settings && Settings->bReduceMotion;
	const float Dt = FMath::Min(float(FApp::GetDeltaTime()), 0.1f);
	const UCommonInputSubsystem* Input = UCommonInputSubsystem::Get(PC->GetLocalPlayer());
	const bool bPad = Input && Input->GetCurrentInputType() == ECommonInputType::Gamepad;
	const FVector2D Mid(PX + PW * 0.5f, PY + PH * 0.5f);
	const float FirstRowY = PY + 76.f;
	// a press and release that barely moved is a click; anything longer is a drag
	bool bClick = false, bClear = false, bInside = false;
	int32 HoverShrine = INDEX_NONE, PickRow = INDEX_NONE;
	FVector2D Mouse(-1000.f, -1000.f);

	const float Steps = PC->ConsumeMapZoomSteps();
	if (Steps != 0.f) { MapZoomTarget = FMath::Clamp(MapZoomTarget * FMath::Pow(1.25f, Steps), 1.f, 8.f); bMapGliding = false; MapZoomAnchor = FVector2D::ZeroVector; }
	float MouseX = 0.f, MouseY = 0.f;
	if (!bPad && PC->GetMousePosition(MouseX, MouseY))
	{
		Mouse = FVector2D(MouseX / S, MouseY / S);
		bInside = Mouse.X >= PX && Mouse.X <= PX + PW && Mouse.Y >= PY && Mouse.Y <= PY + PH;
		const bool bDown = PC->IsInputKeyDown(EKeys::LeftMouseButton);
		if (bInside && Steps != 0.f) { MapZoomAnchor = Mouse - Mid; }
		if (Mouse.X >= RailX && Mouse.X <= RailRight && Shrines.IsValidIndex(FMath::FloorToInt((Mouse.Y - FirstRowY) / RowH)) && Mouse.Y >= FirstRowY)
		{
			HoverShrine = FMath::FloorToInt((Mouse.Y - FirstRowY) / RowH);
		}
		if (bDown && !bMapMouseDown)
		{
			MapPressTravel = 0.f;
			PickRow = HoverShrine;
			bMapDragging = bInside;
		}
		if (bDown && bMapDragging)
		{
			MapPressTravel += float(FVector2D::Distance(Mouse, LastMouse));
			if (MapPressTravel > 5.f) { MapCentre -= (Mouse - LastMouse) / (BaseScale * MapZoom); bMapGliding = false; }
		}
		if (!bDown && bMapMouseDown && bMapDragging) { bClick = MapPressTravel <= 5.f; }
		if (!bDown) { bMapDragging = false; }
		bMapMouseDown = bDown;
		bClear = PC->WasInputKeyJustPressed(EKeys::RightMouseButton);
		LastMouse = Mouse;
	}
	else { bMapDragging = bMapMouseDown = false; }
	if (bPad)
	{
		// right stick pans, triggers zoom, D-pad walks the list, X marks the row, B side keys stay the hero's
		const FVector2D Stick(PC->GetInputAnalogKeyState(EKeys::Gamepad_RightX), -PC->GetInputAnalogKeyState(EKeys::Gamepad_RightY));
		if (Stick.SizeSquared() > 0.04) { MapCentre += Stick * (900.f * Dt / (BaseScale * MapZoom)); bMapGliding = false; }
		const float Push = PC->GetInputAnalogKeyState(EKeys::Gamepad_RightTriggerAxis) - PC->GetInputAnalogKeyState(EKeys::Gamepad_LeftTriggerAxis);
		if (FMath::Abs(Push) > 0.15f) { MapZoomTarget = FMath::Clamp(MapZoomTarget * FMath::Exp(1.6f * Push * Dt), 1.f, 8.f); MapZoomAnchor = FVector2D::ZeroVector; }
		const int32 Move = int32(PC->WasInputKeyJustPressed(EKeys::Gamepad_DPad_Down)) - int32(PC->WasInputKeyJustPressed(EKeys::Gamepad_DPad_Up));
		if (Move != 0 && Shrines.Num() > 0)
		{
			MapRow = MapRow == INDEX_NONE ? 0 : (MapRow + Move + Shrines.Num()) % Shrines.Num();
			PickRow = MapRow;
		}
		HoverShrine = Shrines.IsValidIndex(MapRow) ? MapRow : INDEX_NONE;
		if (HoverShrine != INDEX_NONE && PC->WasInputKeyJustPressed(EKeys::Gamepad_FaceButton_Left))
		{
			bWaypoint = !bWaypoint || !Waypoint.Equals(Shrines[HoverShrine], 1.f);
			Waypoint = Shrines[HoverShrine];
		}
	}
	if (PickRow != INDEX_NONE)
	{
		MapZoomTarget = FMath::Max(MapZoomTarget, 3.f);
		MapZoomAnchor = FVector2D::ZeroVector;
		MapGlideTo = TerrainActor->ToLocal(Shrines[PickRow]);
		bMapGliding = true;
		if (!bPad) { Waypoint = Shrines[PickRow]; bWaypoint = true; }
	}
	if (bClear) { bWaypoint = false; }
	const float OldZoom = MapZoom;
	MapZoom = bCalm || FMath::IsNearlyEqual(MapZoom, MapZoomTarget, 0.002f) ? MapZoomTarget : FMath::Lerp(MapZoom, MapZoomTarget, 1.f - FMath::Exp(-14.f * Dt));
	const float Scale = BaseScale * MapZoom;
	MapCentre += MapZoomAnchor * (1.f / (BaseScale * OldZoom) - 1.f / Scale); // the point under the cursor stays put
	if (bMapGliding)
	{
		MapCentre = bCalm ? MapGlideTo : FMath::Lerp(MapCentre, MapGlideTo, 1.0 - FMath::Exp(-10.0 * Dt));
		bMapGliding = FVector2D::DistSquared(MapCentre, MapGlideTo) > 2500.0;
	}
	Box(0.f, 0.f, W, H, A(Obsidian, 0.965f));
	struct FMapPin { FVector2D P; FString Name; FVector World; };
	TArray<FMapPin> Pins; // everything that can be pointed at

	const FVector2D HalfView(PW * 0.5f / Scale, PH * 0.5f / Scale);
	MapCentre.X = HalfView.X * 2.f >= T.SizeX ? T.SizeX * 0.5f : FMath::Clamp(MapCentre.X, HalfView.X, T.SizeX - HalfView.X);
	MapCentre.Y = HalfView.Y * 2.f >= T.SizeY ? 0.f : FMath::Clamp(MapCentre.Y, -T.SizeY * 0.5f + HalfView.Y, T.SizeY * 0.5f - HalfView.Y);
	auto ToScreen = [&](const FVector2D& L) { return FVector2D(PX + PW * 0.5f + (L.X - MapCentre.X) * Scale, PY + PH * 0.5f + (L.Y - MapCentre.Y) * Scale); };
	auto InPanel = [&](const FVector2D& P) { return P.X >= PX && P.Y >= PY && P.X <= PX + PW && P.Y <= PY + PH; };

	// the land: the part of the painted world inside the panel
	const FVector2D Lo(FMath::Max(MapCentre.X - HalfView.X, 0.f), FMath::Max(MapCentre.Y - HalfView.Y, -T.SizeY * 0.5f));
	const FVector2D Hi(FMath::Min(MapCentre.X + HalfView.X, T.SizeX), FMath::Min(MapCentre.Y + HalfView.Y, T.SizeY * 0.5f));
	const FVector2D S0 = ToScreen(Lo), S1 = ToScreen(Hi);
	Panel(PX - 22.f, PY - 22.f, PW + 44.f, PH + 44.f);
	Tex(FullMapTexture, S0.X, S0.Y, S1.X - S0.X, S1.Y - S0.Y, FLinearColor::White,
		Lo.X / T.SizeX, (Lo.Y + T.SizeY * 0.5f) / T.SizeY, Hi.X / T.SizeX, (Hi.Y + T.SizeY * 0.5f) / T.SizeY);

	// Prefer real mission markers over generic trail ends.
	RefreshMissions();
	const FNagaraMapLayout& Layout = Map->GetLayout();
	for (int32 i = 0; i < T.Sites.Num() && i < Layout.Chunks.Num(); ++i)
	{
		const FVector2D P = ToScreen(T.Sites[i].Local);
		if (!InPanel(P) || !Map->IsRevealed(i))
		{
			continue;
		}
		const ENagaraChunkType Type = Layout.Chunks[i].Type;
		if (Type == ENagaraChunkType::Camp || Type == ENagaraChunkType::Elite)
		{
			Diamond(P.X, P.Y, 8.f, Obsidian);
			Pins.Add({ P, Map->IsCampCleared(i) ? TEXT("Cleared camp") : TEXT("Enemy camp"), TerrainActor->ToWorld(T.Sites[i].Local, T.Sites[i].Height) });
			Diamond(P.X, P.Y, 6.f, Map->IsCampCleared(i) ? FLinearColor(0.45f, 0.32f, 0.26f, 1.f) : FLinearColor(0.9f, 0.26f, 0.15f, 1.f));
		}
		else
		{
			Box(P.X - 5.f, P.Y - 5.f, 10.f, 10.f, Obsidian);
			Box(P.X - 4.f, P.Y - 4.f, 8.f, 8.f, A(Parchment, 0.9f));
		}
	}
	for (const FNagaraTrail& Tr : T.Trails)
	{
		if ((Tr.End != ENagaraTrailEnd::SideQuest && Tr.End != ENagaraTrailEnd::Dungeon) || Tr.Points.Num() == 0 || !Map->IsSeenV2(Tr.Points.Last()))
		{
			continue;
		}
		const FVector2D P = ToScreen(Tr.Points.Last());
		const bool bMissionHere = Missions.ContainsByPredicate([&](const TWeakObjectPtr<ANagaraSideMission>& Mi)
		{
			return Mi.IsValid() && FVector2D::DistSquared(TerrainActor->ToLocal(Mi->GetSiteWorld()), Tr.Points.Last()) < 1000000.0;
		});
		if (!bMissionHere && InPanel(P))
		{
			const bool bQuest = Tr.End == ENagaraTrailEnd::SideQuest;
			Diamond(P.X, P.Y, 9.f, Obsidian);
			Diamond(P.X, P.Y, 7.f, bQuest ? FLinearColor(0.85f, 0.35f, 0.85f, 1.f) : FLinearColor(0.3f, 0.85f, 0.9f, 1.f));
			Label(bQuest ? TEXT("?") : TEXT("D"), P.X, P.Y - 8.f, Font(10.f, true), Obsidian, EAlign::Center);
		}
	}
	for (const TWeakObjectPtr<ANagaraSideMission>& Mi : Missions)
	{
		if (!Mi.IsValid()) { continue; }
		const bool bTrial = Mi->GetKind() == ENagaraMissionKind::ShrineTrial;
		if (bTrial || Mi->GetMissionState() != ENagaraSideMissionState::Hidden)
		{
			const FVector2D P = ToScreen(TerrainActor->ToLocal(Mi->GetSiteWorld()));
			if (InPanel(P))
			{
				const TCHAR* What = bTrial ? TEXT("Shrine trial") : TEXT("Side mission");
				Pins.Add({ P, Mi->GetMissionState() == ENagaraSideMissionState::Done ? FString(What) + TEXT(" (done)") : FString(What), Mi->GetSiteWorld() });
				if (bTrial && Mi->GetMissionState() != ENagaraSideMissionState::Done)
				{
					DrawShrinePin(P.X, P.Y, 1.35f, Gold);
					if (Mi->GetMissionState() == ENagaraSideMissionState::Active)
					{
						Arc(Canvas, S, HudOpacityScale, P.X, P.Y, 17.f, 0.f, 360.f, 2.f, Gold);
					}
				}
				else { DrawMissionMark(Mi.Get(), P.X, P.Y, 1.5f); }
			}
		}
	}
	// planned landmarks (PLACEHOLDER names): a gold ring at each landmark trail's end once seen (the same rule as the side-quest and dungeon ends)
	for (const FNagaraTrail& Tr : T.Trails)
	{
		if (Tr.End != ENagaraTrailEnd::Landmark || Tr.Points.Num() == 0 || !Map->IsSeenV2(Tr.Points.Last()))
		{
			continue;
		}
		const FVector2D P = ToScreen(Tr.Points.Last());
		if (InPanel(P))
		{
			Arc(Canvas, S, HudOpacityScale, P.X, P.Y, 9.f, 0.f, 360.f, 4.f, Obsidian);
			Arc(Canvas, S, HudOpacityScale, P.X, P.Y, 9.f, 0.f, 360.f, 2.f, Gold);
		}
	}
	for (const int32 SiteIdx : { T.StartSite, T.GoalSite })
	{
		if (!T.Sites.IsValidIndex(SiteIdx))
		{
			continue;
		}
		const FVector2D P = ToScreen(T.Sites[SiteIdx].Local);
		if (InPanel(P))
		{
			Diamond(P.X, P.Y, 11.f, Obsidian);
			Diamond(P.X, P.Y, 9.f, SiteIdx == T.GoalSite ? Gold : Emerald);
			Pins.Add({ P, SiteIdx == T.GoalSite ? TEXT("Goal") : TEXT("Start"), TerrainActor->ToWorld(T.Sites[SiteIdx].Local, T.Sites[SiteIdx].Height) });
		}
	}
	if (FVector Target; ObjectiveWorld(GetWorld()->GetSubsystem<UNagaraRouteSubsystem>(), Target))
	{
		const FVector2D P = ToScreen(TerrainActor->ToLocal(Target));
		if (InPanel(P))
		{
			Frame(P.X - 9.f, P.Y - 9.f, 18.f, 18.f, Gold, 2.f);
		}
	}
	const FVector2D Hero = ToScreen(Me);
	// Lift markers off the player without changing their world locations.
	auto ClearHero = [&](const FVector2D& P)
	{
		if (FVector2D::DistSquared(P, Hero) > 900.0) { return P; }
		const double Side = P.X < PX + PW * 0.5f ? 1.0 : -1.0;
		const FVector2D Pin(Hero.X + 36.0 * Side, P.Y);
		Box(FMath::Min(P.X, Pin.X), P.Y - 1.f, FMath::Abs(P.X - Pin.X), 2.f, A(Parchment, 0.8f));
		return Pin;
	};
	for (int32 i = 0; i < Shrines.Num(); ++i)
	{
		const FVector2D P = ToScreen(TerrainActor->ToLocal(Shrines[i]));
		if (!InPanel(P)) { continue; }
		const FVector2D Pin = ClearHero(P);
		if (i == HoverShrine) { Arc(Canvas, S, HudOpacityScale, Pin.X, Pin.Y, 21.f, 0.f, 360.f, 2.f, Gold); }
		DrawShrinePin(Pin.X, Pin.Y, 1.28f, i == HoverShrine ? Gold : Parchment, i + 1);
		Pins.Add({ Pin, FString::Printf(TEXT("Shrine %d"), i + 1), Shrines[i] });
	}
	if (MapBoonShrine.IsValid() && MapBoonShrine->CanInteractNow())
	{
		const FVector2D P = ToScreen(TerrainActor->ToLocal(MapBoonShrine->GetActorLocation()));
		if (InPanel(P))
		{
			const FVector2D Pin = ClearHero(P);
			DrawShrinePin(Pin.X, Pin.Y, 1.3f, Teal);
			Pins.Add({ Pin, TEXT("Opening boon"), MapBoonShrine->GetActorLocation() });
		}
	}
	if (InPanel(Hero))
	{
		// screen up is north (-Y): a yaw of -90 points up
		const float Facing = Pawn->GetActorRotation().Yaw + 90.f;
		const float Ping = FMath::Frac(float(Time) * 0.8f);
		Arc(Canvas, S, HudOpacityScale, Hero.X, Hero.Y, 8.f + 18.f * Ping, 0.f, 360.f, 1.5f, A(Teal, 0.8f * (1.f - Ping)));
		Arrow(Canvas, S, HudOpacityScale, Hero.X, Hero.Y, 11.f, Facing, Obsidian);
		Arrow(Canvas, S, HudOpacityScale, Hero.X, Hero.Y, 8.5f, Facing, Teal);
	}

	// point at something to read it; click it, or bare land, to mark it (click the mark again, or right click, to clear)
	if (bWaypoint)
	{
		const FVector2D P = ToScreen(TerrainActor->ToLocal(Waypoint));
		if (InPanel(P))
		{
			const float Drop = bCalm ? 0.f : 3.f * FMath::Abs(FMath::Sin(float(FPlatformTime::Seconds() - GStartTime) * 3.f));
			Arc(Canvas, S, HudOpacityScale, P.X, P.Y, 9.f, 0.f, 360.f, 2.f, Teal);
			Arrow(Canvas, S, HudOpacityScale, P.X, P.Y - 24.f - Drop, 13.f, 180.f, Obsidian);
			Arrow(Canvas, S, HudOpacityScale, P.X, P.Y - 24.f - Drop, 10.f, 180.f, Teal);
		}
	}
	const FMapPin* Over = nullptr;
	for (const FMapPin& Pin : Pins)
	{
		if (bInside && !(bMapDragging && MapPressTravel > 5.f) && FVector2D::DistSquared(Pin.P, Mouse) < 400.0
			&& (!Over || FVector2D::DistSquared(Pin.P, Mouse) < FVector2D::DistSquared(Over->P, Mouse))) { Over = &Pin; }
	}
	if (bClick)
	{
		const FVector2D Land = MapCentre + (Mouse - Mid) / Scale;
		if (bWaypoint && FVector2D::DistSquared(ToScreen(TerrainActor->ToLocal(Waypoint)), Mouse) < 400.0) { bWaypoint = false; }
		else if (Over) { Waypoint = Over->World; bWaypoint = true; }
		else if (Land.X > 0.f && Land.X < T.SizeX && FMath::Abs(Land.Y) < T.SizeY * 0.5f)
		{
			Waypoint = TerrainActor->ToWorld(Land, NagaraTerrain::SampleHeight(T, Land));
			bWaypoint = true;
		}
	}
	if (Over)
	{
		const FString Far = FString::Printf(TEXT("%.0f m"), FVector::Dist2D(Over->World, Pawn->GetActorLocation()) * 0.01);
		const float TipW = FMath::Max(Measure(Over->Name, Font(16.f, true)).X, Measure(Far, Font(13.f)).X) + 28.f;
		const float TX = FMath::Clamp(float(Over->P.X) + 22.f, PX, PX + PW - TipW);
		const float TY = FMath::Clamp(float(Over->P.Y) - 58.f, PY, PY + PH - 50.f);
		Arc(Canvas, S, HudOpacityScale, Over->P.X, Over->P.Y, 21.f, 0.f, 360.f, 2.f, Gold);
		Box(TX, TY, TipW, 50.f, A(Obsidian, 0.95f));
		Box(TX, TY, 3.f, 50.f, Gold);
		Label(Over->Name, TX + 14.f, TY + 4.f, Font(16.f, true), Parchment);
		Label(Far, TX + 14.f, TY + 27.f, Font(13.f), Teal);
	}

	// title, legend, keys
	const UNagaraRunSubsystem* Run = GetGameInstance() ? GetGameInstance()->GetSubsystem<UNagaraRunSubsystem>() : nullptr;
	const int32 WorldIdx = Run ? Run->GetWorldIndex() : 0;
	const FString Region = WorldIdx > 0 ? FString(NagaraWorlds::Get(WorldIdx).Name).ToUpper() : FString(TEXT("MAP"));
	Label(Region, PX, 28.f, Font(25.f, true), Gold);
	Label(TEXT("N"), PX + PW * 0.5f, PY - 10.f, Font(15.f, true), Gold, EAlign::Center);
	if (!Shrines.IsEmpty())
	{
		const float TextX = RailX + 26.f;
		Panel(RailX, PY - 22.f, RailRight - RailX, PH + 44.f);
		Label(TEXT("SHRINES"), TextX, PY + 12.f, Font(22.f, true), Gold);
		Box(TextX, PY + 50.f, RailRight - TextX - 26.f, 1.f, A(GoldDim, 0.7f));
		float RowY = FirstRowY;
		for (int32 i = 0; i < Shrines.Num(); ++i)
		{
			const bool bHover = HoverShrine == i;
			const bool bMarked = bWaypoint && Waypoint.Equals(Shrines[i], 1.f);
			const float MidY = RowY + RowH * 0.5f;
			const float Nudge = bHover && !bCalm ? 6.f : 0.f;
			if (bHover)
			{
				for (int32 k = 0; k < 10; ++k) { Box(RailX + 14.f + (RailRight - RailX - 28.f) * k / 10.f, RowY, (RailRight - RailX - 28.f) / 10.f, RowH, A(Emerald, 0.24f * (1.f - k / 10.f))); }
				Box(RailX + 14.f, RowY, 3.f, RowH, Emerald);
			}
			DrawShrinePin(TextX + 10.f + Nudge, MidY, 0.96f, bMarked ? Teal : (bHover ? Gold : Parchment));
			Label(FString::Printf(TEXT("Shrine %d"), i + 1), TextX + 32.f + Nudge, MidY - 12.f, Font(17.f, true), bHover ? Gold : Parchment);
			Label(FString::Printf(TEXT("%.0f m"), FVector::Dist2D(Pawn->GetActorLocation(), Shrines[i]) * 0.01), RailRight - 26.f, MidY - 11.f, Font(15.f, true), bMarked ? Teal : A(Parchment, 0.7f), EAlign::Right);
			RowY += RowH;
		}
		Box(TextX, RowY + 15.f, RailRight - TextX - 26.f, 1.f, A(GoldDim, 0.7f));
		DrawShrinePin(TextX + 10.f, RowY + 44.f, 1.f, Gold);
		Label(TEXT("Shrine trial"), TextX + 32.f, RowY + 33.f, Font(15.f, true), Gold);
		if (MapBoonShrine.IsValid() && MapBoonShrine->CanInteractNow())
		{
			DrawShrinePin(TextX + 10.f, RowY + 78.f, 1.f, Teal);
			Label(TEXT("Opening boon"), TextX + 32.f, RowY + 67.f, Font(15.f, true), Teal);
		}
	}
	const float LY = H - 88.f;
	const float CellW = FMath::Min((W - PX - 680.f) / 9.f, 130.f);   // clear of the bars, bottom left
	int32 Entry = 0;
	auto Legend = [&](const TCHAR* Text, TFunctionRef<void(float, float)> Mark)
	{
		const float X = 680.f + Entry++ * CellW;
		Mark(X + 8.f, LY + 10.f);
		Label(Text, X + 24.f, LY, Font(CellW >= 130.f ? 14.f : 12.f), A(Parchment, 0.94f));
	};
	Legend(TEXT("You"), [&](float X, float Y) { Arrow(Canvas, S, HudOpacityScale, X, Y, 9.f, 0.f, Teal); });
	Legend(TEXT("Start"), [&](float X, float Y) { Diamond(X, Y, 8.f, Emerald); });
	Legend(TEXT("Goal"), [&](float X, float Y) { Diamond(X, Y, 8.f, Gold); });
	Legend(TEXT("Camp"), [&](float X, float Y) { Diamond(X, Y, 7.f, FLinearColor(0.9f, 0.26f, 0.15f)); });
	Legend(TEXT("Place"), [&](float X, float Y) { Box(X - 4.f, Y - 4.f, 8.f, 8.f, Parchment); });
	Legend(TEXT("Landmark"), [&](float X, float Y) { Arc(Canvas, S, HudOpacityScale, X, Y, 7.f, 0.f, 360.f, 2.f, Gold); });
	Legend(TEXT("Mission"), [&](float X, float Y) { Arrow(Canvas, S, HudOpacityScale, X, Y, 8.f, 0.f, Parchment); Arrow(Canvas, S, HudOpacityScale, X, Y, 4.f, 0.f, Obsidian); });
	Legend(TEXT("Active"), [&](float X, float Y) { Arrow(Canvas, S, HudOpacityScale, X, Y, 8.f, 0.f, Gold); });
	Legend(TEXT("Done"), [&](float X, float Y) { Disc(Canvas, S, HudOpacityScale, X, Y, 4.f, FLinearColor(0.45f, 0.5f, 0.45f)); });
	Label(bPad ? TEXT("RIGHT STICK move      LT / RT zoom      D-PAD choose      X mark      VIEW close")
		: TEXT("CLICK mark      DRAG move      WHEEL zoom      RIGHT CLICK clear mark      TAB close"), 680.f, H - 50.f, Font(15.f, true), A(Gold, 0.9f));
}
