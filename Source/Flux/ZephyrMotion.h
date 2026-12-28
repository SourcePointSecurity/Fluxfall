#pragma once
#include "CoreMinimal.h"

class AActor;
class UProceduralMeshComponent;
class UWorld;
namespace Waterway {struct FPlant;}

namespace Zephyr
{
struct FWind
{
    TWeakObjectPtr<UProceduralMeshComponent> Ring[3],Sail[2],Trail[6];
    float Force=1.f;
    double Spin=0.,Phase=0.;
    int32 SkyCount=0,StreamCount=0,Batches=0;
    bool Valid=false;

    void Begin(Waterway::FPlant& Plant,AActor* Owner);
    void Step(Waterway::FPlant& Plant,UWorld* World,float Dt);
};
}
