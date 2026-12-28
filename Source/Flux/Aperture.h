#pragma once
#include "CoreMinimal.h"
#include "ApertureRules.h"

class UDirectionalLightComponent;
class UExponentialHeightFogComponent;
class UPostProcessComponent;
class UWorld;
class USkyLightComponent;

namespace FluxAperture
{
    struct FRig
    {
        TWeakObjectPtr<UDirectionalLightComponent> Sun;
        TWeakObjectPtr<USkyLightComponent> Reflection;
        TWeakObjectPtr<UExponentialHeightFogComponent> Mist;
        TWeakObjectPtr<UPostProcessComponent> Grade;
        int32 Mode=0;
        FShot Default{};
        float Density=0,Offset=0;
        void Bind(UDirectionalLightComponent* Light,UExponentialHeightFogComponent* Fog,UPostProcessComponent* Look,int32 Climate,int32 Mood);
        void Set(int32 NewValue);
#if !UE_BUILD_SHIPPING
        bool Check(int32 Expected) const;
#endif
    };
    void Apply(UWorld* World,int32 StyleId);
#if !UE_BUILD_SHIPPING
    bool Verify(UWorld* World,int32 StyleId);
#endif
}
