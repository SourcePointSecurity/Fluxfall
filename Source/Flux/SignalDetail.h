#pragma once
#include "SignalPlan.h"
#include "AudioFX.h"

class AActor;
class USceneComponent;
class UMaterialInstanceDynamic;
class UInstancedStaticMeshComponent;
class USpotLightComponent;
namespace SignalPlan
{
struct FScenery
{
    FSite Site;
    TArray<FTransform> Sign[2];
    TArray<FTransform> Portals,Planters,Chimes,Flags,Cutters,Cliffs,Stacks,Baths,Tablets,Roses;
};
struct FTower
{
    FSite Plan;
    FVector Aim{-1,0,0};
    TWeakObjectPtr<USceneComponent> Lens,Cloth,Bearing,Gate[6],Banners[8];
    TWeakObjectPtr<UInstancedStaticMeshComponent> Haze,Directions[2],Dew;
    TArray<FVector> Pools;
    TArray<FTransform> Ripples;
    TArray<float> Surface;
    double NextDrop=0.;
    TWeakObjectPtr<USpotLightComponent> Light;
    TWeakObjectPtr<UMaterialInstanceDynamic> Face[6],Medals[6],Fire,Air;
    FFluxRoomLoop Sea,House;
    int32 Done=0,Secret=0,Parts=0,Sections=0;
    bool On=false,Loaded=true;
    double Time=0.,Check=0.,Billow=3.,Aeolian=6.,Wake=0.,Catch=0.,Bright=.56;
    bool Chimed=false;
    void Build(AActor* Owner,const FScenery& Set);
    void Confirm(int32 Count,int32 Mask,bool Lit);
    void Tick(UWorld* World,float Dt);
    void Hush();
};
FTower* LocateTower(UWorld* World);
}
