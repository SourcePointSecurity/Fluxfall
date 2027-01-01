#pragma once
#include "CoreMinimal.h"

class UProceduralMeshComponent;
namespace LifelineArmor
{
bool Bind(UProceduralMeshComponent& Part,const FString& Name,int32 Hero);
#if !UE_BUILD_SHIPPING
bool Batched(const UProceduralMeshComponent& Part);
#endif
}
