#pragma once
#include "CoreMinimal.h"

// Arena overrides never extend, advance or reshuffle the exploration deck.
// 0..2 are expedition sites. 3..5 are campaign arenas with inert floor mosaic.
namespace SummitPlan
{
constexpr int32 SealCount=3;
constexpr double ClearRadius=2400., TriggerRadius=210.;
inline int32 Resolve(int32 ExpeditionZone,int32 BossType)
{
    if(ExpeditionZone>=0&&ExpeditionZone<3)return ExpeditionZone;
    return BossType>=33&&BossType<=35?3+BossType-33:-1;
}
inline FVector Center(int32){return FVector(3200,0,0);}
inline FVector Veil(int32,int32 I)
{
    return I==1?FVector(3000,-1450,0):I==2?FVector(3000,1450,0):FVector(4100,0,0);
}
inline FVector Seal(int32,int32 I)
{
    return I==0?FVector(1600,-3100,0):I==1?FVector(1600,3100,0):FVector(6300,0,0);
}
inline bool Valid(int32 Override){return Override>=0&&Override<6;}
inline bool Live(int32 Override){return Override>=0&&Override<3;}
// Safe no-op for cosmetic campaign mosaics, unchanged state and missing scenes.
// Mode 0 dormant, 1 open, 2 secured. Progress is normalized.
void Signal(UWorld* World,int32 I,int32 Mode,float Progress=0.f);
int32 Read(UWorld* World,int32 I);
int32 Venue(UWorld* World);
}
