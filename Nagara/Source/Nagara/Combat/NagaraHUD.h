// NAGARA - in-game HUD, drawn on the canvas with crisp Slate fonts.
//
// Design (after reviewing HUD guidance for action games and roguelites): one vitals cluster in the bottom-left
// corner, run information in the top-right, the objective in the top-left, and everything situational
// (move list, controls, banners, warnings) shown only when it is relevant. Palette: obsidian, royal gold, emerald.

#pragma once

#include "CoreMinimal.h"
#include "Fonts/SlateFontInfo.h"
#include "GameFramework/HUD.h"
#include "NagaraHUD.generated.h"

class ANagaraMapGenerator;
class ANagaraSideMission;
class ANagaraInteractable;
class UTexture2D;
class ANagaraRunGenerator;
struct FNagaraTerrain;
class UNagaraCombatComponent;
class UNagaraRouteSubsystem;
class UNagaraRunSubsystem;

UCLASS()
class ANagaraHUD : public AHUD
{
	GENERATED_BODY()

public:

	ANagaraHUD();

	virtual void DrawHUD() override;

private:

	enum class EAlign : uint8 { Left, Center, Right };

	// ---- drawing helpers (positions and sizes in 1080p units, scaled by S)
	FSlateFontInfo Font(float Size, bool bBold = false) const;
	FVector2D Measure(const FString& Text, const FSlateFontInfo& InFont) const;
	void Label(const FString& Text, float X, float Y, const FSlateFontInfo& InFont, FLinearColor Color, EAlign Align = EAlign::Left);
	void Box(float X, float Y, float W, float H, const FLinearColor& Color);
	void Frame(float X, float Y, float W, float H, const FLinearColor& Color, float Thickness = 1.f);
	void Diamond(float CX, float CY, float Radius, const FLinearColor& Color);
	/** The owner's gilded panel, 9-sliced so its corners never stretch */
	void Panel(float X, float Y, float PanelW, float PanelH, float Corner = 72.f);

	// ---- panels
	void DrawVitals(const UNagaraCombatComponent* Combat, float Dt);
	void DrawBuffs(float X, float Y);
	/** The four Astra slots (keys 1-4) to the right of the health bar */
	void DrawAstraSlots(const UNagaraCombatComponent* Combat, float X, float CY);
	void DrawObjective(const UNagaraRouteSubsystem* Route);
	void DrawBanner(const UNagaraRouteSubsystem* Route);
	void DrawRunPanel(const UNagaraCombatComponent* Combat);
	void DrawMapPanel(const ANagaraMapGenerator* Map, const UNagaraRunSubsystem* Run);
	/** The continuous v2 world: the land around the hero as seen so far, the sites, and the way to the goal */
	void DrawWorldMapV2(const ANagaraMapGenerator* Map, const UNagaraRunSubsystem* Run, float RX);
	void DrawCombatText(const UNagaraCombatComponent* Combat, bool bShowCombatText, bool bShowMoveNames);
	void DrawMoves(const UNagaraCombatComponent* Combat, float Dt, int32 HintMode);
	void DrawWarnings(const UNagaraCombatComponent* Combat, float Dt, float EdgeScale);
	/** The Breath bar (dodge and sprint): bottom centre, faded out while full, labelled when out so colour is never the only cue */
	void DrawBreath(const UNagaraCombatComponent* Combat, float Dt);
	void DrawWhisper(const UNagaraRouteSubsystem* Route, bool bSpeakerNames);
	void DrawCompass(const UNagaraRouteSubsystem* Route);
	void DrawEnemyTellsAndPosture();
	/** Top-of-screen boss bar (name, health, posture) while a boss is awake; reads the boss's getters */
	void DrawBossBar();
	void DrawInteractPrompt();
	/** -NagaraUITour: photographs the bars, map and in-game screens (Saved/Screenshots or -NagaraShotDir=), then quits */
	void TickUITour();
	double TourStart = -1.0;
	int32 TourStep = 0;
	/** Developer live location pin + surface/texture look-trace panel under top-right minimap ([F8] toggle, [F9] bookmark) */
	void DrawDevInspectPanel();

	// ---- the owner's HUD art (2026-11-28), cut from Docs/Concept/UI/04_Owner_HUD_Component_Sheet_2026-11-28.jpg by
	//      Tools/UIArt/src/hud_art.py; drawn in NagaraHUDArt.cpp. Design: Docs/Design/2026-11-28-hud-and-items-design.md
	/** A texture from /Game/UI/Textures/HUD (loaded once; null if missing) */
	UTexture2D* HudTex(const TCHAR* Name);
	/** Draws part of a texture (UV box U0,V0 to U1,V1) at X, Y, size TW x TH, in 1080p units */
	void Tex(UTexture2D* Texture, float X, float Y, float TW, float TH, const FLinearColor& Tint = FLinearColor::White,
		float U0 = 0.f, float V0 = 0.f, float U1 = 1.f, float V1 = 1.f, float RotationDeg = 0.f);
	/** Where the objective points: the route's guide target, or in the open worlds (which set none) the goal */
	bool ObjectiveWorld(const UNagaraRouteSubsystem* Route, FVector& Out) const;
	/** The four quick-slot items above the vitals (Q picks, G uses) */
	void DrawQuickSlots(const UNagaraCombatComponent* Combat, float X, float Y);
	/** The round minimap in the owner's ring, bottom right, turning with the camera (open worlds) */
	void DrawMinimapV2(const ANagaraMapGenerator* Map);
	/** Tab: the whole world, dragged with the mouse and zoomed with the wheel */
	void DrawFullMap(const ANagaraMapGenerator* Map);
	/** Paints the world as far as it has been seen into FullMapTexture (each time the map opens) */
	void BuildFullMapTexture(const ANagaraMapGenerator* Map);
	/** Cache mission and opening-shrine references once per second, not once per map marker. */
	void RefreshMissions();
	void DrawMissionMark(const ANagaraSideMission* M, float X, float Y, float Scale) const;
	void DrawShrinePin(float X, float Y, float Scale, FLinearColor Tint, int32 Number = 0);
	TWeakObjectPtr<ANagaraInteractable> MapBoonShrine;
	FVector2D LastDiscCentre = FVector2D::ZeroVector;

	UPROPERTY()
	TMap<FName, TObjectPtr<UTexture2D>> HudTextures;
	UPROPERTY()
	TObjectPtr<UTexture2D> FullMapTexture;
	/** The minimap: a north-up painted disc round the hero, repainted ten times a second and turned with the camera */
	UPROPERTY()
	TObjectPtr<UTexture2D> MinimapTexture;
	double MinimapPaintedAt = -1.0;
	/** The world's map colours painted once per world (C72: the minimap repaint cost 6-7 ms reading the terrain per
	 *  pixel). One texel per terrain height sample, seen-ness not applied; alpha holds the hill shade (0..255 = 0.6..1.3). */
	TArray<FColor> MapColourGrid;
	int32 MapGridNX = 0, MapGridNY = 0;
	float MapGridCell = 200.f;
	/** Half the terrain's width: row 0 lies at local Y = -MapGridHalfY */
	float MapGridHalfY = 0.f;
	/** Which terrain the grid was painted for (seed, level, trail seed: trails reshuffle each visit, and height data) */
	int32 MapGridSeed = 0, MapGridLevel = 0, MapGridTrailSeed = 0;
	/** The minimap disc's rim darkening and edge alpha per pixel (they depend only on the pixel), built once */
	TArray<FVector2f> MinimapRadial;
	const void* MapGridHeights = nullptr;
	/** Paints MapColourGrid if it is missing or for another terrain */
	void EnsureMapColourGrid(const FNagaraTerrain& T);
	/** The grid's colour at a terrain-local point (bilinear), its shade in Shade */
	FLinearColor GridColour(const FVector2D& L, float& Shade) const;
	void PaintMinimap(const ANagaraMapGenerator* Map, const FVector2D& Centre, float CmPerPixel);
	bool bFullMapWasOpen = false;
	/** Full map view: zoom (1 = the whole world fits), the point at its centre (terrain-local cm), the drag */
	float MapZoom = 1.f;
	FVector2D MapCentre = FVector2D::ZeroVector;
	FVector2D LastMouse = FVector2D::ZeroVector;
	bool bMapDragging = false;
	bool bMapMouseDown = false;
	/** Where the wheel is easing to, the cursor point it keeps still, and the point the view is gliding to (a picked shrine) */
	float MapZoomTarget = 1.f;
	FVector2D MapZoomAnchor = FVector2D::ZeroVector;
	FVector2D MapGlideTo = FVector2D::ZeroVector;
	bool bMapGliding = false;
	float MapPressTravel = 0.f;
	int32 MapRow = INDEX_NONE;   // the gamepad's row
	/** The player's own mark, set on the map; also on the compass and minimap. Clears on arrival. */
	FVector Waypoint = FVector::ZeroVector;
	bool bWaypoint = false;
	/** Quick slots answer a pick or a use with a short pop */
	float SlotPop[8] = {};
	int32 SlotSeen[8] = { -1, -1, -1, -1, -1, -1, -1, -1 };
	int32 SlotSelected = -1;

	UPROPERTY()
	TObjectPtr<UFont> RuntimeFont;

	/** Pixels per 1080p unit */
	float S = 1.f;
	float W = 1920.f;
	float H = 1080.f;
	float HudOpacityScale = 1.f;
	double Time = 0.0;

	// Normalized bar values so equipment changes never overflow a rail.
	float ShownHP = -1.f, GhostHP = -1.f, LastHP = -1.f;
	float ShownEnergy = -1.f, GhostEnergy = -1.f, LastEnergy = -1.f;
	float EnergyGlow = 0.f;
	bool bWasAstraReady = false;
	float HurtFlash = 0.f;
	float HealFlash = 0.f;

	// Breath bar
	float BreathAlpha = 0.f;

	// move list
	float MovesAlpha = 0.f;
	double FirstDrawTime = -1.0;

	// run minimap
	TWeakObjectPtr<ANagaraRunGenerator> Generator;
	TWeakObjectPtr<ANagaraMapGenerator> MapGenerator;
	TArray<TWeakObjectPtr<ANagaraSideMission>> Missions;
	double MissionsAt = -100.0;
	bool bLookedForGenerator = false;
	TSet<int32> VisitedRooms;
	int32 CurrentRoom = INDEX_NONE;
	bool bDevPinToggledOff = false;
	bool bDevPinDrawn = false;
	double LastDevPinLogTime = -10.0;
};
