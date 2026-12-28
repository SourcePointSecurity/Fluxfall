#pragma once
#include "CoreMinimal.h"

class AActor;
namespace Cartouche
{
bool Disabled(bool ExpeditionSummit);
void Fit(AActor* Owner,int32 Collection,const TArray<FTransform>& Steel,const TArray<FTransform>& Hull);
}
