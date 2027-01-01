#pragma once
#include "CoreMinimal.h"

class UFluxSave;

namespace DeploymentBrief
{
struct FCard
{
    FString Heading,Line,Goal,Hint,Status;
    float Fraction=0;
};
FString Location(const UFluxSave& P);
FString Slot(const UFluxSave& P);
FCard Card(const UFluxSave& P,int32 LayoutSeed,const FString& District);
}
