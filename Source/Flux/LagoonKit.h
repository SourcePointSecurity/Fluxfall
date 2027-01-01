#pragma once
#include "CoreMinimal.h"
class AActor;
class UProceduralMeshComponent;
namespace Breakshore
{
struct FSite;
namespace Coastal
{
// The kit owns only cosmetic meshes. All map contacts and location sampling
// belong to the district and must be identical with these models absent.
struct FScenery
{
    TArray<TWeakObjectPtr<UProceduralMeshComponent>> Parts;
    int Views=0,Islands=0,Palms=0,Bases=0,Faces=0;
    void Build(AActor* Owner,const FSite& Plan);
#if !UE_BUILD_SHIPPING
    bool Validate(const FSite& Plan)const;
#endif
};
}
}
