// NAGARA - quick-slot item rules (pure functions). Design: Docs/Design/2026-11-28-hud-and-items-design.md

#include "NagaraItems.h"

const TCHAR* NagaraItems::Name(ENagaraItem Item)
{
	switch (Item)
	{
	case ENagaraItem::HealthPotion: return TEXT("HEALTH POTION");
	case ENagaraItem::AstraElixir: return TEXT("ASTRA ELIXIR");
	case ENagaraItem::HerbPouch: return TEXT("HERB POUCH");
	case ENagaraItem::Ration: return TEXT("RATION");
	default: return TEXT("");
	}
}

const TCHAR* NagaraItems::Effect(ENagaraItem Item)
{
	switch (Item)
	{
	case ENagaraItem::HealthPotion: return TEXT("Restores half your health");
	case ENagaraItem::AstraElixir: return TEXT("Fills your Astra energy");
	case ENagaraItem::HerbPouch: return TEXT("Quicker on your feet for a while");
	case ENagaraItem::Ration: return TEXT("Slowly heals while out of combat");
	default: return TEXT("");
	}
}

const TCHAR* NagaraItems::BlockText(EBlock Block)
{
	switch (Block)
	{
	case EBlock::Empty: return TEXT("NONE LEFT");
	case EBlock::Dead: return TEXT("");
	case EBlock::Busy: return TEXT("NOT NOW");
	case EBlock::Cooldown: return TEXT("WAIT");
	case EBlock::Full: return TEXT("ALREADY FULL");
	default: return TEXT("");
	}
}

int32 NagaraItems::CycleSlot(int32 Current, int32 Dir)
{
	const int32 Step = Dir >= 0 ? 1 : -1;
	return ((FMath::Clamp(Current, 0, Count - 1) + Step) % Count + Count) % Count;
}

int32 NagaraItems::AddCapped(int32& Held, int32 N, int32 MaxCarry)
{
	const int32 Room = FMath::Max(0, MaxCarry - Held);
	const int32 Taken = FMath::Clamp(N, 0, Room);
	Held += Taken;
	return Taken;
}

NagaraItems::EBlock NagaraItems::CanUse(ENagaraItem Item, int32 Held, bool bAlive, bool bBusy, float CooldownLeft, float HP, float MaxHP, float Energy, float MaxEnergy)
{
	if (!bAlive)
	{
		return EBlock::Dead;
	}
	if (Held <= 0)
	{
		return EBlock::Empty;
	}
	if (bBusy)
	{
		return EBlock::Busy;
	}
	if (CooldownLeft > 0.f)
	{
		return EBlock::Cooldown;
	}
	if (Item == ENagaraItem::HealthPotion && HP >= MaxHP - 0.5f)
	{
		return EBlock::Full;
	}
	if (Item == ENagaraItem::AstraElixir && Energy >= MaxEnergy - 0.5f)
	{
		return EBlock::Full;
	}
	return EBlock::None;
}

ENagaraItem NagaraItems::RollDrop(FRandomStream& Rng)
{
	// 35% potion, 30% ration, 20% herb, 15% elixir
	const int32 Roll = Rng.RandRange(0, 99);
	if (Roll < 35) { return ENagaraItem::HealthPotion; }
	if (Roll < 65) { return ENagaraItem::Ration; }
	if (Roll < 85) { return ENagaraItem::HerbPouch; }
	return ENagaraItem::AstraElixir;
}

float NagaraItems::RationHeal(float MaxHP, float SharePerSecond, float TimeSinceHit, float HitPause, float DeltaSeconds)
{
	if (TimeSinceHit < HitPause || DeltaSeconds <= 0.f)
	{
		return 0.f;
	}
	return MaxHP * SharePerSecond * DeltaSeconds;
}
