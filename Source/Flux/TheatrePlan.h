#pragma once
#include "CoreMinimal.h"
class UWorld;
class AField;

namespace TheatrePlan
{
// All positions are floor cm. +X through the jetty, +Y through the wardrobe,
// -X through the fly gallery into the final house. Camera yaw in degrees.
struct FSpan {FVector Low{},High{};};
struct FSite
{
    int32 Variant=0;
    FVector Arrival{-9400,-5120,0};
    FVector Landing[4]={{-9400,-5120,0},{940,-5120,512},{5120,904,1024},{-960,5120,1024}};
    float Yaw[4]={0.f,90.f,180.f,180.f};
    // Wardrobe floor pressures, then fly-gallery chime directly above its disc.
    FVector Prelude[3]={{1040,-3720,512},{3900,-5120,512},{5390,5450,1024}};
    FVector Goal[4]={{-4490,-5120,0},{7630,-5130,512},{4720,8270,1024},{-3240,5120,1024}};
    FVector Secret[4]={{-8970,-8040,0},{950,-8280,512},{2140,7040,0},{-8060,1570,1024}};
    FVector Gate[3]={{-2560,-5120,0},{5120,-2560,512},{0,5120,1024}};
    FVector Spawn[4][6]={
        {{-4230,-3000,0},{-4180,-7760,0},{-6370,-3280,0},{-6360,-7260,0},{-5610,-1620,0},{-3470,-5450,0}},
        {{1520,-3600,512},{3340,-8170,512},{7410,-7770,512},{8090,-3620,512},{4970,-4140,512},{5180,-8380,512}},
        {{1490,1640,1024},{7440,1120,1024},{1160,7540,1024},{6810,8170,1024},{2730,5190,1024},{7530,5330,1024}},
        {{-1470,1900,1024},{-1450,8050,1024},{-7890,2900,1024},{-7780,7880,1024},{-4560,8190,1024},{-4470,1730,1024}}
    };
    FVector Boss{-5120,5120,1024},Chest{-6550,4620,1024},Exit{-8260,5120,1024};
    TArray<FSpan> Ramps;
    TArray<FVector> Tiles;
    void Dress(int32 Choice)
    {
        Variant=(Choice>=0&&Choice<=2)?Choice:0;
        if(Variant==1){
            Goal[0]={-4960,-5120,0}; Goal[1]={7560,-8200,512}; Goal[2]={1060,8040,1024};
            Spawn[0][4]={-6730,-8460,0}; Spawn[1][2]={8060,-5580,512}; Spawn[2][2]={4880,8280,1024};
        }else if(Variant==2){
            Goal[0]={-4110,-5120,0}; Goal[1]={3150,-8450,512}; Goal[2]={7250,4540,1024};
            Spawn[0][0]={-3600,-2120,0}; Spawn[1][1]={3150,-3540,512}; Spawn[2][5]={4520,8130,1024};
        }
    }
};
const FSite* Read(UWorld* World);
const TCHAR* Name(int32 Beat); // -1 title, 0..3 room
// Monotonic during a deployment. Pass the new checkpoint immediately after
// BuildArena for instant restoration. Doors 0..2 stay open once passed.
void Set(UWorld* World,int32 Cleared,int32 SecretsMask,bool RewardReady);
bool Open(UWorld* World,int32 GateIndex);
}
#if !UE_BUILD_SHIPPING
void FluxTheatreViews(AField& F,float Previous);
#endif
