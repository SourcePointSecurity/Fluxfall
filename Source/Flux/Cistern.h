#pragma once
#include "CisternPlan.h"
#include "CanopyPressure.h"
#include "AudioFX.h"
#include "CisternWater.h"
#include "ZephyrMotion.h"

class UProceduralMeshComponent;
class AField;
FCistern* FluxCistern(UWorld* World);
void FluxCisternTrial(AField& F,float Previous);
namespace Waterway
{
struct FPlant
{
    FCistern Plan;
    FFluxRoomLoop Loop;
    TWeakObjectPtr<UProceduralMeshComponent> Tower[4];
    FCisternWater Falls;
    Glasshouse::FCanopy Bed;
    Zephyr::FWind Wind;
    bool Detail=false;
    float Age=0,Next=0,Nearby=0;
    int Sections=0;
    void Begin(AActor* Owner,FCistern&& Data);
    void Step(UWorld* World,float Dt);
};
}
Waterway::FPlant* FluxWaterway(UWorld* World);
