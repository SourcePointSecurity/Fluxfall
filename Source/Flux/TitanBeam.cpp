#include "TitanBeam.h"
#include "Field.h"
#include "AudioFX.h"
#include "Camera/CameraComponent.h"
#include "Components/AudioComponent.h"
#include "Components/SceneComponent.h"
#include "Engine/World.h"

namespace TitanBeam
{
namespace Watch
{
static FVector Clip(AField& F,FVector Start,FVector Target)
{
    FHitResult Hit;
    if(F.GetWorld()->LineTraceSingleByChannel(Hit,Start,Target,ECC_Visibility,FCollisionQueryParams(NAME_None,false,&F)))
        return Hit.bStartPenetrating?Start:FVector(Hit.ImpactPoint);
    return Target;
}
static bool Free(AField& F,FVector Start,FVector End)
{
    return !F.GetWorld()->LineTraceTestByChannel(Start,End,ECC_Visibility,FCollisionQueryParams(NAME_None,false,&F));
}
static void Silence(FRig& R)
{
    if(auto* A=R.Voice.Get())A->Stop();
    R.Voice.Reset();
}
static void Sound(AField& F,FHostile& B,int Id)
{
    Silence(*B.Beacon);
    B.Beacon->Voice=FluxWorldSound(F.GetWorld(),Id,B.At(142),.68f,5400.f);
}
static void Resume(FHostile& B,float Delay)
{
    B.Wind=B.Readiness=0;
    ++B.Pattern;B.Attack=Delay;
}
static void Beam(AField& F,FHostile& B,float Dt)
{
    auto& R=*B.Beacon;
    const int I=Side(B.Pattern);
    R.Burn=FMath::Max(0.f,R.Burn-Dt);
    const FVector Point=R.Goal+R.Across*SweepOffset(Sweep-R.Burn,I);
    const FVector Body=B.At(145);
    R.Source=Lens(B,I);
    const FVector Full=Point+(Point-R.Source).GetSafeNormal()*175.;
    const bool Clear=Free(F,Body,R.Source);
    R.End=Clear?Clip(F,R.Source,Full):R.Source;
    if(!R.End.Equals(Full,1.))++R.Clips;
    const FVector Here=F.GetActorLocation();
    const FVector Near=FMath::ClosestPointOnSegment(Here,R.Source,R.End);
    const double Gap=FVector::DistSquared(Here,Near);
    if(R.Heat.Step(Dt,Clear&&Gap<Radius*Radius&&Free(F,R.Source,Here),Gap))
    {
        ++R.Contacts;
        F.TakeHit(F.HasBoss?18.f:13.f,true,{ImpactCue::EKind::Beam,R.Source-Here});
    }
    R.Clock-=Dt;
    if(R.Clock<=0&&Clear)
    {
        R.Clock=.077f;
        const FVector Arc=R.Across*94.;
        for(int K:{-1,1})F.Particle(R.End,FVector(0,0,142)+Arc*K,FVector(11,2,2),.13f,false);
    }
    B.Strike=.22f;
    if(R.Burn>0)return;
    Resume(B,B.Enraged?1.18f:1.57f);
}
}

bool Active(const FHostile& B)
{
    return B.Beacon&&B.HP>0&&B.Beacon->Alive&&B.Exposure<=0&&Move(B.Pattern)==EMove::Lamp;
}
bool Cut(AField& F,FHostile& B,int Slot)
{
    if(!B.Beacon||B.HP<=0||!Live(B.Pattern,Slot,B.Exposure,B.Beacon->Alive))return false;
    // Only called from a confirmed direct weapon contact. The recorded
    // projectile path is authoritative for shots released around a corner.
    auto& R=*B.Beacon;
    const FVector P=Lens(B,Side(B.Pattern));
    ++R.Counters;R.Flinch=.54f;R.Burn=0;
    Watch::Silence(R);
    Watch::Resume(B,Open+.45f);
    B.Stun=FMath::Max(B.Stun,1.13f);
    B.Exposure=Open;B.Strike=.35f;
    FluxWorldSound(F.GetWorld(),238,P,.78f,5700.f);
    F.LineOps.Feedback(F,.36f,.084f,false);
    F.Flare(P,FLinearColor(.31f,1.81f,2.23f),135,.23f,1,1.88f);
    for(int J=0;J<14;++J)
    {
        const FVector V=FVector(J%2?284.:165.,0,119+J*16.).RotateAngleAxis(J*137.5,FVector::UpVector);
        F.Particle(P,V,FVector(17,4,3),.31f,true);
    }
    return true;
}
void Wind(AField& F,FHostile& B)
{
    auto& R=*B.Beacon;
    ++R.Tells;
    const auto Action=Move(B.Pattern);
    R.Goal=B.Lock;
    R.Across=FVector::CrossProduct(FVector::UpVector,(B.Lock-B.Pos).GetSafeNormal2D());
    if(R.Across.IsNearlyZero())R.Across=FVector::RightVector;
    B.WindMax=B.Wind=Tell(Action,!F.HasBoss);
    Watch::Sound(F,B,Action==EMove::Lamp?234:Action==EMove::Hammer?236:233);
    F.LineOps.Feedback(F,.14f,.048f,false);
}
void Fire(AField& F,FHostile& B)
{
    auto& R=*B.Beacon;
    const auto Action=Move(B.Pattern);
    const int I=Side(B.Pattern);
    Watch::Silence(R);
    if(Action==EMove::Lamp)
    {
        R.Burn=Sweep;R.Clock=0;R.Heat={};++R.Lines;
        B.Attack=Sweep+1.f;B.Wind=0;
        R.Source=Lens(B,I);
        R.End=Watch::Free(F,B.At(145),R.Source)?Watch::Clip(F,R.Source,R.Goal+R.Across*SweepOffset(0,I)):R.Source;
        Watch::Sound(F,B,235);
        return;
    }
    if(Action==EMove::Hammer)
    {
        // The first strike lands at the locked location. One adjacent
        // strike leaves the opposite side free, even when enraged.
        ++R.Slams;R.Flash=.34f;
        const FVector Point=B.At(106);
        const int N=F.HasBoss&&B.Enraged?2:1;
        for(int K=0;K<N;++K)
        {
            FVector To=R.Goal+R.Across*((I==0?1.:-1.)*K*430.);
            if(!Watch::Free(F,Point,To))continue;
            F.Zone(To,K?180:220,K?15:21,.83f+.27f*K);
        }
        for(auto* M:R.Fist)F.Burst(M->GetComponentLocation(),6);
        FluxWorldSound(F.GetWorld(),237,B.At(50),.72f,6100.f);
    }
    else
    {
        ++R.Fans;
        const FVector From=Face(B);
        const int N=F.HasBoss&&B.Enraged?2:1;
        if(Watch::Free(F,B.At(115),From))for(int K=-N;K<=N;++K)
            F.Bolt(From,From+(R.Goal-From).RotateAngleAxis(13.*K,FVector::UpVector),B.Enraged?1080:875,15);
        FluxWorldSound(F.GetWorld(),14,From,.68f);
    }
    Watch::Resume(B,B.Enraged?1.28f:1.57f);
}
void Overload(AField& F,FHostile& B)
{
    auto& R=*B.Beacon;
    if(B.Wind>0||R.Burn>0)
    {
        Watch::Silence(R);R.Burn=0;
        Watch::Resume(B,2.45f);
    }
    B.Attack=FMath::Max(B.Attack,2.45f);
    R.Flash=.45f;
    FluxWorldSound(F.GetWorld(),237,B.At(32),.79f,6100.f);
}
void Update(AField& F,FHostile& B,float Dt)
{
    auto& R=*B.Beacon;
    if(!R.Alive)return;
    if(B.Stun>.155f&&(B.Wind>0||R.Burn>0))
    {
        R.Burn=0;Watch::Silence(R);
        B.Wind=B.Readiness=0;
        B.Attack=FMath::Max(B.Attack,B.Stun+.69f);
        return;
    }
    if(R.Burn>0)Watch::Beam(F,B,Dt);
}
void End(FHostile& B)
{
    auto& R=*B.Beacon;
    R.Alive=false;R.Burn=0;Watch::Silence(R);
}
void Death(AField& F,FHostile& B)
{
    End(B);
    for(int I=0;I<2;++I)
    {
        const FVector P=Lens(B,I);
        F.Flare(P,FLinearColor(2.7f,.79f,.093f),163,.34f,1,1.66f);
        F.Burst(P,8,true);
    }
    FluxWorldSound(F.GetWorld(),239,B.At(86),.73f,6800.f);
}
// Cached HuntFX strips separate mandatory tells from cosmetic particle budgets.
void Show(AField& F,const FHostile& B,TFunctionRef<void(FVector,FVector,int,double)> Strip)
{
    if(!B.Beacon||!B.Beacon->Alive||B.HP<=0)return;
    const auto& R=*B.Beacon;
    const int I=Side(B.Pattern);
    const FVector Up=FVector::UpVector;
    const FVector P=Lens(B,I);
    const FVector Eye=F.Eye->GetComponentLocation();
    const FVector D=(Eye-P).GetSafeNormal();
    const float Charge=B.Wind>0?1.f-B.Wind/B.WindMax:0;
    if(Active(B)&&Reachable(FVector::DistSquared(P,Eye))&&Watch::Free(F,Eye,P)&&
        F.Squad.PanelHit(Eye,-D,float(FVector::Dist(Eye,P)))<0)
    {
        const FVector Right=FVector::CrossProduct(D,Up).GetSafeNormal();
        const FVector Vertical=FVector::CrossProduct(Right,D);
        const double Extent=(37.-7.*Charge+1.25*FMath::Sin(R.Age*6.))*B.Scale;
        const FVector Center=P+12.*D*B.Scale;
        for(double S:{-1.,1.})for(double K:{-1.,1.})
        {
            const FVector Corner=Center+(S*Right+K*Vertical)*Extent;
            for(const auto& Arm:{S*Right,K*Vertical})
            {
                const FVector End=Corner-Arm*(Extent*.45);
                Strip(Corner-4.*D,End-4.*D,7,6.);
                Strip(Corner,End,0,3.);
            }
        }
    }
    if(R.Burn>0)
    {
        Strip(R.Source-FVector(0,0,7.),R.End-FVector(0,0,7.),7,5.);
        Strip(R.Source,R.End,2,10.);
        const FVector Axis=(R.End-R.Source).GetSafeNormal();
        FVector U,V;Axis.FindBestAxisVectors(U,V);
        for(double SideSign:{1.,-1.})
        {
            const FVector A=SideSign*U*10.;
            Strip(R.Source+A,R.End+A,0,2.3);
        }
        return;
    }
    if(B.Wind<=0)return;
    if(Move(B.Pattern)==EMove::Lamp)
    {
        if(!Watch::Free(F,B.At(145),P))return;
        const FVector A=R.Goal+R.Across*SweepOffset(0,I),Z=R.Goal+R.Across*SweepOffset(Sweep,I);
        for(const auto& T:{A,Z})Strip(P,Watch::Clip(F,P,T),0,1.5+1.6*Charge);
        for(int J=0;J<5;++J)
        {
            const FVector T=A+(Z-A)*(J*.25);
            if(Watch::Free(F,P,T))Strip(T-Up*12.,T+Up*12.,J<=4*Charge?2:0,3.4);
        }
    }
    else if(Move(B.Pattern)==EMove::Volley)
    {
        const FVector O=Face(B);
        const int N=F.HasBoss&&B.Enraged?2:1;
        for(int K=-N;K<=N;++K)
        {
            const FVector Full=(R.Goal-O).RotateAngleAxis(13.*K,Up);
            const FVector Target=Watch::Clip(F,O,O+Full);
            Strip(O,Target,0,1.2+Charge*1.7);
        }
    }
    else for(double S:{-1.,1.})
    {
        const FVector A=R.Goal+R.Across*(S*220.)-Up*51.;
        if(Watch::Free(F,B.At(106),A))Strip(A,A+Up*(35.+85.*Charge),0,4.);
    }
}
FString Hint(const FHostile& B)
{
    if(B.Exposure>0)return TEXT("LENS OUT   /   STRIKE THE HULL");
    if(B.Beacon->Burn>0)return TEXT("BEAM   /   MOVE SIDEWAYS");
    if(Active(B))return TEXT("SHOOT THE BRACKETED LENS");
    return Move(B.Pattern)==EMove::Hammer?TEXT("PILE DRIVER   /   LEAVE THE CIRCLE"):TEXT("FAN   /   MOVE AFTER LOCK");
}
}
