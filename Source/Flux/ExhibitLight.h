#pragma once
#include "Components/SpotLightComponent.h"
#include "GameFramework/Actor.h"

// These tiny dioramas face either side of an interior. Keep the beam close
// to the mount and fade out before the geometry itself leaves the scene.
namespace FluxExhibit
{
inline USpotLightComponent* Illuminate(AActor* Owner,const FVector& Foot,double Yaw,const FLinearColor& Tone,float Cd)
{
    const auto Out=FRotator(0,Yaw,0).Vector();
    const auto Position=Foot+Out*467.+FVector(0,0,364)+(FVector::UpVector^Out)*127.;
    const auto Target=Foot+Out*44.+FVector(0,0,102.);
    auto* Spot=NewObject<USpotLightComponent>(Owner);
    Spot->SetupAttachment(Owner->GetRootComponent());
    Spot->SetMobility(EComponentMobility::Movable);
    Spot->SetRelativeLocationAndRotation(Position,(Target-Position).Rotation());
    Spot->SetLightColor(Tone);
    Spot->SetCastShadows(false);
    Spot->SetIntensityUnits(ELightUnits::Candelas);
    Spot->SetIntensity(Cd);
    Spot->SetAttenuationRadius(985.f);
    Spot->SetInnerConeAngle(16.f);
    Spot->SetOuterConeAngle(42.f);
    Spot->SetSourceRadius(48.f);
    Spot->SetSpecularScale(.46f);
    Spot->SetVolumetricScatteringIntensity(0.f);
    Spot->SetMaxDrawDistance(6200.f);
    Spot->SetMaxDistanceFadeRange(850.f);
    Spot->RegisterComponent();
    return Spot;
}
#if !UE_BUILD_SHIPPING
inline bool Covers(const USpotLightComponent* Wash,const FVector& Foot,double Yaw)
{
    if(!Wash||!Wash->IsRegistered()||Wash->CastShadows||Wash->Intensity<=0)return false;
    const auto Across=FRotator(0,Yaw,0).Vector();
    const auto Face=Foot+Across*44.+FVector(0,0,102.);
    const auto Aim=Face-Wash->GetComponentLocation();
    return Aim.Size()<=Wash->AttenuationRadius*.73&&
           (Wash->GetForwardVector()|Aim.GetSafeNormal())>=.998&&
           (Wash->GetForwardVector()|Across)<=-.68;
}
#endif
}

