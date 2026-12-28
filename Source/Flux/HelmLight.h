#pragma once
#include "CoreMinimal.h"
class AField;
namespace HelioLight
{
    // Impact, blade, tremor or crossing. A and B are already clipped by gameplay.
    void Cue(AField& F,int32 Event,FVector A,FVector B,float Scale);
}

