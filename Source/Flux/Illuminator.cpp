#include "Illuminator.h"
#include "IlluminatorClock.h"
#include "Field.h"
#include "RailArt.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Misc/CommandLine.h"
#include "Misc/Parse.h"
#include "ProceduralMeshComponent.h"

namespace Illuminator
{
namespace TideLight
{
static double Azimuth(int32 K){return K*120.+12.;}
static FRotator Axis(int32 K){return FRotator(0.,Azimuth(K),0.);}
static FLinearColor Lamp(float Fill,bool Dim)
{
    // Dark glass -> green water -> warm ivory. No flashing or camera effects.
    const FLinearColor Dormant(.04f,.78f,.98f),Taking(.05f,1.85f,1.08f),Full(2.35f,1.47f,.28f);
    const float T=Fill*2.f;
    const FLinearColor Color=T<1.f?FMath::Lerp(Dormant,Taking,T):FMath::Lerp(Taking,Full,T-1.f);
    return {Color.R*(Dim?.53f:1.f),Color.G*(Dim?.53f:1.f),Color.B*(Dim?.53f:1.f),1.f};
}
}

bool FSignal::Bind(AField& F,const FVector& Center,float Arm)
{
    if(!F.P||Arm<1.f||Center.ContainsNaN())return false;
    const TCHAR* Cmd=FCommandLine::Get();
    if(FParse::Param(Cmd,TEXT("ClassicIlluminator"))||FParse::Param(Cmd,TEXT("ClassicWaymarks"))||
       FParse::Param(Cmd,TEXT("BasicRailArt")))return false;
    Site=Center;DistanceFromAxis=Arm;
    Tier=Finish(F.P->BeaconCount);
    const TCHAR* const Styles[]={TEXT("cis_illuminator_reed"),TEXT("cis_illuminator_swallow"),TEXT("cis_illuminator_corona")};
    const TCHAR* const Parts[]={TEXT("cis_illuminator_foot"),TEXT("cis_illuminator_guide"),TEXT("cis_illuminator_bridge")};
    TArray<FTransform> Copies;Copies.Reserve(3);
    for(int32 K=0;K<3;++K)
    {
        const FRotator Axis=TideLight::Axis(K);
        Copies.Emplace(Axis,Axis.Vector()*Arm);
    }
    const FLinearColor Glass(.11f,.98f,.95f);
    // Build all sections before registration. Missing assets or unsupported materials
    // leave the original pooled pylons in charge of the whole site.
    for(int32 J=0;J<Count;++J)
    {
        auto* Piece=NewObject<UProceduralMeshComponent>(&F);
        Mesh[J]=Piece;
        Piece->SetMobility(EComponentMobility::Movable);
        Piece->SetWorldLocation(J==Rods?Site+FVector(0,0,GuideSeat):Site);
        if(J<3||J==Far)
        {
            const TCHAR* Name=J==Far?TEXT("cis_illuminator_idle_lo"):Parts[J];
            if(!RailArt::Batch(Piece,Name,Glass,0.f,Copies)){Release();return false;}
        }
        else if(J<Wings)
        {
            auto* Lamp=RailArt::Load(Piece,TEXT("cis_illuminator_lens_console"),Glass,0.f,false);
            if(!Lamp){Release();return false;}
            Lamps[J-Lenses]=Lamp;
        }
        else RailArt::Load(Piece,Styles[Tier],Glass,0.f,false);
        if(Piece->GetNumSections()!=1||!Piece->GetMaterial(0)){Release();return false;}
        Piece->SetCastShadow(false);
    }
    LastFill=-1.f;
    Near=false;
    Pose(F,0.f,FVector::DistSquared(F.GetActorLocation(),Center));
    for(auto& Ref:Mesh)
    {
        Ref->RegisterComponent();
        if(!Ref->IsRegistered()){Release();return false;}
    }
    return true;
}

void FSignal::Pose(const AField& F,float Progress,double RangeSq)
{
    const bool Close=Nearby(Near,RangeSq);
    if(Close!=Near||LastFill<0.f)
    {
        Near=Close;
        for(int32 J=0;J<Count;++J)
            if(auto* Piece=Mesh[J].Get())Piece->SetVisibility((J==Far)!=Near);
        LastFill=-1.f;
    }
    if(!Near){LastFill=0.f;return;}
    const bool Soft=F.Tune[6]<=.5f,Quiet=F.OutputCab.Applied.Flash<100;
    if(Progress==LastFill&&Reduced==Soft&&Dim==Quiet)return;
    const bool Repaint=LastFill<0.f||Dim!=Quiet;
    const float Previous=LastFill;
    LastFill=Progress;Reduced=Soft;Dim=Quiet;
    const FSetting State=Shape(Progress,Soft);
    if(auto* Part=Mesh[Rods].Get())
        Part->SetWorldScale3D(FVector(1.,1.,State.Scale));
    const FVector Deck=Site+FVector(0,0,State.Carriage);
    if(auto* Part=Mesh[Bridge].Get())Part->SetWorldLocation(Deck);
    for(int32 K=0;K<3;++K)
    {
        const FRotator Axis=TideLight::Axis(K);
        const FVector Where=Deck+Axis.Vector()*DistanceFromAxis;
        if(auto* Part=Mesh[Lenses+K].Get())Part->SetWorldLocationAndRotation(Where,Axis);
        if(Repaint||State.Fill[K]!=Ease(3.f*Previous-float(K)))
            if(auto* Lamp=Lamps[K].Get())Lamp->SetVectorParameterValue(TEXT("Color"),TideLight::Lamp(State.Fill[K],Dim));
        for(int32 Side=0;Side<2;++Side)
        {
            const FRotator Hinge(0.,Axis.Yaw+180.*Side,State.Angle[K]);
            const FVector At=Where+Axis.RotateVector(FVector(0.,Side?-Span:Span,Axle));
            if(auto* Part=Mesh[Wings+2*K+Side].Get())Part->SetWorldLocationAndRotation(At,Hinge);
        }
    }
}

void FSignal::Release()
{
    for(auto& Part:Mesh)
    {
        if(auto* Piece=Part.Get())Piece->DestroyComponent();
        Part.Reset();
    }
    for(auto& Lamp:Lamps)Lamp.Reset();
    LastFill=-1.f;Near=false;
}
}
