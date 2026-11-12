// NAGARA - default sword moveset.

#include "NagaraComboData.h"

void NagaraCombat::MakeDefaultSwordCombo(TArray<FNagaraAttackStep>& OutSteps, int32& OutLightStart, int32& OutHeavyStart, int32& OutChargedStep)
{
	using namespace SwordStep;
	OutSteps.Reset();
	OutSteps.SetNum(Count);

	auto Set = [&OutSteps](int32 Index, FName Name, FName Section, float Damage, float Poise, float Knockback, float Launch, float Impact, int32 NextLight, int32 NextHeavy) -> FNagaraAttackStep&
	{
		FNagaraAttackStep& S = OutSteps[Index];
		S.Name = Name;
		S.Section = Section;
		S.Damage = Damage;
		S.PoiseDamage = Poise;
		S.Knockback = Knockback;
		S.Launch = Launch;
		S.ImpactImpulse = Impact;
		S.NextOnLight = NextLight;
		S.NextOnHeavy = NextHeavy;
		return S;
	};

	//   index          name                 section          dmg  poise  kb     up     impact   L             H
	Set(Light1,       TEXT("Light1"),       TEXT("Melee01"), 10.f,  8.f, 150.f,   0.f,     0.f, Light2,       RisingSlash);
	Set(Light2,       TEXT("Light2"),       TEXT("Melee02"), 10.f,  8.f, 150.f,   0.f,     0.f, Light3,       Heavy);
	Set(Light3,       TEXT("Light3"),       TEXT("Melee03"), 14.f, 12.f, 300.f,   0.f,     0.f, INDEX_NONE,   Heavy);
	Set(Heavy,        TEXT("Heavy"),        TEXT("Attack"),  18.f, 20.f, 400.f,   0.f, 20000.f, Finisher,     Cleave);
	FNagaraAttackStep& Fin =
	Set(Finisher,     TEXT("Finisher"),     TEXT("Melee03"), 26.f, 40.f, 700.f, 250.f, 32000.f, INDEX_NONE,   INDEX_NONE);
	FNagaraAttackStep& Charged =
	Set(ChargedHeavy, TEXT("ChargedHeavy"), TEXT("Attack"),  28.f, 35.f, 600.f, 150.f, 36000.f, Finisher,     Cleave);

	// L H L: launcher, then a slam on the airborne enemy
	FNagaraAttackStep& Rising =
	Set(RisingSlash,  TEXT("RisingSlash"),  TEXT("Melee02"), 14.f, 15.f, 100.f, 650.f,     0.f, Skyfall,      INDEX_NONE);
	FNagaraAttackStep& Sky =
	Set(Skyfall,      TEXT("Skyfall"),      TEXT("Melee03"), 18.f, 25.f, 550.f,   0.f, 25000.f, INDEX_NONE,   INDEX_NONE);

	// H H H: wide cleave, then a ground slam around the player
	FNagaraAttackStep& Clv =
	Set(Cleave,       TEXT("Cleave"),       TEXT("Attack"),  20.f, 20.f, 450.f,   0.f, 22000.f, Finisher,     Earthshaker);
	FNagaraAttackStep& Quake =
	Set(Earthshaker,  TEXT("Earthshaker"),  TEXT("Attack"),  30.f, 45.f, 600.f, 400.f, 40000.f, INDEX_NONE,   INDEX_NONE);

	// context openers
	FNagaraAttackStep& Dash =
	Set(DashStrike,   TEXT("DashStrike"),   TEXT("Melee01"), 14.f, 12.f, 300.f,   0.f,     0.f, Light2,       Heavy);
	FNagaraAttackStep& Evade =
	Set(EvasiveSlash, TEXT("EvasiveSlash"), TEXT("Melee02"), 16.f, 15.f, 250.f,   0.f,     0.f, Light3,       Heavy);
	FNagaraAttackStep& Rip =
	Set(Riposte,      TEXT("Riposte"),      TEXT("Melee03"), 35.f, 60.f, 650.f, 200.f, 30000.f, INDEX_NONE,   INDEX_NONE);

	Fin.PlayRate = 0.85f;  // heavier-looking reuse of the third swing
	Fin.Reach = 210.f;
	Fin.Radius = 90.f;
	Charged.bGuardBreak = true;
	Charged.Reach = 210.f;
	Charged.Radius = 90.f;

	Rising.PlayRate = 0.9f;
	Sky.PlayRate = 1.1f;
	Sky.Reach = 210.f;

	Clv.PlayRate = 1.15f;
	Clv.Radius = 110.f;      // wide arc
	Quake.PlayRate = 0.8f;
	Quake.AreaRadius = 280.f; // hits everything around the player
	Quake.bGuardBreak = true;

	Dash.PlayRate = 1.2f;
	Dash.Lunge = 1000.f;
	Dash.LungeTime = 0.25f;
	Dash.Reach = 220.f;

	Evade.PlayRate = 1.3f;

	Rip.PlayRate = 0.9f;
	Rip.Reach = 210.f;
	Rip.Lunge = 500.f;
	Rip.LungeTime = 0.12f;

	OutLightStart = Light1;
	OutHeavyStart = Heavy;
	OutChargedStep = ChargedHeavy;
}

UNagaraComboData::UNagaraComboData()
{
	ResetToDefaultCombo();
}

void UNagaraComboData::ResetToDefaultCombo()
{
	NagaraCombat::MakeDefaultSwordCombo(Steps, LightStart, HeavyStart, ChargedStep);
	SprintStep = NagaraCombat::SwordStep::DashStrike;
	DodgeCounterStep = NagaraCombat::SwordStep::EvasiveSlash;
	RiposteStep = NagaraCombat::SwordStep::Riposte;
}
