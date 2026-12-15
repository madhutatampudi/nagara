// NAGARA - side mission rules (see the header).

#include "NagaraSideMissionRules.h"

ENagaraSideMissionState NagaraSideMission::Next(ENagaraSideMissionState State, ENagaraSideMissionEvent Event)
{
	switch (State)
	{
	case ENagaraSideMissionState::Hidden:
		if (Event == ENagaraSideMissionEvent::Discover) { return ENagaraSideMissionState::Found; }
		if (Event == ENagaraSideMissionEvent::Start) { return ENagaraSideMissionState::Active; }
		break;
	case ENagaraSideMissionState::Found:
		if (Event == ENagaraSideMissionEvent::Start) { return ENagaraSideMissionState::Active; }
		break;
	case ENagaraSideMissionState::Active:
		if (Event == ENagaraSideMissionEvent::Complete) { return ENagaraSideMissionState::Done; }
		if (Event == ENagaraSideMissionEvent::Fail) { return ENagaraSideMissionState::Failed; }
		break;
	case ENagaraSideMissionState::Failed:
		if (Event == ENagaraSideMissionEvent::Retry) { return ENagaraSideMissionState::Found; }
		break;
	case ENagaraSideMissionState::Done:
		break;
	}
	return State;
}

const TCHAR* NagaraSideMission::StateName(ENagaraSideMissionState State)
{
	switch (State)
	{
	case ENagaraSideMissionState::Hidden: return TEXT("Hidden");
	case ENagaraSideMissionState::Found: return TEXT("Found");
	case ENagaraSideMissionState::Active: return TEXT("Active");
	case ENagaraSideMissionState::Done: return TEXT("Done");
	case ENagaraSideMissionState::Failed: return TEXT("Failed");
	}
	return TEXT("?");
}

bool NagaraSideMission::IsPlayable(ENagaraMissionKind Kind)
{
	return Kind != ENagaraMissionKind::Cave;
}

float NagaraSideMission::StartRadius(ENagaraMissionKind Kind)
{
	switch (Kind)
	{
	case ENagaraMissionKind::ShrineTrial: return ShrineRingStart;
	case ENagaraMissionKind::CacheHunt: return 250.f;
	default: return 2500.f;
	}
}

bool NagaraSideMission::InRadius(float DistanceCm, float RadiusCm)
{
	return DistanceCm <= RadiusCm;
}

int32 NagaraSideMission::ShrineWaveSize(int32 Wave)
{
	return Wave <= 0 ? 3 : 4;
}

bool NagaraSideMission::ShrineWaveHasElite(int32 Wave)
{
	return Wave >= ShrineWaves - 1;
}

float NagaraSideMission::ShrineRingRadius(int32 Wave)
{
	return ShrineRingStart - ShrineRingShrink * float(FMath::Clamp(Wave, 0, ShrineWaves - 1));
}

bool NagaraSideMission::ShrineLeaveFails(float OutsideSeconds)
{
	return OutsideSeconds > ShrineLeaveSeconds;
}

float NagaraSideMission::ShrineOutsideTime(float Outside, float DeltaSeconds, bool bOutsideRing)
{
	return bOutsideRing ? Outside + FMath::Max(DeltaSeconds, 0.f) : 0.f;
}

bool NagaraSideMission::IsQuiet(int32 RaidersWoken)
{
	return RaidersWoken <= 0;
}

FNagaraMissionReward NagaraSideMission::RewardFor(ENagaraMissionKind Kind, bool bQuiet)
{
	FNagaraMissionReward R;
	switch (Kind)
	{
	case ENagaraMissionKind::Bounty:
		R.Source = ENagaraDropSource::Bounty;
		R.Gold = 100;
		break;
	case ENagaraMissionKind::ShrineTrial:
		R.Source = ENagaraDropSource::Elite;
		break;
	case ENagaraMissionKind::Rescue:
		R.Source = ENagaraDropSource::Cache;
		R.Gold = 60;
		R.bBonusRare = bQuiet;
		break;
	case ENagaraMissionKind::CacheHunt:
		R.Source = ENagaraDropSource::Cache;
		R.Gold = 40;
		break;
	case ENagaraMissionKind::Cave:
		R.Source = ENagaraDropSource::Normal;
		break;
	}
	return R;
}
