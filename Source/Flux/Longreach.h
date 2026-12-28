#pragma once
#include "LongreachRules.h"
#include "AudioFX.h"
class UAudioComponent;
class UProceduralMeshComponent;
class UMaterialInstanceDynamic;
class UInstancedStaticMeshComponent;
class AActor;
class UWorld;

namespace Longreach
{
struct FStation
{
    FPlan Plan;
    TWeakObjectPtr<UProceduralMeshComponent> Base[3],Rotor[3];
    TWeakObjectPtr<UMaterialInstanceDynamic> Signal[2];
    TWeakObjectPtr<UInstancedStaticMeshComponent> Gust[2];
    TArray<FTransform> Lines;
    FFluxRoomLoop Loop;
    double Seconds=0,NextFrame=0,Spin=0;
    float Surge=0,Cool[2]={};
    bool Online=false,Polar=false;
    int32 Flying=-1,Focus=-1;
    int32 Armed=-1,Sections=0,Triangles=0,Shapes=0;
    int32 Last[2]={-1,-1};
    void Begin(AActor* Owner,FPlan&& Spec,const TArray<FPort>* Ribs=nullptr);
    void Viewer(FVector Eye);
    void Animate();
    void PolarMarks();
    void Advance(UWorld* World,float Dt);
    void Stop();
};
}
Longreach::FStation* FluxWind(UWorld* World);
class AField;
void FluxWindwayTrial(AField& F,float Previous);

