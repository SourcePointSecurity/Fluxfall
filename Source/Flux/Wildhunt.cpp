#include "Wildhunt.h"
#include "Field.h"
#include "ShellBeasts.h"
#include "FieldContacts.h"
#include "ConvoyGiants.h"
#include "Components/CapsuleComponent.h"
#include "Engine/World.h"

namespace Wildhunt
{
FVector Body(const FHostile& B) { return B.Maneuver.Custom()?FluxLife::Body(B):B.At(85); }

namespace Detail
{
FVector Local(const FHostile& B,double X,double Y,double Z)
{
    return Body(B)+FRotator(0,B.Turn,0).RotateVector(FVector(X,Y,Z)*B.Scale);
}
float Charge(const FHostile& B)
{
    const float Duration=Tell(B.Type);
    if (!Duration || B.Wind<=0) return B.Strike>0 ? FMath::Clamp(B.Strike/.34f,0.f,1.f) : 0.f;
    float T=FMath::Clamp((Duration-B.Wind)/(Duration-(B.Type==Sentry?AimFreeze:0.f)),0.f,1.f);
    return T*T*(3-2*T);
}
bool Clear(AField& F,FVector A,FVector B)
{
    return !F.GetWorld()->LineTraceTestByChannel(A,B,ECC_Visibility,FCollisionQueryParams(NAME_None,false,&F));
}
FHostile* Alive(AField& F,const TWeakObjectPtr<AActor>& Handle)
{
    AActor* Actor=Handle.Get();
    if (Actor) for (auto& Other:F.Bots) if (Other.Actor==Actor && Other.HP>0) return &Other;
    return nullptr;
}
}

static int BaseSamples(const FHostile& B){
    if(B.Island)return 8;
    if(B.Shell&&B.Shell->Vow)return SaltVow::Samples;
    if(B.Shell&&B.Shell->Wings)return Glasswing::Samples;
    if(B.Maneuver.Custom())return FluxLife::Samples(B);
    if(B.Giant&&B.Giant->Davit)return WakeEngines::Samples;
    return B.Giant&&B.Giant->Drive.Kind==ConvoyGiants::EKind::Marshal?GlassMarshal::Samples:(B.Giant||B.Shell||B.Pursuit.Kind||B.Moon.Active)?6:B.CrownFight?SummitDuel::Samples(B.Type-SummitDuel::First):B.Mael?Maelstrom::Samples:B.Beacon?TitanBeam::Samples:B.Bloom?Rootwake::Samples:B.Chimes?Carillon::Samples:4;}
int SampleCount(const FHostile& B){
    return BaseSamples(B)+int(B.AstralLens.IsValid());
}
FBodySample Sample(const FHostile& B,int Slot)
{
    if(auto* Lens=B.AstralLens.Get();Lens&&Slot==BaseSamples(B))
        return {Lens->GetComponentLocation(),32.f*float(Lens->GetComponentScale().Z),true};
    if(B.Island)return BrassIsles::Sample(B,Slot);
    if(B.Maneuver.Custom())return FluxLife::Sample(B,Slot);
    if(B.Giant)return ConvoyGiants::Sample(B,Slot);
    if(B.Shell)return ShellBeasts::Sample(B,Slot);
    if(B.Court.Kind&&Slot==3)return {FoldedCourt::Face(B),27.f*B.Scale,true};
    if(B.Patrol.Kind)
    {
        if(Slot==3)return {B.At(164)+FRotator(0,B.Turn,0).Vector()*20.,28.f,true};
        if(Slot==2)return {B.At(129),29.f,false};
        if(Slot==1)return {B.At(105),40.f,false};
        return {B.At(51),32.f,false};
    }
    if(B.Chorus)
    {
        if(Slot==3)return {OpalCourt::Eye(B),25.f,true};
        return {B.At(Slot==0?35:Slot==1?78:116),Slot==0?28.f:34.f,false};
    }
    if(B.Pursuit.Kind)return Thunder::Sample(B,Slot);
    if(B.Moon.Active)return FAviary::Sample(B,Slot);
    if(B.CrownFight)return SummitCombat::Sample(B,Slot);
    if(B.Mael)return Maelstrom::Sample(B,Slot);
    if(B.Beacon)return TitanBeam::Sample(B,Slot);
    if(B.Bloom)return Rootwake::Sample(B,Slot);
    if(B.Chimes)return Carillon::Sample(B,Slot);
    if(B.Type==DriftOrrery::Type)return DriftOrrery::Sample(B,Slot);
    using Detail::Local;
    const float S=B.Scale;
    switch(B.Type)
    {
        case Prism:
            if (Slot==3) return {Local(B,13,0,44),23*S,true};
            if (Slot==2) return {Local(B,6,-39,11),24*S,false};
            if (Slot==1) return {Body(B),38*S,false};
            return {Local(B,0,0,-61),35*S,false};
        case Weevil:
            if (Slot==3) return {Local(B,31,0,4),18*S,true};
            if (Slot==2) return {Local(B,-24,0,11),25*S,false};
            if (Slot==1) return {Local(B,0,-17,-11),26*S,false};
            return {Local(B,0,17,-11),26*S,false};
        case Sentry:
            if (Slot==3) return {Local(B,59+12*Detail::Charge(B),0,0),19*S,true};
            if (Slot==2) return {Local(B,0,-36,0),21*S,false};
            if (Slot==1) return {Local(B,0,36,0),21*S,false};
            return {Body(B),33*S,false};
        default: return {B.At(35+43*Slot),(Slot==3?28:39)*S,Slot==3};
    }
}
FVector Aim(const FHostile& B)
{
    if(B.Island)return BrassIsles::Sample(B,3).Center;
    if(B.Maneuver.Custom())return FluxLife::Lens(B);
    if(B.Giant)return ConvoyGiants::Sample(B,3).Center;
    if(B.Shell)return ShellBeasts::Sample(B,3).Center;
    if(B.Court.Casting)return FoldedCourt::Face(B);
    if(B.Chorus)return OpalCourt::Eye(B);
    if(B.Pursuit.Kind)return Thunder::Aim(B);
    if(B.Moon.Active)return FAviary::Sample(B,B.Moon.Target<0?0:B.Moon.Target).Center;
    if(B.CrownFight)return SummitCombat::Aim(B);
    if(B.Mael)return Maelstrom::Sample(B,3).Center;
    if(B.Beacon)return TitanBeam::Face(B);
    if(B.Bloom)return Rootwake::Aim(B);
    if(B.Chimes)return Carillon::Aim(B);
    if(B.Type==DriftOrrery::Type)return DriftOrrery::Eye(B);
    if (!New(B.Type)) return B.At(126);
    if (B.Type==Prism) return Detail::Local(B,6,0,19);
    return B.Type==Weevil?Detail::Local(B,12,0,1):Body(B);
}
FVector Muzzle(const FHostile& B)
{
    if(B.Island)return BrassIsles::Sample(B,3).Center;
    if(B.Maneuver.Custom())return FluxLife::Muzzle(B);
    using Detail::Local;
    if (B.Type==Prism) return Local(B,49,40,15);
    if (B.Type==Weevil) return Local(B,-34,0,50);
    if (B.Type==Sentry) return Local(B,89+12*Detail::Charge(B),0,0);
    return B.At(128);
}

namespace Detail
{
bool Pressure(int T)
{
    return T==2 || T==4 || T==7 || T==8 || T==16 || T==18 || T==19;
}
void Interrupt(FHostile& B)
{
    B.Wind=B.Readiness=0;
    B.Attack=FMath::Max(B.Attack,1.38f);
    B.Hunt=FUnit{};
}
bool Link(AField& F,const FHostile& B,const FHostile& Ward)
{
    return !Ward.Boss() && Ward.Type!=Prism && Ward.HP>0 &&
        FVector::DistSquared(B.Pos,Ward.Pos)<1250.*1250. &&
        Clear(F,Body(B),Body(Ward));
}
// Fix the facing on deployment. The protected unit can move, but circling it
// or getting inside the panel defeats the interception.
bool Place(AField& F,FPanel& P,const FHostile& Ward)
{
    FVector Center=Body(Ward);
    Center.Z=FMath::Max(Center.Z,Ward.Pos.Z+P.HalfHeight+2.);
    const FVector NewCenter=Center+P.Normal*(88.*Ward.Scale);
    if (!Clear(F,Body(Ward),NewCenter)) return false;
    P.Center=NewCenter;
    return true;
}
void UpdatePanel(AField& F,FPanel& P,float Dt)
{
    if (!P.Active()) return;
    P.Life-=Dt;
    auto* Owner=Alive(F,P.Owner);
    auto* Ward=Alive(F,P.Ward);
    if (!Owner || !Ward || Owner->Stun>0 || Owner->Disrupt>0 ||
        !Link(F,*Owner,*Ward) || !Place(F,P,*Ward)) P.Life=0;
}
FVector Curve(const FOrb& O,float Age)
{
    const float U=FMath::Clamp(Age/O.Flight,0.f,1.f);
    return FMath::Lerp(O.From,O.To,U)+FVector(0,0,4*O.Arc*U*(1-U));
}
// Sweep a bounded curve. An early obstruction eats the cast, so a ceiling
// cannot move the payload through a wall or onto the roof above the player.
void Fly(AField& F,FOrb& O,float Dt)
{
    if (!O.Active()) return;
    const float Until=O.Age+Dt;
    while (O.Age<O.Flight && O.Age<Until)
    {
        O.Age=FMath::Min(FMath::Min(O.Age+1.f/40,Until),O.Flight);
        FVector Next=Curve(O,O.Age);
        FHitResult Hit;
        if (F.GetWorld()->SweepSingleByChannel(Hit,O.At,Next,FQuat::Identity,ECC_Visibility,
            FCollisionShape::MakeSphere(10.f),FCollisionQueryParams(NAME_None,false,&F)))
        {
            F.Burst(Hit.Location,4);
            O.Pulses=0;
            return;
        }
        O.At=Next;
    }
    O.Age=Until;
    if (O.Age>=O.Next)
    {
        F.Zone(O.To,PulseRadius,9.f,.64f);
        O.Next+=.79f;
        --O.Pulses;
    }
}
// A frozen shot is a finite line segment against the axis and rounded ends
// of the real pawn capsule. A grazing contact still requires a clear path.
bool Contact(AField& F,FVector Start,FVector End)
{
    float Radius, Half;
    F.GetCapsuleComponent()->GetScaledCapsuleSize(Radius,Half);
    FVector Player=F.GetActorLocation(), E(0,0,Half-Radius);
    FVector Ray, Axis;
    FMath::SegmentDistToSegmentSafe(Start,End,Player-E,Player+E,Ray,Axis);
    return FVector::DistSquared(Ray,Axis)<=Radius*Radius && Clear(F,Start,Axis);
}
}

float FSquad::PanelHit(FVector Origin,FVector UnitDir,float MaxDistance,float Padding) const
{
    if (!Panel.Active()) return -1;
    const double Approach=-(UnitDir|Panel.Normal);
    if (Approach<.0001) return -1;
    const double T=((Origin-Panel.Center)|Panel.Normal)/Approach;
    if (T<0 || T>MaxDistance) return -1;
    const FVector Offset=Origin+UnitDir*T-Panel.Center;
    if (FMath::Abs(Offset.Z)>Panel.HalfHeight+Padding ||
        FMath::Abs(Offset|Panel.Right)>Panel.HalfWidth+Padding) return -1;
    return float(T);
}
bool FSquad::HitPanel(float Damage)
{
    if (!Panel.Active() || Damage<=0) return false;
    Panel.HP=FMath::Max(0.f,Panel.HP-Damage);
    return Panel.HP==0;
}

void FSquad::Reset() { *this=FSquad{}; }
void FSquad::Begin(AField& F,float Dt)
{
    Rest=FMath::Max(0.f,Rest-Dt);
    Detail::UpdatePanel(F,Panel,Dt);
    Detail::Fly(F,Orb,Dt);
    Special=Hazard=false;
    BossWind=F.Meridian.Phase==FMeridian::EPhase::Sweep;
    if(BossWind)Special=true;
    for (auto& B:F.Bots)
    {
        if (B.HP<=0) continue;
        if (New(B.Type) && (B.Stun>0 || B.Disrupt>0))
        {
            if (B.Wind>0) { Detail::Interrupt(B); Rest=FMath::Max(Rest,.38f); }
            continue;
        }
        if((B.Maneuver.Custom()&&(B.Wind>0||B.Maneuver.Busy()))||B.Patrol.Telling||B.Patrol.Life>0||((B.Giant||B.Shell||B.Court.Kind||B.Caravan.Kind)&&B.Wind>0))Special=true;
        if(B.Mael&&B.Surge.Travel>0)BossWind=true;
        if(B.Beacon&&B.Beacon->Burn>0)BossWind=true;
        if ((B.Wind<=0 && B.Dash<=0) || B.Stun>0) continue;
        Special|=New(B.Type);
        Hazard|=Detail::Pressure(B.Type);
        BossWind|=B.Boss();
    }
}
bool FSquad::CanStart(const AField& F,const FHostile& B) const
{
    if (B.Boss()) return true;
    if(B.Maneuver.Custom())return B.Disrupt<=0&&!Special&&!BossWind&&!Hazard&&Rest<=0&&!Orb.Active();
    if(B.Giant||B.Shell||B.Patrol.Kind||B.Caravan.Kind||B.Court.Kind)return !Special&&!BossWind&&!Hazard&&Rest<=0&&!Orb.Active();
    if (!New(B.Type)) return !Detail::Pressure(B.Type) || (!Special && !Orb.Active());
    if (B.Stun>0 || B.Disrupt>0 || Special || BossWind || Hazard || Rest>0 || Orb.Active()) return false;
    return F.Bind<=0 && F.SinceHit>=.40f && F.Zones.IsEmpty();
}

void FSquad::BeginTell(AField& F,FHostile& B)
{
    if(B.Maneuver.Custom()||B.Giant||B.Shell||B.Patrol.Kind||B.Caravan.Kind||B.Court.Kind){Special=true;return;}
    if (B.Boss()) { BossWind=true; return; }
    if (!New(B.Type)) { Hazard|=Detail::Pressure(B.Type); return; }
    Special=true;
    B.Hunt=FUnit{};
    auto& H=B.Hunt;
    B.Lock=F.GetActorLocation();
    H.Origin=Muzzle(B);
    H.LineEnd=B.Lock;
    if (B.Type==Prism && !Panel.Active())
    {
        // Favor exposed teammates who can attack soon, avoiding a wall of
        // nested projectors and carrying weak actor identity across swaps.
        double Best=1.e12;
        for (auto& Other:F.Bots)
        {
            const double Score=FVector::Dist2D(Other.Pos,B.Lock)+
                .3*FVector::Dist2D(Other.Pos,B.Pos)+180*FMath::Max(0.f,Other.Attack);
            if (Score>=Best || !Detail::Link(F,B,Other) || !Detail::Clear(F,Body(Other),B.Lock)) continue;
            H.Ally=Other.Actor;
            H.Linked=true;
            H.LineEnd=Body(Other);
            Best=Score;
        }
    }
    if (B.Type==Weevil)
    {
        // Keep one landing point for the entire wind, including during a jump.
        FHitResult Floor;
        if (F.GetWorld()->LineTraceSingleByChannel(Floor,B.Lock,B.Lock-FVector(0,0,1200),
            ECC_Visibility,FCollisionQueryParams(NAME_None,false,&F)) && !Floor.bStartPenetrating)
            H.LineEnd=Floor.ImpactPoint+FVector(0,0,19);
        else H.LineEnd=F.Nav.OnFloor(B.Lock)+FVector(0,0,19);
        B.Lock=H.LineEnd;
    }
}

bool FSquad::Track(AField& F,FHostile& B,float Dt)
{
    if (!New(B.Type)) return true;
    auto& H=B.Hunt;
    auto Abort=[&]()
    {
        Detail::Interrupt(B);
        Rest=FMath::Max(Rest,.42f);
        return false;
    };
    if (B.Stun>0 || B.Disrupt>0 || BossWind || F.Bind>0) return Abort();
    if (!H.Locked) H.Origin=Muzzle(B);
    if (!Detail::Clear(F,Body(B),H.Origin)) return Abort();
    if (B.Type==Prism && H.Linked)
    {
        auto* Ally=Detail::Alive(F,H.Ally);
        if (!Ally || !Detail::Link(F,B,*Ally)) return Abort();
        H.LineEnd=Body(*Ally);
    }
    if (B.Type==Sentry)
    {
        if (!Detail::Clear(F,H.Origin,F.GetActorLocation())) return Abort();
        if (!H.Locked)
        {
            B.Lock=F.GetActorLocation();
            H.LineEnd=B.Lock;
            H.Locked=B.Wind-Dt<=AimFreeze;
        }
        if (!Detail::Clear(F,H.Origin,H.LineEnd)) return Abort();
    }
    return true;
}

bool FSquad::Fire(AField& F,FHostile& B)
{
    if (!New(B.Type)) return false;
    auto& H=B.Hunt;
    B.Strike=.34f;
    ++B.Pattern;
    B.Attack=Recovery(B.Type);
    Rest=B.Type==Sentry?.85f:.6f;
    if (B.Stun>0 || B.Disrupt>0 || BossWind || !Detail::Clear(F,Body(B),H.Origin)) return true;
    if (B.Type==Prism)
    {
        if (H.Linked)
        {
            auto* Other=Detail::Alive(F,H.Ally);
            if (Other && !Panel.Active() && Detail::Link(F,B,*Other))
            {
                FPanel P;
                P.Owner=B.Actor;
                P.Ward=Other->Actor;
                P.Normal=(B.Lock-Other->Pos).GetSafeNormal2D();
                P.Right=FVector::CrossProduct(FVector::UpVector,P.Normal);
                P.Life=3.45f;
                P.HP=P.Max=FMath::Clamp(B.Max*.42f,48.f,420.f);
                if (!P.Normal.IsNearlyZero() && Detail::Place(F,P,*Other)) Panel=P;
            }
        }
        else if (Detail::Clear(F,H.Origin,B.Lock)) F.Bolt(H.Origin,B.Lock,1090,10);
    }
    if (B.Type==Weevil && !Orb.Active())
    {
        Orb=FOrb{};
        Orb.From=Orb.At=H.Origin;
        Orb.To=H.LineEnd;
        float Distance=float(FVector::Dist2D(Orb.From,Orb.To));
        Orb.Next=Orb.Flight=FMath::Clamp(.32f+Distance/2400,.42f,1.04f);
        Orb.Arc=FMath::Clamp(.16f*Distance,70.f,192.f);
        Orb.Pulses=3;
    }
    if (B.Type==Sentry && H.Locked && F.Bind<=0 && F.SinceHit>=.40f &&
        Detail::Clear(F,H.Origin,H.LineEnd) && Detail::Contact(F,H.Origin,H.LineEnd)) F.TakeHit(16,false,{ImpactCue::EKind::Beam,H.Origin-F.GetActorLocation()});
    return true;
}

FVector FSquad::Steer(AField& F,FHostile& B,FVector Route,float Dt) const
{
    if (!New(B.Type) || B.EvadeTime>0 || B.Blocked>.52f) return Route;
    auto& H=B.Hunt;
    const FVector Here=F.GetActorLocation();
    const double Distance=FVector::Dist2D(B.Pos,Here);
    if (Distance>Reach(B.Type)) return Route;
    const FVector Forward=(Here-B.Pos).GetSafeNormal2D();
    const FVector Right=FVector::CrossProduct(FVector::UpVector,Forward);
    const int Side=(B.Pattern%2?-1:1)*B.Lane;
    if (B.Type==Weevil)
    {
        // Find a patch just outside sight along a continuous strip of
        // walkable ground. Probe only briefly after the toss. As recovery
        // ends, a hidden unit uses the ordinary flow to burst out again.
        if (B.Attack<.74f || Distance<360) { H.Hiding=false; return Route; }
        if (H.Hiding)
        {
            H.Shelter-=Dt;
            if (H.Shelter>0)
            {
                if (FVector::Dist2D(B.Pos,H.Hide)>28) return (H.Hide-B.Pos).GetSafeNormal2D();
                if (!Detail::Clear(F,Aim(B),Here)) return FVector::ZeroVector;
            }
            H.Hiding=false;
            H.Probe=.42f;
        }
        H.Probe-=Dt;
        if (H.Probe<=0)
        {
            H.Probe=.32f;
            H.Hiding=false;
            if (!Detail::Clear(F,Aim(B),Here)) return Route;
            for (int Choice=0;Choice<4;++Choice)
            {
                double Stride=Choice<2?185.:335.;
                FVector Shift=Right*((Choice%2?-Side:Side)*Stride)-Forward*48;
                FVector Candidate=F.Nav.OnFloor(B.Pos+Shift);
                bool Valid=true;
                int Steps=FMath::CeilToInt(Shift.Size2D()/24.);
                for (int I=1;I<=Steps;++I)
                    if (!F.Nav.Walkable(B.Pos+Shift*(double(I)/Steps))) { Valid=false; break; }
                if (!Valid || Detail::Clear(F,Candidate+FVector(0,0,46*B.Scale),Here)) continue;
                H.Hiding=true;
                H.Hide=Candidate;
                H.Shelter=1.35f;
                break;
            }
        }
        if (H.Hiding) return (H.Hide-B.Pos).GetSafeNormal2D();
    }
    if (B.Type==Sentry && (Forward|Route)<.96 && Detail::Clear(F,Aim(B),Here))
    {
        // Favor side-to-side shooting lanes with enough room for the optic.
        // Do not replace the pursuit field on the far side of a wall.
        const FVector Drift=Right*Side+Forward*(Distance<840?-.72:Distance>1900?.53:0.);
        if (F.Nav.Walkable(B.Pos+Drift*95)) return Drift;
    }
    if (B.Type==Prism && Panel.Active() && Panel.Owner.Get()==B.Actor)
    {
        // Step off the protected line instead of sharing its exact silhouette.
        FVector Anchor=Panel.Center-Panel.Normal*345+Panel.Right*(245*Side);
        if (FVector::Dist2D(B.Pos,Anchor)>100 && F.Nav.Walkable(Anchor) &&
            Detail::Clear(F,Body(B),Anchor)) return (Anchor-B.Pos).GetSafeNormal2D();
    }
    return Route;
}
}
