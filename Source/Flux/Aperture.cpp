#include "Aperture.h"
#include "SilverLayer.h"
#include "Components/SkyLightComponent.h"
#include "Engine/TextureCube.h"
#include "Components/DirectionalLightComponent.h"
#include "Components/ExponentialHeightFogComponent.h"
#include "Components/PostProcessComponent.h"

namespace FluxAperture
{
    namespace
    {
        static bool CanLight()
        {
            static const bool Plain=FParse::Param(FCommandLine::Get(),TEXT("ClassicShade"))||
                FParse::Param(FCommandLine::Get(),TEXT("NoBoreal"));
            return !Plain&&FluxSilver::Enabled();
        }

        static USkyLightComponent* InstallSky(UDirectionalLightComponent& Key,int32 Climate,int32 Mood)
        {
            if(!CanLight()||!Key.GetOwner()||Climate<0||Climate>3||Mood<0||Mood>2)return nullptr;
            static const TCHAR* const Cubes[]={
                TEXT("/Game/Finish/TC_Meridian.TC_Meridian"),
                TEXT("/Game/Finish/TC_Smelter.TC_Smelter"),
                TEXT("/Game/Finish/TC_Firn.TC_Firn"),
                TEXT("/Game/Finish/TC_Cobalt.TC_Cobalt")
            };
            auto* Image=LoadObject<UTextureCube>(nullptr,Cubes[Climate],nullptr,LOAD_NoWarn|LOAD_Quiet);
            if(!Image){
                UE_LOG(LogTemp,Display,TEXT("No climate map for %d, keeping the original lighting"),Climate);
                return nullptr;
            }
            // No per-frame capture. Rotate the supplied linear HDR source once
            // at construction and let the engine convolve the mip chain.
            auto* Light=NewObject<USkyLightComponent>(Key.GetOwner());
            Light->SetMobility(EComponentMobility::Movable);
            Light->SetupAttachment(Key.GetAttachParent());
            Light->SourceType=SLS_SpecifiedCubemap;
            Light->Cubemap=Image;
            Light->CubemapResolution=256;
            Light->SourceCubemapAngle=FRotator::ClampAxis(Key.GetRelativeRotation().Yaw+180.);
            Light->bLowerHemisphereIsBlack=false;
            Light->SetRealTimeCaptureEnabled(false);
            static constexpr float Strength[]={.235f,.315f,.219f,.432f};
            static const FLinearColor Cast[]={FLinearColor(.966f,.986f,1),FLinearColor(1,.818f,.673f),
                                                FLinearColor(.85f,.91f,.976f)};
            Light->SetIntensity(Strength[Climate]*(Mood==2?.89f:1.f));
            Light->SetLightColor(Cast[Mood]);
            Light->SetVolumetricScatteringIntensity(0.f);
            Light->SetCastShadows(true);
            Light->RegisterComponent();
            return Light;
        }
        static bool Reflections(int32 Quality)
        {
            static const bool Dry=FParse::Param(FCommandLine::Get(),TEXT("NoLocalReflection"));
            return Quality>=Detail&&CanLight()&&!Dry;
        }
    }
    void FRig::Bind(UDirectionalLightComponent* Light,UExponentialHeightFogComponent* Fog,UPostProcessComponent* Look,int32 Climate,int32 Mood)
    {
        Sun=Light;
        Reflection=InstallSky(*Light,Climate,Mood);
        Mist=Fog;
        Grade=Look;
        Default={Light->DynamicShadowCascades,Light->DynamicShadowDistanceMovableLight,
                 Light->CascadeDistributionExponent,Light->CascadeTransitionFraction,Light->ContactShadowLength,false};
        Density=Fog->FogDensity;
        Offset=Fog->StartDistance;
        Mode=0;
    }
    void FRig::Set(int32 NewValue)
    {
        const int32 N=Style(NewValue);
        auto* Key=Sun.Get();
        auto* Air=Mist.Get();
        auto* Look=Grade.Get();
        if(!Key||!Air||!Look||N==Mode)return;
        const FShot Spec=Sample(N,Default);
        if(Spec.Contact!=Key->ContactShadowLength)
        {
            Key->ContactShadowLength=Spec.Contact;
            Key->MarkRenderStateDirty();
        }
        Key->SetDynamicShadowCascades(Spec.Splits);
        Key->SetDynamicShadowDistanceMovableLight(Spec.Span);
        Key->SetCascadeDistributionExponent(Spec.Exponent);
        Key->SetCascadeTransitionFraction(Spec.Seam);
        // These values belong only to the district's unbound grade. No
        // modification to the camera bloom, authored exposure or vignette.
        auto& S=Look->Settings;
        if(Reflection.IsValid())Reflection->SetVisibility(N!=Fast);
        const bool LocalReflection=Reflections(N);
        S.bOverride_ReflectionMethod=LocalReflection;
        S.bOverride_ScreenSpaceReflectionIntensity=LocalReflection;
        S.bOverride_ScreenSpaceReflectionMaxRoughness=LocalReflection;
        S.bOverride_ScreenSpaceReflectionQuality=LocalReflection;
        if(LocalReflection){
            S.ReflectionMethod=EReflectionMethod::ScreenSpace;
            S.ScreenSpaceReflectionIntensity=N==Shafts?69.f:54.f;
            S.ScreenSpaceReflectionQuality=N==Shafts?67.f:48.f;
            S.ScreenSpaceReflectionMaxRoughness=N==Shafts?.52f:.41f;
        }
        S.bOverride_AmbientOcclusionIntensity=N!=Original;
        S.bOverride_AmbientOcclusionRadiusInWS=N>=Detail;
        S.bOverride_AmbientOcclusionRadius=N>=Detail;
        S.bOverride_AmbientOcclusionQuality=N>=Detail;
        if(N!=Original)
        {
            S.AmbientOcclusionIntensity=N==Fast?0.f:.68f;
            S.AmbientOcclusionRadiusInWS=true;
            S.AmbientOcclusionRadius=53.f;
            S.AmbientOcclusionQuality=74.f;
        }
        if(Spec.Volume)
        {
            // The sun casts into the medium. The cold bounce and rim only
            // light the surfaces. Long halls keep a 28 m clear foreground.
            Air->SetVolumetricFogStartDistance(NearFog(Offset));
            Air->SetVolumetricFogNearFadeInDistance(Fade);
            Air->SetVolumetricFogDistance(FogExtent);
            Air->SetVolumetricFogExtinctionScale(Gain(Density));
            Air->SetVolumetricFogScatteringDistribution(.35f);
            Air->SetVolumetricFogAlbedo(FColor(232,237,246));
        }
        Air->SetVolumetricFog(Spec.Volume);
        Mode=N;
    }
#if !UE_BUILD_SHIPPING
    bool FRig::Check(int32 Expected) const
    {
        const auto* Key=Sun.Get();
        const auto* Air=Mist.Get();
        const auto* Look=Grade.Get();
        if(!Key||!Air||!Look||!Valid(Expected)||Mode!=Expected)return false;
        const FShot Spec=Sample(Mode,Default);
        const auto& S=Look->Settings;
        const bool Local=Reflections(Mode);
        if(bool(S.bOverride_ReflectionMethod)!=Local||bool(S.bOverride_ScreenSpaceReflectionIntensity)!=Local||
           bool(S.bOverride_ScreenSpaceReflectionQuality)!=Local||bool(S.bOverride_ScreenSpaceReflectionMaxRoughness)!=Local||
           (Local&&(S.ReflectionMethod!=EReflectionMethod::ScreenSpace||S.ScreenSpaceReflectionIntensity<50.f)))return false;
        if(CanLight()){
            auto* Sky=Reflection.Get();
            if(!Sky||!Sky->IsRegistered()||!Sky->Cubemap||Sky->SourceType!=SLS_SpecifiedCubemap||
               Sky->bRealTimeCapture||Sky->CubemapResolution!=256||Sky->IsVisible()!=(Mode!=Fast))return false;
        }
        return Key->DynamicShadowCascades==Spec.Splits&&Key->DynamicShadowDistanceMovableLight==Spec.Span&&
            FMath::IsNearlyEqual(Key->ContactShadowLength,Spec.Contact)&&
            FMath::IsNearlyEqual(Key->CascadeDistributionExponent,Spec.Exponent)&&
            FMath::IsNearlyEqual(Key->CascadeTransitionFraction,Spec.Seam)&&
            bool(Air->bEnableVolumetricFog)==Spec.Volume&&
            (!Spec.Volume||(Air->VolumetricFogStartDistance>=1170.f&&Air->VolumetricFogDistance==FogExtent&&
               Air->VolumetricFogExtinctionScale>0.f&&Air->VolumetricFogExtinctionScale<.61f))&&
            bool(S.bOverride_AmbientOcclusionIntensity)==(Mode!=Original)&&
            bool(S.bOverride_AmbientOcclusionQuality)==(Mode>=Detail)&&S.MotionBlurAmount==0.f;
    }
#endif
}
