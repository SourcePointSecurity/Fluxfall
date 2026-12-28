#pragma once
#include "CoreMinimal.h"
class AField;
namespace CrownLight
{
    // Wave or crescent. A and B are already clipped by gameplay.
    void Cue(AField& F,int32 Event,FVector A,FVector B,float Scale);
}

