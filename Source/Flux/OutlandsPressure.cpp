#include "Outlands.h"
#include "OutlandsPrivate.h"
#include "Field.h"
#include "BreadcrumbPath.h"
#include "Components/CapsuleComponent.h"
#include "Engine/World.h"
#include "AudioFX.h"
#include "FarSound.h"

namespace Outland
{
FFiringLane FiringLane(AField& F,FVector Goal,const FVector* VisibleThreat)
{
    FFiringLane Best;
    const auto Feet=F.GetActorLocation()-FVector(0,0,F.GetCapsuleComponent()->GetScaledCapsuleHalfHeight());
    const auto Here=F.Nav.OnFloor(Feet);
    if(!F.Nav.Connected(Here))return Best;
    const double Direct=FVector::Dist2D(Here,Goal);
    double Cost=DBL_MAX;
    const FCollisionQueryParams Query(NAME_None,false,&F);
    // Prefer a stout stretch of railing on the walk to the next lamp.
    // One short bend around the end of another wall is acceptable.
    for(const auto& Rail:FluxMap(F.GetWorld()))
    {
        const double Height=Rail.Center.Z+Rail.Half.Z-Here.Z;
        if(Rail.Kind!=0||Height<80.||Height>130.||FVector::DistSquared2D(Here,Rail.Center)>3990.*3990.)continue;
        const double Thickness=FMath::Min(Rail.Half.X,Rail.Half.Y);
        const double HalfLength=FMath::Max(Rail.Half.X,Rail.Half.Y);
        if(HalfLength<110.||Thickness>115.)continue;
        FVector Face=Rail.Half.X<Rail.Half.Y?FVector::ForwardVector:FVector::RightVector;
        if((Face|(Rail.Center-Here))<0.)Face=-Face;
        const auto Along=FVector::CrossProduct(FVector::UpVector,Face);
        // Allow room to brake, face perpendicular to the rail and clear
        // the edge with a full stance even after a running sidestep.
        const double Shift=FMath::Clamp((Here-Rail.Center)|Along,98.-HalfLength,HalfLength-98.);
        for(int32 Spot=0;Spot<3;++Spot)
        {
            const double Slide=Spot==0?Shift:Spot==1?0.:-Shift;
            if(Spot&&FMath::Abs(Shift)<55.)continue;
            const auto Seat=F.Nav.OnFloor(Rail.Center-Face*(Thickness+122.)+Along*Slide);
            double Walk=FVector::Dist2D(Seat,Here);
            const double Extra=FVector::Dist2D(Seat,Goal)-Direct;
            if(Walk>3510.||Walk+Extra>2190.||((Seat-Here)|Face)<-104.||!F.Nav.Connected(Seat))continue;
            FVector Waypoint=Seat;
            if(!FBreadcrumbPath::Straight(F.Nav,Here,Seat))
            {
                double BestWalk=DBL_MAX;
                for(double Back:{315.,670.})for(double Side:{0.,-330.,330.})
                {
                    const auto Turn=F.Nav.OnFloor(Seat-Face*Back+Along*Side);
                    const double Length=FVector::Dist2D(Here,Turn)+FVector::Dist2D(Turn,Seat);
                    if(Length>3510.||Length+Extra>2190.||Length>=BestWalk||!F.Nav.Connected(Turn)||
                        !FBreadcrumbPath::Straight(F.Nav,Here,Turn)||!FBreadcrumbPath::Straight(F.Nav,Turn,Seat))continue;
                    BestWalk=Length;Waypoint=Turn;
                }
                if(BestWalk==DBL_MAX)continue;
                Walk=BestWalk;
            }
            const double Score=Walk+.82*(Walk+Extra)+FVector::Dist2D(Waypoint,Seat)*.38;
            if(Score>=Cost)continue;
            const auto Stance=CheckFaceAt(F,Face,Seat-Feet);
            if(!Stance.Low()||(Stance.Normal|Face)>-.91)continue;
            const auto Over=Seat+FVector(0,0,160.);
            // Keep a lane between both sides of the rail. A teammate may have
            // occupied the head-on position, so also check offset firing spots.
            for(int32 K=0;K<(VisibleThreat?1:7);++K)
            {
                constexpr double Ranges[]={2110.,1690.,2590.,2050.,2050.,1570.,1570.};
                constexpr double Offsets[]={0.,0.,0.,-395.,395.,-615.,615.};
                const auto Enemy=VisibleThreat?*VisibleThreat:F.Nav.OnFloor(Seat+Face*Ranges[K]+Along*Offsets[K]);
                const auto Direction=(Enemy-Seat).GetSafeNormal2D();
                if((Face|Direction)<.72||FVector::Dist2D(Enemy,Seat)<720.||
                    F.GetWorld()->LineTraceTestByChannel(Over,Enemy+FVector(0,0,110),ECC_Visibility,Query))continue;
                if(!VisibleThreat)
                {
                    if(FVector::DistSquared2D(Here,Enemy)<2220.*2220.||!F.Nav.Connected(Enemy)||
                        !FBreadcrumbPath::Straight(F.Nav,Enemy,Seat+Face*(Thickness*2.+254.)))continue;
                    if(F.Bots.ContainsByPredicate([&](const FHostile& Other)
                        {return FVector::DistSquared2D(Enemy,Other.Pos)<280.*280.;}))continue;
                }
                Best={Seat,Face,Enemy,Waypoint};
                Cost=Score;
                break;
            }
        }
    }
    return Best;
}

void PlanFreight(const AField& F,FState& S)
{
    if(!S.Guide||Risk(S.Site)<2||S.Paid(F.P->OutlandsSalvage))return;
    // Borrow the just-created guidance map before the player's first pin.
    // Build the course once. The enemy flood and the player's path stay live.
    const FVector Origin=S.Marker[Cache].Pos;
    S.Guide->Update(Origin);
    double Best=DBL_MAX;
    for(int32 Way=0;Way<4;++Way)
    {
        if(!Valid(Neighbor(S.Site,Way)))continue;
        FBreadcrumbPath Candidate;
        const FVector Exit=S.Marker[Gate+Way].Pos;
        if(!Candidate.Build(*S.Guide,Origin,Exit,false)||Candidate.Length<3200.)continue;
        const double Score=FMath::Abs(Candidate.Length-7700.);
        if(Score>=Best)continue;
        Best=Score;
        S.Freight.Exit=Way;
        S.Freight.Street=MoveTemp(Candidate.Legs);
        // The guards initially patrol the first few metres of this street.
        // A raised ramp needs to retain the correct deck throughout the split.
        const auto First=S.Freight.Street[1]-Origin;
        if(First.Size2D()>720.)
        {
            const auto Turn=F.Nav.OnFloor(Origin+First*(685./First.Size2D()));
            if(FBreadcrumbPath::Straight(F.Nav,Origin,Turn)&&FBreadcrumbPath::Straight(F.Nav,Turn,S.Freight.Street[1]))
                S.Freight.Street.Insert(Turn,1);
        }
        S.Freight.Total=FMath::Clamp(float(Candidate.Length*.0048)+8.f,32.f,64.f);
    }
}

void Flank(AField& F,FState& S,float Dt)
{
    auto& Side=S.SideMove;
    Side.Cooldown=FMath::Max(0.f,Side.Cooldown-Dt);
    const bool Defending=S.InCover&&S.Wall.Good()&&S.Seam<=0.f&&!S.BossUp&&
        !S.Freight.Active()&&!S.Dispatch.Active()&&
        ((!S.Paid(F.P->OutlandsTaken)&&S.Task!=7&&Risk(S.Site)>0)||
         (S.Swarm.Fighting()&&(S.Reach||Risk(S.Site)>0||S.Swarm.Last)));
    if(!Defending||F.Bots.Num()<2)
    {
        Side.Held=0.f;
        Side.Runner.Reset();
        return;
    }
    if(Side.Runner.IsValid())
    {
        Side.Alert=FMath::Max(0.f,Side.Alert-Dt);
        Side.Remaining-=Dt;
        if(Side.Remaining<=0.f)Side.Runner.Reset();
        return;
    }
    if(Side.Cooldown>0.f)return;
    Side.Held+=Dt;
    if(Side.Held<3.2f)return;
    Side.Held=0.f;
    const auto Here=F.Nav.OnFloor(F.GetActorLocation());
    const auto Right=FRotator(0,F.GetControlRotation().Yaw,0).RotateVector(FVector::RightVector);
    auto Tangent=FVector::CrossProduct(FVector::UpVector,S.Wall.Normal).GetSafeNormal2D();
    if(FVector::DotProduct(Right,Tangent)<0)Tangent=-Tangent;
    // A single ground trooper can take an unobstructed line to the outside
    // of the wall. Include the end of the cover in the search, never grant
    // a shot through it. A warning gives the defender time to move.
    double Best=DBL_MAX;
    AActor* Candidate=nullptr;
    for(int32 Direction:{-1,1})for(double Reach:{975.,1520.})
    {
        const auto End=F.Nav.OnFloor(Here+Tangent*Reach*Direction-S.Wall.Normal*225.);
        if(!F.Nav.Connected(End)||FMath::Abs(End.Z-Here.Z)>80.)continue;
        for(const auto& Other:F.Bots)
        {
            if(!Other.Actor||Other.HP<=0||Other.Boss()||Other.Flying()||Other.Actor==S.Leader.Get()||
                Other.Guard>0||Other.Stun>0||Other.Maneuver.Custom())continue;
            const auto Gap=Other.Pos-Here;
            const double Range=Gap.Size2D();
            if(Range<615.||Range>3010.||FMath::Abs(Gap.Z)>82.)continue;
            const double Travel=FVector::Dist2D(End,Other.Pos);
            if(Travel<400.||Travel>1920.||Travel>=Best||!FBreadcrumbPath::Straight(F.Nav,Other.Pos,End))continue;
            if(FVector::DotProduct(Tangent,Gap)*Direction>Reach-235.)continue;
            Best=Travel;
            Candidate=Other.Actor;
            Side.Target=End;
            Side.Edge=Direction;
        }
    }
    if(!Candidate)return;
    Side.Runner=Candidate;
    Side.Alert=1.65f;
    Side.Remaining=7.8f;
    Side.Cooldown=18.f;
    S.Receipt=Side.Edge<0?TEXT("Left flank   /   Shift cover or intercept"):TEXT("Right flank   /   Shift cover or intercept");
    S.Notice=2.6f;
    FluxWorldSound(F.GetWorld(),FarSound::Awaken,Side.Target,.36f,4700);
}
}

void FOutlands::Steer(const AField& F,const FHostile& Bot,bool& Pursuing,FVector& Route,float& Rate)const
{
    if(!State||!State->Active||!Bot.Actor||Bot.HP<=0||Bot.Stun>0||Bot.Boss()||Bot.Guard>0)return;
    const auto& S=*State;
    const auto& Freight=S.Freight;
    const auto& Side=S.SideMove;
    FVector Target;
    float Pace=1.f;
    if(Freight.Active()&&Freight.Carrier.Get()==Bot.Actor&&Freight.Street.IsValidIndex(Freight.Next))
    {
        Target=Freight.Street[Freight.Next];
        // If a corner still masks the next leg, finish the first one.
        // The normal movement solver still owns contact and separation.
        if(Freight.Next>1&&!FBreadcrumbPath::Straight(F.Nav,Bot.Pos,Target))Target=Freight.Street[Freight.Next-1];
        Pace=Freight.Chasing()?1.04f:.55f;
    }
    else if(Freight.Active()&&!Freight.Chasing()&&Freight.Escort.Get()==Bot.Actor)
    {
        // Patrol opposite ends of the same lane until the alarm.
        Target=Freight.Returning?Freight.Street[1]:Freight.Street[0];
        Pace=.47f;
    }
    else if(Side.Ready()&&Side.Runner.Get()==Bot.Actor)Target=Side.Target;
    // A marked gunner patrols the far side of an existing rail. Hold the
    // sightline only while the player approaches, then allow ordinary AI
    // to pursue around the ends or yield to a nearby player rushing in.
    else if(S.RailDuty>0.f&&S.RailPatrol.Get()==Bot.Actor&&
        FVector::DistSquared2D(Bot.Pos,F.GetActorLocation())>850.*850.)
    {
        const auto Lateral=FVector::CrossProduct(FVector::UpVector,S.RailFacing);
        const auto Offset=S.RailPost+Lateral*(125.*FMath::Sin(double(S.RailDuty)*1.85));
        Target=F.Nav.OnFloor(Offset);
        const bool Clear=F.Nav.Connected(Target)&&FBreadcrumbPath::Straight(F.Nav,Bot.Pos,Target);
        if(!Clear)Target=S.RailPost;
        if(FVector::DistSquared2D(Bot.Pos,Target)<45.*45.)
        {
            Pursuing=false;
            Route=FVector::ZeroVector;
            Rate=0.f;
            return;
        }
        Pace=.66f;
    }
    else return;
    const double Distance=FVector::Dist2D(Target,Bot.Pos);
    if(Distance<30.||Bot.Blocked>.45f||
        !FBreadcrumbPath::Straight(F.Nav,Bot.Pos,Target))return;
    Pursuing=false;
    Route=(Target-Bot.Pos).GetSafeNormal2D();
    Rate=Pace;
}
