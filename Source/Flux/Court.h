#pragma once
#include "CoreMinimal.h"
#include "CourtDrive.h"
#include "Fathom.h"

class AActor;
class AField;
class UProceduralMeshComponent;
class UMaterialInstanceDynamic;
struct FHostile;

namespace Tandem::Court
{
struct FScene
{
    FDrive Drive;
    TWeakObjectPtr<UProceduralMeshComponent> Parts[7];
    TWeakObjectPtr<UMaterialInstanceDynamic> Lamps[6];
    FVector Hub{},Floor[3]{};
    FluxAir::FBurst Sparks;
    double Scheduled=0.;
    bool Armed=false,Disabled=false;

    void Build(AActor* Owner,const TandemRun::FRelay& Relay);
    void Update(AField& F,const TandemRun::FRelay& Relay,TandemRun::EEvent Event,
                const FVector (&Allies)[2],const FHostile* Boss,float Dt);
#if !UE_BUILD_SHIPPING
    bool Confirm(const TandemRun::FRelay& Relay)const;
#endif
};
}
