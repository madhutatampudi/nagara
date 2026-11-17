// NAGARA - default tuning of the four Astras. Every number here is editable on the hero's combat component.

#include "NagaraAstraTypes.h"
#include "NagaraAstraEffects.h"

namespace
{
	FNagaraAstraFeel Feel(float HitStop, float Dilation, float Shake, float ShakeTime, float ShakeHz, float FOV, float FOVIn, float FOVOut,
		float Arm, float Rumble, float RumbleTime, float LightIntensity, float Glow, bool bGlobal = false)
	{
		FNagaraAstraFeel F;
		F.HitStopDuration = HitStop;
		F.HitStopDilation = Dilation;
		F.bGlobalHitStop = bGlobal;
		F.ShakeAmplitude = Shake;
		F.ShakeDuration = ShakeTime;
		F.ShakeFrequency = ShakeHz;
		F.FOVKick = FOV;
		F.FOVKickIn = FOVIn;
		F.FOVKickOut = FOVOut;
		F.CameraArmPush = Arm;
		F.RumbleIntensity = Rumble;
		F.RumbleDuration = RumbleTime;
		F.LightIntensity = LightIntensity;
		F.Glow = Glow;
		return F;
	}
}

void NagaraAstra::MakeDefaultSpecs(TArray<FNagaraAstraSpec>& Out)
{
	Out.Reset();

	// 1. Vajra Breaker: heavy, committed, forward. Slow wind-up, one big hit-stop, rocks fly ahead.
	{
		FNagaraAstraSpec S;
		S.Type = ENagaraAstraType::VajraBreaker;
		S.Name = TEXT("VajraBreaker");
		S.EnergyCost = 30.f;  S.Cooldown = 6.f;
		S.Damage = 40.f;      S.PoiseDamage = 60.f;  S.bGuardBreak = true;
		S.Knockback = 750.f;  S.Launch = 650.f;      S.ImpactImpulse = 60000.f;
		S.PropSpeed = 1100.f; S.PropLift = 0.6f;     S.PropSpin = 720.f;
		S.Range = 900.f;      S.Radius = 160.f;      S.ConeDegrees = 50.f;  S.Speed = 2600.f;
		S.CastTime = 0.95f;   S.ImpactDelay = 0.36f;
		S.PlayRate = 0.9f;    S.BlendIn = 0.28f;     S.BlendOut = 0.4f;
		S.LungeDistance = 90.f; S.LungeStart = 0.12f; S.LungeTime = 0.22f;
		S.EffectClass = ANagaraAstra_VajraBreaker::StaticClass();
		//               stop  dil   shake time  Hz   FOV  in    out   arm   rumble time light   glow
		S.CastFeel   = Feel(0.f,  1.f,  1.5f, 0.2f, 10.f, -3.f, 0.2f, 0.3f, -15.f, 0.15f, 0.2f, 0.f,     1.f);
		S.ImpactFeel = Feel(0.08f, 0.05f, 8.f, 0.45f, 14.f, 5.f, 0.06f, 0.55f, 35.f, 0.8f, 0.35f, 30000.f, 1.5f);
		S.HitFeel    = Feel(0.05f, 0.08f, 4.f, 0.2f, 22.f, 2.f, 0.04f, 0.2f, 0.f, 0.4f, 0.15f, 0.f,     0.f);
		Out.Add(S);
	}

	// 2. Serpent's Reach: quick, light, ranged. Fast swing, the crescent does the work, short crisp stops per connect.
	{
		FNagaraAstraSpec S;
		S.Type = ENagaraAstraType::SerpentsReach;
		S.Name = TEXT("SerpentsReach");
		S.EnergyCost = 20.f;  S.Cooldown = 4.f;
		S.Damage = 28.f;      S.PoiseDamage = 30.f;  S.bGuardBreak = false;
		S.Knockback = 800.f;  S.Launch = 150.f;      S.ImpactImpulse = 35000.f;
		S.PropSpeed = 950.f;  S.PropLift = 0.35f;    S.PropSpin = 900.f;
		S.Range = 1400.f;     S.Radius = 110.f;      S.Speed = 2200.f;
		S.CastTime = 0.62f;   S.ImpactDelay = 0.22f;
		S.PlayRate = 1.15f;   S.BlendIn = 0.22f;     S.BlendOut = 0.35f;
		S.LungeDistance = 60.f; S.LungeStart = 0.05f; S.LungeTime = 0.2f;
		S.EffectClass = ANagaraAstra_SerpentsReach::StaticClass();
		S.CastFeel   = Feel(0.f,   1.f,  1.f,  0.15f, 12.f, -2.f, 0.15f, 0.2f, -10.f, 0.1f, 0.15f, 0.f,     0.8f);
		S.ImpactFeel = Feel(0.04f, 0.1f, 4.f,  0.3f,  20.f, 3.5f, 0.05f, 0.4f, 15.f, 0.45f, 0.2f, 15000.f, 1.f);
		S.HitFeel    = Feel(0.05f, 0.1f, 3.5f, 0.18f, 26.f, 1.5f, 0.03f, 0.2f,  0.f,  0.35f, 0.12f, 0.f,    0.f);
		Out.Add(S);
	}

	// 3. Divine Bastion: fast to raise (it is a defensive answer), camera pulls in, the shatter is the payoff.
	{
		FNagaraAstraSpec S;
		S.Type = ENagaraAstraType::DivineBastion;
		S.Name = TEXT("DivineBastion");
		S.EnergyCost = 25.f;  S.Cooldown = 10.f;
		S.Damage = 8.f;       S.PoiseDamage = 20.f;  S.bGuardBreak = false;  S.SecondaryDamage = 15.f;
		S.Knockback = 550.f;  S.Launch = 120.f;      S.ImpactImpulse = 20000.f;
		S.PropSpeed = 700.f;  S.PropLift = 0.3f;     S.PropSpin = 360.f;
		S.Radius = 260.f;     S.Duration = 4.f;
		S.BarrierHP = 90.f;   S.BarrierLeak = 0.1f;
		S.CastTime = 0.5f;    S.ImpactDelay = 0.14f;
		S.PlayRate = 0.8f;    S.BlendIn = 0.22f;     S.BlendOut = 0.38f;
		S.EffectClass = ANagaraAstra_DivineBastion::StaticClass();
		S.CastFeel   = Feel(0.f,   1.f,  0.5f, 0.15f, 10.f, -2.f, 0.1f, 0.2f, -10.f, 0.1f, 0.1f, 0.f,     1.f);
		S.ImpactFeel = Feel(0.05f, 0.1f, 3.f,  0.3f,  10.f, -4.f, 0.1f, 0.6f, -20.f, 0.4f, 0.3f, 15000.f, 1.2f);
		S.HitFeel    = Feel(0.04f, 0.15f, 2.f, 0.15f, 18.f, 0.f,  0.05f, 0.1f, 0.f,   0.3f, 0.1f, 8000.f, 0.f);
		Out.Add(S);
	}

	// 4. Vajra Storm: the ultimate. Long rise (anticipation), world-wide freeze on the slam, strikes keep the camera alive.
	{
		FNagaraAstraSpec S;
		S.Type = ENagaraAstraType::VajraStorm;
		S.Name = TEXT("VajraStorm");
		S.EnergyCost = 100.f; S.Cooldown = 30.f;
		S.Damage = 50.f;      S.PoiseDamage = 100.f; S.bGuardBreak = true;
		S.SecondaryDamage = 30.f; S.SecondaryRadius = 230.f; S.Count = 10; S.Duration = 3.f;
		S.Knockback = 1100.f; S.Launch = 750.f;      S.ImpactImpulse = 90000.f;
		S.PropSpeed = 1400.f; S.PropLift = 0.7f;     S.PropSpin = 900.f;
		S.Radius = 950.f;
		S.EmpowerTime = 15.f; S.EmpowerDamageMultiplier = 1.25f;
		S.CastTime = 1.45f;   S.ImpactDelay = 0.68f;
		S.PlayRate = 0.75f;   S.BlendIn = 0.3f;      S.BlendOut = 0.45f;
		S.HoverHeight = 150.f; S.HoverTime = 0.5f;   S.SlamSpeed = 1800.f;
		S.EffectClass = ANagaraAstra_VajraStorm::StaticClass();
		S.CastFeel   = Feel(0.f,  1.f,  2.f,  0.5f, 8.f,  -6.f, 0.45f, 0.3f, -30.f, 0.3f, 0.5f, 0.f,      2.f);
		S.ImpactFeel = Feel(0.1f, 0.1f, 12.f, 0.8f, 10.f, 8.f, 0.08f, 0.9f,  60.f, 1.f,  0.6f, 60000.f, 3.f, /*bGlobal*/ true);
		S.HitFeel    = Feel(0.04f, 0.1f, 3.5f, 0.25f, 16.f, 1.5f, 0.04f, 0.25f, 8.f, 0.55f, 0.15f, 20000.f, 0.f);
		Out.Add(S);
	}
}
