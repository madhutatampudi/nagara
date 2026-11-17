// NAGARA - Astra automation tests: the four Astras' pure rules (energy, cooldowns, levels, cone, barrier, side
// knock, smooth motion, strike timing, feel envelopes), default tuning, and the asset wiring done by phase6_astras.py.

#include "Misc/AutomationTest.h"
#include "NagaraAstraTypes.h"
#include "NagaraAstraEffect.h"
#include "NagaraCharacter.h"
#include "NagaraCombatComponent.h"
#include "Animation/AnimSequenceBase.h"
#include "Engine/Blueprint.h"
#include "InputAction.h"
#include "UObject/UnrealType.h"

#if WITH_DEV_AUTOMATION_TESTS

namespace
{
	constexpr EAutomationTestFlags NagaraAstraTestFlags = EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter;

	const FNagaraAstraSpec* FindSpec(const TArray<FNagaraAstraSpec>& Specs, ENagaraAstraType Type)
	{
		return Specs.FindByPredicate([Type](const FNagaraAstraSpec& S) { return S.Type == Type; });
	}
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FNagaraAstraEnergyTest, "Nagara.Astra.Rules.EnergyAndCooldown", NagaraAstraTestFlags)
bool FNagaraAstraEnergyTest::RunTest(const FString&)
{
	// cast needs both: cooldown over and enough energy
	TestTrue(TEXT("ready + energy"), NagaraAstra::CanCast(30.f, 30.f, 10.0, 10.0));
	TestFalse(TEXT("cooldown blocks"), NagaraAstra::CanCast(100.f, 30.f, 9.9, 10.0));
	TestFalse(TEXT("energy blocks"), NagaraAstra::CanCast(29.f, 30.f, 20.0, 10.0));

	// energy clamps to [0, max]
	TestEqual(TEXT("add"), NagaraAstra::AddEnergy(50.f, 15.f, 100.f), 65.f);
	TestEqual(TEXT("clamp max"), NagaraAstra::AddEnergy(95.f, 15.f, 100.f), 100.f);
	TestEqual(TEXT("clamp zero"), NagaraAstra::AddEnergy(10.f, -30.f, 100.f), 0.f);

	// cooldown fraction 1 -> 0
	TestEqual(TEXT("just cast"), NagaraAstra::CooldownFraction(0.0, 6.0, 6.f), 1.f);
	TestEqual(TEXT("half"), NagaraAstra::CooldownFraction(3.0, 6.0, 6.f), 0.5f);
	TestEqual(TEXT("ready"), NagaraAstra::CooldownFraction(7.0, 6.0, 6.f), 0.f);
	TestEqual(TEXT("no cooldown"), NagaraAstra::CooldownFraction(0.0, 6.0, 0.f), 0.f);

	// three upgrade levels, clamped
	TestEqual(TEXT("L1 dmg"), NagaraAstra::LevelDamageScale(1), 1.f);
	TestEqual(TEXT("L2 dmg"), NagaraAstra::LevelDamageScale(2), 1.25f);
	TestEqual(TEXT("L3 dmg"), NagaraAstra::LevelDamageScale(3), 1.5f);
	TestEqual(TEXT("L9 clamps"), NagaraAstra::LevelDamageScale(9), 1.5f);
	TestEqual(TEXT("L0 clamps"), NagaraAstra::LevelDamageScale(0), 1.f);
	TestEqual(TEXT("L3 size"), NagaraAstra::LevelSizeScale(3), 1.2f);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FNagaraAstraShapeTest, "Nagara.Astra.Rules.ConeBarrierSideKnock", NagaraAstraTestFlags)
bool FNagaraAstraShapeTest::RunTest(const FString&)
{
	const FVector O(0, 0, 0);
	const FVector Fwd(1, 0, 0);
	// Vajra Breaker cone: 900 cm, 50 deg
	TestTrue(TEXT("straight ahead"), NagaraAstra::IsInsideCone(O, Fwd, FVector(500, 0, 0), 900.f, 50.f, 160.f));
	TestTrue(TEXT("edge inside (20 deg)"), NagaraAstra::IsInsideCone(O, Fwd, FVector(500, 500 * FMath::Tan(FMath::DegreesToRadians(20.f)), 0), 900.f, 50.f, 160.f));
	TestFalse(TEXT("outside angle (40 deg)"), NagaraAstra::IsInsideCone(O, Fwd, FVector(500, 500 * FMath::Tan(FMath::DegreesToRadians(40.f)), 0), 900.f, 50.f, 160.f));
	TestFalse(TEXT("out of range"), NagaraAstra::IsInsideCone(O, Fwd, FVector(950, 0, 0), 900.f, 50.f, 160.f));
	TestFalse(TEXT("behind"), NagaraAstra::IsInsideCone(O, Fwd, FVector(-500, 0, 0), 900.f, 50.f, 160.f));
	TestTrue(TEXT("behind but in slam radius"), NagaraAstra::IsInsideCone(O, Fwd, FVector(-100, 0, 0), 900.f, 50.f, 160.f));
	TestTrue(TEXT("height ignored"), NagaraAstra::IsInsideCone(O, Fwd, FVector(500, 0, 300), 900.f, 50.f, 160.f));

	// Divine Bastion soaks hits, leaks a little, overflows when spent
	float HP = 90.f;
	TestEqual(TEXT("leak 10%"), NagaraAstra::AbsorbBarrierDamage(HP, 20.f, 0.1f), 2.f);
	TestEqual(TEXT("hp soaked"), HP, 72.f);
	HP = 10.f;
	TestEqual(TEXT("overflow"), NagaraAstra::AbsorbBarrierDamage(HP, 30.f, 0.f), 20.f);
	TestEqual(TEXT("spent"), HP, 0.f);
	TestEqual(TEXT("no barrier passes all"), NagaraAstra::AbsorbBarrierDamage(HP, 30.f, 0.1f), 30.f);
	HP = 50.f;
	TestEqual(TEXT("negative ignored"), NagaraAstra::AbsorbBarrierDamage(HP, -5.f, 0.1f), 0.f);

	// Serpent's Reach knocks sideways, away from the path
	const FVector Left = NagaraAstra::SideKnockDir(Fwd, FVector(0, -50, 0));
	const FVector Right = NagaraAstra::SideKnockDir(Fwd, FVector(0, 50, 0));
	TestTrue(TEXT("left target goes left"), Left.Y < -0.99);
	TestTrue(TEXT("right target goes right"), Right.Y > 0.99);
	TestTrue(TEXT("sideways is perpendicular"), FMath::Abs(FVector::DotProduct(Left, Fwd)) < KINDA_SMALL_NUMBER);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FNagaraAstraSmoothTest, "Nagara.Astra.Feel.FrameRateIndependent", NagaraAstraTestFlags)
bool FNagaraAstraSmoothTest::RunTest(const FString&)
{
	// eased lunge covers the same distance at 30 FPS (the mobile cap), 60 and 120, plus an uneven frame time
	const float Distance = 90.f, Duration = 0.22f;
	for (const float Fps : { 30.f, 60.f, 120.f, 47.3f })
	{
		float T = 0.f, Sum = 0.f;
		const float Dt = 1.f / Fps;
		while (T < Duration + 0.1f)
		{
			Sum += NagaraAstra::SmoothTravelDelta(Distance, Duration, T, T + Dt);
			T += Dt;
		}
		TestTrue(*FString::Printf(TEXT("lunge distance at %.1f fps"), Fps), FMath::IsNearlyEqual(Sum, Distance, 0.01f));
	}
	// speed is zero at both ends (no snap in or out) and peaks mid-move
	TestEqual(TEXT("start speed"), NagaraAstra::SmoothTravelSpeed(Distance, Duration, 0.f), 0.f);
	TestTrue(TEXT("end speed"), FMath::IsNearlyZero(NagaraAstra::SmoothTravelSpeed(Distance, Duration, Duration), 0.01f));
	TestTrue(TEXT("mid speed peaks"), NagaraAstra::SmoothTravelSpeed(Distance, Duration, Duration * 0.5f) > NagaraAstra::SmoothTravelSpeed(Distance, Duration, Duration * 0.2f));

	// exponential approach composes: two half steps == one full step
	const float A1 = NagaraAstra::ExpAlpha(8.f, 1.f / 30.f);
	const float AHalf = NagaraAstra::ExpAlpha(8.f, 1.f / 60.f);
	TestTrue(TEXT("exp alpha frame independent"), FMath::IsNearlyEqual(1.f - A1, (1.f - AHalf) * (1.f - AHalf), 1.e-4f));

	// envelopes start and end at zero (particles and FOV never pop)
	TestEqual(TEXT("size starts 0"), NagaraAstra::SizeEnvelope(0.f), 0.f);
	TestTrue(TEXT("size ends 0"), FMath::IsNearlyZero(NagaraAstra::SizeEnvelope(1.f), 1.e-4f));
	TestTrue(TEXT("size full mid"), FMath::IsNearlyEqual(NagaraAstra::SizeEnvelope(0.4f), 1.f, 1.e-4f));
	TestEqual(TEXT("punch starts 0"), NagaraAstra::PunchEnvelope(0.f, 0.06f, 0.4f), 0.f);
	TestTrue(TEXT("punch peaks 1"), FMath::IsNearlyEqual(NagaraAstra::PunchEnvelope(0.06f, 0.06f, 0.4f), 1.f, 1.e-3f));
	TestEqual(TEXT("punch returns 0"), NagaraAstra::PunchEnvelope(0.5f, 0.06f, 0.4f), 0.f);
	TestTrue(TEXT("back-ease overshoots then lands on 1"), NagaraAstra::EaseOutBack(0.7f) > 1.f && FMath::IsNearlyEqual(NagaraAstra::EaseOutBack(1.f), 1.f, 1.e-4f));

	// Vajra Storm: all strikes inside the window, in order, deterministic per seed
	TArray<float> Times, Again;
	NagaraAstra::MakeStrikeTimes(10, 0.5f, 3.f, 7, Times);
	NagaraAstra::MakeStrikeTimes(10, 0.5f, 3.f, 7, Again);
	TestEqual(TEXT("strike count"), Times.Num(), 10);
	TestTrue(TEXT("deterministic"), Times == Again);
	for (int32 i = 0; i < Times.Num(); ++i)
	{
		TestTrue(TEXT("inside window"), Times[i] >= 0.5f && Times[i] <= 3.5f);
		if (i > 0)
		{
			TestTrue(TEXT("ordered"), Times[i] > Times[i - 1]);
		}
	}
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FNagaraAstraDefaultsTest, "Nagara.Astra.Data.DefaultSpecs", NagaraAstraTestFlags)
bool FNagaraAstraDefaultsTest::RunTest(const FString&)
{
	TArray<FNagaraAstraSpec> Specs;
	NagaraAstra::MakeDefaultSpecs(Specs);
	TestEqual(TEXT("four Astras"), Specs.Num(), int32(ENagaraAstraType::Count));
	for (int32 i = 0; i < Specs.Num(); ++i)
	{
		const FNagaraAstraSpec& S = Specs[i];
		TestEqual(TEXT("slot order"), int32(S.Type), i);
		TestTrue(*FString::Printf(TEXT("%s has an effect"), *S.Name.ToString()), S.EffectClass.Get() != nullptr);
		TestTrue(*FString::Printf(TEXT("%s costs energy"), *S.Name.ToString()), S.EnergyCost > 0.f && S.EnergyCost <= 100.f);
		TestTrue(*FString::Printf(TEXT("%s has a cooldown"), *S.Name.ToString()), S.Cooldown > 0.f);
		TestTrue(*FString::Printf(TEXT("%s impact inside cast"), *S.Name.ToString()), S.ImpactDelay > 0.f && S.ImpactDelay < S.CastTime);
		TestTrue(*FString::Printf(TEXT("%s smooth blends"), *S.Name.ToString()), S.BlendIn >= 0.2f && S.BlendIn <= 0.35f && S.BlendOut >= 0.3f && S.BlendOut <= 0.5f);
		TestTrue(*FString::Printf(TEXT("%s hit-stop 0-0.1s"), *S.Name.ToString()), S.ImpactFeel.HitStopDuration <= 0.1f);
	}
	const FNagaraAstraSpec* Breaker = FindSpec(Specs, ENagaraAstraType::VajraBreaker);
	const FNagaraAstraSpec* Serpent = FindSpec(Specs, ENagaraAstraType::SerpentsReach);
	const FNagaraAstraSpec* Bastion = FindSpec(Specs, ENagaraAstraType::DivineBastion);
	const FNagaraAstraSpec* Storm = FindSpec(Specs, ENagaraAstraType::VajraStorm);
	if (!Breaker || !Serpent || !Bastion || !Storm)
	{
		AddError(TEXT("missing Astra spec"));
		return false;
	}
	TestTrue(TEXT("Breaker guard-breaks"), Breaker->bGuardBreak);
	TestTrue(TEXT("Serpent reaches furthest"), Serpent->Range > Breaker->Range);
	TestTrue(TEXT("Bastion has a barrier"), Bastion->BarrierHP > 0.f && Bastion->Duration > 0.f);
	TestTrue(TEXT("Storm is the ultimate (full bar)"), Storm->EnergyCost >= 100.f);
	TestTrue(TEXT("Storm strikes several times"), Storm->Count > 1 && Storm->EmpowerTime > 0.f && Storm->EmpowerDamageMultiplier > 1.f);
	for (const FNagaraAstraSpec* S : { Breaker, Serpent, Bastion })
	{
		TestTrue(TEXT("Storm hits hardest"), Storm->Damage > S->Damage && Storm->ImpactImpulse >= S->ImpactImpulse);
		TestTrue(TEXT("Storm shakes hardest"), Storm->ImpactFeel.ShakeAmplitude > S->ImpactFeel.ShakeAmplitude && Storm->ImpactFeel.FOVKick > S->ImpactFeel.FOVKick);
		TestTrue(TEXT("Storm lasts longest"), Storm->ImpactFeel.HitStopDuration >= S->ImpactFeel.HitStopDuration);
	}
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FNagaraAstraAssetsTest, "Nagara.Astra.Assets.Wiring", NagaraAstraTestFlags)
bool FNagaraAstraAssetsTest::RunTest(const FString&)
{
	// created by Tools/Python/phase6_astras.py
	static const TCHAR* Actions[] = {
		TEXT("/Game/Input/Actions/IA_Astra1.IA_Astra1"), TEXT("/Game/Input/Actions/IA_Astra2.IA_Astra2"),
		TEXT("/Game/Input/Actions/IA_Astra3.IA_Astra3"), TEXT("/Game/Input/Actions/IA_Astra4.IA_Astra4") };
	static const TCHAR* SlotProps[] = { TEXT("AstraVajraBreakerAction"), TEXT("AstraSerpentsReachAction"), TEXT("AstraDivineBastionAction"), TEXT("AstraVajraStormAction") };
	for (const TCHAR* Path : Actions)
	{
		TestNotNull(Path, LoadObject<UInputAction>(nullptr, Path));
	}

	const UBlueprint* Hero = LoadObject<UBlueprint>(nullptr, TEXT("/Game/ThirdPerson/Blueprints/BP_ThirdPersonCharacter.BP_ThirdPersonCharacter"));
	if (!TestNotNull(TEXT("hero BP"), Hero) || !TestNotNull(TEXT("hero class"), Hero->GeneratedClass.Get()))
	{
		return false;
	}
	const ANagaraCharacter* CDO = Cast<ANagaraCharacter>(Hero->GeneratedClass->GetDefaultObject());
	if (!TestNotNull(TEXT("hero CDO"), CDO))
	{
		return false;
	}
	for (int32 i = 0; i < 4; ++i)
	{
		const FObjectProperty* Prop = FindFProperty<FObjectProperty>(ANagaraCharacter::StaticClass(), SlotProps[i]);
		if (TestNotNull(SlotProps[i], Prop))
		{
			TestNotNull(*FString::Printf(TEXT("%s wired"), SlotProps[i]), Prop->GetObjectPropertyValue_InContainer(CDO));
		}
	}

	const UNagaraCombatComponent* Combat = CDO->GetCombat();
	TestFalse(TEXT("legacy Agni burst is off"), Combat->bUseLegacyAgniAstra);
	TestEqual(TEXT("four Astra specs"), Combat->AstraSpecs.Num(), int32(ENagaraAstraType::Count));
	for (const FNagaraAstraSpec& S : Combat->AstraSpecs)
	{
		TestNotNull(*FString::Printf(TEXT("%s anim"), *S.Name.ToString()), S.Anim.Get());
		TestTrue(*FString::Printf(TEXT("%s effect is an Astra effect"), *S.Name.ToString()),
			S.EffectClass.Get() && S.EffectClass->IsChildOf(ANagaraAstraEffect::StaticClass()));
	}
	return true;
}

#endif
