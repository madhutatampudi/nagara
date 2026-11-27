// NAGARA - carves the fixed mission 1 path into the terrain (see NagaraTerrain.h, CarvePath and Mission1Route).

#include "NagaraTerrain.h"

namespace
{
	/** Distance from P to segment AB; OutT is where the closest point lies along AB (0..1). */
	float DistToSegment(const FVector2D& P, const FVector2D& A, const FVector2D& B, float& OutT)
	{
		const FVector2D AB = B - A;
		const float Len2 = FVector2D::DotProduct(AB, AB);
		const float T = Len2 > KINDA_SMALL_NUMBER ? FMath::Clamp(FVector2D::DotProduct(P - A, AB) / Len2, 0.f, 1.f) : 0.f;
		OutT = T;
		return FVector2D::Distance(P, A + AB * T);
	}
}

void NagaraTerrain::CarvePath(FNagaraTerrain& T, const TArray<FVector2D>& Route, float HalfWidth, float Blend)
{
	if (Route.Num() < 2 || T.NumX < 2 || T.NumY < 2 || T.Height.Num() != T.NumX * T.NumY)
	{
		return;
	}
	T.CarvedRoute = Route;
	T.CarvedHalfWidth = HalfWidth;
	T.CarvedBlend = Blend;
	// the path's height at each route point is the ground there now, so the path follows the land
	TArray<float> NodeHeight;
	for (const FVector2D& P : Route)
	{
		NodeHeight.Add(SampleHeight(T, P));
	}
	const float EffBlend = FMath::Max(Blend * 1.45f, 1.f);
	const float Reach = HalfWidth + EffBlend;
	for (int32 Y = 0; Y < T.NumY; ++Y)
	{
		for (int32 X = 0; X < T.NumX; ++X)
		{
			const FVector2D P = T.SampleLocal(X, Y);
			float Best = BIG_NUMBER;
			float TargetH = 0.f;
			for (int32 i = 0; i + 1 < Route.Num(); ++i)
			{
				float U = 0.f;
				const float D = DistToSegment(P, Route[i], Route[i + 1], U);
				if (D < Best)
				{
					Best = D;
					TargetH = FMath::Lerp(NodeHeight[i], NodeHeight[i + 1], U);
				}
			}
			if (Best > Reach)
			{
				continue;
			}
			// Keep inner corridor and pad apron level; only roughen outer canyon cut banks beyond pad rims
			const float W = Best <= HalfWidth ? 1.f : FMath::Clamp(1.f - (Best - HalfWidth) / EffBlend, 0.f, 1.f);
			const float RimNoise = (Best > HalfWidth + 240.f) ? FMath::PerlinNoise2D(P * 0.0014f) * 140.f * FMath::Sin(W * PI) : 0.f;
			const int32 Idx = T.Index(X, Y);
			T.Height[Idx] = FMath::Lerp(T.Height[Idx], TargetH + RimNoise, W * W * (3.f - 2.f * W));
		}
	}
}

TArray<FVector2D> NagaraTerrain::Mission1Route(const FNagaraTerrain& T)
{
	// start and goal are the generator's own sites, so the path meets the spawn and the goal; four bends between
	// them, as fractions of the level's length (X) and width (Y)
	TArray<FVector2D> Route;
	Route.Add(T.Sites[T.StartSite].Local);
	static const float Fx[] = { 0.25f, 0.40f, 0.55f, 0.70f };
	static const float Fy[] = { 0.10f, -0.08f, 0.12f, -0.05f };
	for (int32 i = 0; i < 4; ++i)
	{
		Route.Add(FVector2D(T.SizeX * Fx[i], T.SizeY * Fy[i]));
	}
	Route.Add(T.Sites[T.GoalSite].Local);
	return Route;
}
