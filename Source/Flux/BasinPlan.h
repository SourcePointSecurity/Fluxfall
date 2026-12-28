#pragma once
#include "CoreMinimal.h"
class UWorld;
class AField;
class AFluxHUD;

namespace BasinPlan
{
// Coordinates in cm, X north and Y east. Feet Z is significant on every
// bridge, including over the maintenance tunnels on the garden floor.
struct FSpan { FVector Low{},High{}; };
struct FWard
{
    FVector Start,Goal[3],Risk,Chest,Elite,Spawn[4];
};
struct FSite
{
    FVector Arrival{0,0,0},Departure{-500,620,0};
    FWard Ward[3]={
        {{0,-3380,0},{{1720,-4940,0},{60,-7200,0},{-1960,-6020,0}},
         {2540,-6820,0},{-1110,-4020,0},{0,-5500,0},
         {{2600,-4070,0},{1940,-7840,0},{-2690,-7450,0},{-3210,-4610,0}}},
        {{3072,3060,512},{{6230,3010,512},{6870,5990,512},{3160,6500,512}},
         {4770,7420,512},{2530,4720,512},{4920,4890,512},
         {{2190,6180,512},{6470,7160,512},{7080,4100,512},{4730,2650,512}}},
        {{-3540,3250,1024},{{-6220,2950,1024},{-6690,5500,1024},{-3710,6460,1024}},
         {-5180,7720,1024},{-3010,4690,1024},{-5210,4610,1024},
         {{-2960,5750,1024},{-7050,3850,1024},{-5580,6560,1024},{-5050,2600,1024}}}
    };
    FVector Secret[6]={{4290,-8380,0},{-5250,-5250,0},
        {5690,5510,0},{7170,7620,512},{-6700,3210,0},{-7210,7590,1024}};
    FVector Vista[3]={{-1050,-8910,0},{2048,7550,512},{-5180,8700,1024}};
    TArray<FVector> Tiles;
    TArray<FSpan> Ramps;
};
const FSite* Read(UWorld* World);
const TCHAR* Name(int32 Ward);
// Active=-1 outside an event. Heroic 0=ordinary, 1=can escalate, 2=engaged.
// Keep Active set until cash-out. Success and optional finds are bit sets.
void Set(UWorld* World,int32 Active,int32 Done,int32 Heroic,int32 CompletedMask,
    int32 SecretsMask,int32 VistaMask,bool RewardReady);
void Chart(AFluxHUD& H,const AField& F,float A,float M,float U);
}
#if !UE_BUILD_SHIPPING
void FluxBasinViews(AField&,float Previous);
#endif
