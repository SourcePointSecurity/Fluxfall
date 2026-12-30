#include "OpalCourt.h"
#include "OpalParts.h"
#include "Field.h"
#include "AudioFX.h"
#include "RailArt.h"
#include "ProceduralMeshComponent.h"
#include "Materials/MaterialInstanceDynamic.h"

// Reuse the campaign's layered-floor walk and visibility policy.
namespace FluxContact
{
bool Path(AField*,FVector,FVector);
bool ClearStep(const FFluxNav&,FVector,FVector);
bool GroundPath(AField*,FVector,FVector);
bool MeleePath(AField*,const FHostile&,FVector);
}
namespace OpalCourt
{
namespace Detail
{
static void Sound(AField& F,const FHostile& B,int Cue,float Volume)
{
    FluxWorldSound(F.GetWorld(),(B.Type?633:628)+Cue,B.At(123),Volume,3250.f);
}
static void Spit(AField& F,FHostile& B,int Side)
{
    const FVector From=Eye(B);
    const FVector Right=FVector::UpVector^(B.Lock-From).GetSafeNormal2D();
    const FVector To=B.Lock+Right*(Side*141.);
    if(!FluxContact::Path(&F,B.At(98),From)||!FluxContact::Path(&F,From,To))return;
    F.Bolt(From,To,F.Opera.Hard()?1230.f:1060.f,Side?8.f:11.f);
    F.Flare(From,FLinearColor(.12f,1.3f,2.7f),68,.11f,1,.85f);
    if(!Side)Sound(F,B,2,.44f);
    if(B.Chorus->Volley==0&&Side)Sound(F,B,3,.29f);
}
}
FVector Eye(const FHostile& B)
{
    if(!B.Chorus)return B.At(148);
    const auto& P=B.Chorus->Pose.Target[0];
    return B.Pos+FRotator(0,B.Turn,0).RotateVector(FVector(P.X,P.Y,P.Z)*B.Scale);
}
bool Bind(AField& F,FHostile& B,int32 Requested)
{
    if((Requested!=0&&Requested!=1)||Requested!=B.Type||!F.Opera.Active()||!IsValid(B.Actor))return false;
    auto R=MakeShared<FRig>();
    const FLinearColor Trim=B.Type?FLinearColor(.28f,.93f,1.f):FLinearColor(1.f,.27f,.11f);
    for(int J=0;J<12;++J)
    {
        auto* Mesh=NewObject<UProceduralMeshComponent>(B.Actor);
        R->Part[J]=Mesh;
        Mesh->SetupAttachment(B.Actor->GetRootComponent());
        auto* Signal=RailArt::Load(Mesh,OpalParts::Key(B.Type+1,J),Trim,0,true);
        if(J==1)R->Eye=Signal;
        if(!Mesh->GetNumSections()||(J==1&&!Signal))
        {
            for(int K=0;K<=J;++K)R->Part[K]->DestroyComponent();
            UE_LOG(LogTemp,Warning,TEXT("Missing chorus model part %s, using normal host"),OpalParts::Key(B.Type+1,J));
            return false;
        }
        Mesh->SetCastShadow(J==0||J>=10||(!B.Type&&J>1&&J%2));
    }
    B.Chorus=R;
    B.Scale=1;B.Lift=0;
    B.Turn=float((F.GetActorLocation()-B.Pos).Rotation().Yaw);
    B.HP=B.Max=B.Max*(B.Type?1.66f:1.52f)*(F.Opera.Hard()?1.19f:1.f);
    // Wildhunt::Sample slot 3 owns the only eye test. Never apply the legacy secondary near-core check.
    B.Core=nullptr;
    for(int K=0;K<4;++K)B.Limb[K]=R->Part[K<2?K+2:K+8];
    Pose(F,B,0,0);
    for(auto* Part:R->Part)Part->RegisterComponent();
    Detail::Sound(F,B,0,.23f);
    return true;
}
void Pose(AField& F,FHostile& B,float Dt,float Speed)
{
    auto& R=*B.Chorus;
    const bool Busy=B.Wind>0||B.Dash>0||R.Volley>0;
    const FVector Look=(Busy?B.Lock:F.GetActorLocation())-B.At(139);
    B.Turn=FMath::FixedTurn(B.Turn,float(Look.Rotation().Yaw),Dt*337.f);
    B.Stride=FMath::FInterpTo(B.Stride,FMath::Clamp(Speed/260.f,0.f,1.f),Dt,11.f);
    B.Phase+=Dt*FMath::Min(Speed,500.f)*.034f;
    B.Actor->SetActorTransform(FTransform(FRotator(0,B.Turn,0),B.Pos,FVector(B.Scale)));
    SummitAct::FState I;
    I.Kind=B.Type+1;I.Age=F.Age;I.Stride=B.Stride;I.Step=B.Phase;
    I.Aim=FMath::Clamp(float(Look.Rotation().Pitch),-19.f,12.f);
    I.Charge=B.Wind>0?FMath::Clamp(1.f-B.Wind/B.WindMax,0.f,1.f):0.f;
    I.Strike=B.Strike;I.Flash=B.Flash;
    OpalAct::Dance(I,R.Pose,Dt);
    for(int J=0;J<12;++J)
    {
        const auto& A=R.Pose.J[J];
        R.Part[J]->SetRelativeTransform(FTransform(FRotator(A.Pitch,A.Yaw,A.Roll),FVector(A.P.X,A.P.Y,A.P.Z),FVector(A.X,A.Y,A.Z)));
    }
    const int Code=B.Stun>0?0:B.Flash>.07f?1:B.Wind>0?2+int(I.Charge*13):B.Strike>0?16:17;
    if(R.Color!=Code&&R.Eye.IsValid())
    {
        const float E=2.f+I.Charge*3;
        R.Eye->SetVectorParameterValue(TEXT("Color"),Code==0?FLinearColor(.04f,.05f,.07f):
            Code==1?FLinearColor(3,3,3):Code==16?FLinearColor(2.9f,.14f,.13f):
            Code==17?FLinearColor(.3f,1.f,1.2f):FLinearColor(E,.52f*E,.06f));
        R.Color=Code;
    }
}
void Raise(AField& F,FHostile& B)
{
    B.Wind=B.WindMax=B.Type?1.07f:.88f;
    Detail::Sound(F,B,1,.43f);
}
void Attack(AField& F,FHostile& B)
{
    B.Strike=.42f;B.Attack=B.Type?2.17f:1.54f;
    ++B.Pattern;
    if(B.Type)
    {
        B.Chorus->Volley=2;B.Chorus->Echo=.17f;
        Detail::Spit(F,B,0);
    }
    else
    {
        B.Dash=.32f;
        B.Lock=B.Pos+(B.Lock-B.Pos).GetClampedToMaxSize2D(472.);
        Detail::Sound(F,B,2,.48f);
    }
}
void Advance(AField& F,FHostile& B,float Dt)
{
    auto& R=*B.Chorus;
    if(B.Stun>0||B.Disrupt>0)
    {
        B.Dash=0;B.Wind=0;R.Volley=0;B.Attack=FMath::Max(B.Attack,.51f);return;
    }
    if(!R.Volley)return;
    R.Echo-=Dt;
    if(R.Echo<=0)
    {
        --R.Volley;R.Echo=.17f;
        Detail::Spit(F,B,(B.Pattern%2?1:-1)*(R.Volley?-1:1));
    }
}
void Pounce(AField& F,FHostile& B,float Dt)
{
    const FVector Start=B.Pos;
    const FVector Remaining=B.Lock-Start;
    const float Travel=FMath::Min(B.Dash,Dt);
    const FVector D=Remaining.GetSafeNormal2D()*FMath::Min(double(Travel)*1560.,Remaining.Size2D());
    B.Dash-=Travel;
    if(!D.IsNearlyZero()&&FluxContact::ClearStep(F.Nav,Start,D)&&FluxContact::GroundPath(&F,Start,Start+D))
        B.Pos=F.Nav.OnFloor(Start+D);
    else B.Dash=0;
    const FVector Here=F.GetActorLocation();
    const FVector Near=FMath::ClosestPointOnSegment(Here,Start,B.Pos);
    if(FVector::Dist2D(Here,Near)<113.&&FluxContact::MeleePath(&F,B,Here)&&FluxContact::GroundPath(&F,Start,Here))
    {
        if(F.Evade<=0)F.TakeHit(F.Opera.Hard()?17.f:14.f,false,{ImpactCue::EKind::Charge,Start-Here});
        B.Dash=0;
    }
    if(B.Dash<=0)Detail::Sound(F,B,3,.38f);
}
void Hurt(AField& F,FHostile& B,bool Crit)
{
    if(B.HP<=0){Detail::Sound(F,B,4,.45f);return;}
    if(Crit&&(B.Wind>0||B.Chorus->Volley>0))
    {
        B.Wind=0;B.Chorus->Volley=0;B.Attack=1.19f;
        B.Stun=FMath::Max(.45f,B.Stun);
        F.Flare(Eye(B),FLinearColor(.39f,1.1f,1.67f),72,.17f,1,1.19f);
    }
}
}
