#include "Fathom.h"
#include "AudioFX.h"
#include "Camera/CameraComponent.h"
#include "Components/AudioComponent.h"
#include "Components/InstancedStaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"
#include "GameFramework/Actor.h"
#include "GameFramework/Pawn.h"
#include "GameFramework/PlayerController.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Math/RotationMatrix.h"
#include "Misc/CommandLine.h"
#include "Misc/PackageName.h"
#include "Misc/Parse.h"

namespace FluxAir
{
int32 Mode()
{
    // 0 off (including the old cubes), 1 sparse, 2 full, 3 comparison.
    int32 Choice=2;
    FParse::Value(FCommandLine::Get(),TEXT("FluxWeather="),Choice);
    return FMath::Clamp(Choice,0,3);
}

bool FBurst::Begin(AActor* Owner,UStaticMesh* Quad,UMaterialInterface* Material,const FPattern& Pattern,int32 Layer)
{
    auto* Ink=UMaterialInstanceDynamic::Create(Material,Owner);
    if(!Ink)return false;
    // Linear light. Cool sky to warm reflected practicals, avoiding the
    // saturated red of damage and the green of route-confirmation effects.
    static const FLinearColor Tints[][2]={
        {{.39f,.58f,.54f},{1.39f,.99f,.36f}},
        {{.82f,.31f,.115f},{2.29f,1.04f,.32f}},
        {{.58f,.95f,1.38f},{1.41f,1.54f,1.51f}},
        {{.29f,.53f,.81f},{.78f,.58f,.94f}}
    };
    // Thin drops and surface rings lose contrast at 720p. Keep the same
    // projected sizes, occlusion, ADS damping and clear aim cone in both tiers.
    static constexpr float RichLight[][Layers]={
        {1.38f,1.55f,1.4f}, {1.3f,1.55f,1.32f},
        {1.95f,1.92f,2.4f}, {2.08f,2.17f,2.17f}
    };
    const float Weight=Pattern.Tier==1?1.f:
        (Pattern.Climate==Downpour&&Layer==Surface?3.72f:RichLight[Pattern.Climate][Layer]);
    Ink->SetVectorParameterValue(TEXT("TintA"),Tints[Pattern.Climate][0]*Weight);
    Ink->SetVectorParameterValue(TEXT("TintB"),Tints[Pattern.Climate][1]*Weight);
    Ink->SetScalarParameterValue(TEXT("Glyph"),float(Pattern.Glyph(Layer)));
    auto* M=NewObject<UInstancedStaticMeshComponent>(Owner);
    M->SetupAttachment(Owner->GetRootComponent());
    M->SetMobility(EComponentMobility::Movable);
    M->SetStaticMesh(Quad);
    M->SetMaterial(0,Ink);
    M->SetCanEverAffectNavigation(false);
    M->SetCollisionProfileName(FName(TEXT("NoCollision")));
    M->SetGenerateOverlapEvents(false);
    M->SetCastShadow(false);
    M->SetVisibleInRayTracing(false);
    M->SetNumCustomDataFloats(2);
    M->ComponentTags.Add(TEXT("FluxWeather"));
    Pose.Init(FTransform(FQuat::Identity,FVector(0,0,-340),FVector(.0001)),Pattern.Budget(Layer));
    Light.Init(0.f,Pose.Num()*2);
    M->AddInstances(Pose,false,false,false);
    M->RegisterComponent();
    ISM=M;
    return M->IsRegistered();
}

void FBurst::Draw(const FCard& Card,const FVector& Eye)
{
    // Engine plane is 1 m square in local XY. Preserve the actual velocity
    // direction in Y. Only the width faces the viewer, including on a slope.
    FQuat Rotation=FQuat::Identity;
    if(!Card.Flat)
    {
        const FVector X=FVector::CrossProduct(Card.Axis,Eye-Card.P);
        if(X.SizeSquared()<.000001)return;
        Rotation=FRotationMatrix::MakeFromYX(Card.Axis,X).ToQuat();
    }
    Pose[Live]=FTransform(Rotation,Card.P,FVector(.01*Card.Width,.01*Card.Length,1.));
    Light[Live*2]=float(Card.Gain);
    Light[Live*2+1]=float(Card.Heat);
    ++Live;
}

void FBurst::Submit(const FVector& Eye)
{
    auto* M=ISM.Get();
    if(!M)return;
    const FTransform Park(FQuat::Identity,Eye-FVector(0,0,280),FVector(.0001));
    for(int32 I=Live;I<Pose.Num();++I)
    {
        Pose[I]=Park;
        Light[I*2]=0.f;
    }
    // One bulk custom-data edit, then one dirty transform update. Fixed slot
    // counts avoid repeated proxy registration as density changes.
    M->SetCustomData(0,Pose.Num()-1,MakeArrayView(Light),false);
    M->BatchUpdateInstancesTransforms(0,Pose,false,true,true);
}

bool FField::Begin(AActor* Owner,int32 Seed,int32 Climate,float Wind)
{
    Actual=Mode();
#if !UE_BUILD_SHIPPING
    FixedStep=(FParse::Param(FCommandLine::Get(),TEXT("FluxWeatherTrial"))||FParse::Param(FCommandLine::Get(),TEXT("FluxBreezeTrial")))&&
        FParse::Param(FCommandLine::Get(),TEXT("FluxTrial"))&&
        FParse::Param(FCommandLine::Get(),TEXT("RenderOffscreen"));
#endif
    if(Actual==0||Actual==3)return Actual==3;
#if !UE_BUILD_SHIPPING
    BuildMs=FPlatformTime::Seconds();
#endif
    auto* Material=FPackageName::DoesPackageExist(TEXT("/Game/Finish/M_Fathom"))?
        LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/Finish/M_Fathom.M_Fathom")):nullptr;
    auto* Quad=LoadObject<UStaticMesh>(nullptr,TEXT("/Engine/BasicShapes/Plane.Plane"));
    Pattern.Tier=Actual;
    Pattern.Climate=Climate;
    Pattern.Salt=Mix(uint32(Seed));
    Pattern.Wind=Wind;
    for(int32 I=0;I<Layers;++I)
        if(!Material||!Quad||!Parts[I].Begin(Owner,Quad,Material,Pattern,I))
        {
            for(auto& Part:Parts)if(Part.ISM.IsValid())Part.ISM->DestroyComponent();
            Actual=3;
            UE_LOG(LogTemp,Warning,TEXT("FluxWeather falling back to the legacy field (M_Fathom or engine plane unavailable)"));
            return true;
        }
    Pattern.Sky.Clear();
    NextAudio=1.7+1.6*Draw(Pattern.Salt);
    return false;
}

void FField::Cover(const TArray<FTransform>& Shapes,bool Solid)
{
    for(const FTransform& Item:Shapes)
    {
        const FVector P=Item.GetLocation();
        const FVector H=Item.GetScale3D().GetAbs()*50.;
        // Paint and fine trim cannot create invisible roofs. Include broad
        // overhangs and decks even when they only have cosmetic geometry.
        if(!Solid&&(P.Z<252.||P.Z>2450.||H.X<55.||H.Y<55.))continue;
        const FQuat Q=Item.GetRotation();
        const FVector Ex=Q.GetAxisX().GetAbs()*H.X+Q.GetAxisY().GetAbs()*H.Y+Q.GetAxisZ().GetAbs()*H.Z;
        if(P.Z+Ex.Z<3.||FMath::Abs(P.X)>10640.+Ex.X||FMath::Abs(P.Y)>10640.+Ex.Y)continue;
        const bool Gutter=Pattern.Climate==Downpour&&Solid&&H.X>550.&&H.Y>340.&&
            P.Z>380.&&P.Z<960.&&Ex.Z<46.;
        Pattern.Sky.Stamp(P,Ex,Gutter);
    }
}

void FField::Protect(FVector P,double HalfX,double HalfY,double Height)
{
    P.Z=Height*.5;
    Pattern.Sky.Stamp(P,FVector(HalfX,HalfY,P.Z),false);
}

void FField::Seal()
{
    Pattern.Sky.Drain();
#if !UE_BUILD_SHIPPING
    BuildMs=(FPlatformTime::Seconds()-BuildMs)*1000.;
#endif
}

void FField::Hush()
{
    if(Accent.IsValid())Accent->Stop();
}

void FField::Tick(UWorld* World,double T)
{
    if(Actual!=1&&Actual!=2)return;
    FView View{{0.,0.,166.},FVector::ForwardVector};
    if(auto* PC=World->GetFirstPlayerController())
    {
        APawn* Pawn=PC->GetPawn();
        if(!Camera.IsValid()||Camera->GetOwner()!=Pawn)
            Camera=Pawn?Pawn->FindComponentByClass<UCameraComponent>():nullptr;
        if(Camera.IsValid()&&Camera->IsActive()&&PC->GetViewTarget()==Pawn)
        {
            View.Eye=Camera->GetComponentLocation();
            View.Forward=PC->GetControlRotation().Vector();
            View.Zoom=FMath::Clamp((94.f-Camera->FieldOfView)/48.f,0.f,1.f);
        }
        else if(PC->GetViewTarget())
        {
            FRotator Aim{};
            PC->GetPlayerViewPoint(View.Eye,Aim);
            View.Forward=Aim.Vector();
        }
    }
    // Never queue a catch-up loop. Camera cuts refresh immediately, even
    // when a level change is followed by a menu without simulation.
    if(T+1.e-6<Next&&FVector::DistSquared(View.Eye,LastEye)<110.*110.&&
        (View.Forward|LastForward)>.965)return;
#if !UE_BUILD_SHIPPING
    const double Start=FPlatformTime::Seconds();
#endif
    const double Rate=Actual==1?30.:Pattern.Climate==Downpour?60.:40.;
    Next=((Next<=T&&T-Next<1./Rate)?Next:T)+1./Rate;
    LastT=T;
    LastEye=View.Eye;
    LastForward=View.Forward;
    Sheltered=Pattern.Sky.Ceiling(View.Eye)>View.Eye.Z;
    for(auto& Part:Parts)Part.Live=0;
    Last=Pattern.Sample(T,View,[&](int32 I,const FCard& Card){Parts[I].Draw(Card,View.Eye);});
    Breeze.Tick(World,T,View,*this);
    for(auto& Part:Parts)Part.Submit(View.Eye);

    if(T>=NextAudio)
    {
        const uint32 Hash=Mix(Pattern.Salt^uint32(T*100.));
        NextAudio=T+(Pattern.Climate==Downpour?2.2:4.5)+Draw(Hash)*2.7;
        if(!Sheltered&&Parts[Fall].Live>4)
        {
            // Choose a real visible fall as the source, not a point across
            // a wall. At most one occlusion query per weather cue.
            const FVector Source=Parts[Fall].Pose[int32(Hash%uint32(Parts[Fall].Live))].GetLocation();
            FCollisionQueryParams Params;
            if(const auto* PC=World->GetFirstPlayerController())if(PC->GetPawn())Params.AddIgnoredActor(PC->GetPawn());
            if(!World->LineTraceTestByChannel(View.Eye,Source,ECC_Visibility,Params))
                Accent=FluxWorldSound(World,68+Pattern.Climate,Source,Pattern.Climate==Downpour?.27f:.21f,2440.f);
        }
    }
#if !UE_BUILD_SHIPPING
    ++Frames;
    Work+=(FPlatformTime::Seconds()-Start)*1000.;
#endif
}
}
