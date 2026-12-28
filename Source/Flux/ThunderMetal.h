#pragma once
#include "CoreMinimal.h"
class UProceduralMeshComponent;
class UMaterialInstanceDynamic;

// Fresh components only, lowercase name without extension or _lo.
// #FF355C drives Lamp, #FE355C drives Aux, #FFF0FF is a fixed low glow.
// Each LOD must include shell faces and the same moving channel(s).
namespace ThunderMetal
{
bool Pair(UProceduralMeshComponent& Part,const FString& Name,
    UMaterialInstanceDynamic* Lamp=nullptr,UMaterialInstanceDynamic* Aux=nullptr);
void Detail(UProceduralMeshComponent& Part,bool Low);
}
