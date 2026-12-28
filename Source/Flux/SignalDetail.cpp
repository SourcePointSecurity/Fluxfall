#include "SignalDetail.h"
#include "SignalRotor.h"
#include "Field.h"
#include "Fathom.h"
#include "RailArt.h"
#include "Components/SpotLightComponent.h"
#include "Components/InstancedStaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"
#include "GameFramework/PlayerController.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Misc/PackageName.h"
#include "ProceduralMeshComponent.h"

namespace SignalPlan
{
namespace Lantern
{
static const FLinearColor Brass(1.18f,.66f,.17f),Bottle(.13f,1.14f,1.21f),Warm(1.38f,1.08f,.65f);
static void Airlight(AActor* Root,FTower& Rig,const FScenery& Set)
{
    // A rotating additive volume, one draw. All cards share the same
    // fixed origin. Even the outer glints stay well above the arena.
    if(!FPackageName::DoesPackageExist(TEXT("/Game/Finish/M_Fathom")))return;
    auto* Paint=LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/Finish/M_Fathom.M_Fathom"));
    auto* Tile=LoadObject<UStaticMesh>(nullptr,TEXT("/Engine/BasicShapes/Plane.Plane"));
    if(!Paint||!Tile)return;
    auto* Ink=UMaterialInstanceDynamic::Create(Paint,Root);
    if(!Ink)return;
    Rig.Air=Ink;
    Ink->SetVectorParameterValue(TEXT("TintA"),Warm);
    Ink->SetVectorParameterValue(TEXT("TintB"),Brass);
    Ink->SetScalarParameterValue(TEXT("Glyph"),0.f);
    auto* M=NewObject<UInstancedStaticMeshComponent>(Root);
    M->SetupAttachment(Root->GetRootComponent());
    M->SetMobility(EComponentMobility::Movable);
    M->SetStaticMesh(Tile);M->SetMaterial(0,Ink);
    M->SetCastShadow(false);M->SetVisibleInRayTracing(false);
    M->SetCanEverAffectNavigation(false);M->SetGenerateOverlapEvents(false);
    M->SetCollisionEnabled(ECollisionEnabled::NoCollision);
    M->SetNumCustomDataFloats(2);
    TArray<FTransform> Pose;
    TArray<float> Power;
    auto Add=[&](FVector P,double Angle,double Width,double Tall,float Gain,float Mix){
        const auto Axis=FRotator(0,0,Angle).Quaternion()*FRotator(0,90.,0).Quaternion();
        Pose.Emplace(Axis,P,FVector(Width*.01,Tall*.01,1.));
        Power.Add(Gain);Power.Add(Mix);
    };
    for(int I=0;I<3;++I){
        Add({8100,0,0},I*60.,924.,15750.,.42f,.33f);
        Add({2920,0,0},I*60.+30.,382.,5470.,.35f,.22f);
        Add({790,0,0},I*60.,217.,1170.,.39f,.053f);
    }
    if(FluxAir::Mode()>0)for(int I=0;I<22;++I){
        const double A=I*2.39996;
        Add({731.+I*413.,std::cos(A)*148.,std::sin(A)*148.},I*48.,14.,46.+I*2.,.64f,.9f);
    }
    M->AddInstances(Pose,false,false,false);
    M->SetCustomData(0,Pose.Num()-1,MakeArrayView(Power),false);
    M->SetRelativeLocation(Rig.Plan.Glass);
    M->RegisterComponent();Rig.Haze=M;

    // The recessed tiles collect wind-driven drops. Keep the ripples small
    // and soft enough to distinguish them from a combat radius.
    if(FluxAir::Mode()<=0||Set.Baths.Num()==0)return;
    auto* Water=UMaterialInstanceDynamic::Create(Paint,Root);
    if(!Water)return;
    Water->SetScalarParameterValue(TEXT("Glyph"),2.f);
    Water->SetVectorParameterValue(TEXT("TintA"),FLinearColor(.24f,.80f,.76f));
    Water->SetVectorParameterValue(TEXT("TintB"),FLinearColor(.48f,.69f,.82f));
    auto* Rain=NewObject<UInstancedStaticMeshComponent>(Root);
    Rain->SetupAttachment(Root->GetRootComponent());
    Rain->SetMobility(EComponentMobility::Movable);
    Rain->SetStaticMesh(Tile);Rain->SetMaterial(0,Water);
    Rain->SetCastShadow(false);Rain->SetVisibleInRayTracing(false);
    Rain->SetCanEverAffectNavigation(false);Rain->SetGenerateOverlapEvents(false);
    Rain->SetCollisionEnabled(ECollisionEnabled::NoCollision);
    Rain->SetNumCustomDataFloats(2);
    for(const auto& Bath:Set.Baths)for(int K=0;K<3;++K){
        const FVector P=Bath.TransformPosition(FRotator(0,K*120.,0).Vector()*111.+FVector(0,0,5.2));
        Rig.Pools.Add(P);Rig.Ripples.Emplace(P);
    }
    Rig.Surface.Init(0.f,Rig.Pools.Num()*2);
    Rain->AddInstances(Rig.Ripples,false,false,false);
    Rain->RegisterComponent();Rig.Dew=Rain;
}
}

void FTower::Build(AActor* Owner,const FScenery& Set)
{
    using namespace Lantern;
    Plan=Set.Site;
    auto Install=[&](const TCHAR* Stem,FVector At,double Yaw,bool Shadow,TWeakObjectPtr<UMaterialInstanceDynamic>* Lamp=nullptr,
        const TArray<FTransform>* Batch=nullptr)->USceneComponent*{
        auto* Mesh=NewObject<UProceduralMeshComponent>(Owner);
        Mesh->SetupAttachment(Owner->GetRootComponent());
        Mesh->SetMobility(EComponentMobility::Movable);
        Mesh->SetVisibleInRayTracing(false);
        Mesh->SetRelativeLocationAndRotation(At,FRotator(0,Yaw,0));
        if(Batch){if(!RailArt::Batch(Mesh,Stem,Warm,0.f,*Batch))Loaded=false;}
        else{
            auto* MID=RailArt::Load(Mesh,Stem,Warm,0.f,Shadow);
            if(Lamp){*Lamp=MID;if(!MID)Loaded=false;}
        }
        if(!Mesh->GetNumSections()){
            Loaded=false;
            UE_LOG(LogTemp,Warning,TEXT("Signal venue missing %s"),Stem);
            Mesh->DestroyComponent();return nullptr;
        }
        ++Parts;Sections+=Mesh->GetNumSections();
        Mesh->SetCastShadow(Shadow);
        Mesh->RegisterComponent();return Mesh;
    };
    const FVector Glass=Plan.Glass;
    Install(TEXT("beacon_gallery"),Glass-FVector(0,0,789),0,true);
    Install(TEXT("beacon_cap"),Glass,0,true);
    Lens=Install(TEXT("beacon_fresnel"),Glass,180,false,&Fire);
    Bearing=Install(TEXT("beacon_cog"),Glass-FVector(0,0,283),0,false);
    Install(TEXT("beacon_wreck"),Plan.Secret[0],0,true);
    Cloth=Install(TEXT("beacon_cloth"),Plan.Secret[0]+FVector(552,0,484),180,false);
    for(int I=0;I<Set.Flags.Num()&&I<8;++I){
        Banners[I]=Install(TEXT("beacon_flag"),Set.Flags[I].GetLocation(),0,false);
    }
    Install(TEXT("beacon_arch"),FVector::ZeroVector,0,true,nullptr,&Set.Portals);
    Install(TEXT("beacon_garden"),FVector::ZeroVector,0,true,nullptr,&Set.Planters);
    Install(TEXT("beacon_chime"),FVector::ZeroVector,0,false,nullptr,&Set.Chimes);
    Install(TEXT("beacon_cutter"),FVector::ZeroVector,0,false,nullptr,&Set.Cutters);
    Install(TEXT("beacon_isle"),FVector::ZeroVector,0,false,nullptr,&Set.Cliffs);
    Install(TEXT("beacon_stack"),FVector::ZeroVector,0,false,nullptr,&Set.Stacks);
    Install(TEXT("beacon_basin"),FVector::ZeroVector,0,false,nullptr,&Set.Baths);
    Install(TEXT("beacon_tablet"),FVector::ZeroVector,0,true,nullptr,&Set.Tablets);
    Install(TEXT("beacon_rose"),FVector::ZeroVector,0,false,nullptr,&Set.Roses);
    for(int I=0;I<6;++I){
        const bool Optional=I>=3;
        const auto At=(Optional?Plan.Secret[I-3]:Plan.Goal[I])+FVector(0,0,5);
        Install(Optional?TEXT("beacon_locker"):TEXT("beacon_key"),At,0,false,&Face[I]);
        if(Optional){
            Gate[I]=Install(TEXT("beacon_sextant"),At,180,false,&Medals[I]);
            if(auto* Dial=Gate[I].Get())Dial->SetRelativeScale3D(FVector(.53));
        }
    }
    // Two preallocated groups follow the first and second resonators.
    // Brass arrow inlays beneath them remain visible on material fallback.
    auto* Cube=LoadObject<UStaticMesh>(nullptr,TEXT("/Engine/BasicShapes/Cube.Cube"));
    auto* Mark=LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/Finish/M_Signal.M_Signal"));
    if(Cube&&Mark)for(int I=0;I<2;++I){
        auto* Ink=UMaterialInstanceDynamic::Create(Mark,Owner);
        if(!Ink)continue;
        Ink->SetVectorParameterValue(TEXT("Color"),FLinearColor(1.16f,.74f,.26f));
        auto* Group=NewObject<UInstancedStaticMeshComponent>(Owner);
        Group->SetupAttachment(Owner->GetRootComponent());
        Group->SetMobility(EComponentMobility::Movable);
        Group->SetStaticMesh(Cube);Group->SetMaterial(0,Ink);
        Group->SetCastShadow(false);Group->SetVisibleInRayTracing(false);
        Group->SetCanEverAffectNavigation(false);
        Group->SetCollisionEnabled(ECollisionEnabled::NoCollision);
        Group->SetGenerateOverlapEvents(false);
        Group->AddInstances(Set.Sign[I],false,false,false);
        Group->SetVisibility(false);Group->RegisterComponent();Directions[I]=Group;
    }
    Airlight(Owner,*this,Set);
    auto* CastLight=NewObject<USpotLightComponent>(Owner);
    CastLight->SetupAttachment(Owner->GetRootComponent());
    CastLight->SetMobility(EComponentMobility::Movable);
    CastLight->SetCastShadows(false);
    CastLight->SetRelativeLocation(Glass);
    CastLight->SetLightColor(Warm);
    CastLight->SetInnerConeAngle(1.1f);CastLight->SetOuterConeAngle(3.3f);
    CastLight->SetAttenuationRadius(16100.f);
    CastLight->SetVolumetricScatteringIntensity(.58f);
    CastLight->SetIntensity(11200.f);
    CastLight->RegisterComponent();Light=CastLight;
    Sea.Begin(Owner,545,{1930,3200,130},.20f,13800.f);
    House.Begin(Owner,546,Glass-FVector(0,0,800),.22f,5450.f);
    Tick(Owner->GetWorld(),0.f);
}

void FTower::Confirm(int32 Count,int32 Mask,bool Lit)
{
    Count=FMath::Clamp(Count,0,3);Mask&=7;
    if(Count==Done&&Mask==Secret&&On==Lit)return;
    if(Count>Done)Catch=.1;
    if(Lit&&!On&&!Chimed){Chimed=true;Wake=.26;}
    Done=Count;Secret=Mask;On=Lit;Check=0.;
    for(int I=0;I<2;++I)if(Directions[I].IsValid())Directions[I]->SetVisibility(Done==I+1&&!Lit);
}
void FTower::Hush()
{
    Sea.Voice.Reset();House.Voice.Reset();
}

void FTower::Tick(UWorld* World,float Dt)
{
    using namespace Lantern;
    Sea.Feed();House.Feed();
    const auto* PC=World->GetFirstPlayerController();
    const auto* F=PC?Cast<AField>(PC->GetPawn()):nullptr;
    const double Motion=!F||F->Tune[6]>.5f?1.:.25;
    const float BrightCap=F?.45f+.0055f*F->OutputCab.Applied.Flash:1.f;
    const auto Player=F?F->GetActorLocation():FVector::ZeroVector;
    const bool Local=F&&F->Ready&&!F->Menu&&!F->Dead&&!F->Clear&&F->Wait<=0.f;
    Time+=Dt;
    const double Angle=OpticalYaw(Time);
    const FRotator Turn(0,Angle,0);
    Aim=Turn.Vector();
    if(Lens.IsValid())Lens->SetRelativeRotation(Turn);
    if(Bearing.IsValid())Bearing->SetRelativeRotation(FRotator(0,180.-2.*Angle,0));
    if(Haze.IsValid())Haze->SetRelativeRotation(Turn);
    if(Light.IsValid())Light->SetRelativeRotation(Turn);
    Bright=Track(Bright,Brightness(On,Done),Dt);
    if(Dew.IsValid()&&NextDrop<=Time){
        NextDrop=Time+.075;
        for(int I=0;I<Pools.Num();++I){
            const double Phase=std::fmod(Time*(.44+.06*(I%3))+.618034*I,1.);
            const double Size=.26+Phase*1.43;
            Ripples[I].SetScale3D(FVector(Size,Size*.87,1.));
            Surface[I*2]=float(.17*Motion*BrightCap*std::sin(Phase*3.14159265));
            Surface[I*2+1]=(I%3)*.42f;
        }
        Dew->SetCustomData(0,Ripples.Num()-1,MakeArrayView(Surface),false);
        Dew->BatchUpdateInstancesTransforms(0,Ripples,false,true,true);
    }
    Check-=Dt;
    if(Check>0.)return;
    Check=1./30.;
    if(Fire.IsValid())Fire->SetVectorParameterValue(TEXT("Color"),Warm*(BrightCap*float(1.1+Bright)));
    if(Air.IsValid()){
        Air->SetVectorParameterValue(TEXT("TintA"),Warm*(BrightCap*float(Bright)));
        Air->SetVectorParameterValue(TEXT("TintB"),Brass*(BrightCap*float(Bright)));
    }
    if(Light.IsValid())Light->SetIntensity(float(14000.*Bright*BrightCap));
    if(Cloth.IsValid())Cloth->SetRelativeRotation(FRotator(0,180.+Motion*8.*Gust(Time*.64,4),0));
    for(int I=0;I<8;++I)if(Banners[I].IsValid())
        Banners[I]->SetRelativeRotation(FRotator(0,(I<4?180.:0.)+Motion*13.*Gust(Time,I),0));
    for(int I=0;I<6;++I){
        const bool Optional=I>=3;
        const bool Collected=Optional?(Secret&(1<<(I-3)))!=0:I<Done;
        const bool Active=!Optional&&I==Done;
        const auto At=Optional?Plan.Secret[I-3]:Plan.Goal[I];
        const auto Color=Collected?Bottle*.38f:Active?Brass*1.5f:Optional?Warm*.52f:Bottle*.23f;
        if(Face[I].IsValid())Face[I]->SetVectorParameterValue(TEXT("Color"),Color*BrightCap);
        if(Medals[I].IsValid())Medals[I]->SetVectorParameterValue(TEXT("Color"),Color*BrightCap);
        if(auto* Dial=Gate[I].Get()){
            const double Size=FMath::Clamp((FVector::Dist(At,Player)-157.)/133.,0.,1.);
            Dial->SetVisibility(!Collected&&Size>.01);
            const double H=65.+Size*(38.+Motion*7.*std::sin(Time*1.9+I*.84));
            const double Rest=I==3?-90.:I==4?90.:180.;
            Dial->SetRelativeTransform(FTransform(FRotator(0,Rest+Motion*39.*std::sin(Time+I),0),At+FVector(0,0,H),FVector(.53*FMath::Max(.01,Size))));
        }
    }
    if(Billow<=Time&&Local&&FVector::DistSquared2D(Plan.Secret[0],Player)<2680.*2680.){
        FluxWorldSound(World,547,Plan.Secret[0]+FVector(0,0,485),.45f,3660.f);Billow=Time+15.;
    }
    if(Aeolian<=Time&&Local&&FVector::Dist(Plan.Goal[1],Player)<2330.){
        FluxWorldSound(World,548,Plan.Goal[1]+FVector(340,-1200,390),.37f,3710.f);Aeolian=Time+18.;
    }
    if(Catch>0.&&Local){FluxWorldSound(World,549,Plan.Glass,.54f,12800.f);Catch=0.;}
    if(Wake>0.&&Local){FluxWorldSound(World,550,Plan.Glass,.67f,13400.f);Wake=0.;}
}
}
