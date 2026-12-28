#pragma once
#include "CoreMinimal.h"

namespace Undertow
{
constexpr int32 First=44;
constexpr double Period=9.4,Charge=1.9,Surge=3.6;
constexpr double Spread=156.,Ceiling=254.;
constexpr float Boost=1.56f;
enum class EPhase : uint8 { Wait, Charging, Live };

inline double Cycle(double T){return T-FMath::FloorToDouble(T/Period)*Period;}
inline EPhase Phase(double T)
{
    const double U=Cycle(T);
    return U<Charge?EPhase::Charging:U<Charge+Surge?EPhase::Live:EPhase::Wait;
}
inline double Left(double T)
{
    const double U=Cycle(T);
    return (U<Charge?Charge:U<Charge+Surge?Charge+Surge:Period)-U;
}
// Opposing shutters transfer the firing line without ever touching the
// pawn channel. Full clearance on the pressure side for the whole surge.
inline double GateLift(double T,bool Opposite)
{
    const double U=Cycle(T);
    double H=U<Charge+Surge?(U-.48)/1.30:1.-(U-Charge-Surge)/1.22;
    H=FMath::Min(1.,FMath::Max(0.,H));
    H=H*H*(3.-2.*H);
    return 199.*(Opposite?1.-H:H);
}
struct FRun
{
    FVector Center,Axis;
    double Half;
    FVector At(double U,double V,double Z=0.)const
    {
        return Center+FVector(Axis.X*U-Axis.Y*V,Axis.Y*U+Axis.X*V,Z);
    }
    FVector Local(FVector P)const
    {
        const FVector D=P-Center;
        return {D.X*Axis.X+D.Y*Axis.Y,D.Y*Axis.X-D.X*Axis.Y,D.Z};
    }
    bool On(FVector P)const
    {
        const FVector Q=Local(P);
        return FMath::Abs(Q.X)<=Half&&FMath::Abs(Q.Y)<=Spread&&Q.Z>=-6.&&Q.Z<=Ceiling;
    }
    bool CanRide(FVector P,FVector Intent)const
    {
        const FVector Q=Local(P);
        if(!On(P)||Q.Z>123.)return false;
        const double D=Axis.X*Intent.X+Axis.Y*Intent.Y;
        return D>.36&&D*D>.55*(Intent.X*Intent.X+Intent.Y*Intent.Y);
    }
    // Earliest entry in a swept, finite volume. Include bolts starting inside.
    double Cut(FVector A,FVector B)const
    {
        const FVector P=Local(A),Q=Local(B);
        double NearT=0.,FarT=1.;
        auto Slab=[&](double X,double End,double Lo,double Hi)
        {
            const double DX=End-X;
            if(FMath::Abs(DX)<1.e-7)return X>=Lo&&X<=Hi;
            const double L=(Lo-X)/DX,R=(Hi-X)/DX;
            NearT=FMath::Max(NearT,FMath::Min(L,R));
            FarT=FMath::Min(FarT,FMath::Max(L,R));
            return NearT<=FarT;
        };
        if(!Slab(P.X,Q.X,-Half,Half)||!Slab(P.Y,Q.Y,-Spread,Spread)||!Slab(P.Z,Q.Z,0.,Ceiling))return -1.;
        return NearT;
    }
    double GapSquared(FVector P)const
    {
        const FVector Q=Local(P);
        const double A=FMath::Max(0.,FMath::Abs(Q.X)-Half),B=FMath::Max(0.,FMath::Abs(Q.Y)-Spread);
        return A*A+B*B;
    }
};

struct FPort { FVector At; double Yaw; };
struct FPlan
{
    int32 Id=-1;
    FVector Stand=FVector::ZeroVector;
    double Yaw=0.;
    TArray<FPort> Doors;
    TArray<FRun> Runs;
    bool Present() const {return Id>=0&&Id<8;}
    int32 Theme() const {return Id/2;}
    int32 Lane(FVector P)const
    {
        for(int32 I=0;I<Runs.Num();++I)if(Runs[I].On(P))return I;
        return INDEX_NONE;
    }
    double Nearest(FVector P,int32& Pick)const
    {
        double Best=1.e20;
        Pick=INDEX_NONE;
        for(int32 I=0;I<Runs.Num();++I)
        {
            const double D=Runs[I].GapSquared(P);
            if(D<Best){Best=D;Pick=I;}
        }
        return FMath::Sqrt(Best);
    }
    bool Intercept(FVector A,FVector B,FVector& Contact)const
    {
        double T=2.;
        for(const FRun& Run:Runs)
        {
            const double Hit=Run.Cut(A,B);
            if(Hit>=0.&&Hit<T)T=Hit;
        }
        if(T>1.)return false;
        Contact=A+(B-A)*T;
        return true;
    }
};
}
