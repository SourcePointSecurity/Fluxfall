#pragma once
#include "CoreMinimal.h"

// Indices are into the caller's unmodified FluxObjectiveSites array.
// Locations are in centimetres. No world queries, allocations or global RNG.
namespace TempestRoutes
{
struct FRoute
{
    int32 Start=INDEX_NONE, Via=INDEX_NONE, Finish=INDEX_NONE, Alternate=INDEX_NONE;
    float Seconds=0, Distance=0, AlternateDistance=0;
    bool Valid() const { return Start>=0 && Via>=0 && Finish>=0; }
};

// The central introduction is untimed. Reserve at least 16.5 m along
// both axes from the 96.5 m perimeter spawn lines (the closest of 24 spawns).
inline bool Eligible(const FVector& P)
{
    // Cardinal rotations in UE can put an 80 m rally a fraction of a
    // millimetre over the exact grid edge. Only tolerate that rounding.
    constexpr double GridEdge=8000.+.01;
    return FMath::Abs(P.Z)<60. && FMath::Abs(P.X)<=GridEdge && FMath::Abs(P.Y)<=GridEdge
        && P.X*P.X+P.Y*P.Y>=3200.*3200.;
}

inline double Leg(const FVector& A,const FVector& B)
{
    const FVector D=B-A;
    const double Sq=D.X*D.X+D.Y*D.Y;
    if (Sq<2950.*2950. || Sq>17600.*17600.) return 0.;
    // Avoid crossing the deployment zone, even when neither stop is in it.
    const double T=FMath::Max(0.,FMath::Min(1.,-(A.X*D.X+A.Y*D.Y)/Sq));
    const FVector Nearest=A+D*T;
    return Nearest.X*Nearest.X+Nearest.Y*Nearest.Y<1400.*1400. ? 0. : FMath::Sqrt(Sq);
}

inline FRoute Pick(const TArray<FVector>& Sites,int32 Seed,int32 PreferredStart=INDEX_NONE)
{
    FRoute Best;
    const int32 N=Sites.Num();
    if (N<3 || N>5) return Best;
    const bool HasPreference=PreferredStart>=0 && PreferredStart<N;
    const FVector Approach=HasPreference ? Sites[PreferredStart] : FVector::ZeroVector;
    FRandomStream Local(int32(uint32(Seed)^0x5DAD917Bu));
    double Cost=1.e12;
    for (int32 I=0; I<N; ++I)
    for (int32 J=0; J<N; ++J)
    {
        const FVector A=Sites[I], C=Sites[J];
        // Across the diagonal, the two other quadrants form opposing flanks.
        if (!Eligible(A) || !Eligible(C) || A.X*C.X>=0 || A.Y*C.Y>=0) continue;
        double Path[2]={1.e10,1.e10};
        int32 Mid[2]={INDEX_NONE,INDEX_NONE};
        for (int32 K=0; K<N; ++K)
        {
            const FVector B=Sites[K];
            if (K==I || K==J || !Eligible(B) || (B.X*A.X>0)==(B.Y*A.Y>0)) continue;
            const double X=Leg(A,B), Y=Leg(B,C);
            if (X==0. || Y==0.) continue;
            const FVector U=B-A, V=C-B;
            const double Bend=U.X*V.Y-U.Y*V.X;
            // At least a 30 degree turn. Reject both straight runs and U-turns.
            if (FMath::Abs(Bend)<.5*X*Y) continue;
            const int32 Side=Bend>0 ? 1 : 0;
            if (X+Y<Path[Side]) { Mid[Side]=K; Path[Side]=X+Y; }
        }
        const int32 Fast=Path[0]<Path[1] ? 0 : 1, Other=1-Fast;
        if (Mid[Fast]==INDEX_NONE) continue;
        const double Short=Path[Fast];
        const bool Fork=Mid[Other]!=INDEX_NONE && Path[Other]<=Short*1.5;
        const double Long=Fork ? Path[Other] : Short;
        const double ApproachCm=FMath::Sqrt(FVector::DistSquared2D(Approach,A));
        // A balanced fork takes precedence over reusing the completed relay.
        const double Rank=(HasPreference && I==PreferredStart ? -5.e4 : 0.)+
            (Fork ? 0. : 1.e5)+ApproachCm+.18*Long+.22*(Long-Short)+Local.FRandRange(0.f,1250.f);
        if (Rank>=Cost) continue;
        Cost=Rank;
        Best.Start=I; Best.Finish=J; Best.Via=Mid[Fast];
        Best.Alternate=Fork ? Mid[Other] : INDEX_NONE;
        Best.Distance=float(Short);
        Best.AlternateDistance=Fork ? float(Long) : 0.f;
        Best.Seconds=float(14.+Long*1.48/595.);
    }
    return Best;
}
}
