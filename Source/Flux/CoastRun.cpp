#include "CoastRun.h"
#include "AudioFX.h"
#include "Field.h"
#include "RailArt.h"
#include "Components/InstancedStaticMeshComponent.h"
#include "Components/PointLightComponent.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"
#include "GameFramework/PlayerController.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "ProceduralMeshComponent.h"
#include "Scalability.h"

namespace CoastRun
{
namespace Workshop
{
static void Prepare(AActor* Owner,UPrimitiveComponent* Component)
{
    Component->SetupAttachment(Owner->GetRootComponent());
    Component->SetMobility(EComponentMobility::Movable);
    Component->SetCollisionEnabled(ECollisionEnabled::NoCollision);
    Component->SetGenerateOverlapEvents(false);
    Component->SetCanEverAffectNavigation(false);
    Component->SetCastShadow(false);
    Component->SetReceivesDecals(false);
    Component->SetVisibleInRayTracing(false);
}

static UProceduralMeshComponent* Model(AActor* Owner,const TCHAR* Name,const FLinearColor& Hue,
                                       const TArray<FTransform>& Placements)
{
    auto* Mesh=NewObject<UProceduralMeshComponent>(Owner);
    Prepare(Owner,Mesh);
    if(!RailArt::Batch(Mesh,Name,Hue,28700.f,Placements))
    {
        Mesh->DestroyComponent();
        return nullptr;
    }
    Mesh->RegisterComponent();
    return Mesh;
}

static UInstancedStaticMeshComponent* Signals(AActor* Owner,UStaticMesh* Cube,UMaterialInterface* Signal,
                                              const FLinearColor& Hue,float Range)
{
    auto* Material=UMaterialInstanceDynamic::Create(Signal,Owner);
    if(!Material)return nullptr;
    auto* Group=NewObject<UInstancedStaticMeshComponent>(Owner);
    Prepare(Owner,Group);
    Material->SetVectorParameterValue(TEXT("Color"),Hue);
    Group->SetStaticMesh(Cube);
    Group->SetMaterial(0,Material);
    Group->SetCullDistance(Range);
    Group->SetVisibility(false);
    Group->RegisterComponent();
    return Group;
}

static void Crowd(AActor* Owner,const FLinearColor& Hue,FChannel& Stage)
{
    TArray<FTransform> Placements;
    Placements.Reserve(Sections);
    for(int I=0;I<Sections;++I)
    {
        const FRotator Face(0,(I/Rows)*90.,0);
        const FVector At=Face.RotateVector(FVector(TerraceX,TerraceY(I%Rows),TerraceZ));
        Placements.Emplace(Face,At,FVector(1.));
    }
    Stage.Audience=Model(Owner,TEXT("coastrun_terrace"),Hue,Placements);
}

static void Sculptures(AActor* Owner,int PlanId,const TArray<Wildcoast::FMount>& Peaks,
                       const FLinearColor& Hue,FChannel& Stage)
{
    static const TCHAR* const Body[]={
        TEXT("coastrun_geyser"),TEXT("coastrun_paddle"),TEXT("coastrun_ray"),
        TEXT("coastrun_kite"),TEXT("coastrun_standard"),TEXT("coastrun_seed")};
    const int R=Stage.Kind;
    const bool Horizon=R==Wildcoast::Island||R==Wildcoast::Stadium;
    if(R==Wildcoast::Stadium)Crowd(Owner,Hue,Stage);
    // A stable nearest-first order keeps the closest sculpture on both
    // quality tiers. Flying rays and pennants have their own horizon anchors.
    TArray<Wildcoast::FMount> Ranked;
    if(!Horizon)
    {
        Ranked=Peaks;
        Ranked.StableSort([](const Wildcoast::FMount& A,const Wildcoast::FMount& B){
            return A.At.SizeSquared()<B.At.SizeSquared();
        });
    }
    const TArray<FTransform> Single{FTransform::Identity};
    const int Count=MountCount(R,Stage.Rich);
    Stage.Rigs.Reserve(Count);
    for(int I=0;I<Count;++I)
    {
        if(!Horizon&&!Ranked.IsValidIndex(I))break;
        FMountRig Item;
        const FVector Origin=Horizon?FVector::ZeroVector:Ranked[I].At;
        const double Heading=Horizon?I*360./Count:Ranked[I].Facing;
        Item.Base=FTransform(FRotator(0,Heading,0),Origin,FVector(1.));
        Item.Phase=R==Wildcoast::Island?3.31+I*4.1:1.6+I*2.21+PlanId%4*.51;
        Item.Body=Model(Owner,Body[R],Hue,Single);
        if(!Item.Body.IsValid())continue;
        if(R==Wildcoast::Island)
        {
            Item.Port=Model(Owner,TEXT("coastrun_port"),Hue,Single);
            Item.Starboard=Model(Owner,TEXT("coastrun_starboard"),Hue,Single);
            if(!Item.Port.IsValid()||!Item.Starboard.IsValid())
            {
                if(Item.Port.IsValid())Item.Port->DestroyComponent();
                if(Item.Starboard.IsValid())Item.Starboard->DestroyComponent();
                Item.Body->DestroyComponent();continue;
            }
        }
        Item.Place(R,Pose(R,Item.Phase,0.));
        Stage.Rigs.Add(Item);
    }
}
}

void FChannel::Begin(AActor* Owner,int PlanId,const TArray<Wildcoast::FMount>& Fords,
                     const TArray<Wildcoast::FMount>& Peaks,UStaticMesh* Cube,UMaterialInterface* Signal,bool Full)
{
    if(!IsValid(Owner)||!Owner->GetRootComponent()||!Wildcoast::Valid(PlanId)||!Cube||!Signal||
       Fords.Num()<Routes||Fords.Num()>81||Kind!=INDEX_NONE)return;
    FSite RowsIn[81]{};
    for(int I=0;I<Fords.Num();++I)
    {
        const auto& M=Fords[I];
        if(M.At.ContainsNaN()||FMath::Abs(M.At.Z)>.001||(M.Facing!=0.&&M.Facing!=90.))return;
        RowsIn[I]={M.At.X,M.At.Y,M.Facing==90.};
    }
    if(!Course.Route.Choose(RowsIn,Fords.Num()))return;
    Kind=Wildcoast::Region(PlanId);
    Rich=HighFX=Full;
    static const FLinearColor LampTone[]={
        {1.69f,.35f,.07f},{.15f,.95f,1.54f},{.16f,1.31f,1.09f},
        {1.57f,.92f,.34f},{.56f,1.14f,1.78f},{.81f,1.29f,.33f}};
    const auto Ink=LampTone[Kind];
    TArray<FTransform> Lines;
    Lines.Reserve(Routes*2);
    for(const auto& Where:Course.Route.Sites)for(int Sign:{-1,1})
    {
        const FVector Point(Where.WorldX(Sign*Stripe,0.),Where.WorldY(Sign*Stripe,0.),0.);
        const double Yaw=(Where.Vertical?90.:0.)+(Sign>0?180.:0.);
        Lines.Emplace(FRotator(0,Yaw,0),Point,FVector(1.));
    }
    const FLinearColor CrossColor(.16f,1.06f,1.15f);
    StripeMesh=Workshop::Model(Owner,TEXT("coastrun_stripe"),CrossColor,Lines);
    if(!StripeMesh.IsValid())return;
    Gauges=Workshop::Signals(Owner,Cube,Signal,CrossColor,17000.f);
    if(!Gauges.IsValid()){StripeMesh->DestroyComponent();return;}
    GaugeBatch.Reserve(Routes*8);
    Workshop::Sculptures(Owner,PlanId,Peaks,Ink,*this);
    if(Rich)
    {
        ParticleBatch.Reserve(MaxParticles);
        Particles=Workshop::Signals(Owner,Cube,Signal,Ink*.66f,28500.f);
        auto* Glow=NewObject<UPointLightComponent>(Owner);
        Glow->SetupAttachment(Owner->GetRootComponent());
        Glow->SetMobility(EComponentMobility::Movable);
        Glow->SetIntensity(0.f);
        Glow->SetLightColor(Ink);
        Glow->SetAttenuationRadius(470.f);
        Glow->SetCastShadows(false);
        Glow->SetVolumetricScatteringIntensity(0.f);
        Glow->RegisterComponent();
        Light=Glow;
    }
    ShowGauges();
}

void FChannel::Visit(AField& Player,float Dt)
{
    Sample(Player,Player.GetActorLocation(),Dt);
}

void FChannel::Sample(AField& Player,const FVector& At,float Dt)
{
    if(!Open())return;
    const int Index=Course.Update(At.X,At.Y,At.Z,Dt);
    if(Index<0)
    {
        // Introduce the stripe once, never over loot, a danger cue or a scope.
        if(!Hinted&&Course.OnGround&&Player.ToastTime<=0&&Player.Aim<.15f&&!Player.SpellAim)
        {
            for(const auto& Site:Course.Route.Sites)
            {
                const double Ahead=FMath::Abs(Site.Along(At.X,At.Y));
                if(Ahead>1180.||Ahead<Stripe||FMath::Abs(Site.Across(At.X,At.Y))>HalfWidth)continue;
                Player.Message(TEXT("CROSSING    /    Run through both stripes for Haste"),-1);
                Hinted=true;break;
            }
        }
        return;
    }
    Hinted=true;
    Player.DashCD=0.f;
    Player.Turbo=Course.Carry(Player.Turbo);
    if(Player.ToastTime<=0)Player.Message(TEXT("CROSSING    /    Haste +18%    /    Dodge ready"),-1);
    const auto& Site=Course.Route.Sites[Index];
    const double End=Course.ExitSign*Stripe;
    const FVector Line(Site.WorldX(End,0.),Site.WorldY(End,0.),66.);
    if(!Player.TrialMode)FluxWorldSound(Player.GetWorld(),1454+Kind,Line,.41f,2140.f);
    UntilUpdate=0.;
}

void FChannel::Tick(UWorld* World,float Dt)
{
    if(!Open()||!World)return;
    const auto* PC=World->GetFirstPlayerController();
    const auto* P=PC?Cast<AField>(PC->GetPawn()):nullptr;
    const bool View=P&&PC->GetViewTarget()==P&&P->Ready&&!P->Dead&&!P->Clear&&!P->Menu&&
        !P->Chart&&!P->ConfirmQuit&&!P->Practice&&!P->Proof.Active;
    const bool Focus=P&&(P->Aim>.15f||P->SpellAim);
    NextQuality-=Dt;
    if(NextQuality<=0.)
    {
        HighFX=Rich&&Scalability::GetQualityLevels().EffectsQuality>=2;
        NextQuality=.25;
    }
    Drive(Limits(HighFX,View,P&&P->Tune[6]>.5f,P&&P->OutputCab.Applied.Flash>=100,Focus),Dt);
}
}
