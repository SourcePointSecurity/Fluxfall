#include "SupportLine.h"
#include "Field.h"
#include "AudioFX.h"
#include "Camera/CameraComponent.h"
#include "Tactics.h"

namespace FluxContact
{
    bool Path(AField* Field,FVector From,FVector To);
    bool GroundPath(AField* Field,FVector From,FVector To);
    bool ClearStep(const FFluxNav& Nav,FVector From,FVector Delta);
    FHostile* Patient(AField* Field,const FHostile& Medic);
}
namespace SupportPlay
{
static FHostile* Find(AField& F,const TWeakObjectPtr<AActor>& Key)
{
    const AActor* Who=Key.Get();
    if(!Who)return nullptr;
    return F.Bots.FindByPredicate([Who](const FHostile& B){return B.Actor==Who&&B.HP>0;});
}
static FVector Origin(const FHostile& B){return B.At(B.Type>=15?114.f:128.f);}
static bool Sight(AField& F,const FHostile& B)
{
    return FluxContact::Path(&F,Origin(B),F.GetActorLocation());
}
static bool Silenced(const FHostile& B)
{
    return B.HP<=0||B.Stun>0||B.Disrupt>0||B.Cloaked||!IsValid(B.Actor)||B.Actor->IsHidden();
}
static bool Passage(const FHostile& B)
{
    return B.Door.Narrowing||B.Door.Backing||B.Door.Waiting||B.Door.Aiming;
}
static double Room(const AField& F,const FHostile& B,FVector Point)
{
    double Dist=1.e7;
    for(const auto& Other:F.Bots)
        if(Other.Actor!=B.Actor&&Other.HP>0)
            Dist=FMath::Min(Dist,FVector::DistSquared2D(Point,Other.Pos));
    return FMath::Sqrt(Dist);
}
static bool CanStep(AField& F,const FHostile& B,FVector Delta)
{
    // A step is reserved only on the existing walkable floor, with a second
    // physical check at chest height. No flanking around a blind corner.
    return FluxContact::ClearStep(F.Nav,B.Pos,Delta)&&
        FluxContact::Path(&F,B.At(84),B.At(84)+Delta);
}
static bool Visible(AField& F,const FHostile& B)
{
    const auto Eye=F.Eye->GetComponentLocation();
    const auto At=Origin(B);
    return ((At-Eye).GetSafeNormal()|F.GetControlRotation().Vector())>.52&&
        FluxContact::Path(&F,Eye,At)&&Sight(F,B);
}
}

void FSupportLine::Reset(AField& F)
{
    *this=FSupportLine{};
    Enabled=FlankRules::Allowed(F.P->Wave,FParse::Param(FCommandLine::Get(),TEXT("ClassicFlank")),
        F.Practice||F.Proof.Active,F.HasBoss);
}
void FSupportLine::Clear(AField& F,bool Lost)
{
    if(!Pending)return;
    if(Lost)
    {
        ++Aborted;
        if(auto* B=SupportPlay::Find(F,Yield))
        {
            B->Attack=FMath::Max(B->Attack,.84f);
            B->Readiness=0;
            if(!F.Dead&&SupportPlay::Visible(F,*B))
            {
                F.Burst(B->At(109),5,true);
                FluxWorldSound(F.GetWorld(),247,B->At(103),.37f,1910.f);
            }
        }
    }
    else ++Freed;
    Lead.Reset();Yield.Reset();Pending=false;
}
void FSupportLine::Tick(AField& F,float Dt)
{
    using namespace SupportPlay;
    if(!Enabled)return;
    const FVector Here=F.GetActorLocation();
    Working=!F.HasBoss&&!F.Practice&&!F.Proof.Active&&!F.Foundry.Heat.Work()&&
        F.Orders.State.Phase==FieldOrders::EPhase::Rest&&F.HP>0&&!F.Dead&&!F.Clear;
    Pressed=F.SinceHit<.81f;
    Threat=F.Squad.Orb.Active()||F.Squad.Panel.Active();
    bool HeavyBusy=false;
    for(auto& B:F.Bots)
    {
        if(B.Boss())Working=false;
        if((B.Maneuver.Custom()&&(B.Wind>0||B.Maneuver.Busy()))||(Wildhunt::New(B.Type)&&B.Wind>0)||B.Patrol.Telling||B.Patrol.Life>0||((B.Giant||B.Shell||B.Caravan.Kind||B.Court.Kind)&&B.Wind>0))Threat=true;
        if(B.Dash>0||(B.Wind>0&&(FlankRules::Heavy(B.Type)||B.Type==4||B.Type==2||B.Type==8)))HeavyBusy=true;
        if(B.Signals.Forecast&&(B.Wind<=0||B.Stun>0||B.Disrupt>0))
        {
            // Arc combat clears Wind itself. Some other stagger sources
            // freeze it. Both must require a fresh warning on recovery.
            B.Signals.Forecast=false;
            if(B.Stun>0||B.Disrupt>0)
            {
                B.Wind=B.Readiness=0;
                B.Attack=FMath::Max(B.Attack,FMath::Max(B.Stun,B.Disrupt)+FlankRules::Recovery(B.Type));
            }
        }
    }
    Threat|=HeavyBusy;
    if(!Pending)return;
    if(!Working){Lead.Reset();Yield.Reset();Pending=false;return;}
    auto* A=Find(F,Lead);
    auto* B=Find(F,Yield);
    if(FlankRules::Interrupt((A&&Silenced(*A))||(B&&Silenced(*B)),Working,
        A&&B&&!Passage(*A)&&!Passage(*B)&&Sight(F,*A)&&Visible(F,*B)&&F.Bind<=0,A&&B))
    {Clear(F,true);return;}
    if(F.Age>=Until){Clear(F,false);return;}
    const float Gap=float(FVector::Dist2D(Goal,B->Pos));
    if(Gap>24.f)
    {
        Hold=Gap<Spacing-.05f?0.f:Hold+Dt;
        Spacing=Gap;
        if(Hold>=FlankRules::Stall||FVector::Dist2D(Here,B->Pos)<390.)Clear(F,true);
    }
}
bool FSupportLine::Allow(AField& F,const FHostile& B)const
{
    if(B.Maneuver.Custom()||B.Giant||B.Shell)return B.Disrupt<=0;
    if(!Working||!FlankRules::Family(B.Type))return true;
    if(B.Disrupt>0)return false;
    if(Pending&&Yield.Get()==B.Actor)return false;
    return Gate.Accept(F.Age,B.Type,F.Bind>0,Threat||!F.Zones.IsEmpty(),F.SinceHit<.33f);
}

void FSupportLine::Pair(AField& F,FHostile& A)
{
    using namespace SupportPlay;
    if(Pending||F.Age<Probe||Pressed||F.Bind>0||Threat||Passage(A)||A.Signals.Repair||
       F.SinceHit<1.1f||F.HP<F.P->MaxHP()*.44f||!Visible(F,A))return;
    Probe=F.Age+.41f;
    const FVector Here=F.GetActorLocation();
    const FVector Axis=(A.Pos-Here).GetSafeNormal2D();
    const FVector Right=FVector::CrossProduct(FVector::UpVector,Axis);
    const FHostile* Candidate=nullptr;
    double Best=1.e8;
    for(const auto& B:F.Bots)
    {
        if(&B==&A||B.Maneuver.Custom()||B.Patrol.Kind||(B.Giant||B.Shell||B.Caravan.Kind||B.Court.Kind)||!FlankRules::Partner(B.Type)||B.Dash>0||B.Wind>0||B.Strike>.12f||B.Guard>0||
           B.Attack>1.05f||B.EvadeTime>0||Silenced(B)||Passage(B)||F.Orders.Slot(B)>=0)continue;
        const FVector D=B.Pos-Here;
        const double Side=FMath::Abs(D|Right);
        const double Range=D.Size2D();
        if(Side>=355.||Range<460||Range>FluxTactics::Profiles[B.Type].Reach-105.||
           FVector::DistSquared2D(A.Pos,B.Pos)>1100.*1100.||Side>=Best||!Visible(F,B)||
           !FluxContact::Path(&F,Origin(A),Origin(B)))continue;
        if(B.Type==10&&FluxContact::Patient(&F,B))continue;
        Best=Side;Candidate=&B;
    }
    if(!Candidate)return;
    const auto& B=*Candidate;
    const double Old=FVector::Dist2D(B.Pos,Here);
    const double Bias=((B.Pos-Here)|Right)<0?-1.:1.;
    for(double Offset:{172.,-172.,111.,-111.})
    {
        const auto P=F.Nav.OnFloor(B.Pos+Right*(Offset*Bias));
        const auto V=P-Here;
        const double Cone=(P-F.Eye->GetComponentLocation()).GetSafeNormal()|F.GetControlRotation().Vector();
        if(!FlankRules::Post(Best,FMath::Abs(V|Right),Old,V.Size2D(),Cone,Room(F,B,P),P.Z-B.Pos.Z))continue;
        if(!CanStep(F,B,P-B.Pos)||Room(F,B,(B.Pos+P)*.5)<144.||
            !FluxContact::Path(&F,Origin(B)+P-B.Pos,Here))continue;
        Pending=true;Lead=A.Actor;Yield=B.Actor;Goal=P;
        Hold=0;Spacing=float(FVector::Dist2D(B.Pos,P));
        Until=F.Age+FMath::Max(FlankRules::Cycle,A.WindMax+.26f);
        Probe=Until+3.45f;
        ++Links;
        FluxWorldSound(F.GetWorld(),243,Origin(B),.43f,2450.f);
        return;
    }
}

void FSupportLine::Begin(AField& F,FHostile& B)
{
    auto& S=B.Signals;
    S=FFlankAction{};
    if(!Working||!FlankRules::Family(B.Type)||B.OrderWind||B.Maneuver.Custom()||(B.Giant||B.Shell||B.Caravan.Kind||B.Court.Kind))return;
    S.Forecast=true;
    B.Wind=B.WindMax=FMath::Max(B.WindMax,FlankRules::Warning(B.Type));
    // An off-axis threat needs time for a deliberate pad turn. The active
    // player can reorient, but a snare cannot resolve entirely unseen.
    S.Seen=SupportPlay::Visible(F,B);
    if(!S.Seen){B.Wind+=.28f;B.WindMax=B.Wind;}
    int Cue=0;
    if(B.Type==10)
    {
        if(auto* Ally=FluxContact::Patient(&F,B))
        {
            S.Repair=true;S.Patient=Ally->Actor;Cue=244;
        }
    }
    else if(B.Type==18)
    {
        const auto V=F.GetVelocity();
        S.Spacing=V.GetSafeNormal2D()*335.;
        S.Marks=FlankRules::Rings(V.SizeSquared2D()>125.*125.,Pressed);
        Cue=245;
    }
    else if(B.Type==19)Cue=246;
    if(Cue&&F.Age>=Audio)
    {
        FluxWorldSound(F.GetWorld(),Cue,SupportPlay::Origin(B),.54f,2620.f);
        Audio=F.Age+.36f;
    }
    Pair(F,B);
    Gate.Book(F.Age,B.Type,Pressed);
    if(FlankRules::Heavy(B.Type))Threat=true;
    ++Marked;
}
bool FSupportLine::Release(AField& F,FHostile& B)
{
    using namespace SupportPlay;
    auto& S=B.Signals;
    if(!S.Forecast)return true;
    S.Forecast=false;
    const FVector At=Origin(B);
    const FVector Here=F.GetActorLocation();
    auto Fail=[&]()
    {
        ++Denied;
        if(Pending&&Lead.Get()==B.Actor)Clear(F,true);
        B.Attack=FMath::Max(B.Attack,FlankRules::Recovery(B.Type));B.Readiness=0;
        return false;
    };
    if(Silenced(B))return Fail();
    if(S.Repair)
    {
        auto* Ally=Find(F,S.Patient);
        // Commit to the advertised patient. A missed repair never becomes
        // an unannounced shot, or a free heal on a different fighter.
        if(!Ally||Ally->HP>=Ally->Max||FVector::DistSquared2D(Ally->Pos,B.Pos)>1550.*1550.||
            !FluxContact::Path(&F,At,Ally->At(110)))return Fail();
        const FVector End=Ally->At(110);
        Ally->HP=FMath::Min(Ally->Max,Ally->HP+.16f*FMath::Min(350.f,Ally->Max));
        F.Burst(End,7,true);F.TraceLight(At,End,4,4,.17f);
        ++Heals;
    }
    else
    {
        const bool Ground=B.Type==7||B.Type==16;
        if(!Sight(F,B)||!FluxContact::Path(&F,At,B.Lock)||
           (Ground&&!FluxContact::GroundPath(&F,B.Pos,B.Lock)))return Fail();
        if(B.Type==19)
        {
            if((!S.Seen&&!Visible(F,B))||F.Evade>0||F.Bind>0||FVector::DistSquared2D(B.Lock,Here)>=190.*190.||
               !F.Zones.IsEmpty()||F.SinceHit<.33f)return Fail();
            F.TraceLight(At,Here,3,4,.18f);
            F.Bind=1.7f;F.TakeHit(7,false,{ImpactCue::EKind::Beam,At-Here});FluxSound(F.GetWorld(),11);
        }
        else if(B.Type==18)
        {
            // This alternate launch still needs all three normal marks
            // and the sight, silence and release checks above.
            if(B.Ambush){++Released;return true;}
            for(int I=0;I<S.Marks;++I)
            {
                const FVector Point=B.Lock+S.Spacing*I;
                if(!FluxContact::Path(&F,At,Point)||(I&&!F.Nav.Walkable(Point)))break;
                F.Zone(Point,215,16,.91f+I*.21f);++Hazards;
            }
            FluxSound(F.GetWorld(),11);
        }
        else if(B.Type==10)F.Bolt(At,B.Lock,900,8);
        else
        {
            // Sentinel, Scorpion, Harvester and Bastion retain their exact
            // dash, area and bolt mechanics after the final clearance check.
            ++Released;return true;
        }
    }
    B.Attack=FlankRules::Recovery(B.Type);B.Strike=.34f;++B.Pattern;++Released;
    return false;
}
bool FSupportLine::Post(AField& F,const FHostile& B,FVector& Route,float& Rate)
{
    if(!Pending||Yield.Get()!=B.Actor)return false;
    if(SupportPlay::Passage(B)||SupportPlay::Silenced(B)||F.Bind>0)
    {Clear(F,true);return false;}
    const FVector Delta=Goal-B.Pos;
    Route=Delta.GetSafeNormal2D();
    Rate=Delta.SizeSquared2D()<24.*24.?0:FlankRules::Pace(B.Type);
    return true;
}
bool FSupportLine::Safe(AField& F,const FHostile& B,FVector Step)
{
    const FVector P=F.Nav.OnFloor(B.Pos+Step);
    if(Step.IsNearlyZero()||SupportPlay::Room(F,B,P)<131.||
       FMath::Abs(P.Z-B.Pos.Z)>24.||!SupportPlay::CanStep(F,B,P-B.Pos)||
       !FluxContact::Path(&F,SupportPlay::Origin(B)+P-B.Pos,F.GetActorLocation()))
    {
        Clear(F,true);return false;
    }
    ++Steps;return true;
}

void FSupportLine::Draw(AField& F,TFunctionRef<void(FVector,FVector,int,double)> Line)const
{
    if(!Enabled)return;
    const auto Up=FVector::UpVector;
    if(Pending)
    {
        auto* A=SupportPlay::Find(F,Lead);
        auto* B=SupportPlay::Find(F,Yield);
        if(A&&B&&FluxContact::Path(&F,SupportPlay::Origin(*A),SupportPlay::Origin(*B)))
        {
            // Two passing bars, always in the world and depth-tested.
            const auto Start=SupportPlay::Origin(*A),End=SupportPlay::Origin(*B);
            for(int I=0;I<2;++I)
            {
                const double T=FMath::Frac(F.Age*1.4+I*.45);
                Line(FMath::Lerp(Start,End,T),FMath::Lerp(Start,End,FMath::Min(1.,T+.115)),0,2.8);
            }
            const FVector D=(Goal-B->Pos).GetSafeNormal2D();
            const FVector Side=FVector::CrossProduct(Up,D);
            const auto P=B->At(176);
            if(!D.IsNearlyZero())for(int Sign:{-1,1})Line(P+D*16.,P-D*7.+Side*Sign*9.,0,3.);
        }
    }
    int Drawn=0;
    for(const auto& B:F.Bots)
    {
        if(!B.Signals.Forecast||B.Ambush||B.Wind<=0||B.Stun>0||B.Disrupt>0||B.HP<=0)continue;
        const double Progress=1.-B.Wind/B.WindMax;
        const FVector At=SupportPlay::Origin(B);
        if(B.Signals.Repair)
        {
            const auto* A=SupportPlay::Find(F,B.Signals.Patient);
            if(A&&FluxContact::Path(&F,At,A->At(110)))
            {
                for(int I=0;I<4;++I)
                {
                    const double T=(I+FMath::Frac(Progress*3.))*.25;
                    Line(FMath::Lerp(At,A->At(110),T),FMath::Lerp(At,A->At(110),FMath::Min(1.,T+.123)),4,2.8);
                }
                Drawn+=4;
            }
        }
        else if(B.Type==18||B.Type==19||B.Type==7||B.Type==16)
        {
            const bool LineUp=B.Type==18;
            const int Count=LineUp?B.Signals.Marks:1;
            for(int I=0;I<Count;++I)
            {
                const FVector Point=B.Type==7?B.At(80):B.Lock+B.Signals.Spacing*I;
                if(!FluxContact::Path(&F,At,Point)||(I&&!F.Nav.Walkable(Point)))break;
                const FVector P=F.Nav.OnFloor(Point)+Up*13.;
                const double Size=B.Type==7?285:B.Type==16?182:B.Type==19?190:215;
                for(int J=0;J<4;++J)
                {
                    const FVector Edge=FVector::ForwardVector.RotateAngleAxis(J*90.+45.,Up);
                    Line(P+Edge*Size,P+Edge*(Size-38.)+Up*(23.-Progress*17.),B.Type==19?3:0,3.7);
                }
                Drawn+=4;
            }
        }
        if(Drawn>=20)break;
    }
}
