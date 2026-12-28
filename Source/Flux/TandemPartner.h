#pragma once
#include "CoreMinimal.h"
#include "TandemMotion.h"

class AActor;
class UProceduralMeshComponent;
class UMaterialInstanceDynamic;

namespace Tandem
{
struct FPartner
{
    bool Bind(AActor* Owner,int32 Role);
    void Clear();
    void Pose(FVector Center,FRotator Facing,float Time,float Speed,float Work,float Hit,float Cheer);
    FVector Tool() const;

private:
    TWeakObjectPtr<UProceduralMeshComponent> Body[Linkage::Capacity];
    TWeakObjectPtr<UMaterialInstanceDynamic> Light[Linkage::Capacity];
    int32 Family=INDEX_NONE;
    int32 LightCode=INDEX_NONE;
};
}
