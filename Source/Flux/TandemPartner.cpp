#include "TandemPartner.h"
#include "GameFramework/Actor.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "ProceduralMeshComponent.h"
#include "RailArt.h"

namespace Tandem
{
namespace PartnerDetail
{
static const TCHAR* const Asset[][Linkage::Capacity]={
    {TEXT("tandem_finch_hull"),TEXT("tandem_finch_iris"),TEXT("tandem_finch_spar_l"),TEXT("tandem_finch_spar_r"),
     TEXT("tandem_finch_fan_l"),TEXT("tandem_finch_fan_r"),TEXT("tandem_finch_cowl"),TEXT("tandem_finch_chin")},
    {TEXT("tandem_cradle_hull"),TEXT("tandem_cradle_spool"),TEXT("tandem_cradle_winch_l"),TEXT("tandem_cradle_winch_r"),
     TEXT("tandem_cradle_jaw_l"),TEXT("tandem_cradle_jaw_r"),TEXT("tandem_cradle_screw_l"),TEXT("tandem_cradle_screw_r"),
     TEXT("tandem_cradle_trim_l"),TEXT("tandem_cradle_trim_r")}
};
}

void FPartner::Clear()
{
    // Children first. Only these components belong to the companion.
    for(int I=Linkage::Capacity-1;I>=0;--I)
    {
        if(auto* Mesh=Body[I].Get())Mesh->DestroyComponent();
        Body[I].Reset();
        Light[I].Reset();
    }
    Family=LightCode=INDEX_NONE;
}

bool FPartner::Bind(AActor* Owner,int32 Role)
{
    Clear();
    const int N=Linkage::Count(Role);
    if(!N||!IsValid(Owner)||!IsValid(Owner->GetRootComponent()))return false;
    for(int I=0;I<N;++I)
    {
        auto* Mesh=NewObject<UProceduralMeshComponent>(Owner);
        Body[I]=Mesh;
        Mesh->SetupAttachment(I?Body[Linkage::Parent(Role,I)].Get():Owner->GetRootComponent());
        if(!I)Mesh->SetAbsolute(true,true,true);
        auto* Glow=RailArt::Load(Mesh,PartnerDetail::Asset[Role][I],FLinearColor::White,0.f,true);
        if(!Glow||!Mesh->GetNumSections())
        {
            Clear();
            return false;
        }
        Light[I]=Glow;
        Mesh->SetCastShadow(false);
        Mesh->RegisterComponent();
    }
    Family=Role;
    Pose(Owner->GetActorLocation(),Owner->GetActorRotation(),0,0,0,0,0);
    return true;
}

void FPartner::Pose(FVector Center,FRotator Facing,float Time,float Speed,float Work,float Hit,float Cheer)
{
    const int N=Linkage::Count(Family);
    if(!N||!Body[0].IsValid())return;
    const auto Frame=Linkage::Solve(Family,Time,Speed,Work,Hit,Cheer);
    for(int I=0;I<N;++I)
    {
        auto* Mesh=Body[I].Get();
        if(!Mesh)continue;
        const auto& D=Frame.Part[I];
        const FRotator Turn(D.Pitch,D.Yaw,D.Roll);
        if(!I)Mesh->SetWorldLocationAndRotation(Center,Facing.Quaternion()*Turn.Quaternion());
        else Mesh->SetRelativeLocationAndRotation(FVector(D.X,D.Y,D.Z),Turn);
    }
    const int32 Key=Frame.Lamp*64+Frame.Power;
    if(Key!=LightCode)
    {
        const FColor Ink[]={Family==0?FColor(110,255,251):FColor(132,255,187),
            FColor(255,221,97),FColor(199,250,255),FColor(255,96,55)};
        const FLinearColor Tint=FLinearColor::FromSRGBColor(Ink[Frame.Lamp])*(Frame.Power*.2f);
        for(int I=0;I<N;++I)
            if(auto* Signal=Light[I].Get())Signal->SetVectorParameterValue(TEXT("Color"),Tint);
        LightCode=Key;
    }
}

FVector FPartner::Tool() const
{
    if(const auto* Emitter=Body[1].Get())
        return Emitter->GetComponentTransform().TransformPosition(FVector(Linkage::Nose(Family),0,0));
    return FVector::ZeroVector;
}
}
