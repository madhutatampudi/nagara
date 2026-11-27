// NAGARA - the player's settings. See the header for the design source and the fail-closed rules.

#include "NagaraGameUserSettings.h"
#include "NagaraUIStyle.h"
#include "Nagara.h"
#include "Engine/Engine.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "GameFramework/Pawn.h"
#include "GameFramework/PlayerController.h"
#include "Kismet/GameplayStatics.h"
#include "Sound/SoundClass.h"
#include "Sound/SoundMix.h"
#include "Blueprint/WidgetBlueprintLibrary.h"
#include "HAL/IConsoleManager.h"
#include "Misc/App.h"
#include "UObject/UnrealType.h"

// ======================================================================== pure helpers

namespace NagaraSettingsMath
{
	float SanitizeFloat(float Value, float Min, float Max, float Default)
	{
		if (!FMath::IsFinite(Value))
		{
			return Default;
		}
		return FMath::Clamp(Value, Min, Max);
	}

	int32 SanitizeIndex(int32 Index, int32 Num, int32 Default)
	{
		return (Num > 0 && Index >= 0 && Index < Num) ? Index : Default;
	}

	float StepValue(float Value, int32 Direction, float Step, float Min, float Max, bool bWrap)
	{
		if (!FMath::IsFinite(Value)) { Value = Min; }
		const float Next = Value + FMath::Sign(static_cast<float>(Direction)) * FMath::Abs(Step);
		if (bWrap)
		{
			if (Next > Max + KINDA_SMALL_NUMBER) { return Min; }
			if (Next < Min - KINDA_SMALL_NUMBER) { return Max; }
			return Next;
		}
		// sliders: snap to the step grid so 1.00 + 0.10 x 3 does not drift to 1.2999
		const float Snapped = Min + FMath::RoundToFloat((Next - Min) / FMath::Max(FMath::Abs(Step), KINDA_SMALL_NUMBER)) * FMath::Abs(Step);
		return FMath::Clamp(Snapped, Min, Max);
	}

	float BrightnessToGamma(float Brightness)
	{
		const float B = SanitizeFloat(Brightness, 0.f, 100.f, 50.f);
		return 1.6f + (B / 100.f) * 1.2f;
	}

	float SnapFrameCap(float Fps)
	{
		if (!FMath::IsFinite(Fps)) { return 30.f; }
		const float Allowed[] = { 30.f, 60.f, 120.f, 0.f };
		for (float A : Allowed)
		{
			if (FMath::IsNearlyEqual(Fps, A, 0.5f)) { return A; }
		}
		return 30.f;
	}

	int32 FrameCapToIndex(float Fps)
	{
		const float Cap = SnapFrameCap(Fps);
		if (Cap == 60.f) { return 1; }
		if (Cap == 120.f) { return 2; }
		if (Cap == 0.f) { return 3; }
		return 0;
	}

	float IndexToFrameCap(int32 Index)
	{
		switch (Index)
		{
		case 1: return 60.f;
		case 2: return 120.f;
		case 3: return 0.f;
		default: return 30.f;
		}
	}

	float RenderScaleForPreset(int32 Level)
	{
		switch (Level)
		{
		case 0: return 67.f;
		case 1: return 77.f;
		default: return 100.f;
		}
	}

	int32 FogForPreset(int32 Level)
	{
		return FMath::Clamp(Level, 0, 2);
	}

	float TextScaleForIndex(int32 Index)
	{
		switch (Index)
		{
		case 1: return 1.25f;
		case 2: return 1.5f;
		default: return 1.f;
		}
	}

	bool IsMeasurementRun(const TCHAR* CommandLine)
	{
		return CommandLine != nullptr && FCString::Strifind(CommandLine, TEXT("-Nagara")) != nullptr;
	}

	int32 WindowModeToIndex(EWindowMode::Type Mode)
	{
		switch (Mode)
		{
		case EWindowMode::WindowedFullscreen: return 1;
		case EWindowMode::Windowed: return 2;
		default: return 0;
		}
	}

	EWindowMode::Type IndexToWindowMode(int32 Index)
	{
		switch (Index)
		{
		case 1: return EWindowMode::WindowedFullscreen;
		case 2: return EWindowMode::Windowed;
		default: return EWindowMode::Fullscreen;
		}
	}
}

// ======================================================================== small reflection helpers
// Look sensitivity and invert live on ANagaraCharacter as editable properties. Setting them by name keeps this
// staging code out of NagaraCharacter.{h,cpp} (reserved for the hero build). A missing property is logged, not fatal.

namespace
{
	bool SetFloatProp(UObject* Obj, const TCHAR* Name, float Value)
	{
		if (!Obj) { return false; }
		if (FFloatProperty* P = CastField<FFloatProperty>(Obj->GetClass()->FindPropertyByName(FName(Name))))
		{
			P->SetPropertyValue_InContainer(Obj, Value);
			return true;
		}
		return false;
	}

	bool SetBoolProp(UObject* Obj, const TCHAR* Name, bool bValue)
	{
		if (!Obj) { return false; }
		if (FBoolProperty* P = CastField<FBoolProperty>(Obj->GetClass()->FindPropertyByName(FName(Name))))
		{
			P->SetPropertyValue_InContainer(Obj, bValue);
			return true;
		}
		return false;
	}

	void SetCVarInt(const TCHAR* Name, int32 Value)
	{
		if (IConsoleVariable* Var = IConsoleManager::Get().FindConsoleVariable(Name))
		{
			Var->Set(Value, ECVF_SetByGameSetting);
		}
	}

}

// ======================================================================== settings object

UNagaraGameUserSettings* UNagaraGameUserSettings::Get()
{
	return GEngine ? Cast<UNagaraGameUserSettings>(GEngine->GetGameUserSettings()) : nullptr;
}

void UNagaraGameUserSettings::SetToDefaults()
{
	Super::SetToDefaults();
	ResetNagaraDefaults();
	SetFrameRateLimit(NagaraDefaults::FrameCap);
	SetOverallScalabilityLevel(NagaraDefaults::Preset);
	SetResolutionScaleValueEx(NagaraSettingsMath::RenderScaleForPreset(NagaraDefaults::Preset));
}

void UNagaraGameUserSettings::LoadSettings(bool bForceReload)
{
	Super::LoadSettings(bForceReload);
	if (NagaraSettingsVersion != CurrentNagaraVersion)
	{
		// first run with this class, or an older layout: Nagara fields to defaults, frame cap back to 30.
		// The engine's own video fields (resolution, window mode, quality) are kept as the player left them.
		UE_LOG(LogNagara, Display, TEXT("NAGARA_UI settings section v%d -> v%d: Nagara options reset to defaults"), NagaraSettingsVersion, CurrentNagaraVersion);
		ResetNagaraDefaults();
		SetFrameRateLimit(NagaraDefaults::FrameCap);
		NagaraSettingsVersion = CurrentNagaraVersion;
	}
	SanitizeNagara();
}

void UNagaraGameUserSettings::SaveSettings()
{
	SanitizeNagara();
	Super::SaveSettings();
}

void UNagaraGameUserSettings::ResetNagaraDefaults()
{
	FogQuality = NagaraDefaults::Fog;
	MotionBlurQuality = NagaraDefaults::MotionBlur;
	Brightness = NagaraDefaults::Brightness;

	VolumeMaster = NagaraDefaults::VolMaster;
	VolumeMusic = NagaraDefaults::VolMusic;
	VolumeEffects = NagaraDefaults::VolEffects;
	VolumeAmbience = NagaraDefaults::VolAmbience;
	VolumeVoice = NagaraDefaults::VolVoice;
	VolumeInterface = NagaraDefaults::VolInterface;
	bMuteInBackground = NagaraDefaults::bMuteInBackground;

	MouseSensitivity = NagaraDefaults::MouseSensitivity;
	GamepadLookSpeed = NagaraDefaults::GamepadLookSpeed;
	bInvertLookY = NagaraDefaults::bInvertLookY;
	Vibration = NagaraDefaults::Vibration;

	Difficulty = NagaraDefaults::Difficulty;
	CameraShake = NagaraDefaults::CameraShake;
	HudOpacity = NagaraDefaults::HudOpacity;
	HudScale = NagaraDefaults::HudScale;
	bShowMap = bShowObjective = bCombatText = bDamageNumbers = bMoveNames = true;
	ControlHints = NagaraDefaults::ControlHints;

	bSubtitles = true;
	SubtitleSize = NagaraDefaults::SubtitleSize;
	SubtitleBackground = NagaraDefaults::SubtitleBackground;
	bSpeakerNames = true;
	TextSizeIndex = NagaraDefaults::TextSize;
	ColourBlindType = NagaraDefaults::ColourBlindType;
	ColourBlindStrength = NagaraDefaults::ColourBlindStrength;
	bReduceFlashing = false;
	bReduceMotion = false;
	DamageEdgeGlow = NagaraDefaults::DamageEdgeGlow;
	bToggleSprint = false;
	bToggleBlock = false;
}

void UNagaraGameUserSettings::SanitizeNagara()
{
	using namespace NagaraSettingsMath;
	FogQuality = SanitizeIndex(FogQuality, 3, NagaraDefaults::Fog);
	MotionBlurQuality = SanitizeIndex(MotionBlurQuality, 3, NagaraDefaults::MotionBlur);
	Brightness = SanitizeFloat(Brightness, 0.f, 100.f, NagaraDefaults::Brightness);

	VolumeMaster = SanitizeFloat(VolumeMaster, 0.f, 100.f, NagaraDefaults::VolMaster);
	VolumeMusic = SanitizeFloat(VolumeMusic, 0.f, 100.f, NagaraDefaults::VolMusic);
	VolumeEffects = SanitizeFloat(VolumeEffects, 0.f, 100.f, NagaraDefaults::VolEffects);
	VolumeAmbience = SanitizeFloat(VolumeAmbience, 0.f, 100.f, NagaraDefaults::VolAmbience);
	VolumeVoice = SanitizeFloat(VolumeVoice, 0.f, 100.f, NagaraDefaults::VolVoice);
	VolumeInterface = SanitizeFloat(VolumeInterface, 0.f, 100.f, NagaraDefaults::VolInterface);

	MouseSensitivity = SanitizeFloat(MouseSensitivity, 0.1f, 3.f, NagaraDefaults::MouseSensitivity);
	GamepadLookSpeed = SanitizeFloat(GamepadLookSpeed, 0.1f, 3.f, NagaraDefaults::GamepadLookSpeed);
	Vibration = SanitizeFloat(Vibration, 0.f, 100.f, NagaraDefaults::Vibration);

	Difficulty = SanitizeIndex(Difficulty, 3, NagaraDefaults::Difficulty);
	CameraShake = SanitizeFloat(CameraShake, 0.f, 100.f, NagaraDefaults::CameraShake);
	HudOpacity = SanitizeFloat(HudOpacity, 25.f, 100.f, NagaraDefaults::HudOpacity);
	HudScale = SanitizeFloat(HudScale, 75.f, 125.f, NagaraDefaults::HudScale);
	ControlHints = SanitizeIndex(ControlHints, 3, NagaraDefaults::ControlHints);

	SubtitleSize = SanitizeIndex(SubtitleSize, 4, NagaraDefaults::SubtitleSize);
	SubtitleBackground = SanitizeFloat(SubtitleBackground, 0.f, 100.f, NagaraDefaults::SubtitleBackground);
	TextSizeIndex = SanitizeIndex(TextSizeIndex, 3, NagaraDefaults::TextSize);
	ColourBlindType = SanitizeIndex(ColourBlindType, 4, NagaraDefaults::ColourBlindType);
	ColourBlindStrength = SanitizeFloat(ColourBlindStrength, 0.f, 100.f, NagaraDefaults::ColourBlindStrength);
	DamageEdgeGlow = SanitizeFloat(DamageEdgeGlow, 0.f, 150.f, NagaraDefaults::DamageEdgeGlow);

	SetFrameRateLimit(SnapFrameCap(GetFrameRateLimit()));
}

// ---------------------------------------------------------------- apply

void UNagaraGameUserSettings::ApplyRuntime(UWorld* World)
{
	SanitizeNagara();
	ApplyRenderExtras(false);
	ApplyAccessibility();
	// mobile always mutes in the background (design §2.2); PC follows the option
	FApp::SetUnfocusedVolumeMultiplier((bMuteInBackground || !NagaraUI::IsDesktop()) ? 0.f : 1.f);
	if (World)
	{
		ApplyAudio(World);
		ApplyToPlayers(World);
	}
}

void UNagaraGameUserSettings::ApplyGraphics()
{
	SanitizeNagara();
	ApplyRenderExtras(true);
	ApplySettings(false);
	SaveSettings();
	UE_LOG(LogNagara, Display, TEXT("NAGARA_UI graphics applied: preset %d, %dx%d mode %d, cap %.0f, vsync %d, render %.0f%%, fog %d"),
		GetOverallScalabilityLevel(), GetScreenResolution().X, GetScreenResolution().Y, static_cast<int32>(GetFullscreenMode()),
		GetFrameRateLimit(), IsVSyncEnabled() ? 1 : 0, GetRenderScalePercent(), FogQuality);
}

void UNagaraGameUserSettings::ApplyRenderExtras(bool bIncludeStaged)
{
	if (GEngine)
	{
		GEngine->DisplayGamma = NagaraSettingsMath::BrightnessToGamma(Brightness);
	}
	// Motion blur is "Live" in the design; Reduce motion forces it off
	const int32 Blur = bReduceMotion ? 0 : MotionBlurQuality;
	SetCVarInt(TEXT("r.MotionBlurQuality"), Blur == 0 ? 0 : (Blur == 1 ? 2 : 4));
	if (bIncludeStaged)
	{
		// Fog and light shafts: Low = height fog only (no volumetric fog), Medium = coarse grid, High = engine default grid
		SetCVarInt(TEXT("r.VolumetricFog"), FogQuality > 0 ? 1 : 0);
		if (FogQuality > 0)
		{
			SetCVarInt(TEXT("r.VolumetricFog.GridPixelSize"), FogQuality == 1 ? 16 : 8);
		}
	}
}

void UNagaraGameUserSettings::ApplyAccessibility()
{
	UGameplayStatics::SetSubtitlesEnabled(bSubtitles);

	// The engine's colour vision deficiency filter. Correction mode (daltonise) so emerald (player / Astra) and
	// red (enemy telegraphs) stay apart for the chosen type. Severity is 0..10 in the engine.
	EColorVisionDeficiency Type = EColorVisionDeficiency::NormalVision;
	switch (ColourBlindType)
	{
	case 1: Type = EColorVisionDeficiency::Protanope; break;
	case 2: Type = EColorVisionDeficiency::Deuteranope; break;
	case 3: Type = EColorVisionDeficiency::Tritanope; break;
	default: break;
	}
	const float Severity = (Type == EColorVisionDeficiency::NormalVision) ? 0.f : ColourBlindStrength / 10.f;
	UWidgetBlueprintLibrary::SetColorVisionDeficiencyType(Type, Severity, /*CorrectDeficiency*/ true, /*ShowCorrectionWithDeficiency*/ false);
}

void UNagaraGameUserSettings::ApplyAudio(UWorld* World)
{
	USoundMix* Mix = Cast<USoundMix>(SoundMixPath.TryLoad());
	USoundClass* Master = Cast<USoundClass>(MasterClassPath.TryLoad());
	if (!Mix || !Master)
	{
		if (!bWarnedAudio)
		{
			// fail-closed: sound stays at the engine's full volume rather than guessing
			UE_LOG(LogNagara, Warning, TEXT("NAGARA_UI audio settings not applied: sound mix or master class missing (%s, %s). Run Tools/Python/ui_setup_assets.py."),
				*SoundMixPath.ToString(), *MasterClassPath.ToString());
			bWarnedAudio = true;
		}
		return;
	}

	CachedSoundMix = Mix;
	CachedSoundClasses.Reset();
	CachedSoundClasses.AddUnique(Master);

	const float M = VolumeMaster / 100.f;
	auto Override = [&](const FSoftObjectPath& Path, float Volume)
	{
		if (USoundClass* Class = Cast<USoundClass>(Path.TryLoad()))
		{
			CachedSoundClasses.AddUnique(Class);
			UGameplayStatics::SetSoundMixClassOverride(World, Mix, Class, Volume, 1.f, 0.f, /*bApplyToChildren*/ false);
		}
	};
	Override(MasterClassPath, M);
	Override(MusicClassPath, M * VolumeMusic / 100.f);
	Override(EffectsClassPath, M * VolumeEffects / 100.f);
	Override(AmbienceClassPath, M * VolumeAmbience / 100.f);
	Override(VoiceClassPath, M * VolumeVoice / 100.f);
	Override(InterfaceClassPath, M * VolumeInterface / 100.f);

	if (MixPushedWorld.Get() != World)
	{
		UGameplayStatics::PushSoundMixModifier(World, Mix);
		MixPushedWorld = World;
	}
}

void UNagaraGameUserSettings::ApplyToPlayers(UWorld* World)
{
	for (FConstPlayerControllerIterator It = World->GetPlayerControllerIterator(); It; ++It)
	{
		APlayerController* PC = It->Get();
		if (!PC || !PC->IsLocalController())
		{
			continue;
		}
		// vibration (APlayerController fields, set by name to stay version-tolerant)
		SetBoolProp(PC, TEXT("bForceFeedbackEnabled"), Vibration > 0.f);
		SetFloatProp(PC, TEXT("ForceFeedbackScale"), Vibration / 100.f);

		// look: ANagaraCharacter::MouseLookSensitivity / GamepadLookSensitivity / bInvertLookY
		if (APawn* Pawn = PC->GetPawn())
		{
			const bool bA = SetFloatProp(Pawn, TEXT("MouseLookSensitivity"), MouseSensitivity);
			const bool bB = SetFloatProp(Pawn, TEXT("GamepadLookSensitivity"), GamepadLookSpeed);
			const bool bC = SetBoolProp(Pawn, TEXT("bInvertLookY"), bInvertLookY);
			if (!(bA && bB && bC))
			{
				UE_LOG(LogNagara, Verbose, TEXT("NAGARA_UI look settings: pawn %s lacks some look properties"), *Pawn->GetName());
			}
		}
	}
}

// ---------------------------------------------------------------- graphics snapshot

float UNagaraGameUserSettings::GetRenderScalePercent() const
{
	float Normalized = 1.f, Value = 100.f, Min = 0.f, Max = 100.f;
	GetResolutionScaleInformationEx(Normalized, Value, Min, Max);
	return Value;
}

void UNagaraGameUserSettings::SetRenderScalePercent(float Percent)
{
	SetResolutionScaleValueEx(NagaraSettingsMath::SanitizeFloat(Percent, 50.f, 100.f, 100.f));
}

FNagaraGraphicsSnapshot UNagaraGameUserSettings::CaptureGraphics() const
{
	FNagaraGraphicsSnapshot S;
	S.Shadow = GetShadowQuality();
	S.GI = GetGlobalIlluminationQuality();
	S.ViewDistance = GetViewDistanceQuality();
	S.Foliage = GetFoliageQuality();
	S.Texture = GetTextureQuality();
	S.Effects = GetVisualEffectQuality();
	S.PostProcess = GetPostProcessingQuality();
	S.AntiAliasing = GetAntiAliasingQuality();
	S.RenderScale = GetRenderScalePercent();
	S.WindowMode = NagaraSettingsMath::WindowModeToIndex(GetFullscreenMode());
	S.Resolution = GetScreenResolution();
	S.bVSync = IsVSyncEnabled();
	S.FrameCap = GetFrameRateLimit();
	S.Fog = FogQuality;
	return S;
}

void UNagaraGameUserSettings::RestoreGraphics(const FNagaraGraphicsSnapshot& S)
{
	SetShadowQuality(S.Shadow);
	SetGlobalIlluminationQuality(S.GI);
	SetViewDistanceQuality(S.ViewDistance);
	SetFoliageQuality(S.Foliage);
	SetTextureQuality(S.Texture);
	SetVisualEffectQuality(S.Effects);
	SetPostProcessingQuality(S.PostProcess);
	SetAntiAliasingQuality(S.AntiAliasing);
	SetRenderScalePercent(S.RenderScale);
	SetFullscreenMode(NagaraSettingsMath::IndexToWindowMode(S.WindowMode));
	SetScreenResolution(S.Resolution);
	SetVSyncEnabled(S.bVSync);
	SetFrameRateLimit(S.FrameCap);
	FogQuality = S.Fog;
}
