#include "Mech.h"
#include "Field.h"
#include "AudioFX.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/World.h"
#include "Misc/CommandLine.h"
#include "Misc/Parse.h"

namespace FluxContact
{
bool Path(AField*,FVector,FVector);
bool GroundPath(AField*,FVector,FVector);
}
namespace Mech
{
namespace Combat
{
static bool Safe(const AField& F,const FHostile& B,int Override)
{
    if(!F.P||F.Story||F.Practice||F.Proof.Active||F.Dead||F.Clear||F.HP<=0||!F.BossPending||
       Override>=0||!B.Pack.Natural||B.Boss()||B.Patrol.Kind||B.Caravan.Kind||B.Court.Kind||
       B.Giant||B.Shell||B.Chorus||F.Pursuers.Warning()||F.Pursuers.Active()||F.Age<=1.65f||
       F.Skiff.IsRunning()||F.Rescue.Run.Escort()||F.P->Wave<1)return false;
    switch(F.P->JourneyId){
    case 0:return !F.HasBoss&&!F.Swarm.Issuing;
    case 1:return !F.HasBoss&&F.Trek.Mode(F)&&F.Trek.Room==F.P->Wave&&!F.Trek.Pending&&Driftbound::Signed(*F.P);
    case 2:return F.Swarm.Issuing&&F.Swarm.Active(F)&&F.Swarm.District==F.P->Wave&&
                  !F.Swarm.Chief&&!F.Swarm.Clock.Finale&&!F.Swarm.Clock.Rest;
    default:return false;
    }
}
static bool FX(const AField& F,const FHostile& B)
{
    return F.Tune[6]>.5f&&!F.OutputCab.Applied.Compact&&F.OutputCab.Applied.Flash>0&&
           FVector::DistSquared(B.Pos,F.GetActorLocation())<2750.*2750.;
}
static bool Stopped(const AField& F,const FHostile& B)
{
    return B.HP<=0||B.Disrupt>0||B.Stun>0||F.HP<=0||F.Dead||F.Clear;
}
static void Cancel(FHostile& B,float Time)
{
    auto& U=B.Maneuver;
    U.MachineRig->Lock.Cancel();
    U.Recovery=FMath::Max(U.Recovery,.23f);
    B.Wind=B.Readiness=0;
    B.Attack=FMath::Max(B.Attack,Time);
    B.RearTell=false;
}
static void Sever(AField& F,FHostile& B)
{
    auto& U=B.Maneuver;
    auto& R=*U.MachineRig;
    ++R.Shattered;
    R.Exposed=1.17f;U.HoldOpen=R.Exposed;
    B.Stun=FMath::Max(B.Stun,Heavy(R.Kind)?.73f:.56f);
    Cancel(B,B.Stun+.63f);
    Sound(F,B,Mech::Sever);
    if(FX(F,B)){
        F.Pyro.Hit(F,Lens(B),47.f,Sunforge::EMark::Storm);
        F.Burst(Lens(B),5,true);
    }
}
static FVector Gun(const FHostile& B,int K,int I)
{
    if(K==Sun)return Lens(B);
    if(K==Headsman)return Body(B);
    return Muzzle(B,I&1);
}
static unsigned Visible(AField& F,const FHostile& B)
{
    const auto& R=*B.Maneuver.MachineRig;
    const int K=R.Kind;
    if(FVector::DistSquared(B.Pos,R.Center)>99.*99.)return 0u;
    const auto A=Move(K,R.Lock.Pattern);
    unsigned Bits=0;
    for(int I=0;I<A.Lanes;++I){
        if(!R.Lock.Has(I))continue;
        const auto End=R.AimPoint[I];
        const auto Source=Gun(B,K,I);
        if(!FluxContact::Path(&F,Body(B),Source)||!FluxContact::Path(&F,Source,End)||
           !FluxContact::Path(&F,R.Launch[I],End))continue;
        if((K==Rasp||K==Grave)&&!F.Nav.Walkable(F.Nav.OnFloor(End)))continue;
        if((K==Rasp||K==Headsman)&&!FluxContact::GroundPath(&F,B.Pos,End))continue;
        if(K==Sun&&!FluxContact::Path(&F,Source,R.Launch[I]))continue;
        Bits|=1u<<I;
    }
    return Bits;
}
static void Ring(AField& F,FHostile& B,int I,float Radius,float Power,float Delay)
{
    const auto& R=*B.Maneuver.MachineRig;
    const auto P=F.Nav.OnFloor(R.AimPoint[I]);
    const auto Source=Muzzle(B,I&1);
    if(!F.Nav.Walkable(P)||!FluxContact::Path(&F,Source,P+FVector(0,0,44)))return;
    F.Zone(P+FVector(0,0,39),Radius,Power,Delay);
    auto& Mark=F.Zones.Last();
    Mark.Thunder=true;
    Mark.Element=Sunforge::EMark::Fire;
    ++F.EnemyMotion.Bombs;
    if(FX(F,B)){
        const auto Mid=FMath::Lerp(Source,R.AimPoint[I],.44)+FVector(0,0,88);
        if(FluxContact::Path(&F,Source,Mid)&&FluxContact::Path(&F,Mid,R.AimPoint[I])){
            F.TraceLight(Source,Mid,0,3.8f,.12f);
            F.TraceLight(Mid,R.AimPoint[I],0,2.2f,.15f);
        }
        F.Pyro.Fire(F,Mark.Pos,Radius*.24f);
    }
}
static void Dart(AField& F,FHostile& B,int I,float Power)
{
    const auto& R=*B.Maneuver.MachineRig;
    const auto Source=Muzzle(B,I&1);
    const auto To=R.AimPoint[I];
    if((To-Source).SizeSquared()<16.)return;
    F.Bolt(Source,To,Ultimate(R.Lock.Pattern)?1090.f:1310.f,Power);
    auto* Orb=F.Bolts.Last().Orb;
    if(Orb&&F.Paints.IsValidIndex(1))Orb->SetMaterial(0,F.Paints[1]);
    if(Orb)Orb->SetWorldScale3D(FVector(.61,.15,.15));
    F.TraceLight(Source,Source+(To-Source).GetSafeNormal()*114.,1,3.5f,.12f);
    ++F.EnemyMotion.Darts;
}
static bool Beam(AField& F,FHostile& B,int I,const FAttack& A)
{
    const auto& R=*B.Maneuver.MachineRig;
    const auto P=R.Launch[I],Q=R.AimPoint[I];
    const auto Here=F.GetActorLocation();
    const auto Near=FMath::ClosestPointOnSegment(Here,P,Q);
    const double D=FVector::Dist2D(Here,Near);
    F.TraceLight(Lens(B),P,0,4.5f,.12f);
    F.TraceLight(P,Q,0,8.5f,.16f);
    if(FX(F,B))F.Pyro.Arc(F,P,Q,.92f,true);
    return D<=A.Width&&PlayerContact(F,P,Q,A.Width*.64f)&&FluxContact::Path(&F,Near,Here);
}
static void Sector(AField& F,const FHostile& B,const FAttack& A,float Time,bool Hit)
{
    const auto& R=*B.Maneuver.MachineRig;
    const auto P=R.Center+FVector(0,0,Hit?43:11);
    const auto D=R.Direction*Spec(Headsman).Reach;
    const int Sides=Ultimate(R.Lock.Pattern)?12:7;
    FVector LastPoint=P;
    for(int I=0;I<=Sides;++I){
        const auto End=P+D.RotateAngleAxis(-A.Width+2.*A.Width*I/Sides,FVector::UpVector);
        if(FluxContact::Path(&F,P,End)&&FluxContact::Path(&F,LastPoint,End)){
            F.TraceLight(LastPoint,End,0,Hit?5.8f:2.45f,Time);
            if(I==Sides)F.TraceLight(P,End,0,Hit?4.9f:1.75f,Time);
        }
        LastPoint=End;
    }
}
static void Sword(AField& F,FHostile& B,const FAttack& A)
{
    const auto& R=*B.Maneuver.MachineRig;
    const auto Here=F.GetActorLocation();
    const auto Gap=Here-R.Center;
    const float Reach=Spec(Headsman).Reach;
    const FVector Axis=Gap.GetSafeNormal2D();
    const float Facing=float(Axis|R.Direction);
    const auto Swing=R.Center+FVector(0,0,84);
    Sector(F,B,A,.19f,true);
    if(Cut(float(Gap.Size2D()),float(Gap.Z),Facing,FMath::Cos(FMath::DegreesToRadians(A.Width)),Reach)&&
       FluxContact::GroundPath(&F,R.Center,Here)&&FluxContact::Path(&F,Swing,Here)&&
       PlayerContact(F,Swing,Swing+Axis*Reach,32.f)){
        F.TakeHit(A.Power,false,{ImpactCue::EKind::Melee,R.Center-Here});
    }
}
static void Bite(AField& F,FHostile& B,bool Open)
{
    auto& U=B.Maneuver;
    const auto& R=*U.MachineRig;
    const auto A=Move(Rasp,R.Lock.Pattern);
    const auto Here=F.GetActorLocation();
    const auto Base=B.Pos+FVector(0,0,53*B.Scale);
    const auto Tip=Base+R.Direction*(75.*B.Scale);
    if(Open&&!U.Contact&&FVector::Dist2D(B.Pos,Here)<A.Width&&FMath::Abs(Here.Z-B.Pos.Z)<147.&&
       FluxContact::GroundPath(&F,B.Pos,Here)&&FluxContact::Path(&F,Base,Here)&&
       PlayerContact(F,Base,Tip,FMath::Max(31.f,A.Width-99.f))){
        F.TakeHit(A.Power,false,{ImpactCue::EKind::Melee,B.Pos-Here});
        U.Contact=true;
    }
    U.Move=FluxLife::EMove::None;
    U.Shot=1;U.Recovery=.38f;
    B.Strike=.33f;B.Dash=0;
    if(FX(F,B))F.Pyro.Fire(F,Tip,31);
}
}

bool Recruit(AField& F,FHostile& B,int Override,float OldHealth,int Seats)
{
    auto& Traffic=F.EnemyMotion;
    const bool Swarm=F.Swarm.Issuing;
    int K=0;
#if !UE_BUILD_SHIPPING
    if(F.Test&&F.TrialMode&&Traffic.Pending>=6&&Traffic.Pending<=10&&FParse::Param(FCommandLine::Get(),TEXT("FluxMech"))){
        K=Traffic.Pending-5;
        Traffic.Pending=0;
    }
#endif
    const bool Forced=Valid(K);
    const int Stage=F.P->Wave;
    const int Round=Swarm?F.Swarm.Clock.Surge:F.Opening.Siege.Round;
    if(!Forced){
        if(!Combat::Safe(F,B,Override))return false;
        FSeat Seat;
        Seat.Stage=Stage;Seat.Journey=F.P->JourneyId;Seat.Round=Round;
        Seat.Seed=uint32(F.Seed);Seat.Ordinal=++Traffic.MechEligible;
        Seat.Current=Traffic.MechLast;Seat.Spawned=Traffic.MechReleased;
        int Special=0;
        for(const auto& Other:F.Bots){
            if(Other.Maneuver.Custom())++Special;
            if(Other.Maneuver.MachineRig){
                ++Seat.Active;
                Seat.Occupied|=1u<<Other.Maneuver.MachineRig->Kind;
            }
        }
        Seat.Safe=Special<Seats+1;
        K=Pick(Seat);
        if(!Valid(K))return false;
    }
    const auto Key=LineMotion::Ticket(F.Seed,Stage,Round,Traffic.Spawned,B.Type+57);
    const int Paint=int((Key>>6)%4u);
    const float Size=(B.Variant?1.06f:1.f)*(K==Grave?.94f:K==Rasp?1.05f:K==Headsman?.96f:1.f);
    const float Scale=FMath::Clamp(Size*LineMotion::Scale(LineMotion::Size(Key)),.77f,1.53f);
    if(!Forced&&!Fits(F,K,Scale,B.Pos))return false;
    const double Range=FVector::DistSquared(B.Pos,F.GetActorLocation());
    const bool Far=Range>(F.OutputCab.Applied.Compact?1500.*1500.:1930.*1930.);
    if(!Bind(F,B,K,Paint,Far))return false;
    auto& U=B.Maneuver;
    U.Kind=static_cast<FluxLife::EKind>(K+5);U.Far=Far;U.Enabled=true;U.Paint=Paint;U.Ticket=Key;
    ++Traffic.MechReleased;Traffic.MechLast=K;Traffic.Variety|=1<<(K+5);
    B.Pack.Natural=false;
    B.Scale=Size;
    B.HP=B.Max=B.Max*Spec(K).HP/OldHealth*Reinforce(Stage);
    U.Altitude=B.Lift=Spec(K).Altitude;
    B.Attack=FMath::Max(B.Attack,1.5f);
    return true;
}
void Sound(AField& F,const FHostile& B,ECue Cue)
{
    if(!B.Maneuver.MachineRig||FVector::DistSquared(F.GetActorLocation(),B.Pos)>4850.*4850.)return;
    const int K=B.Maneuver.MachineRig->Kind;
    const int Id=Sound(K,int(Cue));
    if(Id<0)return;
    const float Volume[]={.28f,.43f,.45f,.52f,.43f,.36f};
    FluxWorldSound(F.GetWorld(),Id,Cue==Release?Muzzle(B):Body(B),
        Cue==Arrival&&B.Maneuver.Rear?.42f:Volume[int(Cue)],4900.f);
}
void Think(AField& F,FHostile& B,float Dt)
{
    auto& U=B.Maneuver;
    auto& R=*U.MachineRig;
    const int K=R.Kind;
    U.Shot=FMath::Max(0.f,U.Shot-Dt/(Heavy(K)?.43f:.29f));
    U.Scan-=Dt;
    R.Exposed=FMath::Max(0.f,R.Exposed-Dt);U.HoldOpen=R.Exposed;
    if(!U.Shown&&U.Elapsed>.09f&&F.Ready&&!F.Dead){
        U.Shown=true;Sound(F,B,Arrival);
    }
    if(R.Lock.Armed){
        if(B.Wind<=0||F.Dead||F.Clear||B.HP<=0)Combat::Cancel(B,.48f);
        else if((B.Stun>0||B.Disrupt>0)&&R.Lock.Interrupt(false,true))Combat::Sever(F,B);
    }
    if(U.Busy()||F.Dead||F.Clear)return;
    if(U.Scan<=0&&(Air(K)||K==Headsman)){
        U.Scan=.115f;
        const auto Axis=(F.GetActorLocation()-B.Pos).GetSafeNormal2D();
        const float Clearance=FMath::Min(Headroom(F,B,B.Pos),Headroom(F,B,B.Pos+Axis*106.));
        R.Tight=Clearance<341.f*B.Scale||B.Door.Narrowing;
        U.Limit=FMath::Max(0.f,Clearance-Spec(K).High*B.Scale-12.f);
    }
    if(Air(K)){
        const float Tip=B.Wind>0?LineMotion::Ease(1.f-B.Wind/B.WindMax):0.f;
        const float Speed=K==Wing?2.39f:1.61f;
        const float Cycle=FMath::Sin(U.Elapsed*Speed+U.Style*1.77f);
        const float Swing=F.Tune[6]<.5f?0.f:(K==Wing?36.f:24.f)*Cycle;
        const float Press=FMath::Clamp(float(FVector::Dist2D(F.GetActorLocation(),B.Pos)-650.)/1170.f,0.f,1.f);
        const float Want=Spec(K).Altitude+Swing+Press*23.f+U.Shot*32.f-Tip*(K==Wing?62.f:18.f);
        const float Low=(K==Wing?52.f:29.f)*B.Scale;
        const float Target=Combat::Stopped(F,B)?Low:FMath::Max(Low,Want);
        U.Altitude=FMath::FInterpTo(U.Altitude,FMath::Min(Target,U.Limit),Dt,6.5f);
        B.Lift=FMath::Min(U.Altitude,U.Limit);
    }
}
void Follow(const AField& F,const FHostile& B,bool Pursuing,FVector& Heading,float& Rate)
{
    const auto& U=B.Maneuver;
    const int K=U.MachineRig->Kind;
    if(U.Recovery>0||B.Blocked>.24f||B.Door.Narrowing||Heading.IsNearlyZero())return;
    const auto Gap=F.GetActorLocation()-B.Pos;
    const auto Ahead=Gap.GetSafeNormal2D();
    const auto Side=(FVector::UpVector^Ahead)*U.Direction;
    const float D=float(Gap.Size2D());
    const double Pulse=FMath::Sin(U.Elapsed*(K==Rasp?4.4f:1.73f)+U.Style);
    if(Pursuing&&D>580.f){
        const auto Weave=Heading+Side*(K==Rasp?.47*Pulse:K==Wing?.53:K==Sun?.36:K==Headsman?.16:.11);
        if(F.Nav.Walkable(B.Pos+Weave.GetSafeNormal2D()*116.))Heading=Weave;
    }else if(K==Rasp||K==Headsman){
        if(D<128.f)Rate*=.12f;
        else if(!Pursuing){Heading=Ahead+Side*(K==Rasp?.46*Pulse:.18);Rate*=K==Rasp?.71f:.65f;}
    }else if(!Pursuing){
        const float Range=K==Grave?1420.f:K==Wing?1060.f:740.f;
        const auto Strafe=Ahead*FMath::Clamp((D-Range)/422.f,-.78f,.93f)+Side*(.79+.21*Pulse);
        if(F.Nav.Walkable(B.Pos+Strafe.GetSafeNormal2D()*119.)){
            Heading=Strafe;
            Rate=K==Grave?.34f:K==Wing?.96f:.63f;
        }
    }
}

void Tell(AField& F,FHostile& B)
{
    auto& U=B.Maneuver;
    auto& R=*U.MachineRig;
    const int K=R.Kind;
    const auto A=Move(K,B.Pattern);
    U.Contact=false;B.Discharges=0;
    B.Wind=B.WindMax=A.Wind;
    R.Center=B.Pos;
    R.Direction=(B.Lock-B.Pos).GetSafeNormal2D();
    if(R.Direction.IsNearlyZero())R.Direction=FRotator(0,B.Turn,0).Vector();
    const auto Side=FVector::UpVector^R.Direction;
    if(K==Rasp){
        const float D=FMath::Clamp(float(FVector::Dist2D(B.Pos,B.Lock))-92.f,0.f,Spec(K).Reach);
        B.Lock=F.Nav.OnFloor(B.Pos+R.Direction*D);
    }else if(K==Headsman){
        const float D=FMath::Clamp(float(FVector::Dist2D(B.Pos,B.Lock)),24.f,Spec(K).Reach);
        B.Lock=B.Pos+R.Direction*D+FVector(0,0,88);
    }else if(K==Grave&&!F.Nav.Walkable(F.Nav.OnFloor(B.Lock))){
        B.Lock=F.GetActorLocation();
    }
    R.Origin=Combat::Gun(B,K,0);
    R.Lock.Begin(K,B.Pattern,~0u);
    for(int I=0;I<A.Lanes;++I){
        const auto Offset=Aim(K,B.Pattern,I);
        const auto Target=B.Lock+R.Direction*Offset.Along+Side*Offset.Across;
        R.AimPoint[I]=(K==Grave||K==Rasp)?F.Nav.OnFloor(Target)+FVector(0,0,44):Target;
        R.Launch[I]=Combat::Gun(B,K,I);
        if(K==Sun)R.Launch[I]+=Side*(.18*Offset.Across);
    }
    R.Lock.Cull(Combat::Visible(F,B));
    Sound(F,B,Ultimate(B.Pattern)?Super:Prime);
    AimLine(F,B,B.WindMax+.15f);
}
void AimLine(AField& F,FHostile& B,float Before)
{
    auto& R=*B.Maneuver.MachineRig;
    if(B.Wind<=0||!R.Lock.Armed||Combat::Stopped(F,B))return;
    if(Before<=B.WindMax&&int(Before*7)==int(B.Wind*7))return;
    // Cull only. A blind that has closed since the tell cannot reveal a
    // previously hidden line or allow that line to fire after re-opening.
    R.Lock.Cull(Combat::Visible(F,B));
    const int K=R.Kind;
    const auto A=Move(K,R.Lock.Pattern);
    const float T=LineMotion::Saturate(1.f-B.Wind/B.WindMax);
    const bool Big=Ultimate(R.Lock.Pattern);
    const int Hue=K==Wing?1:0;
    const auto Side=FVector::UpVector^R.Direction;
    const bool Vivid=Combat::FX(F,B);
    for(int I=0;I<A.Lanes;++I){
        if(!R.Lock.Has(I))continue;
        const auto Pin=R.AimPoint[I];
        if(K==Headsman){
            Combat::Sector(F,B,A,.163f,false);
        }else if(K==Rasp&&I==0){
            const auto From=R.Center+FVector(0,0,11);
            const auto To=Pin-FVector(0,0,33);
            for(int S:{-1,1}){
                F.TraceLight(From+Side*(S*33.),To+Side*(S*33.),0,1.79f,.175f);
                F.TraceLight(To,To-R.Direction*68.+Side*(S*58.),0,2.82f,.175f);
            }
        }else if(K==Grave||K==Rasp){
            const auto At=Pin-FVector(0,0,32);
            const float Outer=K==Rasp?118.f:A.Width;
            for(int J=0;J<6;++J){
                const auto D=R.Direction.RotateAngleAxis(J*60.,FVector::UpVector)*Outer;
                F.TraceLight(At+D,At+D.RotateAngleAxis(52.,FVector::UpVector),0,2.05f,.17f);
            }
            F.TraceLight(At,At+FVector(0,0,24.+48.*T),0,3.7f,.175f);
        }else{
            const auto From=K==Sun?R.Launch[I]:Muzzle(B,I&1);
            F.TraceLight(From,Pin,Hue,(Big?1.85f:1.29f)+1.42f*T,.166f);
            if(K==Sun){
                F.TraceLight(Lens(B),From,0,2.1f,.17f);
                for(int S:{-1,1})F.TraceLight(Pin+Side*(S*A.Width),
                    Pin+Side*(S*A.Width)-R.Direction*112.,0,1.83f,.17f);
            }
        }
    }
    if(Vivid&&R.Lock.Active){
        const auto At=K==Sun?Lens(B):Muzzle(B);
        F.Flare(At,K==Wing?FLinearColor(.16f,1.13f,1.88f):FLinearColor(1.97f,.34f,.07f),
            18.f+T*(Big?42.f:23.f),.138f,1,1.34f);
        if(Big)F.Pyro.Arc(F,Lens(B),At,.54f,true);
    }
}
void Attack(AField& F,FHostile& B)
{
    auto& U=B.Maneuver;
    auto& R=*U.MachineRig;
    const int K=R.Kind;
    const auto A=Move(K,R.Lock.Pattern);
    if(!R.Lock.Armed||R.Lock.Released)return;
    const unsigned Open=R.Lock.Spend(Combat::Visible(F,B),!Combat::Stopped(F,B));
    if(!Open){
        ++R.Denied;
        Combat::Cancel(B,.81f);
        return;
    }
    ++R.Releases;++B.Pattern;
    B.Wind=B.Readiness=0;B.Attack=A.Rest;B.RearTell=false;
    B.Strike=.34f;U.Shot=1.f;
    Sound(F,B,Release);
    if(K==Rasp){
        for(int I=1;I<A.Lanes;++I)
            if(Open&(1u<<I))Combat::Ring(F,B,I,118.f,11.f,.83f);
        if(!(Open&1u))return;
        const auto At=F.Nav.OnFloor(R.AimPoint[0]);
        const float D=float(FVector::Dist2D(B.Pos,At));
        if(D<17.f){Combat::Bite(F,B,true);return;}
        if(D>Spec(K).Reach+99.f||!FluxContact::GroundPath(&F,B.Pos,At))return;
        U.Move=FluxLife::EMove::Bound;U.Goal=At;U.From=B.Pos;
        U.Run=U.Delay=U.Apex=0;U.Timer=FMath::Max(.19f,D/1190.f);
        B.Dash=U.Timer;B.Attack+=U.Timer;
        ++F.EnemyMotion.Bounds;
        return;
    }
    bool Touch=false;
    for(int I=0;I<A.Lanes;++I)if(Open&(1u<<I)){
        if(K==Grave)Combat::Ring(F,B,I,A.Width,A.Power,.84f+.062f*I);
        else if(K==Wing)Combat::Dart(F,B,I,A.Power);
        else if(K==Sun)Touch|=Combat::Beam(F,B,I,A);
        else Combat::Sword(F,B,A);
    }
    if(Touch)F.TakeHit(A.Power,false,{ImpactCue::EKind::Beam,B.Pos-F.GetActorLocation()});
    U.Direction=-U.Direction;
    U.Recovery=Ultimate(R.Lock.Pattern)?.39f:.23f;
    if(Combat::FX(F,B)){
        const auto At=K==Sun?Lens(B):Muzzle(B);
        F.Burst(At,5,Air(K));
        if(K==Grave)F.Pyro.Fire(F,At,46,FVector::UpVector,false);
    }
}
bool Charge(AField& F,FHostile& B,float Dt)
{
    auto& U=B.Maneuver;
    const auto& R=*U.MachineRig;
    U.Run+=Dt;
    const float T=LineMotion::Saturate(U.Run/FMath::Max(.01f,U.Timer));
    const auto Goal=F.Nav.OnFloor(FMath::Lerp(U.From,U.Goal,T));
    const auto Delta=Goal-B.Pos;
    const bool Stop=Combat::Stopped(F,B)||Delta.Size2D()>Dt*1240.+19.||
        FMath::Abs(Delta.Z)>29.||!FluxContact::GroundPath(&F,B.Pos,Goal)||
        !Step(F,B,Delta,false).Equals(Delta,.01);
    B.Dash=FMath::Max(0.f,U.Timer-U.Run);
    if(Stop){Combat::Bite(F,B,false);return true;}
    // Sweep the live player capsule, including on a long frame. Never
    // advance through the player or warp back after a shove or a stun.
    const auto Z=FVector(0,0,53*B.Scale);
    const auto Here=F.GetActorLocation();
    const auto Tip=R.Direction*53.;
    const bool Near=PlayerContact(F,B.Pos+Tip+Z,Goal+Tip+Z,48.f);
    if(Near||FVector::Dist2D(Goal,Here)<93.){
        const auto Closest=FMath::ClosestPointOnSegment(Here,B.Pos,Goal);
        const double D=FVector::Dist2D(B.Pos,Closest)-93.;
        if(D>0.)B.Pos=F.Nav.OnFloor(B.Pos+Delta.GetSafeNormal2D()*D);
        Combat::Bite(F,B,true);
        return true;
    }
    B.Pos=Goal;
    if(T>=1.f)Combat::Bite(F,B,true);
    return true;
}
void Flight(AField& F,FHostile& B,float Dt,float Speed)
{
    if(!IsValid(B.Actor))return;
    auto& U=B.Maneuver;
    const auto& R=*U.MachineRig;
    const int K=R.Kind;
    const auto Target=B.Wind>0&&R.Lock.Armed?R.AimPoint[0]:F.GetActorLocation();
    const auto Direction=(Target-Body(B)).Rotation();
    const float Yaw=U.Busy()||B.Wind>0?float(R.Direction.Rotation().Yaw):float(Direction.Yaw);
    B.Turn=FMath::FixedTurn(B.Turn,Yaw,Dt*(Heavy(K)?242.f:361.f));
    B.Actor->SetActorLocationAndRotation(B.At(85),FRotator(0,B.Turn,0));
    B.Stride=FMath::FInterpTo(B.Stride,FMath::Clamp(Speed/Spec(K).Speed,0.f,1.f),Dt,14);
    B.Phase=FMath::Fmod(B.Phase+Dt*Speed*(2.f*PI)/(Spec(K).Step*B.Scale),2.f*PI);
    U.Bank=FMath::FInterpTo(U.Bank,B.Strafe,Dt,8.f);
    FTrack T;
    T.Age=U.Elapsed;T.Pace=B.Stride;T.Step=B.Phase;T.Lean=U.Bank;
    T.Sight=FMath::Clamp(float(Direction.Pitch),-37.f,37.f);
    T.Super=Ultimate(R.Lock.Pattern);T.Quiet=F.Tune[6]<.5f;
    T.Wind=B.Wind>0?LineMotion::Ease((1.f-B.Wind/B.WindMax)*1.19f):0.;
    T.Shot=LineMotion::Ease(U.Shot);
    if(K==Headsman&&B.Wind>0&&B.Wind<.11f){
        T.Shot=LineMotion::Ease(1.f-B.Wind/.11f);
        T.Wind*=1.-T.Shot;
    }
    T.Charge=U.Busy()?1.:0.;
    T.Hurt=LineMotion::Saturate(B.Flash/.13f);
    T.Stun=LineMotion::Saturate(FMath::Max(B.Stun,B.Disrupt)*2.f);
    T.Open=LineMotion::Saturate(R.Exposed*2.f);
    U.Fold=FMath::FInterpTo(U.Fold,R.Tight?1.f:0.f,Dt,8.f);
    T.Tight=U.Fold;
    Pose(F,B,T);
}
float Hit(AField& F,FHostile& B,float Amount,bool Critical)
{
    auto& R=*B.Maneuver.MachineRig;
    if(Amount>0&&B.Wind>0&&R.Lock.Armed){
        const bool Break=R.Lock.Interrupt(Critical,B.Stun>0||B.Disrupt>0);
        B.Discharges=R.Lock.Hits;
        if(Break)Combat::Sever(F,B);
    }
    return Amount*(R.Exposed>0?1.21f:Critical?1.11f:Heavy(R.Kind)?.91f:1.f);
}
}

