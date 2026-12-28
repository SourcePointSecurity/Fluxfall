#pragma once
#include "CoreMinimal.h"
#include "MaelKinetics.h"

class AField;
class UProceduralMeshComponent;
class UMaterialInstanceDynamic;
struct FHostile;
namespace MaelVisual
{
struct FRig
{
    MaelKinetics::FPose Pose;
    UProceduralMeshComponent* Part[MaelKinetics::Capacity]={};
    TWeakObjectPtr<UMaterialInstanceDynamic> Lamps[MaelKinetics::Capacity];
    int32 Code[MaelKinetics::Capacity]={};
    float Aim=0;
    int32 Pieces=0,Triangles=0,Sections=0;
};
bool Bind(AField& F,FHostile& B);
void Pose(AField& F,FHostile& B,float Dt,float Speed);
bool Bound(const FHostile& B);
FVector Target(const FHostile& B,int32 Slot);
FVector Muzzle(const FHostile& B,int32 Slot);
}
