#include "ThreadGate.h"
#include "Field.h"
#include "AudioFX.h"
#include "RailArt.h"
#include "Engine/World.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "ProceduralMeshComponent.h"

namespace ThreadGate
{
namespace Detail
{
static bool SignedRoute(const AField& F)
{
    return F.P&&F.P->JourneyId==1&&!F.Trek.Pending&&F.Trek.Room==F.P->Wave&&
        Driftbound::Signed(*F.P)&&!F.HasBoss&&FBossPact::Eligible(F)&&
        !F.P->ReadOnly()&&!F.P->Bench.Loan;
}
static bool Active(const AField& F)
{
    return F.Ready&&!F.Menu&&!F.Dead&&!F.Clear&&F.HP>0&&F.Wait<=0&&F.P&&
        Offered(F.P->JourneyId,SignedRoute(F),!F.HasBoss,F.BossPending,F.Opening.Siege.Enabled,F.Practice||F.Proof.Active);
}
static bool Clear(const AField& F,FVector A,FVector B)
{
    return !F.GetWorld()->LineTraceTestByChannel(A,B,ECC_Visibility,FCollisionQueryParams(NAME_None,false,&F));
}
static bool ClearSite(AField& F,FVector Ground,FVector Face,double Radius)
{
    const auto Side=FVector::CrossProduct(FVector::UpVector,Face);
    const FVector Above(0,0,116.);
    // Hold a straight lane on both sides. Floors underneath, a stair lip
    // or an adjacent storey cannot secretly complete the challenge.
    if(!F.Nav.Connected(Ground))return false;
    auto Floor=[&](FVector P){return F.Nav.Walkable(P)&&FMath::Abs(F.Nav.OnFloor(P).Z-Ground.Z)<9.;};
    for(double Y:{-Radius,0.,Radius}){
        const FVector At=Ground+Side*Y;
        for(double X:{-104.,0.,104.})if(!Floor(At+Face*X))return false;
    }
    if(!Detail::Clear(F,F.GetActorLocation(),Ground+Above)||
       !Detail::Clear(F,Ground+Above-Face*125.,Ground+Above+Face*125.)||
       !Detail::Clear(F,Ground+Above-Side*Radius,Ground+Above+Side*Radius))return false;
    const auto Ignore=FCollisionQueryParams(NAME_None,false,&F);
    for(int K:{-1,1}){
        const FVector At=Ground+Side*(K*Radius);
        if(!Detail::Clear(F,At+FVector(0,0,191),At+Side*(K*34.)+FVector(0,0,231)))return false;
        if(F.GetWorld()->SweepTestByChannel(At+FVector(0,0,24),At+FVector(0,0,221),
           FQuat::Identity,ECC_Visibility,FCollisionShape::MakeSphere(19.f),Ignore))return false;
    }
    return true;
}
}
FPoint FSite::Local(FVector Point)const
{
    const FVector Delta=Point-Position;
    return {Delta|Normal,Delta|Side,Delta.Z};
}
void FSite::Reset()
{
    if(auto* A=Root.Get())A->Destroy();
    *this=FSite{};
}
void FSite::Hide()
{
    Visible=false;
    if(auto* A=Root.Get())A->SetActorHiddenInGame(true);
}
bool FSite::Create(AField& F)
{
    if(Root.IsValid())return true;
    auto* A=F.GetWorld()->SpawnActor<AActor>();
    if(!A)return false;
    A->SetActorEnableCollision(false);A->SetActorTickEnabled(false);
    auto* Attach=NewObject<USceneComponent>(A);
    Attach->SetCanEverAffectNavigation(false);
    A->SetRootComponent(Attach);Attach->RegisterComponent();
    static constexpr const TCHAR* Key[]={TEXT("threadgate_jamb"),TEXT("threadgate_wheel"),TEXT("threadgate_wing"),TEXT("threadgate_sill")};
    for(int I=0;I<8;++I){
        auto* M=NewObject<UProceduralMeshComponent>(A);
        M->SetupAttachment(Attach);
        auto* Lamp=RailArt::Load(M,Key[I%4],FLinearColor(1.5f,.72f,.29f),0,true);
        if(!Lamp||!M->GetNumSections()){
            A->Destroy();return false;
        }
        Parts[I]=M;Lights[I]=Lamp;
        M->SetCastShadow(I%4==0);M->RegisterComponent();
    }
    Root=A;return true;
}
void FSite::Show(AField& F,FVector Where,FVector Face,double Width)
{
    auto* A=Root.Get();if(!A)return;
    Position=Where;Normal=Face;Side=FVector::CrossProduct(FVector::UpVector,Face);
    Last=F.GetActorLocation();Half=Width;
    Born=F.Age;Hidden=0;Probe=Born+.4f;Glow=-1;Closed=-1000;Flash=Born;
    A->SetActorLocationAndRotation(Where,Face.Rotation());
    A->SetActorHiddenInGame(false);Visible=true;
    Pose(Born);
    if(!Placed)FluxWorldSound(F.GetWorld(),1197,Position+FVector(0,0,100),.46f,2450);
    Placed=true;
}
bool FSite::Seek(AField& F)
{
    const FVector Here=F.GetActorLocation();
    FVector View=F.GetControlRotation().Vector().GetSafeNormal2D();
    if(View.IsNearlyZero())View=FVector::ForwardVector;
    FVector Face=View;
    double Best=-1.e8,Range=1100.;
    bool Candidate=false;
    for(const auto& B:F.Bots){
        if(!IsValid(B.Actor)||B.HP<=0||B.Cloaked||B.Boss())continue;
        const FVector To=B.Pos-Here;const double D=To.Size2D();
        if(D<295.||D>3900.)continue;
        const FVector Dir=To.GetSafeNormal2D();
        const double Score=(View|Dir)-FMath::Abs(D-1170.)*.00038;
        if(Score<=Best||!Detail::Clear(F,Here,B.At(95)))continue;
        Best=Score;Face=Dir;Range=D;Candidate=true;
    }
    if(!Candidate)return false;
    // Prefer the exact line of sight before settling for a side lane.
    // Narrow indoor halls can use a shortened arch.
    const double Reach=FMath::Clamp(Range*.52,220.,590.);
    for(double Yaw:{0.,22.,-22.,49.,-49.}){
        const FVector Direction=Face.RotateAngleAxis(Yaw,FVector::UpVector);
        for(double Length:{Reach,Reach*.67}){
            const FVector Center=F.Nav.OnFloor(Here+Direction*Length);
            if(FMath::Abs(Center.Z+94.-Here.Z)>70.)continue;
            for(double Width:{184.,134.,94.}){
                if(!Detail::ClearSite(F,Center,Direction,Width))continue;
                if(!Create(F))return false;
                Show(F,Center,Direction,Width);return true;
            }
        }
    }
    return false;
}

void FSite::Pose(float Now)
{
    if(!Visible||!Root.IsValid())return;
    const bool Done=Run.Need()==EStep::Done;
    const bool Cross=Run.Need()==EStep::Cross;
    const float Rise=FMath::SmoothStep(0.f,.44f,Now-Born);
    const float Sink=Done?FMath::SmoothStep(.68f,1.07f,Now-Closed):0.f;
    const float Scale=FMath::Max(.04f,Rise-Sink);
    const float Wave=FMath::Sin(3.5f*Now);
    const float FlashLevel=FMath::Clamp((Flash-Now)*3.2f,0.f,1.f);
    const float Intensity=FMath::RoundToFloat(18.f*(1.f+.09f*Wave+.78f*FlashLevel))/18.f;
    const auto Color=Done?FLinearColor(.08f,2.24f,.86f):Cross?
        FLinearColor(.09f,1.37f,2.61f):FLinearColor(2.78f,1.15f,.08f);
    for(int I=0;I<8;++I){
        auto* M=Parts[I].Get();if(!M)continue;
        const int K=I%4;
        const int Sign=I<4?-1:1;
        const double Yaw=Sign>0?0.:180.;
        const double Z=K==1?194.:K==2?183.:0.;
        const double Spin=K==1?(Now-Born)*123.+Run.Steps*35.:
            K==2?(1.-Scale)*73.+(Cross?43.:2.)+4.*Wave:0.;
        M->SetRelativeLocationAndRotation(FVector(0,Sign*Half,Z*Scale),FRotator(0,Yaw,Spin));
        M->SetRelativeScale3D(K==0?FVector(1.,1.,Scale):FVector(Scale));
        if(Glow!=Intensity)if(auto* Lamp=Lights[I].Get()){
            const float Weight=Done||K==1||K==2||(Cross&&K==3)?1.f:.44f;
            Lamp->SetVectorParameterValue(TEXT("Color"),Color*(Weight*Intensity));
        }
    }
    Glow=Intensity;
}
void FSite::Advance(AField& F,EStep Step)
{
    if(!Run.Accept(Step,F.Age))return;
    const bool Done=Run.Need()==EStep::Done;
    if(Done)Closed=F.Age;
    Glow=-1;Flash=F.Age+.29f;
    const auto At=Position+FVector(0,0,180);
    FluxWorldSound(F.GetWorld(),Done?1199:1198,At,Done?.59f:.42f,2550);
    for(int Sign:{-1,1}){
        const FVector Tip=At+Side*(Half*Sign);
        F.Flare(Tip,Done?FLinearColor(.17f,2.6f,1.1f):FLinearColor(2.3f,1.24f,.33f),
          Done?59.f:35.f,.19f,1);
        if(Done)F.Burst(Tip,5,true);
    }
}
void FSite::Tick(AField& F,float /*Dt*/)
{
    if(!Detail::Active(F)){
        if(Visible)Hide();
        return;
    }
    const int Round=F.Opening.Siege.Round;
    if(Run.Move(Round)){
        Hide();Placed=false;Probe=0;Hidden=0;
    }
    if(Run.Wave!=Round)return;
    if(!Run.Working()){
        if(Visible){
            if(F.Age-Closed>1.08f)Hide();else Pose(F.Age);
        }
        return;
    }
    const auto Here=F.GetActorLocation();
    if(!Visible){
        if(Probe<=F.Age){
            Probe=F.Age+.52f;
            Seek(F);
        }
        return;
    }
    if(!Root.IsValid()){Hide();return;}
    if(F.Age>=Probe){
        Probe=F.Age+.38f;
        const bool Blocked=!Detail::Clear(F,Here,Position+FVector(0,0,104));
        Hidden=Blocked?Hidden+.38f:0.f;
        if(Hidden>1.12f||FVector::DistSquared2D(Position,Here)>MaxRange*MaxRange||
           FMath::Abs(Here.Z-Position.Z)>345.){
            Hide();return;
        }
    }
    if(Run.Need()==EStep::Cross&&Pass(Local(Last),Local(Here),Half,true))
        Advance(F,EStep::Cross);
    Last=Here;
    Pose(F.Age);
}
void FSite::Hit(AField& F,const FHostile& B,float Amount)
{
    if(!Visible||!Root.IsValid()||Run.Need()!=EStep::Hit||F.Age<Run.Next||
       F.Opening.Siege.Round!=Run.Wave||B.Boss()||B.Cloaked||B.HP<=0||
       !FMath::IsFinite(Amount)||Amount<=0||!Detail::Active(F))return;
    const auto Here=F.GetActorLocation(),Target=B.At(85);
    if(Pass(Local(Here),Local(Target),Half,false)&&Detail::Clear(F,Here,Target))
        Advance(F,EStep::Hit);
}
void FSite::Finish(AField& F)
{
    if(Run.Settled||!F.P||!Detail::SignedRoute(F)||!F.Clear||F.Dead||F.HP<=0||!F.Ready)return;
    Hide();
    auto& Stock=F.P->Bench.Spares;
    const bool Real=!F.Automation&&!F.Test&&!F.TrialMode&&!F.Showcase&&!GIsAutomationTesting&&
        F.Opening.Siege.Enabled&&F.Opening.Siege.Round==F.Opening.Siege.Total;
    Award=Run.Settle(true,Real,Stock,BenchRules::MaxParts);
    if(Award>0)Stock+=Award;
}
FString FSite::Hint(const AField& F)const
{
    if(F.Dead||F.HP<=0)return {};
    if(F.Clear)return Award>0?FString::Printf(TEXT("Gate  /  +%d springs"),Award):FString();
    if(!Visible||(F.Age-Closed>1.07f&&Run.Need()==EStep::Done))return {};
    if(Run.Need()==EStep::Done)return FString::Printf(TEXT("Clear for +%d springs"),Run.Bank());
    const FVector To=Position-F.GetActorLocation();
    const auto View=F.GetControlRotation().Vector().GetSafeNormal2D();
    if(To.SizeSquared2D()>160.*160.&&(View|To.GetSafeNormal2D())<.61){
        const bool Right=FVector::CrossProduct(View,To).Z>=0.;
        return FString::Printf(TEXT("Gate %s  /  %d m"),Right?TEXT("right"):TEXT("left"),FMath::CeilToInt(float(To.Size2D()*.01)));
    }
    if(Run.Need()==EStep::Cross)return TEXT("Run through blue gate");
    const int Progress=Run.Kind()==ETask::Reverse?Run.Steps-1:Run.Steps;
    return FString::Printf(TEXT("Hit through gate %d/%d"),Progress,Run.Kind()==ETask::Follow?1:2);
}
}

