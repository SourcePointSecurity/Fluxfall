#pragma once
#include "CoreMinimal.h"
#include "PressureSeed.h"
class AActor;
class AField;
class UMaterialInstanceDynamic;
class UProceduralMeshComponent;
struct FCistern;
namespace Glasshouse
{
struct FCanopy
{
    FClock Timer;
    TWeakObjectPtr<UMaterialInstanceDynamic> Lamps[Beds];
    TWeakObjectPtr<UProceduralMeshComponent> Wheel[Beds],Seedling[Seeds],Halo;
    TWeakObjectPtr<AActor> Tagged[Seeds];
    TWeakObjectPtr<UProceduralMeshComponent> Carrier[2];
    double Track=0.;
    float Rate=1.f;
    FVector Origin=FVector::ZeroVector,Path[Seeds];
    double Previous[Seeds]={};
    double Turn[Beds]={};
    bool Spent[Seeds]={};
    int Fired=0,Hits=0,Hisses=0,Taxes=0,Blocked=0;
    float Age=0;
    void Build(AActor* Owner,const FCistern& Layout);
    void Step(AField& F,const FCistern& Layout,float Dt);
    int Nearby(const AField& F,const FCistern& Layout)const;
    bool Arm(AField& F,const FCistern& Layout);
    FVector Position(int Seed,double Progress)const;
};
void Jump(AField& F);
void Tick(AField& F,float Dt);
}
void FluxGlasshouseTrial(AField& F,float Previous);
