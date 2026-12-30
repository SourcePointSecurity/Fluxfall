#pragma once
#include "CoreMinimal.h"

class AField;
struct FOutputSettings
{
    int32 Master=100, Effects=100, Flash=100;
    int32 Cap=0, Sync=0, Scale=0;
    int32 Compact=0;
    int32 Edges=0, Lighting=0;
    int32 SightFocus=1;
    int32 NorthUp=0;
    int32 BoldMap=0;
};

void FluxApplyOutput(AField& F,const FOutputSettings& Settings);
void FluxPreviewSound(AField& F,const FOutputSettings& Settings);
