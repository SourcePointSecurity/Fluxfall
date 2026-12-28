#pragma once
#include "CoreMinimal.h"
#include "MoonStride.h"

class AField;
class UProceduralMeshComponent;
class UMaterialInstanceDynamic;
struct FFluxNav;

namespace MoonVisual
{
struct FRig
{
    TWeakObjectPtr<UProceduralMeshComponent> Part[MoonStride::Count];
    TWeakObjectPtr<UMaterialInstanceDynamic> Cue;
    MoonStride::FDrive Drive;
    MoonStride::FPose Local;
    float Guard=0,PriorYaw=0;
    int32 Form=INDEX_NONE,Tier=INDEX_NONE,Light=INDEX_NONE;
    int32 Triangles[2]{},Sections[2]{};
};
bool Bind(AField& F,FRig& R,int32 Form);
bool Pose(AField& F,FRig& R,const FFluxNav& Hunt,FVector At,float Facing,float Motion,
          float Stride,float Dt,FVector Face,bool Close,float Wind,float Lunge,float Age,int32 Index,FVector& Tail);
void Release(FRig& R);
}
