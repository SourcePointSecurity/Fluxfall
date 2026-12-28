#pragma once
#include "CoreMinimal.h"
class AField;
namespace PatrolFX
{
    // The warning phase is negative when the elite uses a twin bolt fallback.
    void Cue(AField& F,int32 Kind,int32 Event,FVector A,FVector B,float Alpha,float HalfWidth=0.f,int32 Rank=0);
}
