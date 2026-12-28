#pragma once
#include "CoreMinimal.h"

class AActor;
class AField;
struct FEscortPose;

namespace SkyPet
{
    struct FRig;
    TSharedPtr<FRig> Bind(AField& F,AActor& Owner,int32 Id);
    void Pose(FRig& Rig,const FEscortPose& P);
    FVector Muzzle(const FRig& Rig);
    void Release(FRig& Rig);
}
