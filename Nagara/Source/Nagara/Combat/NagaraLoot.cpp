// NAGARA - loot rules (see NagaraLoot.h). Numbers PROPOSED; the drop odds are the design's table.

#include "NagaraLoot.h"

namespace
{
	struct FLootAffixDef
	{
		float Lo;
		float Hi;
		ENagaraAffixPath Path;
		const TCHAR* Name;
	};

	// level-1 ranges (percent, except poise in points and the perfect-block window in ms) and each affix's build path
	const FLootAffixDef GLootAffixes[NagaraLoot::AffixCountAll] = {
		{ 4.f, 8.f, ENagaraAffixPath::Duelist, TEXT("DAMAGE") },
		{ 5.f, 10.f, ENagaraAffixPath::Guardian, TEXT("MAX HEALTH") },
		{ 3.f, 6.f, ENagaraAffixPath::Guardian, TEXT("POISE") },
		{ 4.f, 8.f, ENagaraAffixPath::AstraWeaver, TEXT("ASTRA CHARGE") },
		{ 5.f, 10.f, ENagaraAffixPath::AstraWeaver, TEXT("ASTRA DAMAGE") },
		{ 2.f, 4.f, ENagaraAffixPath::Duelist, TEXT("CRIT CHANCE") },
		{ 8.f, 16.f, ENagaraAffixPath::Duelist, TEXT("CRIT DAMAGE") },
		{ 1.f, 2.f, ENagaraAffixPath::Duelist, TEXT("LIFESTEAL") },
		{ 4.f, 8.f, ENagaraAffixPath::Guardian, TEXT("BLOCK REDUCTION") },
		{ 10.f, 25.f, ENagaraAffixPath::Guardian, TEXT("PERFECT BLOCK WINDOW") },
		{ 4.f, 8.f, ENagaraAffixPath::Duelist, TEXT("DODGE COST") },
		{ 2.f, 5.f, ENagaraAffixPath::Duelist, TEXT("MOVE SPEED") },
		{ 6.f, 12.f, ENagaraAffixPath::AstraWeaver, TEXT("POTION HEALING") },
	};

	// tier odds per source (Common, Magic, Rare, Legendary, Set): the design's table
	const float GLootOddsNormal[] = { 0.75f, 0.22f, 0.03f, 0.f, 0.f };
	const float GLootOddsElite[] = { 0.20f, 0.50f, 0.27f, 0.03f, 0.f };
	const float GLootOddsBoss[] = { 0.f, 0.30f, 0.50f, 0.15f, 0.05f };

	float LootScale(int32 ItemLevel, const FNagaraLootTuning& T)
	{
		return 1.f + T.AffixGrowthPerLevel * float(FMath::Max(ItemLevel, 1) - 1);
	}

	FNagaraAffixRoll LootRoll(ENagaraAffix A, float Lo, float Hi, FRandomStream& Rng)
	{
		// one decimal for display, kept inside the range
		const float V = FMath::Clamp(FMath::RoundToFloat(Rng.FRandRange(Lo, Hi) * 10.f) / 10.f, Lo, Hi);
		return { A, V };
	}

	FNagaraAffixRoll LootRollAffix(ENagaraAffix A, int32 ItemLevel, FRandomStream& Rng, const FNagaraLootTuning& T)
	{
		const FVector2D R = NagaraLoot::AffixRange(A, ItemLevel, T);
		return LootRoll(A, R.X, R.Y, Rng);
	}

	/** Count distinct affixes, drawn from Pool (affixes already on the item are skipped) */
	void LootPick(TArray<FNagaraAffixRoll>& Out, TArray<ENagaraAffix> Pool, int32 Count, int32 ItemLevel, FRandomStream& Rng,
		const FNagaraLootTuning& T)
	{
		Pool.RemoveAll([&Out](ENagaraAffix A) { return Out.ContainsByPredicate([A](const FNagaraAffixRoll& R) { return R.Affix == A; }); });
		for (int32 i = 0; i < Count && Pool.Num() > 0; ++i)
		{
			const int32 K = Rng.RandRange(0, Pool.Num() - 1);
			Out.Add(LootRollAffix(Pool[K], ItemLevel, Rng, T));
			Pool.RemoveAtSwap(K);
		}
	}

	TArray<ENagaraAffix> LootAll()
	{
		TArray<ENagaraAffix> A;
		for (int32 i = 0; i < NagaraLoot::AffixCountAll; ++i) { A.Add(ENagaraAffix(i)); }
		return A;
	}

	TArray<ENagaraAffix> LootOfPath(ENagaraAffixPath P)
	{
		TArray<ENagaraAffix> A;
		for (int32 i = 0; i < NagaraLoot::AffixCountAll; ++i)
		{
			if (GLootAffixes[i].Path == P) { A.Add(ENagaraAffix(i)); }
		}
		return A;
	}

	ENagaraGearTier LootDraw(const float* Odds, FRandomStream& Rng)
	{
		const float R = Rng.FRand();
		float Acc = 0.f;
		for (int32 t = 0; t < int32(ENagaraGearTier::Count); ++t)
		{
			Acc += Odds[t];
			if (R < Acc) { return ENagaraGearTier(t); }
		}
		// rounding: the last tier with a non-zero share
		for (int32 t = int32(ENagaraGearTier::Count) - 1; t >= 0; --t)
		{
			if (Odds[t] > 0.f) { return ENagaraGearTier(t); }
		}
		return ENagaraGearTier::Common;
	}

	const float* LootOddsFor(ENagaraDropSource S)
	{
		switch (S)
		{
		case ENagaraDropSource::Normal: return GLootOddsNormal;
		case ENagaraDropSource::Boss: return GLootOddsBoss;
		default: return GLootOddsElite;      // elite, cache and a bounty's extra roll
		}
	}
}

TArray<float> NagaraLoot::TierOdds(ENagaraDropSource Source)
{
	const float* O = LootOddsFor(Source);
	return TArray<float>(O, int32(ENagaraGearTier::Count));
}

ENagaraGearTier NagaraLoot::RollTier(ENagaraDropSource Source, FRandomStream& Rng)
{
	return LootDraw(LootOddsFor(Source), Rng);
}

int32 NagaraLoot::AffixCount(ENagaraGearTier Tier, FRandomStream& Rng)
{
	switch (Tier)
	{
	case ENagaraGearTier::Magic: return Rng.RandRange(1, 2);
	case ENagaraGearTier::Rare: return Rng.RandRange(3, 4);
	case ENagaraGearTier::Legendary: return 3;
	case ENagaraGearTier::Set: return 2;
	default: return 0;
	}
}

FVector2D NagaraLoot::AffixRange(ENagaraAffix Affix, int32 ItemLevel, const FNagaraLootTuning& T)
{
	const int32 I = FMath::Clamp(int32(Affix), 0, AffixCountAll - 1);
	const float S = LootScale(ItemLevel, T);
	return FVector2D(GLootAffixes[I].Lo * S, GLootAffixes[I].Hi * S);
}

ENagaraAffixPath NagaraLoot::PathOf(ENagaraAffix Affix)
{
	return GLootAffixes[FMath::Clamp(int32(Affix), 0, AffixCountAll - 1)].Path;
}

ENagaraAffixPath NagaraLoot::SetPath(int32 SetId)
{
	return SetId == 1 ? ENagaraAffixPath::AstraWeaver : ENagaraAffixPath::Guardian;
}

ENagaraGearSlot NagaraLoot::SetPieceSlot(int32 Piece)
{
	static const ENagaraGearSlot Slots[PiecesPerSet] = { ENagaraGearSlot::Armour, ENagaraGearSlot::Helm, ENagaraGearSlot::Amulet, ENagaraGearSlot::Ring };
	return Slots[FMath::Clamp(Piece, 0, PiecesPerSet - 1)];
}

bool NagaraLoot::PickSetPiece(uint32 OwnedMask, FRandomStream& Rng, int32& OutSet, int32& OutPiece)
{
	OutSet = -1;
	OutPiece = -1;
	// the incomplete set with the most pieces owned (ties at random), so bounties finish a set rather than spread
	TArray<int32> Best;
	int32 BestOwned = -1;
	for (int32 S = 0; S < SetCount; ++S)
	{
		const int32 Owned = FMath::CountBits((OwnedMask >> (S * PiecesPerSet)) & ((1u << PiecesPerSet) - 1u));
		if (Owned >= PiecesPerSet) { continue; }
		if (Owned > BestOwned) { BestOwned = Owned; Best.Reset(); }
		if (Owned == BestOwned) { Best.Add(S); }
	}
	if (Best.Num() == 0)
	{
		return false;
	}
	OutSet = Best[Rng.RandRange(0, Best.Num() - 1)];
	TArray<int32> Missing;
	for (int32 P = 0; P < PiecesPerSet; ++P)
	{
		if ((OwnedMask & (1u << (OutSet * PiecesPerSet + P))) == 0u) { Missing.Add(P); }
	}
	OutPiece = Missing[Rng.RandRange(0, Missing.Num() - 1)];
	return true;
}

namespace
{
	ENagaraGearMaker LootPickMaker(ENagaraDropSource Source, FRandomStream& Rng)
	{
		// caches and the kingdom's own stores lean to kingdom craft; a camp fight leans to the raiders
		switch (Source)
		{
		case ENagaraDropSource::Cache: return ENagaraGearMaker::Kingdom;
		case ENagaraDropSource::Boss: return Rng.FRand() < 0.6f ? ENagaraGearMaker::Kingdom : ENagaraGearMaker::Rootborn;
		case ENagaraDropSource::Bounty: return ENagaraGearMaker::Kingdom;
		default:
		{
			const float R = Rng.FRand();
			if (R < 0.40f) { return ENagaraGearMaker::SaltCompany; }
			if (R < 0.65f) { return ENagaraGearMaker::AshVow; }
			if (R < 0.85f) { return ENagaraGearMaker::Tollkeeper; }
			return ENagaraGearMaker::Kingdom;
		}
		}
	}

	ENagaraAffixPath LootMakerPath(ENagaraGearMaker Maker, FRandomStream& Rng)
	{
		switch (Maker)
		{
		case ENagaraGearMaker::Kingdom:
		case ENagaraGearMaker::Rootborn: return ENagaraAffixPath::Guardian;
		case ENagaraGearMaker::SaltCompany:
		case ENagaraGearMaker::AshVow: return ENagaraAffixPath::Duelist;
		default: return ENagaraAffixPath(Rng.RandRange(0, int32(ENagaraAffixPath::Count) - 1));
		}
	}
}

FNagaraGearItem NagaraLoot::RollItem(ENagaraGearTier Tier, int32 ItemLevel, uint32 OwnedSetMask, int32& NextId, FRandomStream& Rng,
	const FNagaraLootTuning& T, ENagaraDropSource Source)
{
	FNagaraGearItem I;
	I.Id = NextId++;
	I.Tier = Tier;
	I.ItemLevel = FMath::Max(ItemLevel, 1);
	I.Maker = LootPickMaker(Source, Rng);
	const float S = LootScale(I.ItemLevel, T);
	if (Tier == ENagaraGearTier::Set)
	{
		if (!PickSetPiece(OwnedSetMask, Rng, I.SetId, I.SetPiece))
		{
			I.SetId = Rng.RandRange(0, SetCount - 1);          // every set complete: a duplicate piece
			I.SetPiece = Rng.RandRange(0, PiecesPerSet - 1);
		}
		I.Slot = SetPieceSlot(I.SetPiece);
	}
	else
	{
		I.Slot = ENagaraGearSlot(Rng.RandRange(0, SlotCount - 1));
	}
	// the slot's main stat: weapon damage, armour health, helm health and poise, amulet Astra charge, ring a random secondary
	switch (I.Slot)
	{
	case ENagaraGearSlot::Weapon: I.Main.Add(LootRoll(ENagaraAffix::Damage, 10.f * S, 15.f * S, Rng)); break;
	case ENagaraGearSlot::Armour: I.Main.Add(LootRoll(ENagaraAffix::MaxHealth, 12.f * S, 20.f * S, Rng)); break;
	case ENagaraGearSlot::Helm:
		I.Main.Add(LootRoll(ENagaraAffix::MaxHealth, 6.f * S, 10.f * S, Rng));
		I.Main.Add(LootRoll(ENagaraAffix::Poise, 5.f * S, 10.f * S, Rng));
		break;
	case ENagaraGearSlot::Amulet: I.Main.Add(LootRoll(ENagaraAffix::AstraCharge, 8.f * S, 14.f * S, Rng)); break;
	default:
	{
		const ENagaraAffix A = ENagaraAffix(Rng.RandRange(0, AffixCountAll - 1));
		const FVector2D R = AffixRange(A, I.ItemLevel, T);
		I.Main.Add(LootRoll(A, R.X * 1.5f, R.Y * 1.5f, Rng));
		break;
	}
	}
	const int32 N = AffixCount(Tier, Rng);
	TArray<ENagaraAffix> Anywhere = LootAll();
	if (I.Maker == ENagaraGearMaker::Rootborn)
	{
		Anywhere.RemoveAll([](ENagaraAffix A) { return NagaraLoot::PathOf(A) == ENagaraAffixPath::AstraWeaver; });
	}
	if (Tier == ENagaraGearTier::Set)
	{
		LootPick(I.Affixes, LootOfPath(SetPath(I.SetId)), N, I.ItemLevel, Rng, T);
	}
	else if (Tier == ENagaraGearTier::Rare)
	{
		// a Rare leans to its maker's path: two affixes from it, the rest from anywhere
		LootPick(I.Affixes, LootOfPath(LootMakerPath(I.Maker, Rng)), 2, I.ItemLevel, Rng, T);
		LootPick(I.Affixes, Anywhere, N - 2, I.ItemLevel, Rng, T);
	}
	else
	{
		LootPick(I.Affixes, Anywhere, N, I.ItemLevel, Rng, T);
	}
	if (Tier == ENagaraGearTier::Legendary)
	{
		I.Legendary = ENagaraLegendary(Rng.RandRange(1, int32(ENagaraLegendary::Count) - 1));
	}
	return I;
}

TArray<FNagaraGearItem> NagaraLoot::RollDrops(ENagaraDropSource Source, int32 ItemLevel, uint32 OwnedSetMask, int32& NextId,
	FRandomStream& Rng, const FNagaraLootTuning& T)
{
	TArray<FNagaraGearItem> Out;
	uint32 Mask = OwnedSetMask;
	auto Add = [&](ENagaraGearTier Tier)
	{
		FNagaraGearItem I = RollItem(Tier, ItemLevel, Mask, NextId, Rng, T, Source);
		if (I.Tier == ENagaraGearTier::Set && I.SetId >= 0)
		{
			Mask |= 1u << (I.SetId * PiecesPerSet + I.SetPiece);
		}
		Out.Add(MoveTemp(I));
	};
	switch (Source)
	{
	case ENagaraDropSource::Normal:
		if (Rng.FRand() < T.NormalDropChance) { Add(RollTier(Source, Rng)); }
		break;
	case ENagaraDropSource::Elite:
	{
		const int32 N = Rng.RandRange(1, 2);
		for (int32 i = 0; i < N; ++i) { Add(RollTier(Source, Rng)); }
		break;
	}
	case ENagaraDropSource::Cache:
		Add(RollTier(Source, Rng));
		break;
	case ENagaraDropSource::Bounty:
		Add(ENagaraGearTier::Set);                       // a bounty always gives a set piece
		Add(RollTier(Source, Rng));                      // and one elite roll
		break;
	case ENagaraDropSource::Boss:
	{
		TArray<ENagaraGearTier> Tiers;
		for (int32 i = 0; i < 3; ++i) { Tiers.Add(RollTier(Source, Rng)); }
		if (!Tiers.ContainsByPredicate([](ENagaraGearTier X) { return X >= ENagaraGearTier::Rare; }))
		{
			Tiers[0] = ENagaraGearTier::Rare;            // at least one Rare or better
		}
		for (ENagaraGearTier X : Tiers) { Add(X); }
		break;
	}
	}
	return Out;
}

FNagaraGearStats NagaraLoot::SumStats(const TArray<FNagaraGearItem>& Worn, const FNagaraLootTuning& T)
{
	FNagaraGearStats S;
	S.Values.Init(0.f, AffixCountAll);
	for (const FNagaraGearItem& I : Worn)
	{
		if (!I.IsValid()) { continue; }
		for (const FNagaraAffixRoll& R : I.Main) { S.Values[int32(R.Affix)] += R.Value; }
		for (const FNagaraAffixRoll& R : I.Affixes) { S.Values[int32(R.Affix)] += R.Value; }
	}
	auto Cap = [&S](ENagaraAffix A, float Max) { S.Values[int32(A)] = FMath::Min(S.Values[int32(A)], Max); };
	Cap(ENagaraAffix::Damage, T.CapDamage);
	Cap(ENagaraAffix::MaxHealth, T.CapHealth);
	Cap(ENagaraAffix::CritChance, T.CapCritChance);
	Cap(ENagaraAffix::Lifesteal, T.CapLifesteal);
	Cap(ENagaraAffix::MoveSpeed, T.CapMoveSpeed);
	Cap(ENagaraAffix::DodgeCost, T.CapDodgeCost);
	Cap(ENagaraAffix::PerfectBlockWindow, T.CapPerfectBlockMs);
	return S;
}

FNagaraGearItem NagaraLoot::DeathKeep(TArray<FNagaraGearItem>& Worn, TArray<FNagaraGearItem>& Bag, int32 PickIndex)
{
	FNagaraGearItem Kept;
	if (Worn.IsValidIndex(PickIndex))
	{
		Kept = Worn[PickIndex];
	}
	else if (Bag.IsValidIndex(PickIndex - Worn.Num()))
	{
		Kept = Bag[PickIndex - Worn.Num()];
	}
	Worn.Reset();
	Bag.Reset();
	return Kept;
}

FLinearColor NagaraLoot::TierColour(ENagaraGearTier Tier)
{
	switch (Tier)
	{
	// 2026-11-30 round 2: the first, pastel colours read as white in the beams; more saturated, still no emerald or red
	case ENagaraGearTier::Magic: return FLinearColor(0.2f, 0.42f, 1.0f);       // deep blue
	case ENagaraGearTier::Rare: return FLinearColor(1.0f, 0.66f, 0.12f);       // amber gold
	case ENagaraGearTier::Legendary: return FLinearColor(1.0f, 0.84f, 0.4f);   // warm gold, the brightest beam
	case ENagaraGearTier::Set: return FLinearColor(0.4f, 0.95f, 0.95f);        // cyan-white (not emerald)
	default: return FLinearColor(0.55f, 0.55f, 0.55f);                         // grey
	}
}

const TCHAR* NagaraLoot::TierName(ENagaraGearTier Tier)
{
	static const TCHAR* Names[] = { TEXT("COMMON"), TEXT("MAGIC"), TEXT("RARE"), TEXT("LEGENDARY"), TEXT("SET") };
	return Names[FMath::Clamp(int32(Tier), 0, 4)];
}

const TCHAR* NagaraLoot::AffixName(ENagaraAffix Affix)
{
	return GLootAffixes[FMath::Clamp(int32(Affix), 0, AffixCountAll - 1)].Name;
}

// ---- gear screen helpers
const TCHAR* NagaraLoot::SlotName(ENagaraGearSlot Slot)
{
	static const TCHAR* Names[] = { TEXT("WEAPON"), TEXT("ARMOUR"), TEXT("HELM"), TEXT("AMULET"), TEXT("RING") };
	return Names[FMath::Clamp(int32(Slot), 0, SlotCount - 1)];
}

const TCHAR* NagaraLoot::LegendaryName(ENagaraLegendary Legendary)
{
	// PLACEHOLDER names (Docs/Decisions.md, 2026-11-30)
	switch (Legendary)
	{
	case ENagaraLegendary::ExecutionersOath: return TEXT("EXECUTIONER'S OATH");
	case ENagaraLegendary::BreakersWeight: return TEXT("BREAKER'S WEIGHT");
	case ENagaraLegendary::AstraWeave: return TEXT("ASTRA WEAVE");
	default: return TEXT("");
	}
}

const TCHAR* NagaraLoot::LegendaryText(ENagaraLegendary Legendary)
{
	// PLACEHOLDER wording of the decided powers (Docs/Decisions.md, 2026-11-30); the powers themselves are loot task 6
	switch (Legendary)
	{
	case ENagaraLegendary::ExecutionersOath: return TEXT("An execution refills 25% Astra and heals 8%.");
	case ENagaraLegendary::BreakersWeight: return TEXT("Heavy attacks deal 60% more posture damage; light attacks 15% less damage.");
	case ENagaraLegendary::AstraWeave: return TEXT("An Astra within 1 s of a perfect block costs nothing (6 s cooldown).");
	default: return TEXT("");
	}
}

NagaraLoot::FNagaraWornPowers NagaraLoot::PowersOf(const TArray<FNagaraGearItem>& Worn)
{
	FNagaraWornPowers P;
	for (const FNagaraGearItem& I : Worn)
	{
		if (!I.IsValid()) { continue; }
		P.bExecutionersOath |= I.Legendary == ENagaraLegendary::ExecutionersOath;
		P.bBreakersWeight |= I.Legendary == ENagaraLegendary::BreakersWeight;
		P.bAstraWeave |= I.Legendary == ENagaraLegendary::AstraWeave;
	}
	return P;
}

float NagaraLoot::OutgoingDamageScale(const FNagaraGearStats& Stats)
{
	return 1.f + Stats.Get(ENagaraAffix::Damage) / 100.f;
}

float NagaraLoot::AstraDamageScale(const FNagaraGearStats& Stats)
{
	return 1.f + Stats.Get(ENagaraAffix::AstraDamage) / 100.f;
}

float NagaraLoot::LightDamageScale(const FNagaraWornPowers& Powers)
{
	return Powers.bBreakersWeight ? 0.85f : 1.f;
}

float NagaraLoot::HeavyPoiseScale(const FNagaraWornPowers& Powers)
{
	return Powers.bBreakersWeight ? 1.60f : 1.f;
}

NagaraLoot::FNagaraOathPay NagaraLoot::ExecutionPay(const FNagaraWornPowers& Powers, float MaxAstra, float MaxHealth)
{
	FNagaraOathPay Pay;
	if (Powers.bExecutionersOath)
	{
		Pay.Astra = 0.25f * FMath::Max(MaxAstra, 0.f);
		Pay.Heal = 0.08f * FMath::Max(MaxHealth, 0.f);
	}
	return Pay;
}

bool NagaraLoot::AstraWeaveIsFree(const FNagaraWornPowers& Powers, double Now, double LastPerfectBlockTime, double LastFreeWeaveTime)
{
	return Powers.bAstraWeave && (Now - LastPerfectBlockTime) <= 1.0 && (Now - LastFreeWeaveTime) >= 6.0;
}

const TCHAR* NagaraLoot::MakerName(ENagaraGearMaker Maker)
{
	switch (Maker)
	{
	case ENagaraGearMaker::SaltCompany: return TEXT("SALT COMPANY");
	case ENagaraGearMaker::AshVow: return TEXT("ASH VOW");
	case ENagaraGearMaker::Tollkeeper: return TEXT("TOLLKEEPER");
	case ENagaraGearMaker::Rootborn: return TEXT("ROOTBORN");
	default: return TEXT("KINGDOM");
	}
}

FString NagaraLoot::StoryLine(const FNagaraGearItem& Item)
{
	// PLACEHOLDER lines. They name a maker's habit, not a solved mystery.
	if (!Item.IsValid() || Item.Maker == ENagaraGearMaker::Rootborn)
	{
		return Item.IsValid() && Item.Maker == ENagaraGearMaker::Rootborn ? FString(TEXT("Grown, not made.")) : FString();
	}
	switch (Item.Maker)
	{
	case ENagaraGearMaker::SaltCompany: return TEXT("Paid for in timber. The tally is still open.");
	case ENagaraGearMaker::AshVow: return TEXT("A name on the roll. Someone crossed it out.");
	case ENagaraGearMaker::Tollkeeper: return TEXT("Passage, paid. The payer was never counted.");
	default: return TEXT("Made for a levy that was never called.");
	}
}

FString NagaraLoot::ItemName(const FNagaraGearItem& Item)
{
	FString N = FString::Printf(TEXT("%s %s"), TierName(Item.Tier), SlotName(Item.Slot));
	if (Item.Legendary != ENagaraLegendary::None)
	{
		N += FString::Printf(TEXT(" - %s"), LegendaryName(Item.Legendary));
	}
	return N;
}

FString NagaraLoot::FormatAffix(ENagaraAffix Affix, float Value)
{
	// a dodge cost value is a reduction: +5 means the dodge costs 5% less
	const float Shown = Affix == ENagaraAffix::DodgeCost ? -Value : Value;
	const TCHAR* Sign = Shown < 0.f ? TEXT("-") : TEXT("+");
	const float A = FMath::Abs(Shown);
	if (Affix == ENagaraAffix::Poise)
	{
		return FString::Printf(TEXT("%s%.0f %s"), Sign, A, AffixName(Affix));
	}
	if (Affix == ENagaraAffix::PerfectBlockWindow)
	{
		return FString::Printf(TEXT("%s%.0f MS %s"), Sign, A, AffixName(Affix));
	}
	return FString::Printf(TEXT("%s%.1f%% %s"), Sign, A, AffixName(Affix));
}

TArray<float> NagaraLoot::ItemStats(const FNagaraGearItem& Item)
{
	TArray<float> V;
	V.Init(0.f, AffixCountAll);
	if (!Item.IsValid())
	{
		return V;
	}
	for (const TArray<FNagaraAffixRoll>* List : { &Item.Main, &Item.Affixes })
	{
		for (const FNagaraAffixRoll& R : *List)
		{
			V[FMath::Clamp(int32(R.Affix), 0, AffixCountAll - 1)] += R.Value;
		}
	}
	return V;
}

TArray<FNagaraAffixRoll> NagaraLoot::CompareItems(const FNagaraGearItem& New, const FNagaraGearItem& Worn)
{
	const TArray<float> A = ItemStats(New);
	const TArray<float> B = ItemStats(Worn);
	TArray<FNagaraAffixRoll> Out;
	for (int32 i = 0; i < AffixCountAll; ++i)
	{
		const float D = A[i] - B[i];
		if (!FMath::IsNearlyZero(D, 0.05f))
		{
			FNagaraAffixRoll R;
			R.Affix = ENagaraAffix(i);
			R.Value = D;
			Out.Add(R);
		}
	}
	return Out;
}
