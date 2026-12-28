#pragma once
#include "CoreMinimal.h"
#include "AudioFX.h"
#include "UndertowRules.h"

class AField;
class UProceduralMeshComponent;
class UInstancedStaticMeshComponent;
class UMaterialInstanceDynamic;

namespace Undertow
{
// Sector-local only. The arena actor owns every render component and sound.
struct FMachine
{
    FPlan Plan;
    FFluxRoomLoop Loop;
    TWeakObjectPtr<UProceduralMeshComponent> Core[2],Rotor[2];
    TWeakObjectPtr<UInstancedStaticMeshComponent> Chase;
    TWeakObjectPtr<UMaterialInstanceDynamic> Glow;
    TSet<TWeakObjectPtr<AActor>> Struck;
    TArray<FTransform> Lights;
    int32 Meshes=0,Triangles=0,Sections=0,Blocked=0,Stuns=0,Catches=0;
    double Time=0.,Angle=0.,NextStep=0.;
    EPhase State=EPhase::Charging;
    bool Riding=false,Played=false,Far=false;
    void Begin(AActor* Owner,FPlan&& Source);
    void Advance(UWorld* World,float Dt);
    void Stop();
    void Move(AField& F,bool Sprint,FVector Intent);
    bool Block(FVector A,FVector B,FVector& Hit)const;
    void Animate();
};
}
Undertow::FMachine* FluxTides(UWorld* World);
void FluxUndertowTrial(AField& F,float Previous);
