#pragma once
#include "CoreMinimal.h"
class AActor;
class UMaterialInstanceDynamic;
class UStaticMeshComponent;

namespace Nightglass
{
struct FStrata
{
    TWeakObjectPtr<UStaticMeshComponent> Layer;
    TWeakObjectPtr<UMaterialInstanceDynamic> Instance;
    float Thickness=0.f,Polar=0.f;
    double Recorded=-1.;
    void Create(AActor* Owner,int32 Climate,int32 District,int32 Mood,FRotator SunOrientation);
    void Advance(double Time);
};
}
