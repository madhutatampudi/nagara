// NAGARA - Phase 1 automation tests: sprint logic, speed caps, zoom clamping, camera defaults, input asset wiring.
// Run: UnrealEditor-Cmd Nagara.uproject -ExecCmds="Automation RunTests Nagara" -TestExit="Automation Test Queue Empty" -nullrhi -unattended

#include "Misc/AutomationTest.h"
#include "NagaraMovementTuning.h"
#include "NagaraCharacter.h"
#include "GameFramework/SpringArmComponent.h"
#include "InputAction.h"
#include "UObject/UnrealType.h"

#if WITH_DEV_AUTOMATION_TESTS

namespace
{
	constexpr EAutomationTestFlags NagaraTestFlags = EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter;
	constexpr float Dt = 1.f / 60.f;

	/** Runs StepSprint for N frames at a constant tilt, returns the final sprint state */
	bool RunFrames(int32 Frames, bool bState, bool bHeld, bool bAuto, float Tilt, float& Timer, const FNagaraMovementTuning& T)
	{
		for (int32 i = 0; i < Frames; ++i)
		{
			bState = NagaraMovement::StepSprint(bState, bHeld, bAuto, Tilt, Dt, Timer, T);
		}
		return bState;
	}
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FNagaraSprintHeldTest, "Nagara.Movement.Sprint.HeldInput", NagaraTestFlags)
bool FNagaraSprintHeldTest::RunTest(const FString& Parameters)
{
	const FNagaraMovementTuning T;
	float Timer = 0.f;

	TestTrue(TEXT("Held sprint while moving sprints immediately"), NagaraMovement::StepSprint(false, true, false, 1.f, Dt, Timer, T));
	TestFalse(TEXT("Held sprint while standing still does not sprint"), NagaraMovement::StepSprint(true, true, false, 0.f, Dt, Timer, T));
	TestFalse(TEXT("Releasing sprint input stops sprint (no auto-sprint)"), NagaraMovement::StepSprint(true, false, false, 1.f, Dt, Timer, T));
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FNagaraSprintKeyboardNoAutoTest, "Nagara.Movement.Sprint.KeyboardNeverAutoSprints", NagaraTestFlags)
bool FNagaraSprintKeyboardNoAutoTest::RunTest(const FString& Parameters)
{
	const FNagaraMovementTuning T;
	float Timer = 0.f;

	// Keyboard WASD is always full tilt; with auto-sprint off it must never sprint by itself
	TestFalse(TEXT("5 s at full tilt without auto-sprint stays jogging"), RunFrames(300, false, false, false, 1.f, Timer, T));
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FNagaraSprintAutoTest, "Nagara.Movement.Sprint.TouchStickHold", NagaraTestFlags)
bool FNagaraSprintAutoTest::RunTest(const FString& Parameters)
{
	const FNagaraMovementTuning T; // 0.95 tilt threshold, 0.4 s hold, 0.6 stop threshold
	float Timer = 0.f;

	TestFalse(TEXT("Full tilt for 0.3 s: not yet sprinting"), RunFrames(18, false, false, true, 1.f, Timer, T));

	Timer = 0.f;
	TestTrue(TEXT("Full tilt for 0.5 s: sprinting"), RunFrames(30, false, false, true, 1.f, Timer, T));

	Timer = 0.f;
	TestFalse(TEXT("Partial tilt (0.8) never starts auto-sprint"), RunFrames(120, false, false, true, 0.8f, Timer, T));

	// Hysteresis: once sprinting, easing the stick to 0.7 keeps the sprint, dropping to 0.4 ends it
	Timer = 0.f;
	bool bState = RunFrames(30, false, false, true, 1.f, Timer, T);
	bState = NagaraMovement::StepSprint(bState, false, true, 0.7f, Dt, Timer, T);
	TestTrue(TEXT("Easing to 0.7 tilt keeps sprinting"), bState);
	bState = NagaraMovement::StepSprint(bState, false, true, 0.4f, Dt, Timer, T);
	TestFalse(TEXT("Dropping to 0.4 tilt ends sprint"), bState);

	// Releasing the stick resets the timer, so a quick re-push must wait the full hold time again
	NagaraMovement::StepSprint(false, false, true, 0.f, Dt, Timer, T);
	TestEqual(TEXT("Releasing the stick resets the hold timer"), Timer, 0.f);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FNagaraSpeedCapTest, "Nagara.Movement.SpeedCaps", NagaraTestFlags)
bool FNagaraSpeedCapTest::RunTest(const FString& Parameters)
{
	const FNagaraMovementTuning T;
	TestEqual(TEXT("Jog cap"), NagaraMovement::GetMaxSpeed(false, T), T.JogSpeed);
	TestEqual(TEXT("Sprint cap"), NagaraMovement::GetMaxSpeed(true, T), T.SprintSpeed);
	TestTrue(TEXT("Sprint is faster than jog"), T.SprintSpeed > T.JogSpeed);
	TestTrue(TEXT("Min analog speed is below jog (walk is possible)"), T.MinAnalogSpeed < T.JogSpeed);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FNagaraZoomClampTest, "Nagara.Camera.ZoomClamp", NagaraTestFlags)
bool FNagaraZoomClampTest::RunTest(const FString& Parameters)
{
	TestEqual(TEXT("Zoom in one step"), NagaraMovement::StepCameraDistance(350.f, 1.f, 40.f, 200.f, 550.f), 310.f);
	TestEqual(TEXT("Zoom out one step"), NagaraMovement::StepCameraDistance(350.f, -1.f, 40.f, 200.f, 550.f), 390.f);
	TestEqual(TEXT("Clamped at minimum"), NagaraMovement::StepCameraDistance(210.f, 5.f, 40.f, 200.f, 550.f), 200.f);
	TestEqual(TEXT("Clamped at maximum"), NagaraMovement::StepCameraDistance(540.f, -5.f, 40.f, 200.f, 550.f), 550.f);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FNagaraCameraDefaultsTest, "Nagara.Camera.NativeDefaults", NagaraTestFlags)
bool FNagaraCameraDefaultsTest::RunTest(const FString& Parameters)
{
	const ANagaraCharacter* CDO = GetDefault<ANagaraCharacter>();
	const USpringArmComponent* Boom = CDO ? CDO->GetCameraBoom() : nullptr;
	if (!TestNotNull(TEXT("Character CDO has a camera boom"), Boom))
	{
		return false;
	}
	TestTrue(TEXT("Wall collision enabled"), Boom->bDoCollisionTest);
	TestTrue(TEXT("Positional camera lag enabled"), Boom->bEnableCameraLag);
	TestFalse(TEXT("No rotation lag (responsive touch look)"), Boom->bEnableCameraRotationLag);
	TestTrue(TEXT("Camera raised above the character"), Boom->SocketOffset.Z > 0.f);
	TestTrue(TEXT("Boom follows control rotation"), Boom->bUsePawnControlRotation);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FNagaraInputWiringTest, "Nagara.Input.PlayerBlueprintWiring", NagaraTestFlags)
bool FNagaraInputWiringTest::RunTest(const FString& Parameters)
{
	UClass* BPClass = LoadClass<ANagaraCharacter>(nullptr, TEXT("/Game/ThirdPerson/Blueprints/BP_ThirdPersonCharacter.BP_ThirdPersonCharacter_C"));
	if (!TestNotNull(TEXT("BP_ThirdPersonCharacter loads and derives from ANagaraCharacter"), BPClass))
	{
		return false;
	}

	const UObject* BPDefaults = BPClass->GetDefaultObject();
	for (const TCHAR* PropName : { TEXT("MoveAction"), TEXT("LookAction"), TEXT("MouseLookAction"), TEXT("JumpAction"), TEXT("SprintAction"), TEXT("ZoomAction") })
	{
		const FObjectProperty* Prop = FindFProperty<FObjectProperty>(ANagaraCharacter::StaticClass(), PropName);
		if (!TestNotNull(FString::Printf(TEXT("Property %s exists"), PropName), Prop))
		{
			continue;
		}
		const UObject* Value = Prop->GetObjectPropertyValue_InContainer(BPDefaults);
		TestNotNull(FString::Printf(TEXT("%s is assigned on BP_ThirdPersonCharacter"), PropName), Value);
	}
	return true;
}

#endif // WITH_DEV_AUTOMATION_TESTS
