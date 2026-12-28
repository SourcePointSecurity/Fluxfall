#include "Sanctum.h"
#include "SanctumMotion.h"
#include "VaultPlan.h"
#include "RailArt.h"
#include "Fathom.h"
#include "Field.h"
#include "Camera/CameraComponent.h"
#include "Components/InstancedStaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"
#include "GameFramework/PlayerController.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Misc/CommandLine.h"
#include "Misc/PackageName.h"
#include "Misc/Parse.h"
#include "ProceduralMeshComponent.h"

namespace VaultPlan
{
struct FBackdrop
{
    Skywork::FRun Engine;
    TWeakObjectPtr<UProceduralMeshComponent> Units[Skywork::Slots];
    FluxAir::FBurst Dust;
    double NextFrame=0.;
};

namespace Skywork
{
static FTransform Transform(const FPose& P)
{
    return FTransform(FRotator(0.,P.Yaw,P.Roll).Quaternion(),FVector(P.X,P.Y,P.Z),FVector(P.Scale));
}

static const TCHAR* Asset(int D,int I)
{
    if(I<4)return I%2?TEXT("seal"):TEXT("pediment");
    static const TCHAR* const Kit[3][5]={
        {TEXT("solarium"),TEXT("meridian"),TEXT("glint"),nullptr,nullptr},
        {TEXT("press"),TEXT("eccentric"),TEXT("eccentric"),TEXT("ram"),TEXT("ladle")},
        {TEXT("aqueduct"),TEXT("glassfin"),TEXT("reef"),TEXT("tack"),TEXT("rudder")}
    };
    return Kit[D][I-4];
}

static void Mist(AActor* Owner,int D,FluxAir::FBurst& Plume)
{
    const int Tier=FluxAir::Mode();
    if((Tier!=1&&Tier!=2)||!FPackageName::DoesPackageExist(TEXT("/Game/Finish/M_Fathom")))return;
    auto* Quad=LoadObject<UStaticMesh>(nullptr,TEXT("/Engine/BasicShapes/Plane.Plane"));
    auto* Surface=LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/Finish/M_Fathom.M_Fathom"));
    if(!Quad||!Surface)return;
    auto* Ink=UMaterialInstanceDynamic::Create(Surface,Owner);
    if(!Ink)return;
    static const FLinearColor Low[]={{.58f,.77f,.77f},{.74f,.25f,.138f},{.29f,.73f,.89f}};
    static const FLinearColor High[]={{1.51f,1.23f,.49f},{1.87f,.81f,.19f},{.9f,1.51f,1.43f}};
    Ink->SetVectorParameterValue(TEXT("TintA"),Low[D]);
    Ink->SetVectorParameterValue(TEXT("TintB"),High[D]);
    Ink->SetScalarParameterValue(TEXT("Glyph"),D==0?1.f:D==1?0.f:3.f);
    auto* Clouds=NewObject<UInstancedStaticMeshComponent>(Owner);
    Clouds->SetupAttachment(Owner->GetRootComponent());
    Clouds->SetMobility(EComponentMobility::Movable);
    Clouds->SetStaticMesh(Quad);
    Clouds->SetMaterial(0,Ink);
    Clouds->SetCanEverAffectNavigation(false);
    Clouds->SetCollisionEnabled(ECollisionEnabled::NoCollision);
    Clouds->SetGenerateOverlapEvents(false);
    Clouds->SetCastShadow(false);
    Clouds->SetVisibleInRayTracing(false);
    Clouds->SetNumCustomDataFloats(2);
    // Stable buffers with one draw. FBurst already knows the M_Fathom API.
    const int N=Tier==1?21:54;
    Plume.Pose.Init(FTransform(FQuat::Identity,FVector(0,0,-390),FVector(.0001)),N);
    Plume.Light.Init(0.f,2*N);
    Clouds->AddInstances(Plume.Pose,false,false,false);
    Clouds->RegisterComponent();
    Plume.ISM=Clouds;
}

static void Span(TArray<FTransform>& Out,int D,int Room)
{
    // The sails and astronomical silhouettes sit behind the playable walls.
    // The foundry is closed, so ornaments bolt to the upper wall instead.
    const double Offset=double(Room-1);
    if(D==1)
    {
        for(int J:{-1,0,1})Out.Add(Transform({10523.,J*4160.+Offset*467.,1060.,180.,0.,1.25}));
        return;
    }
    const double S=D==0?6.:5.;
    for(int J=0;J<4;++J)
    {
        const double Side=J%2==0?-1.:1.;
        const double X=D==0?16100.:13800.;
        const double Y=Side*(J<2?2670.:7810.)+Offset*810.;
        const double Height=J%3==Room?.95:J>=2?.72:.83;
        auto At=Transform({X,Y,D==0?0.:278.,180.+Side*(D==0?12.:6.),0.,S});
        At.SetScale3D(FVector(S,S,S*Height));
        Out.Add(At);
    }
}
}

TSharedPtr<FBackdrop> Dress(AActor* Owner,const FRoom& Room,FVector Machine)
{
    if(!IsValid(Owner)||!Valid(Resolve(Room.Dungeon,Room.Room))||
       FParse::Param(FCommandLine::Get(),TEXT("ClassicSanctums")))return {};
    const int D=Room.Dungeon;
    static const TCHAR* const Roots[]={TEXT("cis_spire_"),TEXT("cis_bore_"),TEXT("cis_locks_")};
    static const FColor Glow[]={FColor(250,236,166),FColor(254,142,57),FColor(119,239,214)};
    const FString Prefix=Roots[D];
    const FLinearColor Tint=FLinearColor::FromSRGBColor(Glow[D])*1.15f;
    TSharedPtr<FBackdrop> Art=MakeShared<FBackdrop>();
    auto& Rig=Art->Engine;
    Rig.X=Machine.X;Rig.Y=Machine.Y;Rig.Theme=D;Rig.Chamber=Room.Room;
    Rig.Tick(FMotion{},0.,false);
    TArray<FTransform> Skyline;
    Skywork::Span(Skyline,D,Room.Room);
    [[maybe_unused]] int Sections=0;
    // Reserve all parts before registration. Failed art falls back as a set
    // so a failed import cannot leave a pair of fins floating above the dock.
    UProceduralMeshComponent* Parts[Skywork::Slots+1]{};
    for(int I=0;I<=Rig.Count();++I)
    {
        auto* Mesh=NewObject<UProceduralMeshComponent>(Owner);
        Parts[I]=Mesh;
        Mesh->SetupAttachment(Owner->GetRootComponent());
        Mesh->SetMobility(EComponentMobility::Movable);
        Mesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);
        Mesh->SetCanEverAffectNavigation(false);
        Mesh->SetGenerateOverlapEvents(false);
        Mesh->SetVisibleInRayTracing(false);
        if(I==Rig.Count())
        {
            RailArt::Batch(Mesh,Prefix+TEXT("horizon"),Tint,0.f,Skyline);
        }
        else
        {
            const auto Path=Prefix+Skywork::Asset(D,I);
            Mesh->SetRelativeTransform(Skywork::Transform(Rig.Parts[I]));
            // Distant parts never get distance-culled. A single solid hero
            // piece takes the sun shadow. Narrow spokes do not strobe the deck.
            RailArt::Load(Mesh,Path,Tint,0.f,I==(D==2?5:4));
            Art->Units[I]=Mesh;
        }
        if(!Mesh->GetNumSections())
        {
            for(int N=0;N<=I;++N)Parts[N]->DestroyComponent();
            UE_LOG(LogTemp,Warning,TEXT("Sanctum scenery omitted, theme=%d part=%d"),D,I);
            return {};
        }
        Sections+=Mesh->GetNumSections();
    }
    for(int I=0;I<=Rig.Count();++I)Parts[I]->RegisterComponent();
    Skywork::Mist(Owner,D,Art->Dust);
#if !UE_BUILD_SHIPPING
    UE_LOG(LogTemp,Display,TEXT("Sanctum built theme=%d room=%d components=%d sections=%d cards=%d"),
        D,Room.Room,Rig.Count()+1,Sections,Art->Dust.Pose.Num());
#endif
    return Art;
}

#if !UE_BUILD_SHIPPING
bool ArtReady(const FBackdrop* Art,int Id)
{
    if(FParse::Param(FCommandLine::Get(),TEXT("ClassicSanctums")))return !Art;
    if(!Art||Resolve(Art->Engine.Theme,Art->Engine.Chamber)!=Id||Art->Engine.Clock<=0.)return false;
    for(int I=0;I<Art->Engine.Count();++I)
    {
        auto* C=Art->Units[I].Get();
        if(!C||!C->IsRegistered()||C->IsCollisionEnabled()||!C->GetNumSections()||
            !C->GetRelativeTransform().Equals(Skywork::Transform(Art->Engine.Parts[I]),.005))return false;
    }
    if(FluxAir::Mode()==1||FluxAir::Mode()==2)
        return Art->Dust.ISM.IsValid()&&Art->Dust.ISM->IsRegistered()&&
               Art->Dust.Pose.Num()==(FluxAir::Mode()==1?21:54)&&
               Art->Dust.ISM->GetInstanceCount()==Art->Dust.Pose.Num()&&!Art->Dust.ISM->IsCollisionEnabled();
    return !Art->Dust.ISM.IsValid();
}
#endif

void AdvanceArt(FBackdrop* Art,UWorld* World,const FMotion& Status,double Dt)
{
    if(!Art||!World||Dt<=0.)return;
    auto* PC=World->GetFirstPlayerController();
    const auto* Hero=PC?Cast<AField>(PC->GetPawn()):nullptr;
    const bool Reduced=Hero&&Hero->Tune[6]<=.5f;
    auto& Rig=Art->Engine;
    Rig.Tick(Status,Dt,Reduced);
    for(int I=1;I<Rig.Count();++I)
    {
        if(I==2||I==4)continue;
        if(auto* Mesh=Art->Units[I].Get())Mesh->SetRelativeTransform(Skywork::Transform(Rig.Parts[I]));
    }
    auto& Spray=Art->Dust;
    if(!Spray.ISM.IsValid()||Status.Time<Art->NextFrame)return;
    Art->NextFrame=Status.Time+1./(Spray.Pose.Num()<30?24.:44.);
    FVector Eye=FVector::ZeroVector;
    FRotator View=FRotator::ZeroRotator;
    if(PC)PC->GetPlayerViewPoint(Eye,View);
    const FVector Forward=View.Vector();
    const double Comfort=Hero?.21+.0079*Hero->OutputCab.Applied.Flash:1.;
    const double Focus=Hero?1.-.93*Hero->Aim:1.;
    const double Exposure=Comfort*Focus*(Reduced?.32:1.);
    const int N=Spray.Pose.Num();
    Spray.Live=0;
    for(int I=0;I<N;++I)
    {
        const auto Drop=Skywork::Sample(Rig,I,N);
        const FVector P(Drop.X,Drop.Y,Drop.Z);
        const FVector Ray=P-Eye;
        const double Range=Ray.Size();
        if(Range<270.||Range>15800.)continue;
        const double Facing=FVector::DotProduct(Ray,Forward)/Range;
        if(Facing<=.18||Facing>=.997)continue;
        const double Fade=FMotion::Ease((Range-270.)/585.)*FMotion::Ease((15800.-Range)/3230.)*
            FMotion::Ease((.997-Facing)/.016)*FMotion::Ease((Facing-.18)/.22);
        const auto Axis=FVector(Drop.DX,Drop.DY,Drop.DZ).GetSafeNormal();
        Spray.Draw({P,Axis,Drop.Width,Drop.Length,Drop.Gain*Fade*Exposure,Drop.Heat,false},Eye);
    }
    Spray.Submit(Eye);
}
}
