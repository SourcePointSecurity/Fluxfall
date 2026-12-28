#pragma once
#include "CoreMinimal.h"

namespace Longreach
{
constexpr int32 First=52;
constexpr int32 Total=12;
constexpr double Run=3040.,Hook=3420.,Width=196.;
struct FPort
{
    FVector At;
    double Yaw;
};
struct FLane
{
    FVector Start,Axis;
    double Yaw;
    FVector At(double X,double Y,double Z=0) const
    {
        return Start+FVector(Axis.X*X-Axis.Y*Y,Axis.Y*X+Axis.X*Y,Z);
    }
    FVector Local(FVector Position) const
    {
        const FVector A=Position-Start;
        return {A.X*Axis.X+A.Y*Axis.Y,A.Y*Axis.X-A.X*Axis.Y,A.Z};
    }
};
struct FPlan
{
    int32 Id=-1;
    TArray<FPort> Near,Far,Doors,Facades,Story,Consoles;
    TArray<FLane> Lanes;
    int32 Family()const{return Id/4;}
    bool Present()const{return Id>=0&&Id<Total;}
    int32 Pad(FVector Position)const
    {
        for(int32 I=0;I<Lanes.Num();++I)
        {
            const auto P=Lanes[I].Local(Position);
            if(P.X*P.X+P.Y*P.Y<=Width*Width&&P.Z>=-1.&&P.Z<=122.)return I;
        }
        return INDEX_NONE;
    }
};
}

