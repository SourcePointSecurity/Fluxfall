#include "StormPennants.h"
#include "StormPennantClock.h"
#include "Field.h"
#include "RailArt.h"
#include "Camera/CameraComponent.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Misc/CommandLine.h"
#include "Misc/Parse.h"
#include "ProceduralMeshComponent.h"

namespace StormPennantArt
{
static FLinearColor Lamp(bool Bolt,float Surge)
{
    const FLinearColor Base=Bolt?FLinearColor(.095f,.90f,2.8f):FLinearColor(2.74f,.53f,.045f);
    return FMath::Lerp(Base,Bolt?FLinearColor(.75f,1.65f,3.1f):FLinearColor(3.f,1.21f,.18f),Surge);
}
static bool Load(UProceduralMeshComponent* Part,bool Badge,bool Bolt)
{
    const TCHAR* Name=Badge?TEXT("cis_stormseal_buckler"):
        Bolt?TEXT("cis_stormseal_bolt_console"):TEXT("cis_stormseal_flame_console");
    auto* MID=RailArt::Load(Part,Name,Badge?FLinearColor(.99f,.84f,.44f):Lamp(Bolt,0.f),0,false);
    return Part->GetNumSections()==1&&Part->GetMaterial(0)&&(Badge||MID);
}
static void Visible(UProceduralMeshComponent* Part,bool On)
{
    if(Part&&Part->IsVisible()!=On)Part->SetVisibility(On);
}
}

void FStormPennants::Release()
{
    for(auto& Handle:Parts)
    {
        if(auto* Part=Handle.Get())Part->DestroyComponent();
        Handle.Reset();
    }
    Host.Reset();
    Previous=0;Unavailable=Shedding=Electric=false;
    LastPulse[0]=LastPulse[1]=-1.f;
}

void FStormPennants::Frame(AField& F,const FHostile& B,int Charges,bool Lightning,float Flash)
{
    auto* Actor=B.Actor;
    if(Charges<=0||!IsValid(Actor)||!Actor->GetRootComponent()||B.HP<=0.f){Release();return;}
    if(Host.Get()!=Actor)
    {
        Release();Host=Actor;
        const auto* Cmd=FCommandLine::Get();
        Unavailable=FParse::Param(Cmd,TEXT("BasicRailArt"))||FParse::Param(Cmd,TEXT("ClassicStormPennants"));
    }
    if(Unavailable)return;
    auto Abort=[&](){Release();Host=Actor;Unavailable=true;};
    const float H=FMath::IsFinite(Flash)?StormPennantMotion::Clamp(Flash):0.f;
    const bool Still=F.Tune[6]<=.5f||F.OutputCab.Applied.Flash<100;
    if(Charges!=1||Still||H<=.045f)Shedding=false;
    else if(Previous==2)Shedding=true;
    const bool First=Previous==0;
    Previous=Charges;
    for(int I=0;I<4;++I)
    {
        if(First)
        {
            auto* C=NewObject<UProceduralMeshComponent>(Actor);
            Parts[I]=C;
            C->SetupAttachment(Actor->GetRootComponent());
            C->SetAbsolute(true,true,true);
            C->SetWorldLocation(B.At(140));
            C->SetVisibility(false);
            C->ComponentTags.Add(TEXT("StormPennant"));
            if(!StormPennantArt::Load(C,(I&1)==0,Lightning)){Abort();return;}
            C->RegisterComponent();
            if(!C->IsRegistered()){Abort();return;}
        }
        else if(!Parts[I].IsValid()){Abort();return;}
        else if(Electric!=Lightning&&(I&1)!=0&&(I==1||Charges==2))
        {
            // Change at the warning boundary only. The spending shard keeps
            // the old element through the tail of its break animation.
            if(!StormPennantArt::Load(Parts[I].Get(),false,Lightning)){Abort();return;}
            LastPulse[I/2]=-1.f;
        }
    }
    Electric=Lightning;
    auto Hide=[&](){for(auto& Ref:Parts)StormPennantArt::Visible(Ref.Get(),false);};
    if(!F.Eye||Actor->IsHidden()||B.Cloaked){Hide();return;}
    const auto Mount=StormPennantMotion::Socket(B.Type);
    const FVector Hub=B.At(Mount.Height),Eye=F.Eye->GetComponentLocation();
    const FVector Ray=Hub-Eye;
    const double Distance=Ray.Size();
    const float Unit=StormPennantMotion::Size(B.Scale,float(Distance));
    if(Unit<.085f||Ray.SizeSquared2D()<425.*425.){Hide();return;}
    const FVector Aim=F.Eye->GetForwardVector(),Toward=Ray/Distance;
    const FVector Across=(FVector::UpVector^Toward).GetSafeNormal(),Up=Toward^Across;
    const double Arm=FMath::Max(149.,double(B.Scale)*Mount.Span);
    for(int I=0;I<2;++I)
    {
        auto* FrameMesh=Parts[2*I].Get();
        auto* Glyph=Parts[2*I+1].Get();
        const bool Spent=I>=Charges;
        const auto S=StormPennantMotion::Pose(F.Age,H,I,Lightning,Spent,Still);
        const FVector At=Hub-Toward*(48.*Unit)+Across*((I?1.:-1.)*(Arm+S.Out*Unit))+Up*S.Up*Unit;
        const FVector To=At-Eye;
        const double Depth=To|Aim;
        if((Spent&&!Shedding)||!StormPennantMotion::ClearSight(Depth,(To-Aim*Depth).SizeSquared(),Unit,Spent?80.*Unit:0.))
        {
            StormPennantArt::Visible(FrameMesh,false);StormPennantArt::Visible(Glyph,false);continue;
        }
        const FQuat Q=(-To).Rotation().Quaternion();
        StormPennantArt::Visible(FrameMesh,S.Size>.035f);
        if(S.Size>.035f)
        {
            FrameMesh->SetWorldLocationAndRotation(At,Q*FRotator(0,S.Tilt,S.Roll).Quaternion());
            FrameMesh->SetWorldScale3D(FVector(Unit*S.Size));
        }
        StormPennantArt::Visible(Glyph,S.Spark>.035f);
        if(S.Spark>.035f)
        {
            const double Relief=Spent?8.+36.*(1.-H):8.;
            Glyph->SetWorldLocationAndRotation(At+Q.RotateVector(FVector(Relief,0,S.Lift)*Unit),
                Q*FRotator(0.,0.,S.Spin).Quaternion());
            Glyph->SetWorldScale3D(FVector(Unit*S.Spark));
            if(!Spent&&S.Surge!=LastPulse[I])
            {
                if(auto* Mat=Cast<UMaterialInstanceDynamic>(Glyph->GetMaterial(0)))
                    Mat->SetVectorParameterValue(TEXT("Color"),StormPennantArt::Lamp(Lightning,S.Surge));
                LastPulse[I]=S.Surge;
            }
        }
    }
}
