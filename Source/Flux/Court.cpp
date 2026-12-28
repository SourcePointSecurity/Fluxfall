#include "Court.h"
#include "Field.h"
#include "SummitSite.h"
#include "RailArt.h"
#include "Camera/CameraComponent.h"
#include "Components/InstancedStaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "GameFramework/Actor.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Misc/CommandLine.h"
#include "Misc/PackageName.h"
#include "Misc/Parse.h"
#include "ProceduralMeshComponent.h"

namespace Tandem::Court
{
static FLinearColor Glass(int Z)
{
    static const FLinearColor Tints[]={{.25f,.98f,.93f},{1.f,.57f,.19f},{.59f,.71f,1.f}};
    return Tints[Z];
}

static FVector Seat(FVector Hub,int Index)
{
    return Hub+FVector(-151.,SeatY(Index),758.);
}

static void Plume(AActor* Owner,int Z,FluxAir::FBurst& Pool)
{
    const int Count=Budget(FluxAir::Mode());
    if(!Count||!FPackageName::DoesPackageExist(TEXT("/Game/Finish/M_Fathom")))return;
    auto* Tile=LoadObject<UStaticMesh>(nullptr,TEXT("/Engine/BasicShapes/Plane.Plane"));
    auto* Surface=LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/Finish/M_Fathom.M_Fathom"));
    if(!Tile||!Surface)return;
    auto* Ink=UMaterialInstanceDynamic::Create(Surface,Owner);
    if(!Ink)return;
    static const FLinearColor Pale[]={{1.5f,1.43f,1.1f},{1.08f,.87f,.68f},{.66f,1.48f,1.5f}};
    Ink->SetVectorParameterValue(TEXT("TintA"),Glass(Z));
    Ink->SetVectorParameterValue(TEXT("TintB"),Pale[Z]);
    Ink->SetScalarParameterValue(TEXT("Glyph"),Z==0?0.f:Z==1?3.f:1.f);
    auto* Quads=NewObject<UInstancedStaticMeshComponent>(Owner);
    Quads->SetupAttachment(Owner->GetRootComponent());
    Quads->SetMobility(EComponentMobility::Movable);
    Quads->SetStaticMesh(Tile);
    Quads->SetMaterial(0,Ink);
    Quads->SetCanEverAffectNavigation(false);
    Quads->SetCollisionEnabled(ECollisionEnabled::NoCollision);
    Quads->SetGenerateOverlapEvents(false);
    Quads->SetCastShadow(false);
    Quads->SetVisibleInRayTracing(false);
    Quads->SetNumCustomDataFloats(2);
    Pool.Pose.Init(FTransform(FQuat::Identity,FVector(0,0,-540),FVector(.0001)),Count);
    Pool.Light.Init(0.f,2*Count);
    Quads->AddInstances(Pool.Pose,false,false,false);
    Quads->RegisterComponent();
    Pool.ISM=Quads;
}

void FScene::Build(AActor* Owner,const TandemRun::FRelay& Relay)
{
    if(!IsValid(Owner)||!Relay.Active())return;
    Disabled=FParse::Param(FCommandLine::Get(),TEXT("ClassicCourt"));
    if(Disabled)return;
    auto* House=SummitPlan::Find(Owner->GetWorld());
    const int Z=Relay.Z;
    if(!House||House->Zone!=Z)return;
    Hub=House->Hub;
    static const TCHAR* const Codes[]={TEXT("cis_pearl_"),TEXT("cis_ohm_"),TEXT("cis_weft_")};
    const FString Prefix=Codes[Z];
    const FLinearColor Tint=Glass(Z);
    TArray<FTransform> Sockets;
    for(int I=0;I<3;++I)
    {
        Sockets.Emplace(FRotator(0,180,0).Quaternion(),Seat(Hub,I));
        Floor[I]=SummitPlan::Seal(Z,I);
    }
    // Parent owns every component. Register only once the whole kit is valid.
    for(int N=0;N<7;++N)
    {
        auto* Mesh=NewObject<UProceduralMeshComponent>(Owner);
        Mesh->SetupAttachment(Owner->GetRootComponent());
        Mesh->SetMobility(EComponentMobility::Movable);
        Mesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);
        Mesh->SetGenerateOverlapEvents(false);
        Mesh->SetCanEverAffectNavigation(false);
        Mesh->SetVisibleInRayTracing(false);
        Parts[N]=Mesh;
        if(N==6)
        {
            RailArt::Batch(Mesh,Prefix+TEXT("cradle"),Tint*.62f,0.f,Sockets);
        }
        else
        {
            const int I=N%3;
            if(N<3)Mesh->SetRelativeTransform(Sockets[I]);
            else Mesh->SetRelativeLocationAndRotation(Floor[I],(SummitPlan::Center(Z)-Floor[I]).Rotation());
            Lamps[N]=RailArt::Load(Mesh,Prefix+(N<3?TEXT("crown_console"):TEXT("tread_console")),Tint*.06f,0.f,false);
        }
        if(!Mesh->GetNumSections()||(N<6&&!Lamps[N].IsValid()))
        {
            for(auto& Part:Parts)if(auto* M=Part.Get())M->DestroyComponent();
            UE_LOG(LogTemp,Warning,TEXT("Tandem Court missing venue=%d section=%d"),Z,N);
            return;
        }
    }
    for(auto& Part:Parts)Part->RegisterComponent();
    Plume(Owner,Z,Sparks);
    Armed=true;
#if !UE_BUILD_SHIPPING
    UE_LOG(LogTemp,Display,TEXT("Tandem Court built venue=%d pieces=7 cards=%d"),Z,Sparks.Pose.Num());
#endif
}

void FScene::Update(AField& F,const TandemRun::FRelay& Relay,TandemRun::EEvent Event,
                    const FVector (&Allies)[2],const FHostile* Boss,float Dt)
{
    if(!Armed||!Relay.Active()||!(Dt>0.f))return;
    const int Z=Relay.Z;
    const bool Warning=Boss&&Boss->CrownFight&&
        (Boss->CrownFight->Beat.Lit()||Boss->CrownFight->Beat.Live()||Boss->CrownFight->Beat.Danger());
    const bool Gentle=F.Tune[6]<=.5f;
    const double Flash=Clip(.01*F.OutputCab.Applied.Flash);
    const FLinearColor GlassColor=Glass(Z);
    FPigment Old[3]={Drive.Ink[0],Drive.Ink[1],Drive.Ink[2]};
    Drive.Step(Relay,Event,Dt,Warning,Gentle,Flash);
    for(int I=0;I<3;++I)
    {
        const auto& P=Drive.Ink[I];
        if(P.Lift!=Old[I].Lift)
            if(auto* Object=Parts[I].Get())Object->SetRelativeLocation(Seat(Hub,I)+FVector(0,0,P.Lift));
        // Skip tiny tail updates. Use quantized absolute values so slower
        // changes are never lost at high frame rates.
        if(int(P.Power*120.)!=int(Old[I].Power*120.))
            if(auto* Lens=Lamps[I].Get())Lens->SetVectorParameterValue(TEXT("Color"),GlassColor*float(P.Power));
        if(int(P.Floor*96.)!=int(Old[I].Floor*96.))
            if(auto* Lens=Lamps[I+3].Get())Lens->SetVectorParameterValue(TEXT("Color"),GlassColor*float(P.Floor));
    }
    if(!Sparks.ISM.IsValid())return;
    const int N=Sparks.Pose.Num();
    const bool Last=Drive.Last>=0&&Drive.Rest[Drive.Last]<1.98;
    const bool Echo=!Last&&Drive.Puff<1.2&&Relay.Phase>=0;
    const double Gain=Power(Flash,Gentle,F.Aim,Drive.Damp,Warning);
    const bool Allowed=(Last||Echo)&&Gain>0.&&F.Eye;
    if(!Allowed)
    {
        if(Sparks.Live){Sparks.Live=0;Sparks.Submit(F.GetActorLocation());}
        return;
    }
    if(Drive.At<Scheduled)return;
    Scheduled=Drive.At+1./(N<20?24.:45.);
    const FVector Eye=F.Eye->GetComponentLocation();
    const FVector Facing=F.GetControlRotation().Vector();
    const FVector Left=(Allies[0]-Eye).GetSafeNormal(),Right=(Allies[1]-Eye).GetSafeNormal();
    const int I=Echo?Relay.Goal():Drive.Last;
    const double Age=Echo?Drive.Puff:Drive.Rest[I];
    const FVector Origin=Seat(Hub,I)+FVector(0,0,Drive.Ink[I].Lift);
    const bool Visible=Sparks.Live>0;
    Sparks.Live=0;
    for(int K=0;K<N;++K)
    {
        const auto D=Drive.Sample(Z,K,Age,Drive.Gilded[I],Echo);
        if(D.Gain<=.001)continue;
        const FVector P=Origin+FVector(D.X,D.Y,D.Z);
        const FVector View=(P-Eye).GetSafeNormal();
        const double Look=Facing|View;
        const double Fade=Visibility(Look,Left|View,Right|View);
        if(Fade<=0.)continue;
        const FVector Axis=FVector(D.DX,D.DY,D.DZ).GetSafeNormal();
        Sparks.Draw({P,Axis,D.W,D.H,D.Gain*Gain*Fade,D.Heat,false},Eye);
    }
    if(Visible||Sparks.Live)Sparks.Submit(Eye);
}

#if !UE_BUILD_SHIPPING
bool FScene::Confirm(const TandemRun::FRelay& Relay)const
{
    if(Disabled)return !Armed;
    if(!Relay.Active()||!Armed||Drive.Stage!=Relay.Links)return false;
    for(int N=0;N<7;++N)
    {
        auto* Unit=Parts[N].Get();
        if(!Unit||!Unit->IsRegistered()||Unit->IsCollisionEnabled()||!Unit->GetNumSections())return false;
        if(N<6&&!Lamps[N].IsValid())return false;
        if(N<3&&!Unit->GetRelativeLocation().Equals(Seat(Hub,N)+FVector(0,0,Drive.Ink[N].Lift),.01))return false;
        if(N>=3&&N<6&&!Unit->GetRelativeLocation().Equals(Floor[N-3],.01))return false;
    }
    const int N=Budget(FluxAir::Mode());
    return N==0?!Sparks.ISM.IsValid():(Sparks.ISM.IsValid()&&Sparks.ISM->IsRegistered()&&
        !Sparks.ISM->IsCollisionEnabled()&&Sparks.ISM->GetInstanceCount()==N&&Sparks.Live<=N);
}
#endif
}
