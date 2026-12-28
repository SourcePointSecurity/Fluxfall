#pragma once
#include "CoreMinimal.h"
class AField;
class AActor;
struct FEscortPose;

namespace GroundPet
{
struct FRig;
// Optional contact sample from the same pose as the rendered feet. Bits
// represent planted heels only. Unused heel slots are not read.
struct FHeels
{
    int32 Id=0,Mask=0;
    float Speed=0,Pivot=0;
    FVector At[6]{};
    float Yaw[6]{};
};
TSharedPtr<FRig> Bind(AField& F,AActor& Owner,int32 Id);
void Pose(FRig& Rig,const FEscortPose& P,FHeels* Heels=nullptr);
FVector Muzzle(const FRig& Rig);
void Release(FRig& Rig);
}
