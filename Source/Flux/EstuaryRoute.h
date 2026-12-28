#pragma once
#include "BasinPlan.h"

namespace BasinPlan
{
// Controller test course. Each leg is walkable in both directions.
// The last leg returns through the herbarium, using four different ramps.
inline void Walkway(TArray<FVector>& Out)
{
    Out.Reset();
    for(FVector V:{
        FVector(0,-3380,0),FVector(0,-830,0),FVector(3072,-830,0),FVector(3072,3060,512),
        FVector(3060,2660,512),FVector(0,2660,512),FVector(0,3584,512),
        FVector(-3540,3584,1024),FVector(-3540,3250,1024),FVector(-3072,3250,1024),
        FVector(-3072,-509,512),FVector(-3072,-3520,0),FVector(-1840,-3520,0),
        FVector(-1840,-1810,0),FVector(0,-1810,0),FVector(0,620,0),FVector(-500,620,0)})
        Out.Add(V);
}
}
