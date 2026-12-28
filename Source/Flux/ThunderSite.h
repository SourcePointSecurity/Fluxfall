#pragma once
#include "ThunderRules.h"

namespace Thunder
{
struct FSite
{
    // The full moving silhouette fits inside this prism, including the
    // negative-X tail. A round turn in place never enlarges the footprint.
    template<class T>
    static bool Room(const T& Nav,const FVector& P,int K)
    {
        if(!Nav.Connected(P)||!Nav.Walkable(P))return false;
        const auto R=Radius(K);
        for(int I=-1;I<=1;++I)for(int J=-1;J<=1;++J)
        {
            const FVector At=P+FVector(I*R,J*R,0.);
            if(!Nav.Walkable(At)||FMath::Abs(Nav.OnFloor(At).Z-P.Z)>6.)return false;
        }
        return true;
    }

    template<class T>
    static bool Road(const T& Nav,FVector A,FVector B,int K)
    {
        if(FMath::Abs(A.Z-B.Z)>5.)return false;
        const int N=FMath::Max(1,FMath::CeilToInt((B-A).Size2D()/48.));
        for(int I=1;I<=N;++I)
        {
            const auto P=A+(B-A)*(double(I)/N);
            if(!Room(Nav,P,K))return false;
        }
        return true;
    }
    static FVector Try(FVector From,double Yaw,int Round,int Step)
    {
        // Search near the edge of the reticle before trying the rest of
        // the floor. Yaw is a fixed snapshot throughout each batch.
        constexpr int Turn[]={15,-15,0,32,-32,55,-55,80,-80,110,-110,146,-146,180};
        constexpr int Dist[]={1820,2260,1460,2670,2070,1580,2450,3010,3200,2540,2820,3080};
        const double Angle=Yaw+((Round&1)?-1.:1.)*Turn[Step%14]+(Round/3)*6.;
        return From+FRotator(0,Angle,0).Vector()*Dist[Round%12];
    }
};
}
