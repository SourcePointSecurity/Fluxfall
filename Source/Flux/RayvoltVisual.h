#pragma once
#include "CoreMinimal.h"

class AField;
struct FHostile;

namespace RayvoltVisual
{
    struct FRig;
    bool Bind(AField& F,FHostile& B);
    bool IsBound(const FHostile& B);
    void Pose(AField& F,FHostile& B,float Dt,float Speed);
    FVector Tip(const FHostile& B,int32 Side);
    bool Body(const FHostile& B,int32 Slot,FVector& At,float& Radius);
    void Release(FHostile& B);
}
