#pragma once
#include "CoreMinimal.h"
#include "PrizewindRules.h"

class AActor;
class AField;
class UProceduralMeshComponent;

namespace Prizewind
{
struct FMachine
{
    FPress Press;
    FVector Start=FVector::ZeroVector,Across=FVector::ZeroVector,Station=FVector::ZeroVector;
    TWeakObjectPtr<UProceduralMeshComponent> Frame,Lever;
    int32 Seed=0,Wave=0;
    float ShowTo=0;
    void Arm(AField& F);
    void Begin(AField& F,AActor* Owner,FVector Player,FVector Target,FVector Axis);
    void Update(AField& F,float Left,bool Sampling);
    void Release();
    FString Cue(bool Electric)const;
    FString Intro()const;
};
}
