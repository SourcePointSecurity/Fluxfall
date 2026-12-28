#pragma once
#include "CoreMinimal.h"

class AField;
class UProceduralMeshComponent;
class UMaterialInstanceDynamic;

namespace PrismHardware
{
    struct FSeat
    {
        double RailX,Axis,Optical,Top;
        double SideX,SideY,SideZ,Scale,Flank;
        bool Traveling;
        FTransform Local(bool Coupler,bool Shoe) const;
    };
    int32 Resolve(int32 Family);
    const FSeat* Find(int32 Receiver);
    constexpr int32 SlotCount=2, Row=4, Count=12, Bench=8, Twin=4;
    struct FModule
    {
        int32 Part=0;
        bool Gold=false;
        FTransform Piece=FTransform::Identity;
        FTransform Mount=FTransform::Identity;
        TWeakObjectPtr<UMaterialInstanceDynamic> Beacon;
        TWeakObjectPtr<UMaterialInstanceDynamic> Edge;
        float Light=0;
        void Material(int32 Id,bool Mastered,float Power);
        void Change(UProceduralMeshComponent* Component,int32 Id);
    };
}
struct FPrismHardware
{
    PrismHardware::FModule Modules[PrismHardware::Count/2];
    TWeakObjectPtr<UProceduralMeshComponent> Slide;
    int32 Receiver=INDEX_NONE;
    void Setup(AField& F,UProceduralMeshComponent* Moving);
    void Equip(AField& F);
    void Inspect(AField& F,int32 Id);
    void Exit(AField& F);
    void Move(AField& F);
    void Update(AField& F,int32 Group,int32 Id);
    void Pose(AField& F,int32 Group,bool Visible);
    void Trial(AField& F,float Previous);
};

