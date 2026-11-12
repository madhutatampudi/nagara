// NAGARA - pure world rules.

#include "NagaraWorldTypes.h"

ENagaraSpikePhase NagaraWorld::SpikePhaseAt(float Time, float RestTime, float WarnTime, float UpTime, float DownTime, float& OutHeightAlpha)
{
	RestTime = FMath::Max(RestTime, 0.f);
	WarnTime = FMath::Max(WarnTime, 0.f);
	UpTime = FMath::Max(UpTime, 0.f);
	DownTime = FMath::Max(DownTime, 0.f);
	const float Cycle = RestTime + WarnTime + UpTime + DownTime;
	if (Cycle <= KINDA_SMALL_NUMBER)
	{
		OutHeightAlpha = 0.f;
		return ENagaraSpikePhase::Rest;
	}

	constexpr float WarnHeight = 0.15f;
	float T = FMath::Fmod(Time, Cycle);
	if (T < 0.f)
	{
		T += Cycle;
	}

	if (T < RestTime)
	{
		OutHeightAlpha = 0.f;
		return ENagaraSpikePhase::Rest;
	}
	T -= RestTime;
	if (T < WarnTime)
	{
		OutHeightAlpha = WarnHeight;
		return ENagaraSpikePhase::Warn;
	}
	T -= WarnTime;
	if (T < UpTime)
	{
		OutHeightAlpha = 1.f;
		return ENagaraSpikePhase::Up;
	}
	T -= UpTime;
	OutHeightAlpha = DownTime > 0.f ? 1.f - T / DownTime : 0.f;
	return ENagaraSpikePhase::Down;
}

float NagaraWorld::SwingAngleAt(float Time, float AmplitudeDeg, float PeriodSeconds, float PhaseOffset)
{
	if (PeriodSeconds <= KINDA_SMALL_NUMBER)
	{
		return 0.f;
	}
	return AmplitudeDeg * FMath::Sin(UE_TWO_PI * (Time / PeriodSeconds + PhaseOffset));
}

FString NagaraWorld::ValidateRoute(const TArray<FNagaraRoomInfo>& Rooms)
{
	if (Rooms.Num() < 2)
	{
		return TEXT("a route needs at least two rooms");
	}

	TArray<const FNagaraRoomInfo*> Ordered;
	Ordered.Init(nullptr, Rooms.Num());
	for (const FNagaraRoomInfo& Room : Rooms)
	{
		if (!Ordered.IsValidIndex(Room.RouteIndex))
		{
			return FString::Printf(TEXT("route index %d is outside 0..%d"), Room.RouteIndex, Rooms.Num() - 1);
		}
		if (Ordered[Room.RouteIndex])
		{
			return FString::Printf(TEXT("route index %d is used twice"), Room.RouteIndex);
		}
		Ordered[Room.RouteIndex] = &Room;
	}

	if (Ordered[0]->Type != ENagaraRoomType::Start)
	{
		return TEXT("the first room is not a Start room");
	}
	const ENagaraRoomType LastType = Ordered.Last()->Type;
	if (LastType != ENagaraRoomType::Landmark && LastType != ENagaraRoomType::Boss && LastType != ENagaraRoomType::Elite)
	{
		return TEXT("the last room is not a Landmark, Elite or Boss room");
	}
	for (int32 i = 0; i < Ordered.Num(); ++i)
	{
		if (i > 0 && Ordered[i]->NumEntrances < 1)
		{
			return FString::Printf(TEXT("room %d has no entrance"), i);
		}
		if (i < Ordered.Num() - 1 && Ordered[i]->NumExits < 1)
		{
			return FString::Printf(TEXT("room %d has no exit"), i);
		}
	}
	return FString();
}
