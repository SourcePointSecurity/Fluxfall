#pragma once
#include "CoreMinimal.h"
#include "SailMotion.h"

class AField;
class UWorld;
class AActor;
class UFluxSave;
class UProceduralMeshComponent;
class UMaterialInstanceDynamic;

namespace Mainsail
{
    // One nonphysical, player-only drawing component on the existing rig.
    // The material evaluates the current and previous vertex offsets in GPU
    // space. No garment vertex buffer is reallocated during movement.
    float Breeze(UWorld* World);
    bool Assemble(UProceduralMeshComponent& Mesh,const UFluxSave& Profile,int32 Id,int32 Mantle,
                  float& Length,bool& Woven,TWeakObjectPtr<UMaterialInstanceDynamic>& Shader);
    struct FView
    {
        TWeakObjectPtr<UProceduralMeshComponent> Drape;
        TWeakObjectPtr<UMaterialInstanceDynamic> Textile;
        FMotion Flow;
        int32 Worn=INDEX_NONE,Color=0,Skills=0,Tier=0,Mantle=0;
        float Length=1.f;
        bool Flexible=false;
        void Tick(AField& F,AActor& Actor,const FTransform& Chest,const FVector& Run,
                  double Yaw,double Dt,double Crouch,bool Hidden);
        void Park();
        void Remove();
        bool AttachedTo(const AActor* Owner)const;
    };
}
