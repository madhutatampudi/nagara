// NAGARA - the player's settings: the engine's own video settings plus the game's extra options, saved to
// Saved/Config/<Platform>/GameUserSettings.ini.
//
// Design: Docs/Design/2026-11-17-game-shell-ux-design.md §2 (all five tabs) and §6 (owner's answers: Q1-b frame rate
// 30 / 60 / 120 / Uncapped with 30 as the default, Q3-b difficulty presets, Q4-b this class in DefaultEngine.ini).
//
// Fail-closed:
//  - Everything read from the ini is clamped to its range; NaN or out-of-range values fall back to the default.
//  - A missing or older Nagara section resets only the Nagara fields (and puts the frame cap back to 30).
//  - If GameUserSettingsClassName has not been switched to this class, Get() returns null and callers keep
//    today's behaviour (30 FPS from the GameMode, engine audio at full volume). Nothing crashes.
//
// The UI only stores and applies settings. It never changes run or combat state (UI rule).

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/GameUserSettings.h"
#include "NagaraGameUserSettings.generated.h"

class UWorld;
class USoundMix;
class USoundClass;

/** Pure helpers, unit-tested in Tests/NagaraSettingsTests.cpp */
namespace NagaraSettingsMath
{
	/** Value clamped to [Min, Max]; NaN or infinite gives Default */
	float SanitizeFloat(float Value, float Min, float Max, float Default);
	/** Index inside [0, Num); otherwise Default */
	int32 SanitizeIndex(int32 Index, int32 Num, int32 Default);
	/** One step of a slider or list. Wrap is for lists; sliders clamp. */
	float StepValue(float Value, int32 Direction, float Step, float Min, float Max, bool bWrap);
	/** Brightness 0..100 to display gamma: 0 -> 1.6, 50 -> 2.2 (engine default), 100 -> 2.8 */
	float BrightnessToGamma(float Brightness);
	/** The four allowed caps are 30, 60, 120 and 0 (uncapped). Anything else falls back to 30. */
	float SnapFrameCap(float Fps);
	int32 FrameCapToIndex(float Fps);
	float IndexToFrameCap(int32 Index);
	/** Render resolution that goes with a quality preset: Low 67, Medium 77, High and Epic 100 (design §2.1) */
	float RenderScaleForPreset(int32 Level);
	/** Fog and light shafts level that goes with a preset: Low 0, Medium 1, High and Epic 2 */
	int32 FogForPreset(int32 Level);
	/** Menu and HUD text size: 100%, 125%, 150% */
	float TextScaleForIndex(int32 Index);
	/** True when any -Nagara* switch is on the command line (scripted checks and measurements). Those runs keep
	 *  today's fixed 30 FPS cap and render scale, so a player's saved 60 FPS never changes a check result. */
	bool IsMeasurementRun(const TCHAR* CommandLine);
	/** Display mode rows: 0 Fullscreen, 1 Windowed fullscreen, 2 Windowed (design §2.1 order) */
	int32 WindowModeToIndex(EWindowMode::Type Mode);
	EWindowMode::Type IndexToWindowMode(int32 Index);
}

/** Default values, shared by the settings class, the Settings screen's "changed" markers and Reset tab */
namespace NagaraDefaults
{
	constexpr float FrameCap = 30.f;
	constexpr int32 Preset = 2;           // High (design: "Detected at first launch, else High"; detection is later polish)
	constexpr int32 Fog = 2;
	constexpr int32 MotionBlur = 0;       // Off: it smears at 30 FPS
	constexpr float Brightness = 50.f;

	constexpr float VolMaster = 80.f, VolMusic = 70.f, VolEffects = 80.f, VolAmbience = 80.f, VolVoice = 90.f, VolInterface = 70.f;
	constexpr bool bMuteInBackground = true;

	constexpr float MouseSensitivity = 1.f, GamepadLookSpeed = 1.f, Vibration = 100.f;
	constexpr bool bInvertLookY = false;

	constexpr int32 Difficulty = 1;       // Normal. Story / Normal / Hard values are PROPOSED (owner Q3-b), tuned in playtest
	constexpr float CameraShake = 100.f, HudOpacity = 100.f, HudScale = 100.f;
	constexpr int32 ControlHints = 1;     // Always, Automatic, Never

	constexpr int32 SubtitleSize = 1;     // Small, Medium, Large, Extra large
	constexpr float SubtitleBackground = 60.f;
	constexpr int32 TextSize = 0;         // 100%
	constexpr int32 ColourBlindType = 0;  // Off, Protanopia, Deuteranopia, Tritanopia
	constexpr float ColourBlindStrength = 100.f;
	constexpr float DamageEdgeGlow = 100.f;
}

/** What the Graphics tab can change before Apply, so Discard can put it back */
struct FNagaraGraphicsSnapshot
{
	int32 Shadow = 2, GI = 2, ViewDistance = 2, Foliage = 2, Texture = 2, Effects = 2, PostProcess = 2, AntiAliasing = 2;
	float RenderScale = 100.f;
	int32 WindowMode = 0;
	FIntPoint Resolution = FIntPoint(1920, 1080);
	bool bVSync = false;
	float FrameCap = 30.f;
	int32 Fog = 2;
};

UCLASS(config=GameUserSettings, configdonotcheckdefaults)
class UNagaraGameUserSettings : public UGameUserSettings
{
	GENERATED_BODY()

public:

	/** The live settings object, or null when DefaultEngine.ini still names the engine's class (see INTEGRATION.md) */
	static UNagaraGameUserSettings* Get();

	// ---- UGameUserSettings
	virtual void SetToDefaults() override;
	virtual void LoadSettings(bool bForceReload = false) override;
	/** Sanitises first, so a bad value never reaches the ini */
	virtual void SaveSettings() override;

	/** Puts every Nagara field back to its default (engine video fields are untouched) */
	void ResetNagaraDefaults();
	/** Clamps every Nagara field (and the frame cap) into range. Called after load and before save. */
	void SanitizeNagara();

	/** Applies everything that is "Live" in the design: audio, look sensitivity, vibration, brightness, motion blur,
	 *  colour-blind filter, subtitles, background mute. Safe to call often; World may be null (skips world parts). */
	void ApplyRuntime(UWorld* World);
	/** Applies the staged Graphics tab (engine ApplySettings, which also saves) plus the fog level */
	void ApplyGraphics();

	FNagaraGraphicsSnapshot CaptureGraphics() const;
	void RestoreGraphics(const FNagaraGraphicsSnapshot& Snap);

	/** Render resolution in percent (50..100), read through the engine's resolution-scale info */
	float GetRenderScalePercent() const;
	void SetRenderScalePercent(float Percent);

	float GetTextScale() const { return NagaraSettingsMath::TextScaleForIndex(TextSizeIndex); }
	/** 0 when Reduce motion is on */
	float GetEffectiveCameraShake() const { return bReduceMotion ? 0.f : CameraShake / 100.f; }

	// ---------------- Graphics extras (engine fields cover the rest)
	UPROPERTY(config) int32 FogQuality = NagaraDefaults::Fog;
	UPROPERTY(config) int32 MotionBlurQuality = NagaraDefaults::MotionBlur;
	UPROPERTY(config) float Brightness = NagaraDefaults::Brightness;

	// ---------------- Audio (0..100)
	UPROPERTY(config) float VolumeMaster = NagaraDefaults::VolMaster;
	UPROPERTY(config) float VolumeMusic = NagaraDefaults::VolMusic;
	UPROPERTY(config) float VolumeEffects = NagaraDefaults::VolEffects;
	UPROPERTY(config) float VolumeAmbience = NagaraDefaults::VolAmbience;
	UPROPERTY(config) float VolumeVoice = NagaraDefaults::VolVoice;
	UPROPERTY(config) float VolumeInterface = NagaraDefaults::VolInterface;
	UPROPERTY(config) bool bMuteInBackground = NagaraDefaults::bMuteInBackground;

	// ---------------- Controls
	UPROPERTY(config) float MouseSensitivity = NagaraDefaults::MouseSensitivity;
	UPROPERTY(config) float GamepadLookSpeed = NagaraDefaults::GamepadLookSpeed;
	UPROPERTY(config) bool bInvertLookY = NagaraDefaults::bInvertLookY;
	UPROPERTY(config) float Vibration = NagaraDefaults::Vibration;

	// ---------------- Gameplay (stored now; the HUD / combat read them once hooked, see INTEGRATION.md)
	UPROPERTY(config) int32 Difficulty = NagaraDefaults::Difficulty;
	UPROPERTY(config) float CameraShake = NagaraDefaults::CameraShake;
	UPROPERTY(config) float HudOpacity = NagaraDefaults::HudOpacity;
	UPROPERTY(config) float HudScale = NagaraDefaults::HudScale;
	UPROPERTY(config) bool bShowMap = true;
	UPROPERTY(config) bool bShowObjective = true;
	UPROPERTY(config) bool bCombatText = true;
	UPROPERTY(config) bool bDamageNumbers = true;
	UPROPERTY(config) bool bMoveNames = true;
	/** Blood droplets and splats when a blow lands on an enemy (2026-11-30, ANagaraBloodBurst) */
	UPROPERTY(config) bool bBlood = true;
	UPROPERTY(config) int32 ControlHints = NagaraDefaults::ControlHints;

	// ---------------- Accessibility
	UPROPERTY(config) bool bSubtitles = true;
	UPROPERTY(config) int32 SubtitleSize = NagaraDefaults::SubtitleSize;
	UPROPERTY(config) float SubtitleBackground = NagaraDefaults::SubtitleBackground;
	UPROPERTY(config) bool bSpeakerNames = true;
	UPROPERTY(config) int32 TextSizeIndex = NagaraDefaults::TextSize;
	UPROPERTY(config) int32 ColourBlindType = NagaraDefaults::ColourBlindType;
	UPROPERTY(config) float ColourBlindStrength = NagaraDefaults::ColourBlindStrength;
	UPROPERTY(config) bool bReduceFlashing = false;
	UPROPERTY(config) bool bReduceMotion = false;
	UPROPERTY(config) float DamageEdgeGlow = NagaraDefaults::DamageEdgeGlow;
	UPROPERTY(config) bool bToggleSprint = false;
	UPROPERTY(config) bool bToggleBlock = false;

	/** Set by the later first-launch flow (safety notice, brightness, quick setup); unused by the title for now */
	UPROPERTY(config) bool bFirstLaunchDone = false;

	// ---------------- Asset paths (config, so they can move without a code change)
	/** Flat sound classes made by Tools/Python/ui_setup_assets.py. Master is the engine's default class so sounds
	 *  without a class still follow the master slider. The classes have no parent on purpose: each gets
	 *  Master x its own volume, so nothing is applied twice. */
	UPROPERTY(config) FSoftObjectPath SoundMixPath = FSoftObjectPath(TEXT("/Game/Audio/SCM_NagaraSettings.SCM_NagaraSettings"));
	UPROPERTY(config) FSoftObjectPath MasterClassPath = FSoftObjectPath(TEXT("/Engine/EngineSounds/Master.Master"));
	UPROPERTY(config) FSoftObjectPath MusicClassPath = FSoftObjectPath(TEXT("/Game/Audio/Classes/SC_Music.SC_Music"));
	UPROPERTY(config) FSoftObjectPath EffectsClassPath = FSoftObjectPath(TEXT("/Game/Audio/Classes/SC_Effects.SC_Effects"));
	UPROPERTY(config) FSoftObjectPath AmbienceClassPath = FSoftObjectPath(TEXT("/Game/Audio/Classes/SC_Ambience.SC_Ambience"));
	UPROPERTY(config) FSoftObjectPath VoiceClassPath = FSoftObjectPath(TEXT("/Game/Audio/Classes/SC_Voice.SC_Voice"));
	UPROPERTY(config) FSoftObjectPath InterfaceClassPath = FSoftObjectPath(TEXT("/Game/Audio/Classes/SC_Interface.SC_Interface"));

	/** Bump when a Nagara field's meaning changes; an older saved section is reset to defaults */
	static constexpr int32 CurrentNagaraVersion = 1;
	UPROPERTY(config) int32 NagaraSettingsVersion = 0;

private:

	void ApplyAudio(UWorld* World);
	void ApplyToPlayers(UWorld* World);
	void ApplyRenderExtras(bool bIncludeStaged);
	void ApplyAccessibility();

	TWeakObjectPtr<UWorld> MixPushedWorld;
	bool bWarnedAudio = false;

	/** Strong transient references keep dynamic sound mix / class overrides alive across OpenLevel GC (FAudioDevice does not trace SoundMixClassEffectOverrides) */
	UPROPERTY(Transient)
	TObjectPtr<USoundMix> CachedSoundMix;

	UPROPERTY(Transient)
	TArray<TObjectPtr<USoundClass>> CachedSoundClasses;
};
