#pragma once
#include "CoreMinimal.h"
#include "NightglassMotion.h"
#include "SkylineStage.h"
#include "AtlasVisual.h"

class AActor;
class UWorld;
class UProceduralMeshComponent;

namespace Nightglass
{
// The yard owns the panorama meshes, berth and regional scenery.
// All handles are weak. The two additions read the local motion preference.
struct FPanorama
{
    TWeakObjectPtr<UProceduralMeshComponent> Part[NightglassMotion::Count];
    int32 Climate=INDEX_NONE,District=INDEX_NONE,Mood=0;
    SkylineStage::FDisplay Berth;
    AtlasVisual::FRange Range;
    bool Skyline=false;
    double PosedAt=-1.;
#if !UE_BUILD_SHIPPING
    double ReviewAt=-1.; // Optional matched frame for the disposable Skyline trial.
#endif
    void Build(AActor* Owner,int32 Zone,int32 Plan,int32 Weather,bool ShiftedEclipse);
    void Advance(double Time);
};
#if !UE_BUILD_SHIPPING
const FPanorama* Probe(UWorld* World);
#endif
}
