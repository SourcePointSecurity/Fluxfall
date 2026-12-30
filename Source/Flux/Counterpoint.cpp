#include "Counterpoint.h"
#include "Field.h"
#include "CanticleFlight.h"
#include "Camera/CameraComponent.h"
#include "Materials/MaterialInterface.h"
#include "Misc/App.h"
#include "ProceduralMeshComponent.h"

namespace Counterpoint
{
constexpr int Limit=16;
struct FBurst
{
    FVector Point;
    int First,Last;
    float Age;
    bool Ammo;
};
struct FScene
{
    TArray<FBurst> Pulses;
    float Until=0,AmmoAfter=0;
    FCounters Count;
    TWeakObjectPtr<UProceduralMeshComponent> Mesh;
    TArray<FVector> Vertices;
    TArray<FVector2D> UV,Light,Voice,Motion;
    TArray<FColor> Dye;
    bool Built=false,Failed=false;
    bool Ready(AField& F)
    {
        if(Mesh.IsValid())return true;
        if(Failed)return false;
        auto* Surface=LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/Finish/M_Counterpoint.M_Counterpoint"),nullptr,LOAD_NoWarn|LOAD_Quiet);
        if(!Surface){Failed=true;return false;}
        auto* M=NewObject<UProceduralMeshComponent>(&F);
        M->SetAbsolute(true,true,true);
        M->SetMobility(EComponentMobility::Movable);
        M->SetCanEverAffectNavigation(false);
        M->SetCollisionEnabled(ECollisionEnabled::NoCollision);
        M->SetGenerateOverlapEvents(false);
        M->SetCastShadow(false);M->SetReceivesDecals(false);
        M->SetMaterial(0,Surface);
        M->RegisterComponent();M->SetWorldTransform(FTransform::Identity);
        M->SetVisibility(false);
        Mesh=M;Built=false;
        Vertices.SetNumZeroed(4*Limit);
        Light.SetNumZeroed(4*Limit);Voice.SetNumZeroed(4*Limit);
        Motion.SetNumZeroed(4*Limit);Dye.SetNumZeroed(4*Limit);
        UV.Reset();
        for(int J=0;J<Limit;++J)
        {
            UV.Emplace(0.,0.);UV.Emplace(1.,0.);
            UV.Emplace(1.,1.);UV.Emplace(0.,1.);
        }
        return true;
    }
    void Quad(FVector P,FVector R,FVector U,int School,double Side,double Age,double Glow,double Phase,double Filter)
    {
        if(Count.Quads>=Limit)return;
        const int N=Count.Quads++*4;
        Vertices[N]=P-R+U;Vertices[N+1]=P+R+U;
        Vertices[N+2]=P+R-U;Vertices[N+3]=P-R-U;
        const auto Spectrum=ArcFlight::Tint(School);
        const auto Ink=(Spectrum/FMath::Max(1.f,Spectrum.GetMax())).ToFColor(false);
        for(int J=N;J<N+4;++J)
        {
            Dye[J]=Ink;
            Light[J]=FVector2D(Age,Glow);
            Voice[J]=FVector2D(double(School),Side);
            Motion[J]=FVector2D(Phase,Filter);
        }
    }
    void Finish()
    {
        auto* M=Mesh.Get();Count.Live=false;
        if(!M)return;
        if(!Count.Quads){M->SetVisibility(false);return;}
        for(int J=Count.Quads*4;J<4*Limit;++J)Vertices[J]=Vertices[0];
        if(!Built)
        {
            TArray<int32> Indices;
            for(int J=0;J<Limit*4;J+=4)Indices.Append({J,J+1,J+2,J,J+2,J+3});
            M->CreateMeshSection(0,Vertices,Indices,{},UV,Light,Voice,Motion,Dye,{},false);
            Built=true;
        }
        else M->UpdateMeshSection(0,Vertices,{},UV,Light,Voice,Motion,Dye,{});
        Count.Peak=FMath::Max(Count.Peak,Count.Quads);
        Count.Live=true;M->SetVisibility(true);
    }
};

static FScene* Obtain(AField& F)
{
    if(!FApp::CanEverRender()||!F.P||!F.Eye||!F.Ready||F.Menu||((F.Practice||F.Proof.Active)&&!F.Proof.PowersActive())||
       F.Dead||F.Clear||F.HP<=0||F.OutputCab.Applied.Flash<=0)return nullptr;
    auto& S=F.Magic.Canticle.Score;
    if(!S)S=MakeShared<FScene>();
    return S->Ready(F)?S.Get():nullptr;
}
static bool Queue(AField& F,FVector Point,int First,int Last,bool Ammo)
{
    if(First<0||First>=8||Last<0||Last>=8||Point.ContainsNaN())return false;
    auto* S=Obtain(F);
    if(!S)return false;
    auto& List=S->Pulses;
    if(Ammo)
    {
        if(F.Age<S->AmmoAfter||List.Num()>=6)return false;
        int Active=0;
        for(const auto& Hit:List)if(Hit.Ammo&&++Active>=2)return false;
        S->AmmoAfter=F.Age+.095f;++S->Count.Hits;
    }
    else
    {
        if(List.Num()>=6)
        {
            const int Low=List.IndexOfByPredicate([](const FBurst& H){return H.Ammo;});
            List.RemoveAt(Low<0?0:Low,1,EAllowShrinking::No);
        }
        ++S->Count.Pairs;
    }
    List.Add(FBurst{Point,First,Last,0.f,Ammo});
    return true;
}
bool Impact(AField& F,FVector Point,int First,int Last){return Queue(F,Point,First,Last,true);}
bool React(AField& F,FVector Point,int First,int Last){return Queue(F,Point,First,Last,false);}
void Mark(AField& F){if(auto* S=Obtain(F))S->Until=F.Age+3.05f;}
void Clear(TSharedPtr<FScene>& S)
{
    if(S&&S->Mesh.IsValid())S->Mesh->DestroyComponent();
    S.Reset();
}
FCounters Stats(const AField& F)
{
    const auto& S=F.Magic.Canticle.Score;
    return S?S->Count:FCounters{};
}
void Tick(AField& F,float Delta)
{
    auto* S=F.Magic.Canticle.Score.Get();
    if(!S||!S->Mesh.IsValid()||!F.Eye||F.Menu)return;
    S->Count.Quads=S->Count.Marks=0;
    const auto Eye=F.Eye->GetComponentLocation();
    const auto Right=F.Eye->GetRightVector(),Up=F.Eye->GetUpVector();
    const auto Forward=F.Eye->GetForwardVector();
    const double Lens=FMath::Tan(FMath::DegreesToRadians(.5*F.Eye->FieldOfView));
    const double Gain=.01*F.OutputCab.Applied.Flash;
    const bool Quiet=F.Tune[6]<.5f||F.OutputCab.Applied.Flash<=25;
    auto Visible=[&](FVector P)
    {
        const auto Ray=P-Eye;
        const double D=Ray.Size();
        return D>145&&D<5600&&FVector::DotProduct(Ray,Forward)>.2*D&&
            ArcFlight::Open(F,Eye,P)&&F.Squad.PanelHit(Eye,Ray/D,float(D))<0;
    };
    for(int I=S->Pulses.Num()-1;I>=0;--I)
    {
        auto& B=S->Pulses[I];
        B.Age+=Delta;
        const double A=B.Age/(B.Ammo?.31:.56);
        if(A>=1){S->Pulses.RemoveAt(I,1,EAllowShrinking::No);continue;}
        if(Gain<=0||!Visible(B.Point))continue;
        const double D=FVector::Dist(Eye,B.Point);
        const auto P=B.Point+(Eye-B.Point).GetSafeNormal()*FMath::Min(48.,D*.061);
        const double R=FMath::Min((B.Ammo?80.:180.)*(Quiet?.72:1.-.61*(1.-A)*(1.-A)),D*Lens*.19);
        const double Glow=Gain*(B.Ammo?.72:1.18)*(1.-A*A)*(Quiet?.7:1.);
        for(int Side:{-1,1})S->Quad(P,Right*R,Up*R,Side<0?B.First:B.Last,Side,A,Glow,Quiet?0.:A*4.8,D*Lens/(80.*R));
    }
    if(Gain>0&&S->Until>F.Age)
    {
        for(const auto& B:F.Bots)
        {
            const int Id=B.Reaction.School;
            if(Id<0||Id>=8||B.Reaction.Until<=F.Age||!IsValid(B.Actor)||B.HP<=0||B.Cloaked)continue;
            const auto P=B.At(137)-Right*(64.*B.Scale)+Up*(19.*B.Scale);
            if(!Visible(P)||!Visible(B.At(120)))continue;
            const double D=FVector::Dist(Eye,P);
            const double R=FMath::Min(24.*B.Scale+D*Lens*.009,D*Lens*.049);
            const double A=FMath::Clamp(1.-(B.Reaction.Until-F.Age)/3.,0.,1.);
            S->Quad(P,Right*R,Up*R,Id,0,A,Gain*.84,Quiet?0.:A*6.,D*Lens/(80.*R));
            if(++S->Count.Marks>=4)break;
        }
    }
    S->Finish();
}
}
