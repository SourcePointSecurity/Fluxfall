#pragma once
#include "CoreMinimal.h"

class AField;
namespace Breakshore
{
// Report a confirmed player weapon contact with an upward facing surface.
// Consumed contacts use water instead of debris. No speculative sight traces.
bool Spray(AField& Field,FVector Surface,FVector Normal,float Power=1.f);
#if !UE_BUILD_SHIPPING
struct FStage;
struct FSurfView
{
    int Wet,Primed,Shots,Tests,Vertices,Airborne;
    int Crowns=0;
    double Height=0.;
};
bool ObservePool(const FStage& Stage,int Channel,FVector& Target);
bool ReviewPool(const FStage& Stage,int Channel,bool Quiet);
bool SampleSurf(const FStage& Stage,FSurfView& View);

void SprayTrial(AField& F,float Previous);
#endif
}
