#pragma once
#include "CoreMinimal.h"
class AField;
class UProceduralMeshComponent;
class UMaterialInstanceDynamic;
struct FProcMeshTangent;
namespace Argent
{
    enum ELink : int32 { Distal, Reflected, Shuttle, Fan, Cup, Point, Links };
    UProceduralMeshComponent* Parent(AField& F,int32 Link);
    FString File(int32 Style,const TCHAR* Part);
    bool Complete(int32 Style);
    bool Mount(AField& F,int32 Style);
    void Visible(AField& F,bool Enabled,bool Paired,int32 Active);
    void Drive(AField& F,int32 Active,float Finger,float Gesture,float Charge);
    UMaterialInstanceDynamic* Surface(UProceduralMeshComponent* Mesh,FColor Color,
        const TArray<FVector>& Normals,TArray<FProcMeshTangent>& Basis);
}
