// NAGARA - settings automation tests: ranges, fail-closed fallbacks, frame-cap choices, presets, check-mode detection.
// Also Nagara.UI.* (menu style and title defaults).
// Run: UnrealEditor-Cmd Nagara.uproject -ExecCmds="Automation RunTests Nagara.Settings+Nagara.UI" -TestExit="Automation Test Queue Empty" -nullrhi -unattended

#include "Misc/AutomationTest.h"
#include <limits>
#include "UI/NagaraGameUserSettings.h"
#include "UI/NagaraUIStyle.h"
#include "UI/NagaraTitleScreen.h"

#if WITH_DEV_AUTOMATION_TESTS

namespace
{
	constexpr EAutomationTestFlags NagaraSettingsTestFlags = EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FNagaraSettingsSanitizeTest, "Nagara.Settings.Sanitize", NagaraSettingsTestFlags)
bool FNagaraSettingsSanitizeTest::RunTest(const FString& Parameters)
{
	using namespace NagaraSettingsMath;
	TestEqual(TEXT("In range stays"), SanitizeFloat(40.f, 0.f, 100.f, 80.f), 40.f);
	TestEqual(TEXT("Above max clamps"), SanitizeFloat(250.f, 0.f, 100.f, 80.f), 100.f);
	TestEqual(TEXT("Below min clamps"), SanitizeFloat(-5.f, 0.f, 100.f, 80.f), 0.f);
	TestEqual(TEXT("NaN falls back to default"), SanitizeFloat(std::numeric_limits<float>::quiet_NaN(), 0.f, 100.f, 80.f), 80.f);
	TestEqual(TEXT("Infinity falls back to default"), SanitizeFloat(std::numeric_limits<float>::infinity(), 0.f, 100.f, 80.f), 80.f);
	TestEqual(TEXT("Valid index stays"), SanitizeIndex(2, 4, 0), 2);
	TestEqual(TEXT("Negative index falls back"), SanitizeIndex(-1, 4, 1), 1);
	TestEqual(TEXT("Index past the end falls back"), SanitizeIndex(4, 4, 1), 1);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FNagaraSettingsFrameCapTest, "Nagara.Settings.FrameCap", NagaraSettingsTestFlags)
bool FNagaraSettingsFrameCapTest::RunTest(const FString& Parameters)
{
	using namespace NagaraSettingsMath;
	// owner decision 2026-11-17 (Q1-b): 30 default; 30 / 60 / 120 / uncapped (0) allowed; anything else -> 30
	TestEqual(TEXT("30 stays"), SnapFrameCap(30.f), 30.f);
	TestEqual(TEXT("60 stays"), SnapFrameCap(60.f), 60.f);
	TestEqual(TEXT("120 stays"), SnapFrameCap(120.f), 120.f);
	TestEqual(TEXT("0 (uncapped) stays"), SnapFrameCap(0.f), 0.f);
	TestEqual(TEXT("144 falls back to 30"), SnapFrameCap(144.f), 30.f);
	TestEqual(TEXT("NaN falls back to 30"), SnapFrameCap(NAN), 30.f);
	for (int32 i = 0; i < 4; ++i)
	{
		TestEqual(*FString::Printf(TEXT("Index %d round-trips"), i), FrameCapToIndex(IndexToFrameCap(i)), i);
	}
	TestEqual(TEXT("Unknown index means 30"), IndexToFrameCap(9), 30.f);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FNagaraSettingsStepTest, "Nagara.Settings.Step", NagaraSettingsTestFlags)
bool FNagaraSettingsStepTest::RunTest(const FString& Parameters)
{
	using namespace NagaraSettingsMath;
	TestEqual(TEXT("Slider steps up"), StepValue(80.f, +1, 5.f, 0.f, 100.f, false), 85.f);
	TestEqual(TEXT("Slider clamps at max"), StepValue(100.f, +1, 5.f, 0.f, 100.f, false), 100.f);
	TestEqual(TEXT("Slider clamps at min"), StepValue(0.f, -1, 5.f, 0.f, 100.f, false), 0.f);
	TestTrue(TEXT("Fractional steps do not drift"), FMath::IsNearlyEqual(StepValue(StepValue(StepValue(1.f, +1, 0.1f, 0.1f, 3.f, false), +1, 0.1f, 0.1f, 3.f, false), +1, 0.1f, 0.1f, 3.f, false), 1.3f, 0.0001f));
	TestEqual(TEXT("List wraps past the end"), StepValue(3.f, +1, 1.f, 0.f, 3.f, true), 0.f);
	TestEqual(TEXT("List wraps before the start"), StepValue(0.f, -1, 1.f, 0.f, 3.f, true), 3.f);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FNagaraSettingsPresetTest, "Nagara.Settings.Presets", NagaraSettingsTestFlags)
bool FNagaraSettingsPresetTest::RunTest(const FString& Parameters)
{
	using namespace NagaraSettingsMath;
	// design sec. 2.1: render resolution Low 67, Medium 77, High/Epic 100; fog Low = height fog only
	TestEqual(TEXT("Low render scale"), RenderScaleForPreset(0), 67.f);
	TestEqual(TEXT("Medium render scale"), RenderScaleForPreset(1), 77.f);
	TestEqual(TEXT("High render scale"), RenderScaleForPreset(2), 100.f);
	TestEqual(TEXT("Epic render scale"), RenderScaleForPreset(3), 100.f);
	TestEqual(TEXT("Low fog"), FogForPreset(0), 0);
	TestEqual(TEXT("Epic fog capped at High"), FogForPreset(3), 2);
	TestEqual(TEXT("Brightness 50 is the engine's 2.2 gamma"), BrightnessToGamma(50.f), 2.2f);
	TestEqual(TEXT("Brightness clamps"), BrightnessToGamma(500.f), 2.8f);
	TestEqual(TEXT("Text 150%"), TextScaleForIndex(2), 1.5f);
	TestEqual(TEXT("Bad text index is 100%"), TextScaleForIndex(7), 1.f);
	TestEqual(TEXT("Window mode round-trip"), WindowModeToIndex(IndexToWindowMode(2)), 2);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FNagaraSettingsCheckModeTest, "Nagara.Settings.CheckMode", NagaraSettingsTestFlags)
bool FNagaraSettingsCheckModeTest::RunTest(const FString& Parameters)
{
	using namespace NagaraSettingsMath;
	// scripted checks and measurements keep the fixed 30 FPS cap
	TestTrue(TEXT("-NagaraMapCheck is a measurement run"), IsMeasurementRun(TEXT("\"D:/AI/Game/Nagara/Nagara.uproject\" /Game/Maps/Lvl_ForestWorld -game -NagaraMapCheck")));
	TestTrue(TEXT("-NagaraFrameCap=0 is a measurement run"), IsMeasurementRun(TEXT("-game -NagaraFrameCap=0")));
	TestFalse(TEXT("A plain launch is not"), IsMeasurementRun(TEXT("\"D:\\AI\\Game\\Nagara\\Nagara.uproject\" -game -windowed")));
	TestFalse(TEXT("Null command line is not"), IsMeasurementRun(nullptr));
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FNagaraUIStyleTest, "Nagara.UI.Style", NagaraSettingsTestFlags)
bool FNagaraUIStyleTest::RunTest(const FString& Parameters)
{
	// owner decision 2026-11-17: focus is emerald (green dominant), resting chrome is gold (red over blue)
	const FLinearColor Focus = NagaraUI::FocusText();
	TestTrue(TEXT("Focus text is emerald"), Focus.G > Focus.R && Focus.G > Focus.B);
	const FLinearColor Glow = NagaraUI::FocusGlow();
	TestTrue(TEXT("Focus glow is emerald"), Glow.G > Glow.R && Glow.G > Glow.B);
	TestTrue(TEXT("Gold stays gold"), NagaraUI::Gold().R > NagaraUI::Gold().B);
	TestTrue(TEXT("Mote cap is small"), NagaraUI::MaxMotes() > 0 && NagaraUI::MaxMotes() <= 24);
	TestEqual(TEXT("Ease starts at 0"), NagaraUI::EaseOutCubic(0.f), 0.f);
	TestEqual(TEXT("Ease ends at 1"), NagaraUI::EaseOutCubic(1.f), 1.f);
	TestEqual(TEXT("Ease clamps"), NagaraUI::EaseOutCubic(2.f), 1.f);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FNagaraUITitleDefaultsTest, "Nagara.UI.TitleDefaults", NagaraSettingsTestFlags)
bool FNagaraUITitleDefaultsTest::RunTest(const FString& Parameters)
{
	// owner decision 2026-11-17: New Run opens Lvl_ForestWorldV2 (DefaultGame.ini may override; the CDO reads it)
	const UNagaraTitleScreen* Title = GetDefault<UNagaraTitleScreen>();
	TestTrue(TEXT("Title CDO exists"), Title != nullptr);
	if (Title)
	{
		TestEqual(TEXT("New Run map"), Title->NewRunMap, FString(TEXT("/Game/Maps/Lvl_ForestWorldV2")));
	}
	TestEqual(TEXT("High preset renders at 100%"), NagaraSettingsMath::RenderScaleForPreset(2), 100.f);
	TestEqual(TEXT("Epic preset renders at 100%"), NagaraSettingsMath::RenderScaleForPreset(3), 100.f);
	return true;
}

#endif // WITH_DEV_AUTOMATION_TESTS
