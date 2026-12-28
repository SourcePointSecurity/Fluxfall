#pragma once
#include "CoreMinimal.h"
#include "AirworksMotion.h"

class UProceduralMeshComponent;
struct FFluxMapRect;
class USpotLightComponent;
namespace Galleria {struct FSite;}

namespace Airworks
{
struct FBanks
{
    TWeakObjectPtr<UProceduralMeshComponent> Body,Fan;
    FQuat Frame=FQuat::Identity;
};
struct FBeam
{
    TWeakObjectPtr<USpotLightComponent> Lens;
    int Mount=-1;
};
// Held by the existing district scene. No owning UObject references, tasks,
// primitive tick functions or static world pointers survive a sector change.
struct FPlant
{
    FSchedule Rows;
#if !UE_BUILD_SHIPPING
    FSchedule Study;
#endif
    FGovernor Drive;
    FBanks Units[Limit];
    FBeam Beams[LampCount];
    void Build(AActor* Owner,const TArray<Galleria::FSite>& Sites,const TArray<FFluxMapRect>& Parcels,
               const TMap<int32,TArray<FTransform>>& Batches,int32 District,int32 Climate,
               int32 SolidMask,int32 RoundMask,int32 MovingMask);
    void Step(UWorld* World,float Dt);
};
bool Classic();
#if !UE_BUILD_SHIPPING
const FPlant* Probe(UWorld* World);
#if WITH_DEV_AUTOMATION_TESTS
namespace Casting
{
bool SurveyWalls(FSchedule& Schedule,const TArray<Galleria::FSite>& Sites,const TArray<FFluxMapRect>& Parcels,
                 const TMap<int32,TArray<FTransform>>& Batches,int32 District,int32 Climate,
                 int32 SolidMask,int32 RoundMask,int32 MovingMask);
}
bool Witness(int32 Wave,int32& District,FSchedule& Planned);
#endif
#endif
}
