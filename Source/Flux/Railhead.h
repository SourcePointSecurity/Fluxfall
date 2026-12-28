#pragma once
#include "RailPlan.h"
#include "RailRun.h"
#include "AudioFX.h"

class AField;
class AFluxHUD;
class UCanvas;
class UInstancedStaticMeshComponent;
class UProceduralMeshComponent;
class UMaterialInstanceDynamic;
class USpotLightComponent;

namespace Railhead
{
struct FLine
{
    FPlan Plan;
    FRun Run;
    FFluxRoomLoop Loop;
    TWeakObjectPtr<UProceduralMeshComponent> Cars[3], Towers[3];
    TWeakObjectPtr<UMaterialInstanceDynamic> Signals[5],Lights[2];
    TWeakObjectPtr<UInstancedStaticMeshComponent> Strip[2];
    TWeakObjectPtr<USpotLightComponent> Showcase;
    TArray<FTransform> Shapes;
    TArray<TWeakObjectPtr<AActor>> Tagged;
    double Angle=0,UntilNext=0;
    int Tall=-1,Tint=-1,Stuns=0,Sections=0,Guided=-1;
    bool Close=false;
    void Begin(AActor* Owner,FPlan&& Spec);
    void Step(AField& F,float Dt,bool Sprint);
    void Draw(AFluxHUD* HUD,AField& F,UCanvas* Canvas,bool Chart)const;
    void Animate(FVector Eye);
    void Mark(FVector Eye,bool Motion);
    void Stop(){Loop.Voice.Reset();Tagged.Reset();}
};
}
Railhead::FLine* FluxRailhead(UWorld* World);
void FluxRailheadTrial(AField& F,float Previous);
