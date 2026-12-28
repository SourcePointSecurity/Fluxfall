#pragma once
#include "SummitPlan.h"
#include "AudioFX.h"
#include "SummitMotion.h"
class UMaterialInstanceDynamic;
class UProceduralMeshComponent;

namespace SummitPlan
{
struct FAssembly
{
    TArray<FTransform> Buttress, Canopy, Outer, Screen, Dish;
    FVector Hub;
};
struct FInstrument : FIndex
{
    TWeakObjectPtr<UProceduralMeshComponent> Needle,Face,Chevron;
    TWeakObjectPtr<UMaterialInstanceDynamic> Color;
};
struct FHouse
{
    FInstrument Seals[SealCount];
    FFluxRoomLoop Loop;
    TWeakObjectPtr<UProceduralMeshComponent> Rotor;
    TWeakObjectPtr<UProceduralMeshComponent> Sails[4];
    FVector Hub;
    int32 Zone=-1,Parts=0,Sections=0;
    bool Complete=true;
    double Time=0.;
    float Until=17.f;
    float PreviousBeat=-60.f;
    void Begin(AActor* Owner,int32 InZone,const FAssembly& Assembly);
    void Advance(UWorld* World,float Dt);
    void Change(UWorld* World,int Index,int State,float Fraction);
};
FHouse* Find(UWorld* World);
}
class AField;
void FluxSummitWorldTrial(AField& F,float Previous);
