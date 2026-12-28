#pragma once
#include "SkyPlan.h"
#include "SkyLift.h"
#include "HighAir.h"
#include "AudioFX.h"

class AField;
class AFluxHUD;
class UCanvas;
class UInstancedStaticMeshComponent;
class UProceduralMeshComponent;
class UMaterialInstanceDynamic;
class USpotLightComponent;

namespace Skyvault
{
struct FSpans
{
    FPlan Plan;
    FFluxRoomLoop Loop;
    TWeakObjectPtr<UProceduralMeshComponent> Hero[4];
    TWeakObjectPtr<UMaterialInstanceDynamic> Signals[4];
    TWeakObjectPtr<UInstancedStaticMeshComponent> Halo[2];
    TWeakObjectPtr<USpotLightComponent> Showcase[2];
    TArray<FTransform> Strokes;
    FLift Lift;
    FHighAir SkyDetails;
    int PadIndex=-1,Nearby=-1,Sections=0,Tint=-1;
    int Recent=-1,Launches=0,Landings=0,Perfects=0,Chains=0,Cancels=0;
    bool NearDetail=false,Aligned=false;
    float Clock=0,Lock=0,Spark=0,Alert=0,Update=0,Link=0,Roll=0;
    void Begin(AActor* Owner,FPlan&& Spec);
    void Animate(FVector Eye);
    void Step(AField& F,float Dt,bool Jump,bool Dodge,FVector Wish);
    void Draw(AFluxHUD* HUD,AField& F,UCanvas* Canvas,bool Chart) const;
    bool Flying() const {return Lift.Active();}
};
}
Skyvault::FSpans* FluxSkyvault(UWorld* World);
void FluxSkyvaultTrial(AField& F,float Previous);
