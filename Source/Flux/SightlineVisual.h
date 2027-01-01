#pragma once
#include "CoreMinimal.h"
#include "StudioMotion.h"
#include "ImpactMotion.h"
#include "RailSoles.h"
#include "RivetGuardMotion.h"
#include "RivetArmature.h"

struct FHostile;
struct FFluxNav;
class AField;
class UProceduralMeshComponent;
class UMaterialInstanceDynamic;

namespace SightlineVisual
{
// Tier 0 close, 1 middle and 2 distant. The orchestrator owns distance policy.
constexpr int32 Count(int32 Tier) { return Tier==0 ? 12 : (Tier==1 || Tier==2 ? 5 : 0); }

struct FRig
{
    int32 Tier=INDEX_NONE;
    // All components are owned by the hostile actor. The first four are
    // stable across LOD changes, shared with B.Limb for existing effects.
    UProceduralMeshComponent* Part[12]{};
    TWeakObjectPtr<UMaterialInstanceDynamic> Signal;
    int32 LightCode=INDEX_NONE;
    float LastAge=0,LastAim=0;
    float PursuitTrail=0;
    bool Pursuit=false;
    RivetGuardMotion::FDetail Detail;
    RivetArms::FBody Body;
    RivetArms::FMount Mount;
    FVector Patient=FVector::ZeroVector;
    float NextLook=0;
    bool Aiding=false;
    UProceduralMeshComponent* Implement=nullptr;
    // Child fittings follow the same eye when the whole actor topples.
    UProceduralMeshComponent* Crest[2]{};
    StudioMotion::FStride Feet;
    ImpactMotion::FResponse Pulse;
    RailSoles::FGrade FeetSurface;
    SightlineMotion::FJoint Last[12]{};
};

// Called only after the original movement, lift and heading logic.
FVector Port(const FHostile& B);
FVector Discharge(AField& F,FHostile& B,const FVector& Stock,const FVector& Target);
void SlipPose(const FFluxNav& Nav,FHostile& B,float Dt,float Age,const FVector& Target);
bool Bind(FHostile& B,int32 Tier);
bool Attach(AField& F,FHostile& B);
void Balance(AField& F,float Dt);
bool Retier(FHostile& B,int32 Tier);
bool Pose(const FFluxNav& Nav,FHostile& B,float Dt,float Speed,float Age,const FVector& Target);
}

