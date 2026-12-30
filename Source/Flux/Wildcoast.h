#pragma once
#include "WildcoastPlan.h"
#include "CoastRun.h"

class AActor;
class AField;
class UWorld;
class UProceduralMeshComponent;
class UInstancedStaticMeshComponent;
class UMaterialInstanceDynamic;
class UPointLightComponent;

namespace Wildcoast
{
// Scene-owned, non-colliding effects. Activation checks use field simulation
// time, so menus and pauses cannot spend the warning period.
struct FStage
{
    FPlan SitesPlan;
    CoastRun::FChannel Crossings;
    FRun Run;
    double Time=0.,Visual=0.,NextFX=0.;
    int Parts=0,LastKills=0,Paint[Wildcoast::Sites]={-1,-1,-1};
    TWeakObjectPtr<UInstancedStaticMeshComponent> Rings[Wildcoast::Sites],Spray;
    TWeakObjectPtr<UMaterialInstanceDynamic> Tint[Wildcoast::Sites];
    TWeakObjectPtr<UPointLightComponent> Sparks[Wildcoast::Sites];
    TWeakObjectPtr<UProceduralMeshComponent> Sheets;
    TArray<FTransform> Scratch;
    TArray<FVector> Surface;
    void Start(AActor* Owner,FPlan&& Plan);
    void Tick(UWorld* World,float Dt);
    void Touch(AField& Player,float Dt);
    FString Status()const;
};
FStage* Find(UWorld* World);
void Visit(AField& Player,float Dt);
void TintDeck(int Kind,FLinearColor* Palette);
void Forecast(int Kind,FLinearColor& Sun,FLinearColor& Bounce,float& Lux);
#if !UE_BUILD_SHIPPING
void Trial(AField& Player,float Before);
#endif
}

