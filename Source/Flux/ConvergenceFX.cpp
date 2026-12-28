#include "ThunderRun.h"
#include "Field.h"
#include "FurnacebackVisual.h"
#include "RayvoltVisual.h"
#include "GameFramework/Actor.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "ProceduralMeshComponent.h"

namespace Thunder
{
namespace Glass
{
// The owner is still the original hunt actor. Never hide the root or let
// hiding a parent affect storm paint or a separately animated filament.
struct FModel
{
    TArray<TWeakObjectPtr<UProceduralMeshComponent>> Parts;
    TWeakObjectPtr<USceneComponent> Eye,Limb[4];
    void Capture(const FHostile& B)
    {
        Eye=B.Core;
        for(int I=0;I<4;++I)Limb[I]=B.Limb[I];
    }
    bool Ready()const
    {
        if(Parts.IsEmpty()||!Eye.IsValid())return false;
        for(const auto& Leg:Limb)if(!Leg.IsValid())return false;
        for(const auto& Part:Parts)if(!Part.IsValid()||!Part->IsRegistered())return false;
        return true;
    }
    void Show(bool Visible)
    {
        for(const auto& Part:Parts)if(auto* Mesh=Part.Get())Mesh->SetHiddenInGame(!Visible);
    }
    void Mount(FHostile& B,int K)
    {
        B.Type=K==Furnaceback?13:14;
        B.Pursuit.Kind=K;
        B.Core=Eye.Get();
        for(int I=0;I<4;++I)B.Limb[I]=Limb[I].Get();
        B.Lift=0;
        Show(true);
    }
};

// Thin swept arcs travel up the flanks over the old and new silhouettes.
// The front remains open and the actual eye target stays in the clear.
static UProceduralMeshComponent* Wake(AField& F,FHostile& B)
{
    auto* M=NewObject<UProceduralMeshComponent>(B.Actor,NAME_None,RF_Transient);
    M->SetCollisionEnabled(ECollisionEnabled::NoCollision);
    M->SetGenerateOverlapEvents(false);
    M->SetCanEverAffectNavigation(false);
    M->SetCastShadow(false);
    M->SetReceivesDecals(false);
    M->SetComponentTickEnabled(false);
    M->SetAbsolute(true,true,true);
    M->SetVisibility(false);
    for(int Side=0;Side<2;++Side)
    {
        TArray<FVector> V;TArray<int32> I;
        for(int Ring=0;Ring<2;++Ring)
        {
            for(int J=0;J<=18;++J)
            {
                const double U=double(J)/18.;
                const double Spin=FMath::DegreesToRadians(55.+105.*U+Ring*9.);
                const double R=204.-Ring*15.;
                const FVector P(R*FMath::Cos(Spin),(Side?1.:-1.)*R*FMath::Sin(Spin),22.*U+Ring*13.);
                const double Width=(Ring?2.:4.6)*FMath::Sin(UE_DOUBLE_PI*(.05+.90*U));
                const int K=V.Num();
                V.Add(P-FVector(0,0,Width));
                V.Add(P+FVector(0,0,Width));
                if(J)I.Append({K-2,K-1,K,K,K-1,K+1,K,K-1,K-2,K+1,K-1,K});
            }
        }
        M->CreateMeshSection(Side,V,I,{},{},{},{},false);
        M->SetMaterial(Side,F.Paints[Side].Get());
    }
    M->RegisterComponent();
    return M;
}

// Alternating circular brackets guide the aiming eye without covering it.
// A depth-tested backing works in snow, amber haze and reduced flash modes.
static UProceduralMeshComponent* Aperture(AField& F,FHostile& B)
{
    if(!F.Paints.IsValidIndex(7)||!F.Paints[7]||!F.Paints[0]||!F.Paints[1])return nullptr;
    auto* M=NewObject<UProceduralMeshComponent>(B.Actor,NAME_None,RF_Transient);
    M->SetCollisionEnabled(ECollisionEnabled::NoCollision);
    M->SetGenerateOverlapEvents(false);
    M->SetCanEverAffectNavigation(false);
    M->SetCastShadow(false);
    M->SetReceivesDecals(false);
    M->SetComponentTickEnabled(false);
    M->SetAbsolute(true,true,true);
    M->SetVisibility(false);
    for(int Layer=0;Layer<3;++Layer)
    {
        TArray<FVector> V;TArray<int32> I;
        for(int Arm=0;Arm<4;++Arm)
        {
            if(Layer&&1+Arm%2!=Layer)continue;
            const double Span=Layer?27.:30.;
            for(int J=0;J<=8;++J)
            {
                const double A=FMath::DegreesToRadians(Arm*90.+Span*(J*.25-1.));
                const auto Radial=FVector(0,FMath::Cos(A),FMath::Sin(A));
                const FVector Lift(Layer?.8:0.,0,0);
                const int K=V.Num();
                const double Point=J==4?4.:0.;
                V.Add(Lift+Radial*((Layer?38.:36.)-Point));
                V.Add(Lift+Radial*(Layer?42.:44.));
                if(J)I.Append({K-2,K-1,K,K,K-1,K+1,K,K-1,K-2,K+1,K-1,K});
            }
        }
        M->CreateMeshSection(Layer,V,I,{},{},{},{},false);
        M->SetMaterial(Layer,F.Paints[Layer?Layer-1:7].Get());
    }
    M->RegisterComponent();
    return M;
}
}

struct FTwin
{
    Glass::FModel Skin[2];
    TWeakObjectPtr<UProceduralMeshComponent> Marker,Wake;
};

bool PrepareTwin(AField& F,FHostile& B,FRun& R)
{
    if(!IsValid(B.Actor))return false;
    TInlineComponentArray<UProceduralMeshComponent*> Before(B.Actor);
    FHostile Other{};
    Other.Actor=B.Actor;Other.Pos=Other.Prev=B.Pos;Other.Scale=B.Scale;Other.Turn=B.Turn;
    Other.Pursuit.Kind=3-R.Kind;
    Other.Type=Other.Pursuit.Kind==Furnaceback?13:14;
    Other.Max=B.Max;Other.HP=B.HP;
    const bool Bound=Other.Pursuit.Kind==Furnaceback?
        FurnacebackVisual::Bind(F,Other):RayvoltVisual::Bind(F,Other);
    if(!Bound){Release(Other);return false;}
    TInlineComponentArray<UProceduralMeshComponent*> After(B.Actor);
    auto Pair=MakeShared<FTwin>();
    auto& Live=Pair->Skin[R.Kind-1];
    auto& Next=Pair->Skin[2-R.Kind];
    Live.Capture(B);Next.Capture(Other);
    for(auto* Mesh:After)(Before.Contains(Mesh)?Live.Parts:Next.Parts).Add(Mesh);
    if(!Live.Ready()||!Next.Ready()){Release(Other);return false;}
    Pair->Marker=Glass::Aperture(F,B);
    if(!Pair->Marker.IsValid()||!Pair->Marker->IsRegistered())
    {
        if(Pair->Marker.IsValid())Pair->Marker->DestroyComponent();
        Release(Other);
        return false;
    }
    Pair->Wake=Glass::Wake(F,B);
    Next.Show(false);
    if(Other.ForgeRig)B.ForgeRig=Other.ForgeRig;
    if(Other.RayRig)B.RayRig=Other.RayRig;
    R.Standby=MoveTemp(Pair);
    return true;
}

bool ChangeForm(AField&,FHostile& B,FRun& R)
{
    auto& Pair=*R.Standby;
    auto& Current=Pair.Skin[R.Kind-1];
    auto& Next=Pair.Skin[2-R.Kind];
    if(!Next.Ready()||!Current.Ready())
    {
        // Only an externally torn-down component can reach this branch.
        // Recover the original rig if complete, otherwise retire safely.
        if(Pair.Marker.IsValid())Pair.Marker->SetVisibility(false);
        if(Pair.Wake.IsValid())Pair.Wake->SetVisibility(false);
        R.Kind=R.Original;
        auto& Original=Pair.Skin[R.Kind-1];
        if(R.Kind==Furnaceback)RayvoltVisual::Release(B);
        else FurnacebackVisual::Release(B);
        Original.Mount(B,R.Kind);
        R.Withdraw=!Original.Ready();
        const float Fraction=B.HP/B.Max;
        B.Max/=RelayLife;B.HP=Fraction*B.Max;
        R.Standby.Reset();
        return false;
    }
    Current.Show(false);
    R.Kind=3-R.Kind;
    Next.Mount(B,R.Kind);
    return true;
}

void Iris(AField& F,FHostile& B,FRun& R)
{
    auto* M=R.Standby->Marker.Get();
    if(!M)return;
    const auto& S=B.Pursuit;
    const auto Eye=Sample(B,0);
    const FVector ToCamera=F.GetPawnViewLocation()-Eye.Center;
    if(auto* W=R.Standby->Wake.Get())
    {
        const float Phase=(Handoff-S.Relay)/.84f;
        const bool Sweep=Phase>=0&&Phase<1&&F.Tune[6]>.5f&&F.OutputCab.Applied.Flash>25&&
            ToCamera.SizeSquared()>540.*540.;
        if(Sweep!=W->IsVisible())W->SetVisibility(Sweep);
        if(Sweep)
        {
            const float Span=FMath::Sin(UE_PI*Phase);
            const double SweepScale=.75+.25*Span;
            W->SetWorldTransform(FTransform(FRotator(0,B.Turn+12.*(Phase-.5f),0),
                B.Pos+FVector(0,0,17.+222.*Phase),FVector(SweepScale,SweepScale,.05+.95*Span)));
        }
    }
    const bool Show=CanEarth(S)&&ToCamera.SizeSquared()>155.*155.;
    if(Show!=M->IsVisible())M->SetVisibility(Show);
    if(!Show)return;
    const auto Normal=ToCamera.GetSafeNormal();
    const float T=S.Relay/EyeTime;
    const float Strength=F.Tune[6]>.5f?T:0.f;
    const float Scale=(Eye.Radius/28.f)*(1.f+.27f*Strength);
    auto Rotation=Normal.Rotation();
    Rotation.Roll=28.*Strength;
    M->SetWorldTransform(FTransform(Rotation,Eye.Center+Normal*(Eye.Radius*.77f),FVector(Scale)));
}
}
