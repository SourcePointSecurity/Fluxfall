#include "LifelinePrivate.h"
#include "Field.h"
#include "AudioFX.h"
#include "FarSound.h"
#include "Hero.h"
#include "Tactics.h"
#include "Camera/CameraComponent.h"
#include "Misc/CommandLine.h"
#include "Engine/World.h"
#include "Components/StaticMeshComponent.h"

namespace LifelineOps
{
bool EasedStances()
{
#if !UE_BUILD_SHIPPING
    static const bool Enabled=!FParse::Param(FCommandLine::Get(),TEXT("ClassicLifelineStance"));
    return Enabled;
#else
    return true;
#endif
}
static bool CrossesSight(const AField& F,const FMember& Ally)
{
    const FVector Sight=F.GetControlRotation().Vector();
    const double Level=Sight.Size2D();
    if(Level<.12)return false;
    const auto Forward=Sight.GetSafeNormal2D();
    const auto Side=FVector::CrossProduct(FVector::UpVector,Forward);
    const auto From=Ally.Feet-F.Eye->GetComponentLocation();
    const double Ahead=From|Forward;
    return FCrewStance::Crosses(Ahead,From|Side,(Ally.Velocity-F.GetVelocity())|Side,
        Ahead*Sight.Z/Level-From.Z);
}
FLinearColor Tint(int32 Role)
{
    return Role==0?FLinearColor(.19f,1.f,.68f):
           Role==1?FLinearColor(1.f,.65f,.21f):FLinearColor(.43f,.78f,1.f);
}
const TCHAR* Specialty(int32 Index)
{
    return Index==0?TEXT("MEDIC"):Index==1?TEXT("BREACH"):TEXT("SCOUT");
}

// Ordinary hostiles can choose an operator in place of firing at the player.
// Take ownership only for a committed attack. The game's ordinary movement,
// blockers, stun timers and boss mechanics continue to run everywhere else.
bool FRun::Engage(AField& F,FHostile& B,float Dt)
{
    if(!Manifest.Running()||!F.Ready)return false;
    if(Patrol.Grade&&Patrol.Rushing(B.Actor)&&BoardRush(F,B,Dt))return true;
    const int32 Intent=Threats.IndexOfByPredicate([&](const FThreat& T){return T.Shooter.Get()==B.Actor;});
    if(B.Type<0||B.Type>=int32(UE_ARRAY_COUNT(FluxTactics::Profiles)))return false;
    const auto Profile=FluxTactics::Profiles[B.Type];
    const bool Melee=Profile.Role==FluxTactics::ERole::Brawler||Profile.Role==FluxTactics::ERole::Lancer;
    if(Intent!=INDEX_NONE)
    {
        const auto Cast=Threats[Intent];
        auto& Peer=Team[Cast.Who];
        const FVector Origin=Wildhunt::Aim(B);
        if(!Peer.Up()||B.Stun>0||B.Wind<=0)
        {
            Threats.RemoveAtSwap(Intent);
            B.Wind=B.Readiness=0;B.Attack=FMath::Max(.48f,B.Attack);
            return false;
        }
        const float Before=B.Wind;
        B.Wind-=Dt;
        if(B.Wind>.24f)B.Lock=Peer.Eye();
        if(B.Wind<=0)
        {
            const bool Connected=Melee?Close(F,B.Pos,Peer.Feet,320.):
                FVector::DistSquared(B.Lock,Peer.Eye())<158.*158.&&Clear(F,Origin,Peer.Eye());
            F.TraceLight(Origin,Connected?Peer.Eye():B.Lock,0,Melee?6.f:3.f,.115f);
            if(!Melee)FluxWorldSound(F.GetWorld(),14,Origin,.36f,2600.f);
            if(Connected)
            {
                const float Hit=(Melee?21.f:14.f)*(1.f+Route.Pressure*.09f);
                Stagger(F,Cast.Who,Hit,Origin);
            }
            B.Strike=.37f;B.Wind=B.Readiness=0;
            B.Attack=Melee?1.18f:1.56f;
            ++B.Pattern;
            Threats.RemoveAtSwap(Intent);
        }
        else if(Before==B.WindMax||(Before>.22f&&B.Wind<=.22f))
            F.TraceLight(Origin,B.Lock,2,1.05f,.16f);
        F.Anim(B,Dt,0);
        return true;
    }
    if(Threats.Num()>=3||B.Attack>0||B.Wind>0||B.Stun>0||B.Dash>0||B.Strike>0||
       B.Boss()||B.Pursuit.Kind||B.Maneuver.Custom()||B.Maneuver.Busy()||B.Maneuver.Grace>0||
       B.Patrol.Kind||B.Court.Kind||B.Caravan.Kind||B.Giant||B.Shell||B.Chorus||B.Maneuver.Standard||
       B.Type==10||B.Type==15||B.Type>20||B.Door.Narrowing||F.Orders.Slot(B)>=0)return false;
    const auto Origin=Wildhunt::Aim(B);
    int32 Preferred=INDEX_NONE;
    const double Human=FVector::Dist2D(F.GetActorLocation(),B.Pos);
    const double Pull=Recovery>0?10000.:Human-65.;
    double Score=Pull;
    for(int32 I=0;I<Wing;++I)
    {
        const auto& A=Team[I];
        if(!A.Up()||A.Grace>0)continue;
        const double Dist=FVector::Dist2D(B.Pos,A.Feet);
        if(Dist>(Melee?255.:FMath::Min(1720.f,Profile.Reach)))continue;
        const double Weight=Dist-(I==1?205.:0.)-(A.Supporting?95.:0.)-
            (Recovery<=0&&OrderAt(I)==EOrder::Cover?345.:0.);
        if(Weight>=Score||!Clear(F,Origin,A.Eye()))continue;
        if(Melee&&!Close(F,B.Pos,A.Feet,260.))continue;
        Preferred=I;Score=Weight;
    }
    if(Preferred<0)return false;
    B.Wind=B.WindMax=Melee?.48f:.74f;
    B.Readiness=0;B.Lock=Team[Preferred].Eye();
    Threats.Add(FThreat{B.Actor,Preferred,B.Lock});
    F.TraceLight(Origin,B.Lock,2,1.25f,.15f);
    F.Anim(B,Dt,0);
    return true;
}

void FRun::Stagger(AField& F,int32 Index,float Power,FVector From)
{
    auto& A=Team[Index];
    if(!A.Up()||A.Grace>0||Power<=0)return;
    const double Toward=FVector::DotProduct(A.Facing.Vector(),(From-A.Eye()).GetSafeNormal());
    if(Index==1&&Toward>.45)Power*=.72f;
    if(OrderAt(Index)==EOrder::Cover)Power*=Road::Veteran(Wave)>=3?.69f:.85f;
    A.HP=FMath::Max(0.f,A.HP-Power);A.Grace=.24f;A.Hurt=1.f;++Hits;
    F.Burst(A.Eye(),4);
    if(A.Up())return;
    A.ReleaseOrder();A.Report=0;
    A.Bleed=Road::Veteran(Wave)>=11?35.f:25.f;A.Help=0;A.Patched=false;A.Foe.Reset();A.Supporting=false;A.Velocity=FVector::ZeroVector;
    Say(FString::Printf(TEXT("%s down    /    Cover the rescue"),Crew::Name(A.Hero)));
}

static bool Shot(const AField& F,const FMember& A,const FHostile& B,double Distance)
{
    return B.HP>0&&!B.Cloaked&&FVector::DistSquared2D(B.Pos,A.Feet)<Distance*Distance&&
        Clear(F,A.Eye(),Wildhunt::Aim(B));
}
bool FRun::ThreatensPatient(const AField& F,const FHostile& B)const
{
    for(int I=0;I<=Wing;++I)
    {
        const int Patient=Rescue.To[I];
        if(Patient<0)continue;
        const FVector At=Patient==Wing?F.GetActorLocation():Team[Patient].Feet;
        if(FVector::DistSquared2D(At,B.Pos)<535.*535.)return true;
        for(const auto& ShotAt:Threats)
            if(ShotAt.Who==I&&ShotAt.Shooter.Get()==B.Actor)return true;
    }
    return false;
}
int32 FRun::Select(const AField& F,int32 Index)const
{
    const auto& A=Team[Index];
    int32 Best=INDEX_NONE;
    double Highest=-1.e10;
    for(int32 J=0;J<F.Bots.Num();++J)
    {
        const auto& B=F.Bots[J];
        if(!Shot(F,A,B,ReachFor(Index)))continue;
        // The scout hunts long range discharges. The breacher screens rushes.
        // The medic protects wounded squadmates. All three respect marked fire.
        double Score=-FVector::Dist2D(A.Feet,B.Pos);
        if(A.Foe.Get()==B.Actor)Score+=340.;
        if(Priority(Index).Get()==B.Actor)Score+=30000.;
        if(Patrol.Grade)
        {
            if(Patrol.Feeds(B.Actor))Score+=Index==2?12500.:Index==1?6500.:2100.;
            if(Patrol.Rushing(B.Actor))Score+=Index==1?13400.:Index==2?8100.:3200.;
            // The medic protects the aid lane. A scout opens intact
            // conductors, while the breacher intercepts the nearest rush.
            if(Index==0&&ThreatensPatient(F,B))Score+=3200.;
        }
        if(Quarry.Get()==B.Actor)Score+=1400.;
        Score+=EscortPriority(Index,Tender.Paused&&Tender.Blocker.Get()==B.Actor,
            Tender.Patrol.Get()==B.Actor,Intruder.Get()==B.Actor);
        if(Index==0&&B.Wind>0)Score+=780.;
        if(Index==1&&(B.Dash>0||FVector::Dist2D(B.Pos,F.GetActorLocation())<550.))Score+=1600.;
        if(Index==2)Score+=(B.Boss()?2300.:0.)+(B.Type==10?1700.:0.)+(B.Wind>0?1300.:0.);
        if(AtLift())
        {
            const bool Inside=Close(F,B.Pos,Site[Pad],Block);
            Score+=LiftPriority(Index,Inside,ThreatensPatient(F,B),B.Wind>0||B.Dash>0,B.Armor>0);
            if(Index==2&&B.Marked>0&&B.Armor<=0&&!Inside)Score-=850.;
        }
        else
        {
            if(Manifest.Stage==EStage::Lift&&FVector::DistSquared2D(B.Pos,Site[Pad])<560.*560.)Score+=3800.;
            const bool Emergency=ThreatensPatient(F,B);
            if(Emergency||A.Posture==EPosture::Screen||A.Posture==EPosture::Watch||A.Posture==EPosture::Guard)
                Score+=Protect(Index,Emergency,FVector::DistSquared2D(B.Pos,F.GetActorLocation())<735.*735.,
                    B.Wind>0||B.Dash>0,B.Armor>0);
        }
        if(OrderAt(Index)==EOrder::Cover)Score-=FVector::Dist2D(F.GetActorLocation(),B.Pos)*.66;
        for(const auto& Other:Team)if(&Other!=&A&&Other.Foe.Get()==B.Actor&&!B.Boss())Score-=420.;
        if(Score>Highest){Best=J;Highest=Score;}
    }
    return Best;
}

void FRun::Shoot(AField& F,int32 Index,int32 TargetIndex)
{
    auto& A=Team[Index];
    if(!F.Bots.IsValidIndex(TargetIndex)||A.Cadence>0||A.Reload>0||A.Cast>.5f)return;
    auto& B=F.Bots[TargetIndex];
    if(!Shot(F,A,B,ReachFor(Index)))return;
    const FVector To=Wildhunt::Aim(B);
    if(FVector::DotProduct((To-A.Eye()).GetSafeNormal(),A.Facing.Vector())<.86)return;
    FVector Tip=A.Rig.Muzzle();
    if(Tip.ContainsNaN()||FVector::DistSquared(Tip,A.Eye())>215.*215.)Tip=A.Eye();
    if(!Clear(F,Tip,To))
    {
        // The eyes can see over a parapet while the barrel cannot. Let
        // the operator rise for a clear shot. Never fire through cover.
        if(EasedStances())A.CoverPose.Obstructed();
        return;
    }
    A.Cadence=Interval(Index);A.Kick=1.f;++A.Shots;++AlliedFire;
    if(--A.Ammo<=0)A.Reload=Road::Veteran(Wave)>=8?1.19f:1.6f;
    const bool Helping=Patrol.Grade&&(Patrol.Feeds(B.Actor)||Patrol.Rushing(B.Actor)||
        B.Actor==Priority(Index).Get()||B.Actor==Tender.Blocker.Get()||
        (AtLift()&&FVector::DistSquared2D(B.Pos,Site[Pad])<Block*Block)||ThreatensPatient(F,B));
    const float Power=Damage(Index)*CombatScale(Wave)*(1.f+.055f*Rank)*
        PatrolRules::TeamScale(Patrol.Grade,Index,Helping);
    F.TraceLight(Tip,To,Index==1?0:1,Index==2?3.2f:1.63f,.073f);
    FluxWorldSound(F.GetWorld(),Gun(Index),Tip,Index==0?.19f:.26f,2350.f);
    F.Particle(Tip,A.Facing.Vector()*70,FVector(7,3,3),.055f,Index!=1);
    // Squad shots share field XP. A remote teammate's hit must not fake a
    // trigger confirmation or a critical marker on the human's reticle.
    const float WasHit=F.Hit,WasKill=F.ConfirmKill,WasCrit=F.ConfirmCrit;
    const auto Prior=F.P->Kills;
    F.Damage(TargetIndex,Power,false);
    F.Hit=WasHit;F.ConfirmKill=WasKill;F.ConfirmCrit=WasCrit;
    if(F.P->Kills>Prior){++Assists;++A.Kills;}
}
void FRun::Skill(AField& F,int32 Index,int32 TargetIndex)
{
    auto& A=Team[Index];
    if(A.Skill>0||A.Supporting)return;
    if(Index==0)
    {
        int32 Patient=INDEX_NONE;
        float Fraction=.69f;
        const auto Here=F.GetActorLocation();
        if(Recovery<=0&&F.HP>0&&F.HP<F.P->MaxHP()*Fraction&&
           FVector::DistSquared(Here,A.Eye())<1200.*1200.&&Clear(F,A.Eye(),Here))
        {
            Fraction=F.HP/F.P->MaxHP()-.14f;Patient=Wing;
        }
        for(int32 J=0;J<Wing;++J)
        {
            const auto& Peer=Team[J];
            if(Peer.Up()&&Peer.HP/Peer.Max<Fraction&&FVector::DistSquared(Peer.Eye(),A.Eye())<1100.*1100.&&
               (J==Index||Clear(F,A.Eye(),Peer.Eye())))
            {
                Patient=J;Fraction=Peer.HP/Peer.Max;
            }
        }
        if(Patient<0)return;
        const FVector End=Patient==Wing?Here:Team[Patient].Eye();
        if(Patient==Wing)F.HP=FMath::Min(F.P->MaxHP(),F.HP+F.P->MaxHP()*(Rank>=2?.24f:.18f));
        else
        {
            auto& Peer=Team[Patient];
            Peer.HP=FMath::Min(Peer.Max,Peer.HP+Peer.Max*.32f);
        }
        if(Patient!=Index)F.TraceLight(A.Eye(),End,1,4,.28f);
        F.Flare(End,FLinearColor(.14f,2.f,.62f),97,.36f,1,1.4f);
        A.Signal=EOperatorSignal::Heal;A.Healed=Patient;
        A.Skill=Road::Veteran(Wave)>=1?11.f:14.f;
    }
    else
    {
        if(!F.Bots.IsValidIndex(TargetIndex))return;
        auto& B=F.Bots[TargetIndex];
        if(!Shot(F,A,B,ReachFor(Index)))return;
        if(Index==1)
        {
            const double Extent=Patrol.Rushing(B.Actor)?1510.:
                Patrol.Feeds(B.Actor)?1320.:Road::Veteran(Wave)>=10?1030.:765.;
            if(FVector::DistSquared2D(A.Feet,B.Pos)>Extent*Extent)return;
            // Save the interrupt for the ring or a committed attack. A
            // staggered intruder can still be shot while the charge waits.
            const bool Reserve=AtLift()||A.Posture==EPosture::Screen||
                (Guiding()&&!Tender.Leg.Chosen&&OrderAt(Index)==EOrder::Rally);
            const bool Pinned=Tender.Paused&&Tender.Blocker.Get()==B.Actor;
            if(!InterruptReady(Reserve,Priority(Index).Get()==B.Actor||Patrol.Rushing(B.Actor)||Patrol.Feeds(B.Actor),B.Stun>.19f,
                AtLift()&&Close(F,B.Pos,Site[Pad],Block),Pinned,ThreatensPatient(F,B),
                FVector::DistSquared2D(B.Pos,F.GetActorLocation())<=410.*410.,B.Dash>0||B.Wind>0))return;
            if(!B.Boss()){B.Stun=FMath::Max(B.Stun,1.16f);B.Dash=0;B.Wind=0;}
            else B.Disrupt=FMath::Max(B.Disrupt,1.5f);
            F.Flare(B.At(75),FLinearColor(1.9f,.87f,.09f),135,.38f,1,1.5f);
            A.Signal=B.Boss()?EOperatorSignal::Disrupt:EOperatorSignal::Stun;
            A.Skill=10.f;
            if(Pinned&&!B.Boss())Tender.Check=0;
        }
        else
        {
            // A direct shot from the player still has to reach the opening.
            if((AtLift()||A.Posture==EPosture::Watch)&&B.Marked>1.f&&B.Armor<=0)return;
            A.Signal=B.Armor>0?EOperatorSignal::Expose:EOperatorSignal::Mark;
            B.Marked=FMath::Max(B.Marked,Road::Veteran(Wave)>=5?8.f:5.6f);
            if(B.Armor>0){B.Exposure=FMath::Max(2.6f,B.Exposure);B.Armor=0;}
            F.TraceLight(A.Eye(),Wildhunt::Aim(B),1,3.f,.23f);
            F.Flare(Wildhunt::Aim(B),FLinearColor(.21f,.94f,2.f),84,.28f,1,1.2f);
            A.Skill=11.5f;
        }
    }
    ++A.Skills;A.Cast=1.f;A.Report=1.85f;
}

static bool Straight(const AField& F,FVector From,FVector To)
{
    return F.Nav.Walkable(To)&&FBreadcrumbPath::Straight(F.Nav,From,To);
}
static FVector Shelter(const AField& F,const FMember& A,FVector Destination)
{
    const FVector Up(0,0,109);
    for(const auto& Z:F.Zones)
    {
        if(Z.Wave||Z.Spent||Z.Life>1.25f||Z.Life<=0||FMath::Abs(Z.Pos.Z-A.Feet.Z)>160.)continue;
        const FVector Gap=A.Feet-Z.Pos;
        if(Gap.SizeSquared2D()>FMath::Square(double(Z.Radius)+55.))continue;
        const FVector Away=Gap.IsNearlyZero()?FVector::ForwardVector:Gap.GetSafeNormal2D();
        for(int I:{0,54,-54,108,-108})
        {
            const auto At=F.Nav.OnFloor(Z.Pos+FRotator(0,I,0).RotateVector(Away)*(Z.Radius+128.));
            if(Straight(F,A.Feet,At)&&Clear(F,A.Feet+Up,At+Up))return At;
        }
    }
    return Destination;
}

FVector FRun::Perimeter(const AField& F,int32 Index)const
{
    const FVector Center=Site[Pad];
    const FVector Across=FVector::CrossProduct(FVector::UpVector,Approach);
    FVector Offset=Index==0?Across*186.-Approach*115.:
        Index==1?Approach*276.+Across*42.:-Across*234.-Approach*162.;
    if(Index==1)
    {
        // Keep the breacher just inside the ring, between an approaching
        // attacker and the people treating casualties. Never chase off-pad.
        const int32 Pick=Find(F,Team[Index].Foe);
        if(Pick>=0)
        {
            const auto& B=F.Bots[Pick];
            const auto Enemy=B.Pos-Center;
            if(Enemy.SizeSquared2D()>105.*105.&&Enemy.SizeSquared2D()<820.*820.&&
               !B.Cloaked&&Clear(F,Team[Index].Eye(),Wildhunt::Aim(B)))
            {
                Offset=Enemy.GetSafeNormal2D()*272.;
                // When an intruder lands on the guard point itself, flank
                // the contact. Use the actual pilot-to-target lane. A quick
                // camera turn must not send the guard across the sights.
                if(Intruder.Get()==B.Actor)
                {
                    const auto Pilot=Floor(F);
                    const auto Lane=(B.Pos-Pilot).GetSafeNormal2D();
                    const auto Side=FVector::CrossProduct(FVector::UpVector,Lane);
                    for(int Turn:{54,-54,76,-76,96,-96})
                    {
                        const auto P=F.Nav.OnFloor(Center+FRotator(0,Turn,0).RotateVector(Offset));
                        if(FMath::Abs((P-Pilot)|Side)<171.||FVector::DistSquared2D(P,B.Pos)<174.*174.||
                           (Tender.Arrived&&FVector::DistSquared2D(P,Tender.Feet)<207.*207.))continue;
                        if(F.Nav.Connected(P)&&Straight(F,Center,P))return P;
                    }
                }
            }
        }
    }
    FVector Fallback=Center;
    bool Found=false;
    for(int Angle:{0,31,-31,64,-64})
    {
        const auto P=F.Nav.OnFloor(Center+FRotator(0,Angle,0).RotateVector(Offset));
        if(!F.Nav.Connected(P)||!Straight(F,Center,P))continue;
        if(!Tender.Arrived||FVector::DistSquared2D(P,Tender.Feet)>=207.*207.)return P;
        if(!Found){Fallback=P;Found=true;}
    }
    return Fallback;
}

void FRun::Move(AField& F,int32 Index,float Dt,int32 Patient)
{
    auto& A=Team[Index];
    const FVector Human=Floor(F);
    const FVector Lead=FRotator(0,F.GetControlRotation().Yaw,0).Vector();
    const FVector Side=FVector::CrossProduct(FVector::UpVector,Lead);
    FVector Destination=Human;
    const bool Supporting=Patient>=0;
    const EOrder Action=OrderAt(Index);
    const bool Guarding=Action==EOrder::Post;
    const bool Dock=Manifest.Stage==EStage::Lift&&FVector::DistSquared2D(Human,Site[Pad])<580.*580.;
    const FVector Travel=F.GetVelocity();
    const bool Sprint=F.PadFeel.Sprinting&&Travel.SizeSquared2D()>465.*465.&&F.Aim<.22f;
    const bool Sightline=F.Aim>.26f||F.Firing||A.Regroup>0;
    const auto Previous=A.Posture;
    A.Posture=Formation(Index,Action,Dock&&AtLift(),Supporting,Sprint,Protecting,A.Regroup>0);
    if(Previous!=A.Posture)A.Think=0;
    if(Supporting)Destination=Patient==Wing?Human:Team[Patient].Feet;
    else
    {
        const bool Hold=Action==EOrder::Cover;
        const bool Posted=Guarding&&A.Personal.Active();
        const FVector Center=Posted?A.Personal.Point:Guarding?Post:Dock?Site[Pad]:Human;
        const double Width=Hold?157.:Guarding||Dock?235.:325.;
        const double Along=Index==0?-154.:Index==1?244.:-250.;
        const double Offset=Index==1?.64:Index==2?-.86:1.;
        // A single guard holds the requested point. Turning the camera
        // should not march that guard in a circle around it.
        Destination=Posted?Center:Center+Lead*Along+Side*(Offset*Width);
        if(!Guarding&&Dock&&AtLift())Destination=Perimeter(F,Index);
        if(!Guarding&&!Dock)
        {
            Destination+=Travel.GetClampedToMaxSize2D(625)*.21;
            if(A.Posture==EPosture::Trail)
            {
                // Form on the direction of travel, not on a fast camera pan.
                const auto Heading=Travel.GetSafeNormal2D();
                const auto WingSide=FVector::CrossProduct(FVector::UpVector,Heading);
                Destination=Human-Heading*(Index==1?142.:Index==0?278.:412.)+WingSide*(Index==1?168.:Index==0?-161.:58.);
            }
            else if(A.Posture==EPosture::Screen)
            {
                // Screen one flank during a reload or rescue. Keep the
                // central sightline available to a recovering operator.
                const int32 Pick=Find(F,A.Foe);
                const double Flank=Pick>=0&&((F.Bots[Pick].Pos-Human)|Side)<0.?-1.:1.;
                Destination=Human+Lead*168.+Side*(Flank*214.);
            }
            else if(A.Posture==EPosture::Watch)Destination=Human-Lead*283.-Side*307.;
            else if(A.Posture==EPosture::Guard)Destination=Human-Lead*172.+Side*173.;
            if(Guiding()&&Action==EOrder::Rally&&!A.Personal.Active()&&Recovery<=0&&
                FVector::DistSquared2D(Tender.Feet,Human)<1850.*1850.)
            {
                if(Index==0)Destination=Tender.Feet+Side*196.;
                if(Index==1&&Tender.Paused)Destination=Tender.Feet-Side*208.;
            }
            if(Index==1&&Action==EOrder::Focus&&Priority(Index).IsValid())
            {
                const int32 Pick=Find(F,Priority(Index));
                if(Pick>=0)Destination=Human+(F.Bots[Pick].Pos-Human).GetSafeNormal2D()*385.+Side*168.;
            }
            if(Manifest.Working()&&Job()==EJob::Beacon&&FVector::DistSquared2D(Human,Site[Manifest.JobIndex()])<450.*450.)
                Destination=Site[Manifest.JobIndex()]+(Destination-Human).GetClampedToMaxSize2D(250.);
        }
        Destination=F.Nav.OnFloor(Destination);
        if(!F.Nav.Connected(Destination))Destination=F.Nav.OnFloor(Center);
        Destination=Shelter(F,A,Destination);
    }
    const double Dist=FVector::Dist2D(A.Feet,Destination);
    const double Toward=FVector::Dist2D(Human,A.Feet);
    FVector Dir=FVector::ZeroVector;
    if(Dist>(Supporting?108.:48.)||FMath::Abs(Destination.Z-A.Feet.Z)>125.)
    {
        if(Straight(F,A.Feet,Destination))Dir=(Destination-A.Feet).GetSafeNormal2D();
        else
        {
            // The shared flood is anchored on the operator. Follow it home,
            // or join the farthest visible leg of a route to a posted point.
            Dir=F.Nav.Direction(A.Feet);
            A.Repath-=Dt;
            if(A.Repath<=0)
            {
                A.Repath=.33f+.05f*Index;
                A.Course.Build(F.Nav,F.Nav.OnFloor(Human),Destination,true);
            }
            for(int32 J=A.Course.Legs.Num()-1;J>0;--J)
            {
                const auto At=A.Course.Legs[J];
                if(FVector::DistSquared2D(At,A.Feet)<55.*55.||!Straight(F,A.Feet,At))continue;
                Dir=(At-A.Feet).GetSafeNormal2D();break;
            }
        }
    }
    if(!Supporting)
    {
        auto Repel=[&](FVector Other,double Gap)
        {
            const auto D=A.Feet-Other;
            const double Length=D.Size2D();
            if(Length>0&&Length<Gap&&FMath::Abs(D.Z)<140.)Dir+=D.GetSafeNormal2D()*(1.45*(1.-Length/Gap));
        };
        Repel(Human,155.);
        if(!Guarding&&Dock&&Tender.Arrived)Repel(Tender.Feet,203.);
        for(int32 I=0;I<Wing;++I)if(I!=Index&&(Team[I].Up()||Team[I].Down()))Repel(Team[I].Feet,130.);
        for(const auto& B:F.Bots)if(!B.Flying())Repel(B.Pos,Index==1?145.:250.);
        if(Sightline&&!Guarding)
        {
            const auto Offset=A.Feet-Human;
            const int Way=ClearLane(Index,Offset|Lead,Offset|Side,Offset.Z,false);
            if(Way)
            {
                const auto At=F.Nav.OnFloor(A.Feet+Side*(Way*114.));
                if((!Dock||FVector::DistSquared2D(At,Site[Pad])<Board*Board)&&Straight(F,A.Feet,At))
                    Dir+=Side*(1.45*Way);
            }
        }
    }
    const double Pace=(Supporting||Toward>1140.)?815.:Toward>630.?708.:518.;
    const FVector Wish=Dir.GetClampedToMaxSize2D(1.)*Pace;
    A.Velocity=FMath::VInterpTo(A.Velocity,Wish,Dt,9.f);
    const FVector Step=(A.Velocity*Dt).GetClampedToMaxSize2D(FMath::Max(18.,Dist));
    FVector Went=FVector::ZeroVector;
    if(!Step.IsNearlyZero())
    {
        for(int32 Angle:{0,35,-35,76,-76})
        {
            const FVector Trial=FRotator(0,Angle,0).RotateVector(Step);
            const FVector NextFeet=F.Nav.OnFloor(A.Feet+Trial);
            if(!Straight(F,A.Feet,NextFeet))continue;
            Went=NextFeet-A.Feet;A.Feet=NextFeet;break;
        }
    }
    A.Distance+=float(Went.Size2D());
    A.Velocity=Dt>0?Went/Dt:FVector::ZeroVector;
    if((Toward>1200.||Supporting)&&Dist>295.&&FVector::DistSquared2D(A.Anchor,A.Feet)<78.*78.)A.Slow+=Dt;
    else{A.Slow=0;A.Anchor=A.Feet;}
    // Exceptional recovery only. A disconnected ally can return behind the
    // camera, never materialise at a remote command or directly on a target.
    if(A.Slow>3.f||(Toward>4250.&&Action!=EOrder::Post))
    {
        for(double Angle:{157.,-157.,126.,-126.,180.})
        {
            const auto Spot=F.Nav.OnFloor(Human+FRotator(0,Angle,0).RotateVector(Lead)*455.);
            if(!F.Nav.Connected(Spot)||FVector::DistSquared2D(Spot,A.Feet)<440.*440.)continue;
            A.Feet=A.Anchor=Spot;A.Slow=0;A.Velocity=FVector::ZeroVector;A.Course.Reset();break;
        }
    }
}

void FRun::Aid(AField& F,int32 Medic,int32 Patient,float Dt)
{
    if(Patient<0||Patient==Medic)return;
    if(Patient==Wing?Recovery<=0:!Team[Patient].Down())return;
    const FVector Start=Medic==Wing?Floor(F):Team[Medic].Feet;
    const FVector End=Patient==Wing?Floor(F):Team[Patient].Feet;
    if(!Close(F,Start,End,212.))return;
    const float Rate=(Medic==0?1.5f:Medic==Wing?1.18f:1.f)*(Road::Veteran(Wave)>=4?1.25f:1.f);
    float& Meter=Patient==Wing?Reviving:Team[Patient].Help;
    Meter+=Dt*Rate;
    if(Medic!=Wing)Team[Medic].Cast=1;
    if(int32(Meter*6)!=int32((Meter-Dt*Rate)*6))F.TraceLight(Start+FVector(0,0,125),End+FVector(0,0,60),1,2.2f,.18f);
    if(Meter<1.9f)return;
    Meter=0;++Saves;
    if(Medic!=Wing){++Team[Medic].Rescues;Team[Medic].Regroup=1.35f;}
    if(Patient==Wing)
    {
        Recovery=0;F.HP=F.P->MaxHP()*.51f;F.Evade=2.1f;F.LastImpact={};F.SinceHit=0;
        Say(FString::Printf(TEXT("%s revived you    /    %d rescues left"),Crew::Name(Team[Medic].Hero),Life));
    }
    else
    {
        auto& Peer=Team[Patient];
        Peer.HP=Peer.Max*.62f;Peer.Bleed=0;Peer.Grace=3.f;Peer.Cadence=.35f;Peer.Regroup=1.35f;
        Peer.CoverPose=FCrewStance{};Peer.CoverPose.Duck=1.f;
#if !UE_BUILD_SHIPPING
        // Another actor can finish the revive after this member's tick.
        // Both poses are still low until the next animation update.
        Peer.OriginalDuck=1.f;
#endif
        Say(FString::Printf(TEXT("%s back in formation"),Crew::Name(Peer.Hero)));
    }
    F.Flare(End+FVector(0,0,47),FLinearColor(.17f,1.9f,.64f),126,.48f,1,1.6f);
    FluxSoundAtGain(F.GetWorld(),Patient==Wing?FarSound::OperatorBack:FarSound::AllyBack,.74f);
}

void FRun::Present(AField& F,int32 Index,float Dt,float Duck,bool ShotReady)
{
    auto& A=Team[Index];
    const bool Down=A.Down();
    const auto Offset=A.Feet-F.GetActorLocation();
    const auto Dist=Offset.SizeSquared2D();
    const double Forward=Dist>975.*975.?(Offset.GetSafeNormal2D()|F.GetControlRotation().Vector()):1.;
    A.PoseDt+=Dt;
    // Refresh the muzzle before every possible shot. A new actor or an
    // ally returning to view renders immediately, even between distant poses.
    if(!ShotReady&&A.Rig.Actor()&&A.PoseDt+.0001f<PosePeriod(Dist,Forward,Down))
    {
#if !UE_BUILD_SHIPPING
        if(Budget)++A.Skipped;
#endif
        return;
    }
#if !UE_BUILD_SHIPPING
    const auto Start=Budget?FPlatformTime::Seconds():0.;
#endif
    A.Rig.Pose(F,A.Hero,Gun(Index),A.Feet,Down?FRotator(-32,A.Facing.Yaw,0):A.Facing,
       Down?FVector::ZeroVector:A.Velocity,A.PoseDt,Duck,Down?0.f:A.Aim,
       !Down&&A.Reload>0?1.f-A.Reload/1.6f:0.f,Down?0.f:A.Kick,Down?0.f:A.Cast,true);
    A.PoseDt=0;
#if !UE_BUILD_SHIPPING
    if(Budget){++A.Poses;A.RigMS+=(FPlatformTime::Seconds()-Start)*1000.;}
#endif
}

void FRun::StepMember(AField& F,int32 Index,float Dt,int32 Patient)
{
    auto& A=Team[Index];
    // A hero can change at the deployment desk or mid-sortie in the armory.
    // Keep one body per identity while retaining this role's health and kit.
    const int32 Expected=Officer(Index,F.P->Hero);
    if(A.Hero!=Expected){A.Rig.Reset();A.Hero=Expected;}
    if(!A.Up())
    {
        if(!A.Down()){A.Rig.Hide();return;}
        A.Bleed-=Dt;
        if(A.Bleed<=0){A.Rig.Hide();return;}
        Present(F,Index,Dt,1.f,false);
        return;
    }
    A.Report=FMath::Max(0.f,A.Report-Dt);
    A.Grace-=Dt;A.Cadence-=Dt;A.Think-=Dt;A.Skill-=Dt;A.Regroup=FMath::Max(0.f,A.Regroup-Dt);
    A.Kick=FMath::Max(0.f,A.Kick-Dt*5.8f);A.Cast=FMath::Max(0.f,A.Cast-Dt*2.1f);A.Hurt-=Dt*2.4f;
    if(A.Reload>0){A.Reload-=Dt;if(A.Reload<=0)A.Ammo=Magazine(Index);}
    A.Supporting=Patient>=0;
    Move(F,Index,Dt,Patient);
    if(A.Think<=0&&!A.Supporting)
    {
        const auto Pick=Select(F,Index);
        A.Foe=Pick>=0?F.Bots[Pick].Actor:nullptr;
        A.Think=(.18f+Index*.035f)*(1.f-.077f*Patrol.Grade);
    }
    const int32 Enemy=A.Supporting?INDEX_NONE:Find(F,A.Foe);
    FRotator Facing=F.GetControlRotation();Facing.Pitch=0;
    if(A.Supporting)Facing=((Patient==Wing?Floor(F):Team[Patient].Feet)-A.Eye()).Rotation();
    else if(Enemy>=0)Facing=(Wildhunt::Aim(F.Bots[Enemy])-A.Eye()).Rotation();
    else if(A.Velocity.SizeSquared2D()>80.*80.)Facing=A.Velocity.Rotation();
    Facing.Pitch=FMath::Clamp(FRotator::NormalizeAxis(Facing.Pitch),-46.,54.);
    A.Facing=FMath::RInterpTo(A.Facing,Facing,Dt,9.7f);
    A.Aim=FMath::FInterpTo(A.Aim,Enemy>=0?1.f:0.f,Dt,10.f);
    const bool Guarding=OrderAt(Index)==EOrder::Post||OrderAt(Index)==EOrder::Cover;
    const double SpeedSq=A.Velocity.SizeSquared2D();
    const float OldPose=(A.Supporting||(Guarding&&SpeedSq<35.*35.))?.76f:0.f;
#if !UE_BUILD_SHIPPING
    A.OriginalDuck=OldPose;
#endif
    if(EasedStances())
    {
        const bool Lower=Recovery<=0&&F.Eye&&!A.Supporting&&(F.Firing||F.Aim>.26f)&&CrossesSight(F,A);
        A.CoverPose.Step(Dt,SpeedSq,Guarding,A.Supporting,Lower);
    }
    else A.CoverPose.Duck=OldPose;
    Present(F,Index,Dt,A.CoverPose.Duck,Enemy>=0&&A.Cadence<=0&&A.Reload<=0&&A.Cast<=.5f);
    if(A.Supporting){Aid(F,Index,Patient,Dt);return;}
    Skill(F,Index,Enemy);
    if(Enemy>=0)Shoot(F,Index,Enemy);
}

void FRun::PlanAid(AField& F)
{
    FRescueGrid Grid;
    const FVector Human=Floor(F);
    Grid.Ready[Wing]=Recovery<=0&&F.HP>0;
    Grid.Left[Wing]=Recovery;
    bool Casualty=Recovery>0;
    for(int I=0;I<Wing;++I)
    {
        Grid.Ready[I]=Team[I].Up();
        if(Team[I].Down()){Grid.Left[I]=Team[I].Bleed;Casualty=true;}
    }
    Protecting=Casualty||Tender.Paused||F.Reload>0||F.HP<F.P->MaxHP()*.54f;
    if(Casualty)
    {
        // Distances rank jobs. Only actual reach and sight allow Aid to
        // advance the timer. Do not choose an unreachable ally from afar.
        Grid.Pressure=Threats.Num()>0;
        if(Recovery>0&&!Grid.Pressure)
            for(const auto& B:F.Bots)
                if(B.HP>0&&!B.Cloaked&&B.Stun<=0&&
                   (Close(F,B.Pos,Human,870.)||(AtLift()&&Close(F,B.Pos,Site[Pad],Block))))
                {Grid.Pressure=true;break;}
        for(int Patient=0;Patient<=Wing;++Patient)
        {
            if(Grid.Left[Patient]<=0)continue;
            const auto At=Patient==Wing?Human:Team[Patient].Feet;
            for(int I=0;I<=Wing;++I)
            {
                if(!Grid.Ready[I])continue;
                const auto Start=I==Wing?Human:Team[I].Feet;
                const auto Dist=FVector::Dist2D(At,Start);
                const bool Touch=Close(F,Start,At,212.);
                Grid.Touch[I][Patient]=Touch;
                if(I==Wing)continue;
                const double Limit=OrderAt(I)==EOrder::Post?790.:AtLift()?1810.:1500.;
                const bool Reachable=Touch||Patient==Wing||(Dist<Limit&&F.Nav.Connected(At));
                const bool NeedsRoute=Reachable&&!Touch&&!Straight(F,Start,At);
                Grid.Travel[I][Patient]=Reachable?float(Dist)+(NeedsRoute?430.f:0.f):-1.f;
            }
        }
    }
    const auto Next=Grid.Assign(Rescue);
    for(int I=0;I<Wing;++I)
    {
        if(Next.To[I]==Rescue.To[I])continue;
        auto& Peer=Team[I];
        Peer.Course.Reset();Peer.Repath=0;Peer.Think=0;Peer.Foe.Reset();
    }
    Rescue=Next;
    Guard=Rescue.Duty(Wing);
}

void FRun::Flight(AField& F,float Dt)
{
    // Use the last swept segment only. UpdateFX has already resolved walls
    // and player impacts, so this never resurrects or duplicates a bolt.
    for(int32 N=F.Bolts.Num()-1;N>=0;--N)
    {
        const auto& Bolt=F.Bolts[N];
        for(int32 I=0;I<Wing;++I)
        {
            const auto& A=Team[I];
            if(!A.Up()||A.Grace>0)continue;
            const FVector Center=A.Feet+FVector(0,0,99);
            const FVector Nearest=FMath::ClosestPointOnSegment(Center,Bolt.Pos-Bolt.Velocity*Dt,Bolt.Pos);
            if(FVector::DistSquared(Nearest,Center)>73.*73.||!Clear(F,Nearest,Center))continue;
            Stagger(F,I,FMath::Clamp(Bolt.Power,6.f,28.f)*(1.f+Route.Pressure*.09f),Nearest);
            F.Recycle(Bolt.Orb);F.Bolts.RemoveAtSwap(N);break;
        }
    }
    if(Recovery>0&&Upright()==0){Manifest.Finish(EEnd::Wipe);return;}
    PlanAid(F);
    if(Rescue.To[Wing]>=0)Aid(F,Wing,Rescue.To[Wing],Dt);
    for(int I=0;I<Wing;++I)
    {
        StepMember(F,I,Dt,Rescue.To[I]);
        auto& A=Team[I];
        if(A.Personal.Advance(Dt,A.Personal.Target.IsValid()))A.ReleaseOrder();
    }
    if(OrderTime>0&&(OrderTime-=Dt)<=0)Order=EOrder::Rally;
    if(MarkTime>0&&(MarkTime-=Dt)<=0){Mark.Reset();if(Order==EOrder::Focus)Order=EOrder::Rally;}
}
}
