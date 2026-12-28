#pragma once
#include "CoreMinimal.h"
#include "SummitAct.h"

class AField;
class UProceduralMeshComponent;
class UMaterialInstanceDynamic;
struct FHostile;

namespace SummitVisual
{
struct FRig
{
    SummitAct::FPose Pose;
    UProceduralMeshComponent* Part[SummitAct::Capacity]={};
    TWeakObjectPtr<UMaterialInstanceDynamic> Lamps[SummitAct::Capacity];
    int32 Code[SummitAct::Capacity]={};
    float Aim=0;
    int32 Pieces=0,Triangles=0,Sections=0;
};
bool Bind(AField& F,FHostile& B);
bool Bound(const FHostile& B);
void Pose(AField& F,FHostile& B,float Dt,float Speed);
// World positions. 0 is core, 1 port (-Y), 2 starboard (+Y).
FVector Target(const FHostile& B,int32 Slot);
FVector Muzzle(const FHostile& B,int32 Slot);
// Iterate I from zero. False ends enumeration. Radius already includes B.Scale.
bool Body(const FHostile& B,int32 I,FVector& At,float& Radius);
}
