#include "LifelinePressure.h"
#include "LifelinePrivate.h"
#include "Field.h"
#include "AudioFX.h"
#include "FarSound.h"

namespace LifelineOps
{
namespace PatrolArt
{
static const FVector Upper(0,0,96),Ground(0,0,8);
static const FLinearColor Danger(2.42f,.36f,.09f),Wire(2.21f,1.01f,.19f),Cut(.14f,1.8f,.87f);
static bool Lane(const AField& F,FVector Spot,FVector From,double Clearance)
{
    if(!OpenSite(F,Spot,49.)||FVector::DistSquared2D(Spot,F.GetActorLocation())<Clearance*Clearance||
       !Clear(F,From+Upper,Spot+Upper))return false;
    for(const auto& B:F.Bots)if(B.HP>0&&FVector::DistSquared2D(Spot,B.Pos)<140.*140.)return false;
    return true;
}
static void MoveIn(AField& F,FHostile& B,FVector At,float Prepare,FLinearColor TintColor)
{
    B.Pos=B.Prev=At;
    if(B.Actor)B.Actor->SetActorLocation(B.At(85));
    B.Attack=FMath::Max(Prepare,B.Attack);
    F.Flare(At+Ground,TintColor,119,.62f,1,1.48f,true);
}
static bool Energized(const AField& F,const FHostile& Sentry,const FHostile& Leader)
{
    const double Len=FVector::DistSquared2D(Sentry.Pos,Leader.Pos);
    return !Sentry.Cloaked&&Sentry.HP>0&&
        PatrolRules::Live(true,Len,Sentry.Stun,Sentry.Marked,Sentry.Disrupt)&&
        Clear(F,Wildhunt::Aim(Sentry),Wildhunt::Aim(Leader));
}
}

void FRun::ArmInterception(AField& F,bool Reinforcing)
{
    const int32 Count=PatrolRules::Posts(Wave);
    const int32 Index=Find(F,Ward);
    if(!Patrol.Grade||!Count||Index<0)return;
    const FVector StationPoint=F.Bots[Index].Pos;
    const double Yaw=(F.GetActorLocation()-StationPoint).Rotation().Yaw;
    const float Health=F.Bots[Index].Max;
    const int32 Initial=Patrol.Spawned;
    for(int32 I=0;I<Count;++I)
    {
        auto& Source=Patrol.Linkers[I];
        if(Find(F,Source.Source)>=0)continue;
        if(F.Bots.Num()>=ThreatCap(Route.Pressure,false)+1)break;
        // The closest open lateral point on each side of the Warden.
        // Keep both ramps reachable and outside immediate melee distance.
        FVector PointAt=StationPoint;
        for(int32 Try=0;Try<21;++Try)
        {
            const double Sweep=Try==0?0.:(Try%2?1.:-1.)*((Try+1)/2)*15.;
            const double YawAt=Yaw+(I?1.:-1.)*(67.+Sweep);
            const double Radius=Try<9?780.:Try<17?565.:389.;
            const FVector Spot=F.Nav.OnFloor(StationPoint+FRotator(0,YawAt,0).Vector()*Radius);
            if(!PatrolArt::Lane(F,Spot,StationPoint,925.))continue;
            PointAt=Spot;break;
        }
        if(PointAt.Equals(StationPoint))continue;
        static constexpr int32 Roles[]={1,17,19,3,1,20};
        const int32 Old=F.Bots.Num();
        Arrival(F,Roles[(Road::Front(Wave)+2*I+int32(Reinforcing))%UE_ARRAY_COUNT(Roles)]);
        if(F.Bots.Num()==Old)continue;
        auto& S=F.Bots.Last();
        PatrolArt::MoveIn(F,S,PointAt,1.47f,PatrolArt::Wire);
        S.HP=S.Max=FMath::Max(S.Max,Health*(Reinforcing?.079f:.105f));
        Source.Source=S.Actor;
        Source.Connected=PatrolArt::Energized(F,S,F.Bots[Index]);
        Source.Flash=0;
        ++Patrol.Spawned;
        for(auto& A:Team)A.Think=0;
    }
    if(Patrol.Spawned>Initial)
    {
        Patrol.Guide=3.3f;
        Patrol.Clock=0;
        Say(Reinforcing?TEXT("Fresh guards    /    Stun or mark them"):TEXT("Critical hits pierce more shielding"),3.1f);
    }
}

void FRun::Links(AField& F,float Dt)
{
    if(Manifest.Stage!=EStage::Warden||Tender.Leg.Moving())return;
    const int32 Index=Find(F,Ward);
    if(Index<0)return;
    if(!Patrol.Reinforced&&Patrol.Grade>=3&&F.Bots[Index].HP<F.Bots[Index].Max*.54f)
    {
        Patrol.Reinforced=true;
        if(Upright()>1&&Recovery<=0&&F.HP>F.P->MaxHP()*.31f)ArmInterception(F,true);
    }
    Patrol.Clock-=Dt;
    if(Patrol.Clock>0)return;
    Patrol.Clock=.106f;
    const auto& Leader=F.Bots[Index];
    const auto Crown=Wildhunt::Aim(Leader);
    const int32 Previous=Patrol.Active();
    for(auto& G:Patrol.Linkers)
    {
        const int32 Seat=Find(F,G.Source);
        if(Seat<0){G={};continue;}
        const auto& Sentry=F.Bots[Seat];
        const auto At=Wildhunt::Aim(Sentry);
        const bool Active=PatrolArt::Energized(F,Sentry,Leader);
        if(G.Connected&&!Active)
        {
            ++Patrol.Cuts;
            F.Flare(At,PatrolArt::Cut,97,.33f,1,1.46f);
        }
        G.Connected=Active;
        if(!Active)continue;
        // One visible, pulsing conductor. A wall or stun breaks the line.
        F.TraceLight(At,Crown,2,1.85f,.135f);
        G.Flash-=.106f;
        if(G.Flash<=0)
        {
            G.Flash=.74f;
            F.Flare(At,PatrolArt::Wire,52,.44f,1,1.55f);
        }
    }
    if(Previous>0&&Patrol.Active()==0&&Patrol.Guide<=0)
        Say(TEXT("Guards cut off    /    Focus fire"),1.8f);
}

void FRun::RecordDown(const FHostile& B)
{
    if(Ward.Get()==B.Actor)
    {
        for(auto& G:Patrol.Linkers)G={};
        Patrol.Guide=0;
    }
    else for(auto& G:Patrol.Linkers)if(G.Source.Get()==B.Actor)
    {
        if(G.Connected)++Patrol.Cuts;
        G={};
    }
    for(auto& Rush:Patrol.Raiders)if(Rush.Source.Get()==B.Actor)
    {
        Rush={};++Patrol.Repelled;
    }
}

// The breacher and medic can engage a gunner across a narrow street once
// they have a few sectors of experience. A scout still owns the long lane.
float FRun::ReachFor(int32 Role)const
{
    return Range(Role)+Patrol.Grade*(Role==0?96.f:Role==1?86.f:33.f);
}

void FRun::StagePair(AField& F,FHostile& B,PatrolRules::EPattern Pattern,int32 Place)
{
    using PatternId=PatrolRules::EPattern;
    const bool Landing=Pattern==PatternId::Boarding;
    const bool IsDashLane=Landing&&(Place==0||(Patrol.Grade>=4&&(Patrol.Bursts&1)))&&
        (B.Type==0||B.Type==7)&&!B.Maneuver.Enabled&&
        !B.Patrol.Kind&&!B.Court.Kind&&!B.Caravan.Kind&&!Patrol.Raiders[Place].Source.IsValid();
    const auto Origin=Landing?Site[Pad]:Floor(F);
    const double Facing=Landing?Approach.Rotation().Yaw:F.GetControlRotation().Yaw;
    const double Side=Place==0?-1.:1.;
    const double Swing=IsDashLane?(Patrol.Bursts%2?51.:106.):Pattern==PatternId::Cross?44.:82.;
    for(int Step=0;Step<15;++Step)
    {
        const double Angle=Facing+Side*(Swing+(Step%2?1.:-1.)*21.*((Step+1)/2));
        const auto Along=FRotator(0,Angle,0).Vector();
        const double RangeCm=IsDashLane?(Step<9?1090.:960.):(Pattern==PatternId::Cross?2070.:1500.);
        const auto From=F.Nav.OnFloor(Origin+Along*RangeCm);
        if(!PatrolArt::Lane(F,From,Origin,IsDashLane?733.:1180.))continue;
        const auto End=F.Nav.OnFloor(Origin+Along*221.);
        if(IsDashLane&&(!OpenSite(F,End,36.)||!FBreadcrumbPath::Straight(F.Nav,From,End)))continue;
        PatrolArt::MoveIn(F,B,From,PatrolRules::Warning(Patrol.Grade),PatrolArt::Danger);
        if(IsDashLane)
        {
            auto& Rush=Patrol.Raiders[Place];
            Rush={};
            Rush.Source=B.Actor;Rush.From=From;Rush.To=End;
            Rush.Windup=PatrolRules::Warning(Patrol.Grade)+.31f*Place;
            B.HP=B.Max=FMath::Max(B.Max,CombatScale(Wave)*PatrolRules::TroopScale(Patrol.Grade)*208.f);
            B.Turn=float((End-From).Rotation().Yaw);
            Patrol.NextRush=4.8f;
            ++Patrol.Boarders;
        }
        else
        {
            ++Patrol.Pairs;
            if(!Place&&!Landing&&CalloutTime<=0&&Recovery<=0)
                Say(Pattern==PatternId::Cross?TEXT("Crossfire    /    Break sight"):TEXT("Flanks    /    Watch both sides"),2.1f);
        }
        return;
    }
}

bool FRun::BoardRush(AField& F,FHostile& B,float Dt)
{
    for(auto& Rush:Patrol.Raiders)
    {
        if(!B.Actor||Rush.Source.Get()!=B.Actor)continue;
        // Mark or interrupt the approach to cancel the charge. The raider
        // remains a normal enemy and still has to be dealt with.
        if(B.Stun>0||B.Disrupt>0||B.Marked>0||B.Wind>0||B.Dash>0||
           !Manifest.Running()||FVector::DistSquared2D(B.Pos,Rush.From)>1290.*1290.)
        {
            Rush={};++Patrol.Repelled;
            B.Attack=FMath::Max(B.Attack,.71f);
            F.Flare(B.At(83),PatrolArt::Cut,97,.34f);
            return false;
        }
        B.Attack=FMath::Max(.69f,B.Attack);
        if(Rush.Windup>0)
        {
            Rush.Windup-=Dt;Rush.Glow-=Dt;
            if(Rush.Glow<=0)
            {
                Rush.Glow=.145f;
                F.TraceLight(Rush.From+PatrolArt::Ground,Rush.To+PatrolArt::Ground,0,3.2f,.174f);
                F.Flare(Rush.To+PatrolArt::Ground,PatrolArt::Danger,117,.205f,1,1.36f,true);
            }
            F.Anim(B,Dt,0);return true;
        }
        Rush.Flight=FMath::Min(1.f,Rush.Flight+Dt/PatrolRules::LungeTime);
        const auto Next=F.Nav.OnFloor(FMath::Lerp(Rush.From,Rush.To,PatrolRules::Sprint(Rush.Flight)));
        // Revalidate every segment. The committed path can never cut a wall
        // or a deck after a knockback, even on a long simulation frame.
        if(!F.Nav.Walkable(Next)||!FBreadcrumbPath::Straight(F.Nav,B.Pos,Next)||
           FVector::DistSquared2D(Next,B.Pos)>FMath::Square(36.+Dt*1980.))
        {
            Rush={};++Patrol.Repelled;return false;
        }
        B.Prev=B.Pos;B.Pos=Next;
        F.Anim(B,Dt,475.f);
        if(Rush.Flight>=1.f)
        {
            Rush={};++Patrol.Reached;
            F.Flare(B.Pos+PatrolArt::Ground,PatrolArt::Danger,129,.33f,1,1.63f,true);
        }
        return true;
    }
    return false;
}
}

int32 LifelineOps::FRun::PoweredLinks(const AField& F,const FHostile& Leader)const
{
    // Recheck live units on impact. A chain reaction can break a link and
    // hit the Warden in the very same frame, between visual refreshes.
    int32 Count=0;
    for(const auto& G:Patrol.Linkers)
    {
        if(!G.Connected)continue;
        const int32 Id=LifelineOps::Find(F,G.Source);
        if(Id>=0&&LifelineOps::PatrolArt::Energized(F,F.Bots[Id],Leader))++Count;
    }
    return Count;
}

float FLifeline::Screen(const AField& F,const FHostile& B,float Amount,bool Critical)
{
    if(!Live||!Live->Patrol.Grade||!B.Actor||Live->Ward.Get()!=B.Actor||Amount<=0)return Amount;
    const int32 Count=Live->PoweredLinks(F,B);
    const float Net=Amount*LifelineOps::PatrolRules::Net(Count,Critical,B.Disrupt>0);
    Live->Patrol.Prevented+=Amount-Net;
    return Net;
}
