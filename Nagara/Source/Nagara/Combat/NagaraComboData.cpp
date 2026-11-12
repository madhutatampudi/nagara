// NAGARA - default sword combo.

#include "NagaraComboData.h"

void NagaraCombat::MakeDefaultSwordCombo(TArray<FNagaraAttackStep>& OutSteps, int32& OutLightStart, int32& OutHeavyStart, int32& OutChargedStep)
{
	OutSteps.Reset();

	auto Add = [&OutSteps](FName Name, FName Section, float Damage, float Poise, float Knockback, float Launch, float Impact, int32 NextLight, int32 NextHeavy)
	{
		FNagaraAttackStep& S = OutSteps.AddDefaulted_GetRef();
		S.Name = Name;
		S.Section = Section;
		S.Damage = Damage;
		S.PoiseDamage = Poise;
		S.Knockback = Knockback;
		S.Launch = Launch;
		S.ImpactImpulse = Impact;
		S.NextOnLight = NextLight;
		S.NextOnHeavy = NextHeavy;
		return &S;
	};

	//   name                section    dmg  poise kb    up    impact  L   H
	Add(TEXT("Light1"),    TEXT("Melee01"), 10.f,  8.f, 150.f,   0.f,     0.f, 1,  3);
	Add(TEXT("Light2"),    TEXT("Melee02"), 10.f,  8.f, 150.f,   0.f,     0.f, 2,  3);
	Add(TEXT("Light3"),    TEXT("Melee03"), 14.f, 12.f, 300.f,   0.f,     0.f, -1, 3);
	Add(TEXT("Heavy"),     TEXT("Attack"),  18.f, 20.f, 400.f,   0.f, 20000.f, 4,  4);
	FNagaraAttackStep* Finisher =
	Add(TEXT("Finisher"),  TEXT("Melee03"), 26.f, 40.f, 700.f, 250.f, 32000.f, -1, -1);
	FNagaraAttackStep* Charged =
	Add(TEXT("ChargedHeavy"), TEXT("Attack"), 28.f, 35.f, 600.f, 150.f, 36000.f, 4, 4);

	Finisher->PlayRate = 0.85f;  // heavier-looking reuse of the third swing
	Finisher->Reach = 210.f;
	Finisher->Radius = 90.f;
	Charged->bGuardBreak = true;
	Charged->Reach = 210.f;
	Charged->Radius = 90.f;

	OutLightStart = 0;
	OutHeavyStart = 3;
	OutChargedStep = 5;
}

UNagaraComboData::UNagaraComboData()
{
	NagaraCombat::MakeDefaultSwordCombo(Steps, LightStart, HeavyStart, ChargedStep);
}
