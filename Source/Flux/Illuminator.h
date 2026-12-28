#pragma once
#include "CoreMinimal.h"
class AField;
class UProceduralMeshComponent;
class UMaterialInstanceDynamic;

namespace Illuminator
{
struct FSignal
{
    // The fixed batch and two traveling batches cover all three lanterns.
    // Each lens and hinged vane has its own channel. One section each.
    enum : int32 { Shoe=0,Rods,Bridge,Lenses,Wings=6,Far=12,Count };
    TWeakObjectPtr<UProceduralMeshComponent> Mesh[Count];
    TWeakObjectPtr<UMaterialInstanceDynamic> Lamps[3];
    FVector Site=FVector::ZeroVector;
    float DistanceFromAxis=0,LastFill=-1.f;
    int32 Tier=0;
    bool Near=false,Reduced=false,Dim=false;

    bool Bind(AField& F,const FVector& Center,float Arm);
    void Pose(const AField& F,float Progress,double RangeSq);
    void Release();
};
}
