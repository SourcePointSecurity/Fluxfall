#pragma once
#include "CoreMinimal.h"
#include "KerbworksLayout.h"

class AActor;
class UWorld;
namespace Kerbworks
{
struct FBook
{
    TArray<FSite> Sites;
    void Add(EPad Pad,const FVector& Origin,const FQuat& Facing);
    void Build(AActor* Owner,int32 Climate,const FLinearColor& Hull,const FLinearColor& Stripe,const FLinearColor& Deck);
};
bool Classic();
#if !UE_BUILD_SHIPPING
const TArray<FSite>* Probe(UWorld* World);
#endif
}
