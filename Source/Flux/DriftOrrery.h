#pragma once
#include "CoreMinimal.h"
#include "Wildhunt.h"

struct FHostile;
class USceneComponent;
class UMaterialInstanceDynamic;

namespace DriftOrrery
{
inline constexpr int32 Type=30;

// Owned by the actor. No pointer into the movable Bots array is retained.
struct FRig
{
    USceneComponent* Hull=nullptr;
    USceneComponent* Foot[2]={};
    USceneComponent* Lance[2]={};
    USceneComponent* Sail[2]={};
    USceneComponent* Dial[3]={};
    // Eye, port, starboard, meridian, orbit.
    TWeakObjectPtr<UMaterialInstanceDynamic> Lamps[5];
    int32 Last[5]={-1,-1,-1,-1,-1};
    float Rotation=0,Pitch=0,Yaw=0,Brake=0,Gait=0;
    int32 WindMode=0;
};

bool Bind(FHostile& B);
bool Pose(FHostile& B,float Dt,float Speed,float Age,const FVector& Target);
void Release(FHostile& B);

// World-space sockets. Sides -1/+1 are port/starboard. Satellite index 0..2.
FVector Eye(const FHostile& B);
FVector Muzzle(const FHostile& B,int32 Side);
FVector Satellite(const FHostile& B,int32 Index);
Wildhunt::FBodySample Sample(const FHostile& B,int32 Slot);
}
