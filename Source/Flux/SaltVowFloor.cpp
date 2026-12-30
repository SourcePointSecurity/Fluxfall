#include "SaltVow.h"
#include "SaltVowInk.h"
#include "ShellBeasts.h"
#include "Field.h"
#include "BlastCue.h"
#include "Engine/World.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "ProceduralMeshComponent.h"

namespace SaltVow::Workshop
{
bool Sight(const AField& F,const FHostile& B,FVector Target)
{
    if(!F.GetWorld()||!IsValid(B.Actor))return false;
    FCollisionQueryParams Query(NAME_None,false,&F);
    Query.AddIgnoredActor(B.Actor);
    return !F.GetWorld()->LineTraceTestByChannel(Pivot(B,1,FVector(10.,0.,1.)),Target,ECC_Visibility,Query);
}

static bool ExitLane(AField& F,const FState& V)
{
    const auto& Pattern=V.Cast.Pattern;
    const auto Here=F.GetActorLocation();
    const auto Ahead=V.Local(Here);
    // A decoy or lead can already have put the operator outside the cast.
    if(Space(Pattern,Ahead))return true;
    for(int J=0;J<16;++J)
    {
        const auto Local=Polar((J*5)*Pi/8.,V.Cast.Small?152.:238.);
        if(!Space(Pattern,Local))continue;
        const auto End=F.Nav.OnFloor(V.World(Local));
        if(FVector::DistSquared2D(End,Here)>308.*308.||FMath::Abs(End.Z-V.Floor.Z)>31.)continue;
        if(FluxContact::ClearLane(F,Here,End))return true;
    }
    return false;
}

// The graph carries deck height and wall clearance. Validate the floor itself
// beneath the lock and at the 8 principal directions of each outer contour.
static bool Supported(AField& F,const FHostile& B)
{
    const auto& V=*B.Shell->Vow;
    FCollisionQueryParams Trace(NAME_None,false,&F);
    Trace.AddIgnoredActor(B.Actor);
    auto Surface=[&](FPoint Coord)
    {
        auto Deck=F.Nav.OnFloor(V.World(Coord));
        if(!F.Nav.Walkable(Deck)||FMath::Abs(Deck.Z-V.Floor.Z)>36.)return false;
        FHitResult Found;
        return F.GetWorld()->LineTraceSingleByChannel(Found,Deck+FVector(0.,0.,39.),Deck-FVector(0.,0.,21.),
            ECC_Visibility,Trace)&&!Found.bStartPenetrating&&Found.ImpactNormal.Z>.76&&
            FMath::Abs(Found.ImpactPoint.Z-Deck.Z)<8.;
    };
    if(!Surface({})||!Sight(F,B,V.Floor+FVector(0.,0.,79.)))return false;
    for(int I=0;I<V.Cast.Pattern.Used;++I)
    {
        const auto& Mark=V.Cast.Pattern.Mark[I];
        for(int J=0;J<8;++J)if(!Surface(Mark.Outline(J*.125)))return false;
    }
    return ExitLane(F,V);
}

struct FBrush
{
    TArray<FVector> Shade,Color;
    TArray<int32> Indices;
    bool Safe=true;
    void Mark(AField& F,const FState& V,FPoint A,FPoint B,double Thickness,bool Edge)
    {
        if(!Safe)return;
        const auto Delta=B-A;
        const double Length=std::sqrt(Delta.Size2());
        if(Length<1.){Safe=false;return;}
        const auto Axis=Delta*(1./Length),Right=Axis.Turn();
        const int Start=Shade.Num();
        for(int Layer=0;Layer<2;++Layer)
        {
            const double Half=Thickness*(Layer?.5:1.04);
            const double Pad=Edge?(Layer?1.15:2.6):.74;
            for(int J=0;J<4;++J)
            {
                const auto P=(J<2?A-Axis*Pad:B+Axis*Pad)+Right*(J%2?Half:-Half);
                const auto Ground=F.Nav.OnFloor(V.World(P));
                if(!F.Nav.Walkable(Ground)||FMath::Abs(Ground.Z-V.Floor.Z)>37.){Safe=false;return;}
                const double Up=10.+(Layer?1.5:0.)+(Edge?.27:0.);
                (Layer?Color:Shade).Add(Ground-V.Floor+FVector(0.,0.,Up));
            }
        }
        Indices.Append({Start,Start+1,Start+2,Start+2,Start+1,Start+3});
    }
};
bool Visible(const FState& V)
{
    const auto* Mesh=V.Warning.Get();
    return Mesh&&Mesh->IsRegistered()&&Mesh->IsVisible()&&Mesh->GetNumSections()==2&&
        Mesh->GetMaterial(0)&&Mesh->GetMaterial(1)&&V.Ink.IsValid()&&
        FVector::DistSquared(Mesh->GetComponentLocation(),V.Floor)<1.;
}
void Lift(FState& V,bool Destroy)
{
    if(auto* Mesh=V.Warning.Get())
    {
        Mesh->SetVisibility(false);
        if(Destroy)Mesh->DestroyComponent();
    }
    if(Destroy)
    {
        V.Warning.Reset();
        V.Ink.Reset();
    }
    V.Color=-1;
}
void Tint(const AField& F,FHostile& B)
{
    auto& V=*B.Shell->Vow;
    if(!V.Ink.IsValid()||!V.Cast.Live)return;
    // A steady dark keyline surrounds the warming copper signal.
    const float P=FMath::Clamp(V.Cast.Elapsed/V.Cast.Duration,0.f,1.f);
    const float Step=Quiet(F)?0.f:.12f+.062f*FMath::FloorToFloat(12.f*P);
    if(Step==V.Color)return;
    V.Color=Step;
    const auto Early=FLinearColor(1.25f,.24f,.06f),Late=FLinearColor(2.13f,.51f,.075f);
    V.Ink->SetVectorParameterValue(TEXT("Color"),FMath::Lerp(Early,Late,Step));
}
bool Lay(AField& F,FHostile& B)
{
    auto& V=*B.Shell->Vow;
    if(!IsValid(B.Actor)||!V.Cast.Live||!F.Paints.IsValidIndex(7)||!F.Paints[7]||!Supported(F,B))return false;
    FBrush G;
    Sketch(V.Cast.Pattern,[&](FPoint A,FPoint P,double Width,bool Edge){G.Mark(F,V,A,P,Width,Edge);});
    if(!G.Safe||G.Indices.IsEmpty()||G.Shade.Num()!=G.Color.Num())return false;
    auto* Mesh=V.Warning.Get();
    if(!Mesh)
    {
        auto* Signal=LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/Finish/M_Signal.M_Signal"),nullptr,LOAD_NoWarn);
        if(!Signal)return false;
        Mesh=NewObject<UProceduralMeshComponent>(B.Actor,NAME_None,RF_Transient);
        V.Warning=Mesh;
        Mesh->SetCanEverAffectNavigation(false);
        Mesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);
        Mesh->SetGenerateOverlapEvents(false);
        Mesh->SetCastShadow(false);
        Mesh->SetReceivesDecals(false);
        Mesh->SetAbsolute(true,true,true);
        Mesh->SetWorldTransform(FTransform::Identity);
        Mesh->SetComponentTickEnabled(false);
        Mesh->RegisterComponent();
        V.Ink=UMaterialInstanceDynamic::Create(Signal,Mesh);
        if(!Mesh->IsRegistered()||!V.Ink.IsValid()){Lift(V,true);return false;}
    }
    Mesh->SetWorldLocation(V.Floor);
    Mesh->CreateMeshSection(0,G.Shade,G.Indices,{},{},{},{},false);
    Mesh->CreateMeshSection(1,G.Color,G.Indices,{},{},{},{},false);
    Mesh->SetMaterial(0,F.Paints[7].Get());
    Mesh->SetMaterial(1,V.Ink.Get());
    Tint(F,B);
    Mesh->SetVisibility(true);
    return Visible(V);
}

void Impact(AField& F,FHostile& B)
{
    const auto& R=*B.Shell;
    const auto& V=*R.Vow;
    const int Family=R.State.Family;
    if(Quiet(F))return;
    const auto& Pattern=V.Cast.Pattern;
    const auto Lamp=Light(Family);
    const auto Eye=F.GetActorLocation();
    for(int I=0;I<Pattern.Used;++I)
    {
        const auto& M=Pattern.Mark[I];
        const auto At=F.Nav.OnFloor(V.World(M.Center))+FVector(0.,0.,15.);
        const auto Goal=M.Hole>0.?V.Floor+FVector(0.,0.,15.):At;
        const auto Socket=Pivot(B,I%2?5:6);
        if(FVector::DistSquared2D(Socket,Eye)>235.*235.)
            F.TraceLight(Socket,Socket+(Goal-Socket)*.63,Family==Vane?0:1,2.45f,.117f);
        F.Flare(Goal,Lamp,M.Hole>0.?47.f:64.f,.21f,2,1.24f,true);
        for(int J=0;J<8;++J)
        {
            auto A=F.Nav.OnFloor(V.World(M.Outline(J*.125)))+FVector(0.,0.,11.);
            if(FVector::DistSquared2D(A,Eye)<94.*94.)continue;
            const FVector Out=(A-At).GetSafeNormal2D();
            const FVector Velocity=Out*(Family==Mason?139.:89.)+FVector(0.,0.,109.+(J%3)*62.);
            F.Particle(A,Velocity,FVector(6.,2.,3.),.21f+.025f*(J%3),Family!=Vane);
        }
    }
}
}
