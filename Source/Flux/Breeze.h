#pragma once
#include "BreezeMath.h"
class UProceduralMeshComponent;
class UWorld;
class AActor;
namespace FluxAir { struct FField; }
namespace FluxDriftAir
{
struct FRig
{
    FVector Base=FVector::ZeroVector;
    double Facing=0.;
    FClock Clock;
    TWeakObjectPtr<UProceduralMeshComponent> Vanes[2];
};
struct FBreeze
{
    FRig Rigs[2];
    FChoice Choice;
    FWake Tracks;
    int32 Sites=0,Live=0;
    bool Enabled=false;
    double Next=0.;
#if !UE_BUILD_SHIPPING
    int32 Peak=0,Frames=0,Steps=0,Accepted=0;
    double Work=0.;
#endif
    void Begin(AActor* Owner,int32 Climate,int32 Tier);
    void Tick(UWorld* World,double T,const FluxAir::FView& Cam,FluxAir::FField& Air);
};
}
void FluxBreezeTrial(class AField& Field,float Prev);
