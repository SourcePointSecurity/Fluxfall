#pragma once
#include "CoreMinimal.h"

struct FHostile;
class AField;
namespace ZenithHarness
{
    struct FRig;
    bool Bind(AField& F,FHostile& B,int32 Kind);
    void Pose(FHostile& B,float Dt,float Open,float Cracked);
    void Release(FHostile& B);
}
