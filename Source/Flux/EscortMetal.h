#pragma once
#include "CoreMinimal.h"
class UProceduralMeshComponent;
class UMaterialInstanceDynamic;

// For new empty components only. Name omits ".tri" and the LOD suffix.
// Tier 0, 1 and 2 are raw bronze, trophy gold and moon silver respectively.
// #FEB668 is the changing trim. #FFF0FF is a fixed lamp, #FF355C a moving one.
namespace EscortMetal
{
bool Set(UProceduralMeshComponent& Part,const FString& Name,int32 Tier,UMaterialInstanceDynamic* Lamp=nullptr);
// Bind both Name and Name_lo. Require matching presence of the moving mark.
bool Pair(UProceduralMeshComponent& Part,const FString& Name,int32 Tier,UMaterialInstanceDynamic* Lamp=nullptr);
// Five pigments (#995bc0..#995bc4) replace shell, ridge, shade, vane and rim
// before local surface wear. Original mesh cache remains palette independent.
bool TintedPair(UProceduralMeshComponent& Part,const FString& Name,UMaterialInstanceDynamic* Lamp,
                const FColor (&Pigments)[5]);
void Detail(UProceduralMeshComponent& Part,bool Low);
}
