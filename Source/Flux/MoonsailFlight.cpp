#include "Aviary.h"
#include "Field.h"
#include "AudioFX.h"
#include "MoonsailVisual.h"
#include "SummitPlan.h"
#include "ProceduralMeshComponent.h"
#include "Engine/World.h"

namespace FluxContact
{
    bool Path(AField*,FVector,FVector);
    bool GroundPath(AField*,FVector,FVector);
}

namespace Moonsail
{
namespace Flight
{
static bool Sees(AField& F,const FHostile& B)
{
    const FVector Eye=MoonsailVisual::Core(B);
    return FluxContact::Path(&F,Eye,F.GetActorLocation());
}

static FVector Port(const FHostile& B,int Slot)
{
    return Slot==0?MoonsailVisual::Core(B):MoonsailVisual::Tip(B,Slot-1);
}

// Project onto connected level ground. In particular,
// never create a blast underneath a gallery, inside a wall or on a roof.
static bool FloorAt(AField& F,const FHostile& B,FVector Start,FVector Candidate,FVector& Point)
{
    Candidate.Z=0;
    const auto Floor=F.Nav.OnFloor(Candidate);
    if(FMath::Abs(Floor.Z)>15||!F.Nav.Walkable(Floor))return false;
    Point=Floor+FVector(0,0,34);
    if(!FluxContact::Path(&F,Start,Point)||!FluxContact::Path(&F,B.At(150),Point))return false;
    if(!FluxContact::GroundPath(&F,B.Pos,Floor))return false;
    FHitResult Hit;
    return F.GetWorld()->LineTraceSingleByChannel(Hit,Point,Floor-FVector(0,0,24),ECC_Visibility,
        FCollisionQueryParams(NAME_None,false,&F))&&!Hit.bStartPenetrating&&FMath::Abs(Hit.ImpactPoint.Z-Floor.Z)<18;
}
static FVector LandingPoint(const FHostile& B,FVector Origin,FVector Fixed,int Index,int Wave)
{
    FVector Axis=(Fixed-Origin).GetSafeNormal2D();
    if(Axis.IsNearlyZero())Axis=FRotator(0,B.Turn,0).Vector();
    if(B.Moon.Action==Toll)
    {
        // Start the wave near the crane. Long-range players still see a
        // crossing, with at least a second to react before the ring arrives.
        return Origin+Axis*FMath::Max(0.,FVector::Dist2D(Fixed,Origin)-1300.);
    }
    return Fixed+FVector(-Axis.Y,Axis.X,0).RotateAngleAxis(Slant(Wave,B.Moon.Phase,B.Moon.Side),FVector::UpVector)*PinOffset(Index);
}
}

}

void FAviary::Walk(AField& F,FHostile& B,float Dt)
{
    using namespace Moonsail;
    const FVector Here=F.GetActorLocation();
    const FVector To=(Here-B.Pos).GetSafeNormal2D();
    const auto& M=B.Moon;
    const bool Still=M.Phase<0||M.Strike>0||M.Stagger>0||Beat.Locked||B.Stun>0;
    const float Dist=FVector::Dist2D(Here,B.Pos);
    const FVector Side(-To.Y,To.X,0);
    const float Lean=FMath::Clamp((Dist-1450.f)*.42f,-225.f,230.f);
    const float Pace=Still?0.f:M.Action?.24f:1.f;
    const float Sweep=Heading*(130.f+FMath::Max(0,M.Phase)*24.f);
    const FVector Want=(To*Lean+Side*Sweep)*Pace;
    Drift+=(Want-Drift)*(1.f-FMath::Exp(-Dt*(Still?18.f:7.f)));
    const FVector Center=SummitPlan::Center(2);
    const FVector Candidate=Center+(B.Pos+Drift*Dt-Center).GetClampedToMaxSize2D(FlightRadius);
    const FVector Next(Candidate.X,Candidate.Y,0);
    B.Prev=B.Pos;
    if(F.Nav.Walkable(Next))
        B.Pos=Next;
    Speed=Dt>0?float(FVector::Dist2D(B.Pos,B.Prev)/Dt):0.f;
    if(!Still&&!To.IsNearlyZero())
        B.Turn=FMath::FixedTurn(B.Turn,float(To.Rotation().Yaw),Dt*180.f);
}

void FAviary::Hint(AField& F,FHostile& B)
{
    using namespace Moonsail;
    const auto& M=B.Moon;
    const int Slot=M.Target;
    if(Slot<0||!Flight::Sees(F,B))return;
    const auto Socket=Sample(B,Slot);
    const FVector Focus=Socket.Center;
    const auto Toward=(F.GetActorLocation()-Focus).GetSafeNormal();
    const FVector Side=Toward.Cross(FVector::UpVector).GetSafeNormal();
    const FVector Up=Side.Cross(Toward).GetSafeNormal();
    const float Span=Socket.Radius+10+(F.Tune[6]>=.5f?(1-M.Raise)*16:8);
    const auto Front=Focus+Toward*Socket.Radius;
    // Four inward brackets contract around the actual animated collider.
    for(int SideIndex=0;SideIndex<4;++SideIndex)
    {
        const auto N=SideIndex%2?Up:Side;
        const auto Out=N*(SideIndex<2?1.:-1.);
        F.TraceLight(Front+Out*Span,Front+Out*(Span+14),1,2.2f,.125f);
    }
    if(!Beat.Locked)return;
    const FVector Start=Flight::Port(B,Slot);
    if(!FluxContact::Path(&F,B.At(175),Start))return;
    const int N=Count(M.Action,M.Phase);
    if(M.Action==Fan)
    {
        const FVector Direction=(Aim-Start).GetSafeNormal();
        for(int I=0;I<N;I+=N/2)
        {
            const FVector D=Direction.RotateAngleAxis(Bearing(I,N),FVector::UpVector);
            const FVector End=Start+D*FMath::Min(315.,FVector::Distance(Start,Aim)*.45);
            if(FluxContact::Path(&F,Start,End))F.TraceLight(Start,End,0,2.2f,.12f);
        }
        return;
    }
    for(int I=0;I<N;++I)
    {
        FVector At;
        if(!Flight::FloorAt(F,B,Start,Flight::LandingPoint(B,StrikeOrigin,Aim,I,Room),At))continue;
        for(int J=0;J<4;++J)
        {
            const FVector Nudge=FVector::ForwardVector.RotateAngleAxis(J*90.,FVector::UpVector);
            F.TraceLight(At+Nudge*14.,At+Nudge*46.,0,3.f,.12f);
        }
    }
}

void FAviary::Release(AField& F,FHostile& B,int Slot)
{
    using namespace Moonsail;
    const auto& M=B.Moon;
    const FVector Start=Flight::Port(B,Slot);
    if(!Flight::Sees(F,B)||!FluxContact::Path(&F,B.At(175),Start))return;
    const float Power=Hit(M.Action,M.Phase,Room);
    const int N=Count(M.Action,M.Phase);
    const int32 Before=Sent;
    if(M.Action==Fan)
    {
        const FVector Ray=Aim-Start;
        if(Ray.Size()<120.||!FluxContact::Path(&F,Start,Aim))return;
        for(int I=0;I<N;++I)
        {
            F.Bolt(Start,Start+Ray.RotateAngleAxis(Bearing(I,N),FVector::UpVector),Rate(M.Phase,float(Ray.Size())),Power);
            ++Sent;
        }
    }
    else
    {
        for(int I=0;I<N;++I)
        {
            FVector At;
            if(!Flight::FloorAt(F,B,Start,Flight::LandingPoint(B,StrikeOrigin,Aim,I,Room),At))continue;
            if(M.Action==Rain){
                F.Zone(At,PinRadius,Power,PinWait(I));
                F.Zones.Last().Element=Sunforge::EMark::Storm;
                F.Pyro.Arc(F,Start,At,1.08f);
            }
            else
            {
                F.Zone(At,880.f,Power,WaveStart);
                auto& Bell=F.Zones.Last();
                Bell.Wave=true;
                Bell.Ring->SetWorldScale3D(FVector(100./880.,100./880.,1.));
            }
            if(M.Action==Rain&&F.Tune[6]>=.5f&&F.OutputCab.Applied.Flash>=75)
            {
                // A single crooked discharge to each burning marker, occluded
                // just like the bolt. No extra hits or persistent hazards.
                const FVector Bend=Start+(At-Start)*.62+FVector(0,I%2?78.:-78.,55);
                if(FluxContact::Path(&F,Start,Bend)&&FluxContact::Path(&F,Bend,At))
                {
                    F.TraceLight(Start,Bend,1,2.5f,.14f);
                    F.TraceLight(Bend,At,1,2.5f,.14f);
                }
                else F.TraceLight(Start,At,1,2.5f,.13f);
                for(int J=-1;J<=1;++J)
                    F.Particle(At,FVector(J*84.,J*46.,170.+30.*J),FVector(11,2,2),.22f,false);
            }
            else F.TraceLight(Start,At,1,2.5f,.13f);
            ++Sent;
        }
    }
    if(Sent>Before)
    {
        B.Strike=Downbeat;
        FluxWorldSound(F.GetWorld(),M.Action==Fan?783:M.Action==Rain?785:787,Start,.65f,6900);
    }
}

void FAviary::Solstice(AField& F,FHostile& B)
{
    using namespace Moonsail;
    // A cancelled volley stays cancelled. On each phase boundary the two outer
    // instruments mark a stationary footprint. Always leave a route fore and aft.
    const FVector Start=Flight::Port(B,0);
    const FVector Here=F.GetActorLocation();
    if(!Flight::Sees(F,B)||!FluxContact::Path(&F,B.At(175),Start))return;
    const auto Across=FVector::CrossProduct((Here-B.Pos).GetSafeNormal2D(),FVector::UpVector);
    const int CountHere=B.Moon.Phase==2&&!Across.IsNearlyZero()?3:1;
    float Latest=0;
    for(int I=0;I<CountHere;++I){
        FVector At;
        if(!Flight::FloorAt(F,B,Start,Here+Across*PinOffset(I),At))continue;
        F.Zone(At,SolarRadius,SolarDamage(B.Moon.Phase),SolarDelay(I));
        F.Zones.Last().Element=Sunforge::EMark::Fire;
        Latest=SolarDelay(I);
        ++SolarWarnings;
    }
    if(Latest>0){
        Solar=Latest;
        Beat.Delay=FMath::Max(Beat.Delay,Latest+.12f);
    }
}

void FAviary::Flight(AField& F,float Dt)
{
    using namespace Moonsail;
    if(!Ready||Won||Failed||F.HP<=0||F.Bots.Num()!=1||Dt<=0)return;
    auto& B=F.Bots[0];
    auto& M=B.Moon;
    if(!M.Active||!IsValid(B.Actor)||!MoonsailVisual::IsBound(B)){Failed=true;Ready=false;return;}
    F.Flow-=Dt;
    if(F.Flow<=0){F.Nav.Update(F.GetActorLocation());F.Flow=.2f;}
    B.Stun=FMath::Max(0.f,B.Stun-Dt); B.Flash=FMath::Max(0.f,B.Flash-Dt);
    B.Strike=FMath::Max(0.f,B.Strike-Dt);
    B.Exposure=FMath::Max(0.f,B.Exposure-Dt);
    Walk(F,B,Dt);
    const auto Forward=FRotator(0,B.Turn,0).Vector();
    const auto Facing=(Forward|(F.GetActorLocation()-B.Pos).GetSafeNormal2D());
    const bool CanSee=Facing>.48&&Moonsail::Flight::Sees(F,B);
    // The high galleries are valid firing positions. Reach them with the
    // same telegraphed, interceptible fan rather than authoring a floor
    // marker at the wrong elevation. Distance is sampled at tell start.
    const bool Perched=FVector::DistSquared2D(B.Pos,F.GetActorLocation())>SafeRange*SafeRange||
        F.Nav.OnFloor(F.GetActorLocation()).Z>15;
    const auto Event=Beat.Advance(M,Dt,B.HP,B.Max,CanSee,B.Stun>0||B.Disrupt>0,Perched);
    if(Event==EEvent::Warn)
    {
        Heading=-Heading;
        B.WindMax=Tell(M.Action,M.Phase);
        Glint=0;
        const int Sound=M.Action==Fan?780+M.Target:M.Action==Rain?784:786;
        FluxWorldSound(F.GetWorld(),Sound,B.At(230),.62f,6900);
    }
    Solar=FMath::Max(0.f,Solar-Dt);
    if(Event==EEvent::Change){
        FluxWorldSound(F.GetWorld(),790,B.At(230),.55f,6200);
        Solstice(F,B);
    }
    if(M.Target>=0)
    {
        if(!Beat.Locked||Event==EEvent::Commit)
        {
            Aim=F.GetActorLocation();
            StrikeOrigin=B.Pos;
        }
        B.Lock=Aim;
        B.Wind=(1.f-M.Raise)*B.WindMax;
    }
    else B.Wind=0;
    MoonsailVisual::Pose(F,B,Dt,Speed);
    if(Event==EEvent::Launch)Release(F,B,M.Side);
    if(M.Target>=0)
    {
        Glint-=Dt;
        if(Glint<=0||Event==EEvent::Commit){Hint(F,B);Glint=.115f;}
    }
    Sky.Tick(F,Dt,M.Phase,FMath::Max(M.Strike,M.Raise));
}
