#pragma once
#include "TheatrePlan.h"
namespace TheatrePlan
{
inline void Course(TArray<FVector>& Out)
{
    Out.Reset();
    for(auto Q:{
        FVector(-3550,-5120,0),FVector(970,-5120,512),FVector(970,-3820,512),
        FVector(2850,-3820,512),FVector(3230,-5080,512),FVector(5120,-5080,512),
        FVector(5120,-3350,512),FVector(5120,915,1024),FVector(5520,1120,1024),
        FVector(5520,5100,1024),FVector(950,5120,1024),FVector(-960,5120,1024),
        FVector(-5100,5120,1024),FVector(-8230,5120,1024)})Out.Add(Q);
}
}
