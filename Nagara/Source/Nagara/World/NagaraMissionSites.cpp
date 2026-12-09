// NAGARA - where world 1's side missions stand (see NagaraMissionSites.h).

#include "NagaraMissionSites.h"
#include "NagaraTerrain.h"

namespace
{
	const float GMissionSpacing = 6000.f;      // cm between any two mission sites (and a cache from any trail end or camp)
	const float GCacheMinOff = 4000.f;         // cm from the nearest trail centre line: a real walk off the trail
	const float GCacheMaxOff = 12000.f;        // cm: the clue stone still points at something findable
	const float GCacheMaxSlope = 30.f;         // degrees
	const float GCacheMinOutline = 1500.f;     // cm inside the world's outline
	const int32 GCacheTries = 600;
	const int32 GCacheCount = 2;

	/** Nearest point on any trail's centre line to P, measured over every segment (the trail map stops at 40 m) */
	float MissionSitesNearestTrail(const FNagaraTerrain& T, const FVector2D& P, int32& OutTrail, FVector2D& OutPoint)
	{
		float Best = BIG_NUMBER;
		OutTrail = INDEX_NONE;
		OutPoint = P;
		for (int32 t = 0; t < T.Trails.Num(); ++t)
		{
			const TArray<FVector2D>& L = T.Trails[t].Points;
			for (int32 i = 0; i + 1 < L.Num(); ++i)
			{
				const FVector2D AB = L[i + 1] - L[i];
				const float Len2 = AB.SizeSquared();
				const float U = Len2 > KINDA_SMALL_NUMBER ? FMath::Clamp(FVector2D::DotProduct(P - L[i], AB) / Len2, 0.f, 1.f) : 0.f;
				const FVector2D Q = L[i] + AB * U;
				const float D = FVector2D::Distance(P, Q);
				if (D < Best)
				{
					Best = D;
					OutTrail = t;
					OutPoint = Q;
				}
			}
		}
		return Best;
	}

	/** Where a mission at the end of trail t stands: a site end's pad, otherwise the clearing the planner picked */
	FVector2D MissionSitesEndPoint(const FNagaraTerrain& T, int32 t)
	{
		const FNagaraTrail& Tr = T.Trails[t];
		return Tr.End == ENagaraTrailEnd::Site && T.Sites.IsValidIndex(Tr.EndSite) ? T.Sites[Tr.EndSite].Local : Tr.Points.Last();
	}
}

const TCHAR* NagaraMissions::KindName(ENagaraMissionKind Kind)
{
	switch (Kind)
	{
	case ENagaraMissionKind::Bounty: return TEXT("Bounty");
	case ENagaraMissionKind::Rescue: return TEXT("Rescue");
	case ENagaraMissionKind::Cave: return TEXT("Cave");
	case ENagaraMissionKind::CacheHunt: return TEXT("CacheHunt");
	case ENagaraMissionKind::ShrineTrial: return TEXT("ShrineTrial");
	}
	return TEXT("Unknown");
}

TArray<FNagaraMissionSite> NagaraMissions::AssignSites(const FNagaraTerrain& T, int32 TrailSeed)
{
	TArray<FNagaraMissionSite> Out;
	if (T.Trails.Num() == 0 || !T.Sites.IsValidIndex(T.StartSite))
	{
		return Out;
	}
	FRandomStream Rng(TrailSeed * 31 + 7);
	TArray<int32> Dungeons, Quests;
	for (int32 t = 0; t < T.Trails.Num(); ++t)
	{
		if (T.Trails[t].End == ENagaraTrailEnd::Dungeon)
		{
			Dungeons.Add(t);
		}
		else if (T.Trails[t].End == ENagaraTrailEnd::SideQuest)
		{
			Quests.Add(t);
		}
	}
	TArray<int32> Used;
	auto Take = [&](TArray<int32>& From) -> int32
	{
		if (From.Num() == 0)
		{
			return INDEX_NONE;
		}
		const int32 Pick = From[Rng.RandRange(0, From.Num() - 1)];
		From.Remove(Pick);
		return Pick;
	};
	// the farthest site end from the start whose site is a camp (bPreferCamp) or a clearing or camp, not yet used
	const FVector2D Start = T.Sites[T.StartSite].Local;
	auto Fallback = [&](bool bPreferCamp) -> int32
	{
		for (int32 Pass = bPreferCamp ? 0 : 1; Pass < 2; ++Pass)
		{
			int32 Best = INDEX_NONE;
			float BestD = -1.f;
			for (int32 t = 0; t < T.Trails.Num(); ++t)
			{
				const FNagaraTrail& Tr = T.Trails[t];
				if (Tr.End != ENagaraTrailEnd::Site || !T.Sites.IsValidIndex(Tr.EndSite) || Used.Contains(t))
				{
					continue;
				}
				const ENagaraChunkType Type = T.Sites[Tr.EndSite].Chunk.Type;
				if (Type != ENagaraChunkType::Camp && (Pass == 0 || Type != ENagaraChunkType::Clearing))
				{
					continue;
				}
				const float D = FVector2D::Distance(Start, MissionSitesEndPoint(T, t));
				if (D > BestD)
				{
					BestD = D;
					Best = t;
				}
			}
			if (Best != INDEX_NONE)
			{
				return Best;
			}
		}
		return INDEX_NONE;
	};
	auto Place = [&](ENagaraMissionKind Kind, int32 Trail)
	{
		if (Trail == INDEX_NONE)
		{
			return;
		}
		Used.Add(Trail);
		FNagaraMissionSite& S = Out.AddDefaulted_GetRef();
		S.Kind = Kind;
		S.TrailIndex = Trail;
		S.Local = MissionSitesEndPoint(T, Trail);
	};

	// the cave needs the steep face a dungeon end has, so it never falls back; the others do
	Place(ENagaraMissionKind::Cave, Take(Dungeons));
	const int32 BountyEnd = Take(Dungeons);
	const int32 RescueEnd = Take(Quests);
	const int32 TrialEnd = Take(Quests);
	Place(ENagaraMissionKind::Bounty, BountyEnd != INDEX_NONE ? BountyEnd : Fallback(false));
	Place(ENagaraMissionKind::Rescue, RescueEnd != INDEX_NONE ? RescueEnd : Fallback(true));
	Place(ENagaraMissionKind::ShrineTrial, TrialEnd != INDEX_NONE ? TrialEnd : Fallback(false));

	// two caches off the trails: random tries that pass the cheap tests, one walk flood for all of them, then the
	// first reachable ones far enough from every mission, trail end and camp
	TArray<FVector2D> Avoid;
	for (const FNagaraMissionSite& S : Out)
	{
		Avoid.Add(S.Local);
	}
	for (int32 t = 0; t < T.Trails.Num(); ++t)
	{
		Avoid.Add(MissionSitesEndPoint(T, t));
	}
	for (const FNagaraSite& Site : T.Sites)
	{
		if (Site.Chunk.Type == ENagaraChunkType::Camp)
		{
			Avoid.Add(Site.Local);
		}
	}
	struct FCacheTry
	{
		FVector2D P;
		int32 Trail = INDEX_NONE;
		FVector2D Clue;
	};
	TArray<FCacheTry> Tries;
	TArray<FVector2D> TryPoints;
	for (int32 i = 0; i < GCacheTries; ++i)
	{
		const FVector2D P(Rng.FRandRange(0.f, T.SizeX), Rng.FRandRange(-T.SizeY * 0.5f, T.SizeY * 0.5f));
		if (!NagaraTerrain::OnMap(T, P) || NagaraTerrain::SampleEdgeDistance(T, P) < GCacheMinOutline || NagaraTerrain::SampleWaterDepth(T, P) > 0.f
			|| NagaraTerrain::SlopeDegAt(T, P) > GCacheMaxSlope)
		{
			continue;
		}
		FCacheTry C;
		C.P = P;
		const float Off = MissionSitesNearestTrail(T, P, C.Trail, C.Clue);
		if (Off < GCacheMinOff || Off > GCacheMaxOff)
		{
			continue;
		}
		Tries.Add(C);
		TryPoints.Add(P);
	}
	const TArray<bool> Reached = NagaraTerrain::ReachableFromStart(T, TryPoints);
	int32 Caches = 0;
	for (int32 i = 0; i < Tries.Num() && Caches < GCacheCount; ++i)
	{
		if (!Reached[i])
		{
			continue;
		}
		bool bClear = true;
		for (const FVector2D& A : Avoid)
		{
			bClear &= FVector2D::Distance(A, Tries[i].P) >= GMissionSpacing;
		}
		if (!bClear)
		{
			continue;
		}
		FNagaraMissionSite& S = Out.AddDefaulted_GetRef();
		S.Kind = ENagaraMissionKind::CacheHunt;
		S.Local = Tries[i].P;
		S.TrailIndex = Tries[i].Trail;
		S.ClueLocal = Tries[i].Clue;
		Avoid.Add(S.Local);
		++Caches;
	}
	return Out;
}

FString NagaraMissions::Validate(const FNagaraTerrain& T, const TArray<FNagaraMissionSite>& Sites)
{
	const ENagaraMissionKind Kinds[] = { ENagaraMissionKind::Bounty, ENagaraMissionKind::Rescue, ENagaraMissionKind::Cave,
		ENagaraMissionKind::ShrineTrial, ENagaraMissionKind::CacheHunt };
	for (const ENagaraMissionKind Kind : Kinds)
	{
		const int32 Want = Kind == ENagaraMissionKind::CacheHunt ? 2 : 1;
		int32 Have = 0;
		for (const FNagaraMissionSite& S : Sites)
		{
			Have += S.Kind == Kind ? 1 : 0;
		}
		if (Have != Want)
		{
			return FString::Printf(TEXT("%d %s sites (want %d)"), Have, KindName(Kind), Want);
		}
	}
	for (int32 i = 0; i < Sites.Num(); ++i)
	{
		for (int32 j = i + 1; j < Sites.Num(); ++j)
		{
			const float D = FVector2D::Distance(Sites[i].Local, Sites[j].Local);
			if (D < GMissionSpacing)
			{
				return FString::Printf(TEXT("%s and %s only %.0f m apart (want %.0f)"), KindName(Sites[i].Kind), KindName(Sites[j].Kind), D / 100.f, GMissionSpacing / 100.f);
			}
		}
	}
	for (const FNagaraMissionSite& S : Sites)
	{
		if (S.Kind == ENagaraMissionKind::Cave && !(T.Trails.IsValidIndex(S.TrailIndex) && T.Trails[S.TrailIndex].End == ENagaraTrailEnd::Dungeon))
		{
			return FString::Printf(TEXT("the cave is not on a dungeon end (trail %d)"), S.TrailIndex);
		}
	}
	return FString();
}

FString NagaraMissions::Describe(const TArray<FNagaraMissionSite>& Sites)
{
	if (Sites.Num() == 0)
	{
		return TEXT("no mission sites");
	}
	TArray<FString> Parts;
	for (const FNagaraMissionSite& S : Sites)
	{
		Parts.Add(FString::Printf(TEXT("%s t%d (%.0f, %.0f m)"), KindName(S.Kind), S.TrailIndex, S.Local.X / 100.f, S.Local.Y / 100.f));
	}
	return FString::Printf(TEXT("%d sites: %s"), Sites.Num(), *FString::Join(Parts, TEXT(", ")));
}
