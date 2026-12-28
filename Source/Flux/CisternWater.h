#pragma once
#include "CoreMinimal.h"
struct FCistern;
class AActor;
class UWorld;
class UPointLightComponent;
class UProceduralMeshComponent;

// One emitter per wall plus the hero fountain. No independent actor ticks
// or per-drop components. All cosmetic updates use the district clock.
struct FCisternWater
{
    struct FEmitter
    {
        TWeakObjectPtr<UProceduralMeshComponent> Mesh;
        TArray<FVector> Buffer;
        int32 Tier=0;
        double Last=-100.;
    };
    TArray<FEmitter> Emitters;
    TWeakObjectPtr<UPointLightComponent> Lamps[4];
    double Time=0.,LastLight=-100.;
    void Begin(AActor* Owner,const FCistern& Plan);
    void Step(UWorld* World,const FCistern& Plan,UProceduralMeshComponent* Rotor,float Dt);
    void Reset();
};

