#include "SkyLayers.h"
#include "GameFramework/Actor.h"
#include "Engine/StaticMesh.h"
#include "Components/StaticMeshComponent.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Misc/CommandLine.h"
#include "Misc/Parse.h"

namespace Nightglass
{
void FStrata::Create(AActor* Owner,int32 Climate,int32 District,int32 Mood,FRotator SunOrientation)
{
    static const bool Disabled=FParse::Param(FCommandLine::Get(),TEXT("ClassicHorizon"))||
        FParse::Param(FCommandLine::Get(),TEXT("ClearSky"));
    if(Disabled||!IsValid(Owner)||Climate<0||Climate>3)return;
    auto* Sphere=LoadObject<UStaticMesh>(nullptr,TEXT("/Engine/BasicShapes/Sphere.Sphere"));
    auto* Master=LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/Finish/M_Nightglass.M_Nightglass"));
    if(!Sphere||!Master)return;
    auto* Material=UMaterialInstanceDynamic::Create(Master,Owner);
    if(!Material)return;
    const bool Alternate=District>=24;
    // Design midtones for the fixed exposure of each district. Keep the warm
    // scatter on sun-facing edges, reserve the most saturated colors for combat.
    const FLinearColor Blue[]={{.061f,.236f,.558f},{.218f,.079f,.108f},{.119f,.242f,.389f},{.025f,.018f,.107f}};
    const FLinearColor Cool[]={{.353f,.092f,.151f},{.055f,.188f,.204f},{.15f,.071f,.24f},{.006f,.062f,.122f}};
    const FLinearColor Grey[]={{.226f,.315f,.51f},{.32f,.14f,.095f},{.354f,.511f,.713f},{.062f,.027f,.124f}};
    const FLinearColor Horizon[]={{.427f,.72f,1.13f},{1.12f,.41f,.134f},{.816f,.97f,1.22f},{.283f,.134f,.464f}};
    const FLinearColor Remote[]={{1.164f,.59f,.24f},{.337f,.67f,.62f},{.76f,.44f,.679f},{.055f,.287f,.243f}};
    const FLinearColor Light[]={{1.39f,1.24f,1.05f},{1.27f,.593f,.238f},{1.31f,1.39f,1.46f},{.164f,.231f,.332f}};
    const FLinearColor Sunset=Mood==1?FLinearColor(1.06f,.81f,.63f):FLinearColor::White;
    const FLinearColor Base=Alternate?Cool[Climate]:Blue[Climate];
    const FLinearColor Rim=Alternate?Remote[Climate]:Horizon[Climate];
    Material->SetVectorParameterValue(TEXT("Zenith"),Base*Sunset);
    Material->SetVectorParameterValue(TEXT("Horizon"),Rim*Sunset);
    Material->SetVectorParameterValue(TEXT("Strata"),FMath::Lerp(Grey[Climate],Base,.44f));
    Material->SetVectorParameterValue(TEXT("Backlight"),FMath::Lerp(Light[Climate],Rim,.19f)*Sunset);
    const FVector Dir=-SunOrientation.Vector();
    Material->SetVectorParameterValue(TEXT("SolarVector"),FLinearColor(float(Dir.X),float(Dir.Y),float(Dir.Z)));
    const float Az=.831f*float(District)+.38f*float(Mood);
    Material->SetVectorParameterValue(TEXT("Drift"),FLinearColor(FMath::Cos(Az),FMath::Sin(Az),float(District%17)*.103f));
    Thickness=Mood==0?.28f:Mood==1?.45f:.74f;
    Polar=Climate==3?1.f:(Climate==2&&Alternate?.49f:.0f);
    auto* C=NewObject<UStaticMeshComponent>(Owner);
    C->SetupAttachment(Owner->GetRootComponent());
    C->SetMobility(EComponentMobility::Movable);
    C->SetCollisionEnabled(ECollisionEnabled::NoCollision);
    C->SetGenerateOverlapEvents(false);
    C->SetCanEverAffectNavigation(false);
    C->SetCastShadow(false);
    C->SetReceivesDecals(false);
    C->SetTranslucentSortPriority(-200);
    C->SetStaticMesh(Sphere);
    C->SetRelativeScale3D(FVector(2360.));
    C->SetMaterial(0,Material);
    C->ComponentTags.Add(TEXT("NightglassStrata"));
    Layer=C;Instance=Material;
    Advance(0.);
    C->RegisterComponent();
}
void FStrata::Advance(double Time)
{
    if(Time>=Recorded&&Time-Recorded<.033)return;
    if(auto* M=Instance.Get())
    {
        Recorded=Time;
        M->SetVectorParameterValue(TEXT("AirState"),FLinearColor(float(Time),Thickness,Polar));
    }
}
}
