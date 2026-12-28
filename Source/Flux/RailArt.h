#pragma once
#include "CoreMinimal.h"

class UProceduralMeshComponent;
class UMaterialInstanceDynamic;

namespace RailArt
{
    // Cistern static batches. Instances are component-local, preserve orientation and
    // must have strictly positive scale. Group by span to keep culling effective.
    bool Batch(UProceduralMeshComponent* Mesh,const FString& Name,FLinearColor Light,
        float Cull,const TArray<FTransform>& Instances);
    // Configure before registration. Calling again replaces geometry and materials.
    // Name is the basename without extension. Light is linear with intensity applied.
    // Set the returned MID's "Color" vector to pulse only the control lights.
    UMaterialInstanceDynamic* Load(UProceduralMeshComponent* Mesh,const FString& Name,
        FLinearColor Light,float Cull,bool Moving);
}
