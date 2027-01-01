#pragma once
#include "CoreMinimal.h"
class AActor;
class UWorld;
namespace Fairwind
{
struct FReach;
TSharedPtr<FReach> Build(AActor* Owner,int Site,int Coast,int Mood);
void Travel(const TSharedPtr<FReach>& Display,double Time,float Wind);
#if !UE_BUILD_SHIPPING
const FReach* Probe(UWorld* World);
struct FCheck
{
    int Models=0,Sections=0,Faces=0,Tide=0,Sail=0,Flights=0;
    bool Quiet=false;
    double Clock=0.;
    FVector Witness=FVector::ZeroVector;
};
bool Inspect(const FReach* Display,FCheck& Verify);
#endif
}
