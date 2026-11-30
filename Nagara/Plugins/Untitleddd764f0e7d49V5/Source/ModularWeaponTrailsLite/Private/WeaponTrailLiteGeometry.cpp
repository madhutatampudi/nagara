// Copyright 2026 Xae Game Systems. All Rights Reserved.
#include "WeaponTrailLiteGeometry.h"

namespace WeaponTrailLite
{
    namespace
    {
        constexpr double MinTimeStep = 1.0e-6;
        constexpr double MaxAnglePerSection = UE_DOUBLE_PI / 45.0; // 4 degrees of blade rotation per section
        constexpr double MaxTravelPerSection = 0.15;               // fraction of the blade length per section

        // Cubic Hermite in time. Tangents are limited to twice the chord so a hitch after a fast motion cannot
        // throw the curve far outside the two samples.
        FVector Hermite(const FVector& P0, const FVector& P1, FVector M0, FVector M1, double S)
        {
            const double Chord = FVector::Dist(P0, P1);
            const double Limit = 2.0 * Chord;
            if (M0.SizeSquared() > Limit * Limit)
            {
                M0 = M0.GetSafeNormal() * Limit;
            }
            if (M1.SizeSquared() > Limit * Limit)
            {
                M1 = M1.GetSafeNormal() * Limit;
            }
            const double S2 = S * S;
            const double S3 = S2 * S;
            return (2.0 * S3 - 3.0 * S2 + 1.0) * P0 + (S3 - 2.0 * S2 + S) * M0 + (-2.0 * S3 + 3.0 * S2) * P1 +
                   (S3 - S2) * M1;
        }

        struct FScratch
        {
            TArray<FSample> Points;     // newest first, clipped to the lifetime
            TArray<FVector> VelStart;   // d(Start)/dt at each point
            TArray<FVector> VelEnd;     // d(End)/dt at each point
            TArray<int32> Subdivisions; // per segment
            TArray<FSample> Sections;   // final cross-sections, newest first
        };

        FScratch& Scratch()
        {
            // Geometry is built on the game thread only; reusing the buffers avoids per-frame allocations.
            static thread_local FScratch Instance;
            return Instance;
        }

        FVector Velocity(const FVector& Newer, const FVector& Older, double NewerTime, double OlderTime)
        {
            const double Dt = NewerTime - OlderTime;
            return Dt > MinTimeStep ? (Newer - Older) / Dt : FVector::ZeroVector;
        }
    }

    float FadeAlpha(float Age, float Lifetime, float FadeDuration)
    {
        if (Age >= Lifetime)
        {
            return 0.f;
        }
        if (FadeDuration <= KINDA_SMALL_NUMBER)
        {
            return 1.f;
        }
        const float T = FMath::Clamp((Lifetime - FMath::Max(Age, 0.f)) / FadeDuration, 0.f, 1.f);
        return T * T * (3.f - 2.f * T);
    }

    int32 SubdivisionsBetween(const FSample& A, const FSample& B)
    {
        const FVector EdgeA = A.End - A.Start;
        const FVector EdgeB = B.End - B.Start;
        const double LengthA = EdgeA.Size();
        const double LengthB = EdgeB.Size();
        const double Blade = FMath::Max(0.5 * (LengthA + LengthB), 1.0);

        double Angle = 0.0;
        if (LengthA > KINDA_SMALL_NUMBER && LengthB > KINDA_SMALL_NUMBER)
        {
            Angle = FMath::Acos(FMath::Clamp(FVector::DotProduct(EdgeA / LengthA, EdgeB / LengthB), -1.0, 1.0));
        }
        const double Travel = FMath::Max(FVector::Dist(A.Start, B.Start), FVector::Dist(A.End, B.End));

        const int32 ByAngle = FMath::CeilToInt32(Angle / MaxAnglePerSection);
        const int32 ByTravel = FMath::CeilToInt32(Travel / (MaxTravelPerSection * Blade));
        return FMath::Clamp(FMath::Max(ByAngle, ByTravel), 1, MaxSubdivisionsPerSegment);
    }

    int32 BuildStrip(TConstArrayView<FSample> OldestToNewest, const FBuildParams& Params, TArray<FVertex>& OutVertices,
                     FBox& OutLocalBounds)
    {
        OutVertices.Reset();
        OutLocalBounds = FBox(ForceInit);

        const double Lifetime = FMath::Max(Params.Lifetime, 0.01f);
        const int32 MaxSegments = FMath::Max(Params.MaxSegments, 1);
        FScratch& S = Scratch();

        // 1. Newest first, cut exactly at the lifetime.
        S.Points.Reset();
        for (int32 Index = OldestToNewest.Num() - 1; Index >= 0; --Index)
        {
            const FSample& Sample = OldestToNewest[Index];
            if (S.Points.Num() > 0 && S.Points.Last().Time - Sample.Time < MinTimeStep)
            {
                continue; // same moment twice (for example the live head and the last stored sample)
            }
            const double Age = Params.Now - Sample.Time;
            if (Age < Lifetime)
            {
                S.Points.Add(Sample);
                continue;
            }
            if (S.Points.Num() > 0)
            {
                const FSample& Younger = S.Points.Last();
                const double YoungerAge = Params.Now - Younger.Time;
                const double Alpha = FMath::Clamp((Lifetime - YoungerAge) / FMath::Max(Age - YoungerAge, MinTimeStep), 0.0, 1.0);
                FSample Clipped;
                Clipped.Start = FMath::Lerp(Younger.Start, Sample.Start, Alpha);
                Clipped.End = FMath::Lerp(Younger.End, Sample.End, Alpha);
                Clipped.Time = Params.Now - Lifetime;
                S.Points.Add(Clipped);
            }
            break;
        }

        // 2. Never more sampled segments than the budget (the oldest are dropped).
        if (S.Points.Num() > MaxSegments + 1)
        {
            S.Points.SetNum(MaxSegments + 1, EAllowShrinking::No);
        }
        const int32 NumPoints = S.Points.Num();
        if (NumPoints < 2)
        {
            return NumPoints;
        }
        const int32 NumSegments = NumPoints - 1;

        // 3. In-between sections, scaled down to stay inside the budget.
        S.Subdivisions.SetNumUninitialized(NumSegments);
        int32 Extra = 0;
        for (int32 Index = 0; Index < NumSegments; ++Index)
        {
            S.Subdivisions[Index] = Params.bSmooth ? SubdivisionsBetween(S.Points[Index], S.Points[Index + 1]) : 1;
            Extra += S.Subdivisions[Index] - 1;
        }
        const int32 AllowedExtra = MaxSegments - NumSegments;
        if (Extra > AllowedExtra)
        {
            for (int32& Count : S.Subdivisions)
            {
                Count = 1 + static_cast<int32>((static_cast<int64>(Count - 1) * AllowedExtra) / Extra);
            }
        }

        // 4. Velocities for the curve (finite differences in time; newer neighbour has the lower index).
        S.VelStart.SetNumUninitialized(NumPoints);
        S.VelEnd.SetNumUninitialized(NumPoints);
        for (int32 Index = 0; Index < NumPoints; ++Index)
        {
            const FSample& Newer = S.Points[FMath::Max(Index - 1, 0)];
            const FSample& Older = S.Points[FMath::Min(Index + 1, NumPoints - 1)];
            S.VelStart[Index] = Velocity(Newer.Start, Older.Start, Newer.Time, Older.Time);
            S.VelEnd[Index] = Velocity(Newer.End, Older.End, Newer.Time, Older.Time);
        }

        // 5. Cross-sections.
        S.Sections.Reset();
        for (int32 Index = 0; Index < NumSegments; ++Index)
        {
            const FSample& A = S.Points[Index];
            const FSample& B = S.Points[Index + 1];
            S.Sections.Add(A);

            const int32 Count = S.Subdivisions[Index];
            if (Count <= 1)
            {
                continue;
            }
            // Rigid-blade interpolation: find the point on the blade line that moved least between the two samples
            // (the pivot of the swing when the blade turns about a point on its own line), move that point along a
            // smooth curve and turn the blade around it. A blade turning about its hilt or the wrist then sweeps exact
            // circular arcs; any remaining translation is carried by the curve.
            const double Dt = B.Time - A.Time; // negative: B is older
            const FVector EdgeA = A.End - A.Start;
            const FVector EdgeB = B.End - B.Start;
            const double LengthA = EdgeA.Size();
            const double LengthB = EdgeB.Size();
            const FVector DirA = LengthA > KINDA_SMALL_NUMBER ? EdgeA / LengthA : FVector::UpVector;
            const FVector DirB = LengthB > KINDA_SMALL_NUMBER ? EdgeB / LengthB : DirA;
            const FVector EdgeChange = EdgeB - EdgeA;
            const double EdgeChangeSq = EdgeChange.SizeSquared();
            const double Pivot = EdgeChangeSq > KINDA_SMALL_NUMBER
                                     ? FMath::Clamp(-FVector::DotProduct(B.Start - A.Start, EdgeChange) / EdgeChangeSq, -0.5, 1.5)
                                     : 0.5;
            const FVector PivotA = A.Start + EdgeA * Pivot;
            const FVector PivotB = B.Start + EdgeB * Pivot;
            const FVector PivotVelA = S.VelStart[Index] * (1.0 - Pivot) + S.VelEnd[Index] * Pivot;
            const FVector PivotVelB = S.VelStart[Index + 1] * (1.0 - Pivot) + S.VelEnd[Index + 1] * Pivot;
            const FQuat Turn = FQuat::FindBetweenNormals(DirA, DirB);

            for (int32 Step = 1; Step < Count; ++Step)
            {
                const double T = static_cast<double>(Step) / Count;
                const FVector PivotT = Hermite(PivotA, PivotB, PivotVelA * Dt, PivotVelB * Dt, T);
                const FVector DirT = FQuat::Slerp(FQuat::Identity, Turn, T).RotateVector(DirA);
                const FVector EdgeT = DirT * FMath::Lerp(LengthA, LengthB, T);
                FSample Mid;
                Mid.Time = A.Time + Dt * T;
                Mid.Start = PivotT - EdgeT * Pivot;
                Mid.End = Mid.Start + EdgeT;
                S.Sections.Add(Mid);
            }
        }
        S.Sections.Add(S.Points.Last());

        // 6. Vertices.
        const int32 NumSections = S.Sections.Num();
        OutVertices.SetNumUninitialized(NumSections * 2);
        for (int32 Index = 0; Index < NumSections; ++Index)
        {
            const FSample& Section = S.Sections[Index];
            const float Age = static_cast<float>(FMath::Max(Params.Now - Section.Time, 0.0));
            const float AgeRatio = FMath::Clamp(Age / static_cast<float>(Lifetime), 0.f, 1.f);
            const uint8 Alpha = static_cast<uint8>(FMath::RoundToInt32(255.f * FadeAlpha(Age, Lifetime, Params.FadeDuration)));

            const FSample& Newer = S.Sections[FMath::Max(Index - 1, 0)];
            const FSample& Older = S.Sections[FMath::Min(Index + 1, NumSections - 1)];
            const FVector Along = ((Older.Start + Older.End) - (Newer.Start + Newer.End)).GetSafeNormal();
            const FVector EdgeDir = (Section.End - Section.Start).GetSafeNormal();
            FVector Normal = FVector::CrossProduct(Along, EdgeDir).GetSafeNormal();
            if (Normal.IsNearlyZero())
            {
                Normal = FVector::UpVector;
            }
            const FVector TangentX = Along.IsNearlyZero() ? FVector::CrossProduct(EdgeDir, Normal).GetSafeNormal() : Along;

            for (int32 Side = 0; Side < 2; ++Side)
            {
                FVertex& Vertex = OutVertices[Index * 2 + Side];
                const FVector Local = (Side == 0 ? Section.Start : Section.End) - Params.Origin;
                Vertex.Position = FVector3f(Local);
                Vertex.TangentX = FVector3f(TangentX);
                Vertex.TangentZ = FVector3f(Normal);
                Vertex.UV0 = FVector2f(AgeRatio, static_cast<float>(Side));
                Vertex.UV1 = FVector2f(Age, static_cast<float>(Side));
                Vertex.Alpha = Alpha;
                OutLocalBounds += Local;
            }
        }
        return NumSections;
    }
}
