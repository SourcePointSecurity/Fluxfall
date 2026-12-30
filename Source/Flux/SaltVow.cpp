#include "SaltVow.h"
#include "ShellBeasts.h"
#include "Field.h"
#include "AudioFX.h"
#include "BlastCue.h"
#include "Standard.h"
#include "StormWarden.h"
#include "Components/AudioComponent.h"
#include "Materials/MaterialInstanceDynamic.h"

namespace FluxContact { bool Path(AField*,FVector,FVector); }

namespace SaltVow
{
namespace Workshop
{
static FPass Route(const UFluxSave& P)
{
    return {P.JourneyId,P.Wave,P.CampaignSeed,P.TrekLane,P.TrekGun};
}
static bool Contract(const UFluxSave& P)
{
    if(P.ReadOnly()||P.Bench.Loan||P.Wave<3||P.Wave>=MAX_int32||!P.CampaignSeed)return false;
    if(P.JourneyId==0)return true;
    return P.JourneyId==1&&P.Wave>=5&&P.Wave%4!=0&&Driftbound::Signed(P)&&
        Driftbound::FreshDeck(P)&&Driftbound::FreshAssignments(P)&&
        P.TrekPaid<Driftbound::Hall(P.Wave)&&P.TrekGun>=0&&P.TrekGun<P.GunCount()&&
        (P.TrekLane==Driftbound::Temper?P.Owned.Contains(P.TrekGun):P.CanFind(P.TrekGun));
}
bool Eligible(const AField& F)
{
    if(!F.P||!Contract(*F.P)||!FBossPact::Eligible(F)||F.HasBoss||!F.Opening.Siege.Enabled||
        F.Foundry.Heat.Work()||F.Swarm.District>0||F.Swarm.Issuing||F.Practice||F.Proof.Active)return false;
    return F.P->JourneyId==0||(F.Trek.Mode(F)&&F.Trek.Room==F.P->Wave&&!F.Trek.Pending);
}
static void Stop(FHostile& B,bool Interrupted)
{
    auto& R=*B.Shell;
    auto& S=R.State;
    auto& V=*R.Vow;
    V.Cast.Cancel();
    Lift(V);
    S.End(false);
    StormWarden::Silence(B);
    B.Wind=B.Readiness=0.f;
    B.Door.Aiming=false;
    B.Lane=-B.Lane;
    B.Attack=FMath::Max(B.Attack,Interrupted?ShellBeasts::Exposure+.47f:1.17f);
    R.Decide=0.f;
    if(!Interrupted)return;
    ++S.Cracks;
    S.Open=ShellBeasts::Exposure;
    S.Shock=0.f;
    B.Strike=0.f;
    B.Stun=FMath::Max(B.Stun,ShellBeasts::Stagger);
}
static void Fracture(AField& F,FHostile& B)
{
    Stop(B,true);
    const auto At=Pivot(B,1);
    FluxWorldSound(F.GetWorld(),Cue(B.Shell->State.Family,2),At,.65f,3400.f);
    if(FVector::DistSquared2D(At,F.GetActorLocation())<1150.*1150.)
        F.LineOps.Feedback(F,.24f,.061f,false);
    if(Quiet(F)||FVector::DistSquared(At,F.GetActorLocation())<145.*145.)return;
    F.Flare(At,FLinearColor(.09f,2.06f,1.06f),61.f,.18f,2,1.49f);
    for(int I=0;I<2;++I)
    {
        const auto Side=Pivot(B,7+I,FVector(0.,0.,26.));
        F.TraceLight(At,Side,1,2.2f,.114f);
        F.Burst(Side,4,true);
    }
}
}
bool Recruit(AField& F,FHostile& B,float Stock)
{
    // Enter only through ShellBeasts::Recruit. That caller has already
    // reserved an ordinary seat and excluded ranks with a contractual role.
    const auto& Siege=F.Opening.Siege;
    if(!Seat(Siege.Round,Siege.Count-F.Left,Siege.Count)||F.Opening.Vow.Id||
        !(Stock>0.f)||!(B.Max>0.f)||B.Shell||B.Giant||B.Island||!IsValid(B.Actor)||
        B.Pursuit.Kind||B.Breach.Heading()||F.Pursuers.Active()||F.Pursuers.Warning()||
        F.Dead||F.Clear||F.HP<=0||!F.Ready||!F.BossPending||!Workshop::Eligible(F))return false;
    // Round three's existing captain receives the first eligible infantry
    // slot. If another system delays it, yield the seat without changing RNG.
    if(FluxStandards::Enabled(F)&&FluxStandards::Chosen(Round,false)&&
        !(F.EnemyMotion.StandardMask&(1u<<Round)))return false;
    const auto& P=*F.P;
    FVisit GuestVisit;
    if(!GuestVisit.Appointment(Workshop::Route(P),P.Edges.Worn()))return false;
    const int Id=GuestVisit.Id;
    const float Amount=Health(Id,B.Max/Stock,P.DPSFor(P.Equipped));
    if(!(Amount>0.f)||!Workshop::Bind(B,Id))return false;
    F.Opening.Vow=GuestVisit;
    F.Opening.LastShell=Round;
    B.Pack.Natural=false;
    B.HP=B.Max=Amount;
    B.Attack=FMath::Max(1.37f,B.Attack);
    Animate(F,B,0.f,0.f);
    return true;
}

void Tell(AField& F,FHostile& B)
{
    auto& R=*B.Shell;
    auto& S=R.State;
    auto& V=*R.Vow;
    if(S.Telling)return;
    S.Begin();
    S.Tight=false;
    B.Wind=B.WindMax=FMath::Max(B.WindMax,Style(S.Family).Wind);
    V.Floor=F.Nav.OnFloor(B.Lock);
    V.Axis=(B.Lock-B.Pos).GetSafeNormal2D();
    V.Side=FVector::CrossProduct(FVector::UpVector,V.Axis);
    // Freeze the AI's original lock, including any decoy or movement lead.
    // A cramped landing may reduce the footprint once, never during windup.
    if(B.HP<=0||B.Stun>0||B.Disrupt>0||S.Open>0||V.Axis.IsNearlyZero()||
        F.Dead||F.Clear||F.HP<=0||F.Calling.Hidden()||F.Practice||F.Proof.Active||
        !F.P||F.P->Bench.Loan||FVector::DistSquared2D(B.Pos,B.Lock)<136.*136.||
        F.Bots.ContainsByPredicate([](const FHostile& Other){return FluxStandards::Charging(Other);}))
    {
        Workshop::Stop(B,false);
        return;
    }
    for(int Tight=0;Tight<2;++Tight)
    {
        V.Cast.Begin(S.Family,B.Pattern,B.HP<=B.Max*.46f,!!Tight,B.WindMax);
        if(!Workshop::Lay(F,B))continue;
        S.Tight=!!Tight;
        V.Compact+=Tight;
        const auto Eye=Workshop::Pivot(B,1);
        B.WarningVoice=FluxWorldSound(F.GetWorld(),Cue(S.Family,0),Eye,.67f,4200.f);
        if(!Workshop::Quiet(F)&&FVector::DistSquared(Eye,F.GetActorLocation())>255.*255.)
            F.Flare(Eye,Workshop::Light(S.Family),40.f,.215f,1,1.17f);
        return;
    }
    ++V.Unsafe;
    Workshop::Stop(B,false);
}

void Prepare(AField& F,FHostile& B,float Dt)
{
    auto& R=*B.Shell;
    auto& S=R.State;
    auto& V=*R.Vow;
    S.Advance(Dt);
    if(S.Telling)
    {
        if(B.Wind<=0||B.Stun>0||B.Disrupt>0||B.HP<=0||F.Dead||F.Clear||F.HP<=0||
            F.Practice||F.Proof.Active||F.Calling.Hidden()||!Workshop::Visible(V))
        {
            Workshop::Stop(B,false);
            return;
        }
        V.Cast.Advance(Dt);
        return;
    }
    if(S.Open>0.f||B.Stun>0.f||B.Strike>0.f||B.Wind>0.f)return;
    R.Decide-=Dt;
    if(R.Decide>0)return;
    R.Decide=.49f;
    const auto Here=F.GetActorLocation();
    const auto Right=FVector::CrossProduct(FVector::UpVector,(Here-B.Pos).GetSafeNormal2D());
    const int Current=B.Lane<0?-1:1;
    auto Lane=[&](int Side)
    {
        const auto Destination=F.Nav.OnFloor(B.Pos+Right*(184.*Side));
        return F.Nav.Walkable(Destination)&&FMath::Abs(Destination.Z-B.Pos.Z)<28.&&
            FluxContact::GroundPath(&F,B.Pos,Destination)&&
            FluxContact::Path(&F,Destination+FVector(0.,0.,142.),Here);
    };
    if(!Lane(Current)&&Lane(-Current))B.Lane=-Current;
}

void Release(AField& F,FHostile& B)
{
    auto& R=*B.Shell;
    auto& S=R.State;
    auto& V=*R.Vow;
    if(!S.Telling)return;
    const bool Ready=B.HP>0.f&&B.Stun<=0&&B.Disrupt<=0&&!F.Dead&&!F.Clear&&F.HP>0.f&&
        !F.Practice&&!F.Proof.Active&&F.P&&!F.P->Bench.Loan&&!F.Calling.Hidden()&&
        Workshop::Visible(V)&&Workshop::Sight(F,B,V.Floor+FVector(0.,0.,79.));
    if(!V.Cast.Release(Ready)){Workshop::Stop(B,false);return;}
    const auto Here=F.GetActorLocation(),Ground=F.Nav.OnFloor(Here);
    const bool HitPlayer=V.Cast.Touch(V.Local(Here),Here.Z-Ground.Z,Ground.Z-V.Floor.Z,
        Workshop::Sight(F,B,Here)&&FluxContact::GroundPath(&F,V.Floor,Here));
    S.End(true);
    StormWarden::Silence(B);
    Workshop::Lift(V);
    ++B.Pattern;
    B.Strike=Follow;
    B.Wind=B.Readiness=0.f;
    B.Lane=-B.Lane;
    B.Attack=Style(S.Family).Recovery;
    R.Decide=0.f;
    Workshop::Impact(F,B);
    FluxWorldSound(F.GetWorld(),Cue(S.Family,1),V.Floor+FVector(0.,0.,31.),.65f,3840.f);
    if(!HitPlayer)return;
    // At most one contact across every blade, even where two footprints cross.
    // This remains a regular strike so evade, guard and damage grace all work.
    ++V.Touches;
    F.TakeHit(Style(S.Family).Damage,false,{ImpactCue::EKind::Pattern,B.Pos-Here});
}

float Hit(AField& F,FHostile& B,float Damage,bool Crit)
{
    auto& R=*B.Shell;
    auto& S=R.State;
    auto& V=*R.Vow;
    if(!(Damage>0.f&&B.Max>0.f))return Damage;
    V.Blink=FMath::Min(1.f,.32f+Damage*4.f/B.Max);
    if(S.Open>0.f)return Damage*ShellBeasts::Bonus;
    // A killing hit cannot farm a simultaneous break. Hard disables also
    // cancel the telegraph but do not award a break unless earned by damage.
    if(!S.Telling||Damage>=B.HP)return Damage;
    const bool Infused=(F.Pets.MarkTime>0&&F.Pets.Marked.Get()==B.Actor)||B.Marked>0||B.Burn>0||
        B.ArcUntil>F.Age||B.ChilledUntil>F.Age||B.FresnelUntil>F.Age;
    if(V.Cast.Strike(Damage/B.Max,Crit,Infused,F.Blades.Applying))
        Workshop::Fracture(F,B);
    else S.Shock=V.Cast.Pressure;
    return Damage;
}

void Death(AField& F,FHostile& B)
{
    auto& R=*B.Shell;
    auto& S=R.State;
    R.Vow->Cast.Cancel();
    Workshop::Lift(*R.Vow,true);
    StormWarden::Silence(B);
    S.End(false);
    F.Opening.Vow.Defeat(S.Family,S.Cracks);
    const auto At=Workshop::Pivot(B,0);
    FluxWorldSound(F.GetWorld(),Cue(S.Family,3),At,.59f,4100.f);
    for(auto& Lamp:R.Lamp)if(Lamp.IsValid())Lamp->SetVectorParameterValue(TEXT("Color"),FLinearColor(.021f,.016f,.021f));
    if(Workshop::Quiet(F)||FVector::DistSquared(At,F.GetActorLocation())<130.*130.)return;
    F.Flare(At,Workshop::Light(S.Family),83.f,.24f,2);
    for(int I=3;I<=8;++I)
    {
        const auto Socket=Workshop::Pivot(B,I);
        const auto Velocity=(Socket-At).GetSafeNormal()*(116.+I*13.)+FVector(0.,0.,128.);
        F.Particle(Socket,Velocity,FVector(11.,5.,3.),.42f,S.Family!=Vane);
    }
}

bool Settle(UFluxSave& P,FVisit& Visit,bool Cleared,bool Rewardable)
{
    const bool Real=Workshop::Contract(P)&&P.Edges.Owned(Visit.Blade);
    if(!Visit.Close(Workshop::Route(P),Cleared,Real&&Rewardable))return false;
    const int Family=EdgeLaw::Family(Visit.Blade);
    const int Start=P.Alloy,Before=P.Edges.Marks(Family);
    P.GrantAlloy(Visit.Metal());
    const bool Point=P.Edges.Gain(Visit.Blade,Visit.XP());
    Visit.Alloy=P.Alloy-Start;
    Visit.Study=P.Edges.Marks(Family)-Before;
    return Point;
}
void Payout(AField& F)
{
    auto& Visit=F.Opening.Vow;
    if(!Visit.Down||Visit.Settled||!F.P)return;
    const bool Clear=F.Ready&&F.Clear&&!F.Dead&&F.HP>0&&!F.BossPending&&F.Left==0&&F.Bots.IsEmpty()&&
        F.Opening.Siege.Round==F.Opening.Siege.Total;
    const bool Pay=!F.Automation&&!F.Test&&!F.TrialMode&&!F.Showcase&&!GIsAutomationTesting&&Workshop::Eligible(F);
    if(Settle(*F.P,Visit,Clear,Pay))F.Blades.ActionTime=4.f;
}
FString Receipt(const FVisit& Visit)
{
    if(!Visit.Settled||!Kind(Visit.Id)||!(Visit.Study||Visit.Alloy))return {};
    return FString::Printf(TEXT("%s%s   /   +%d Alloy   +%d %s XP"),Name(Visit.Id),
        Visit.Breaks>0?TEXT(" + BREAK"):TEXT(""),Visit.Alloy,Visit.Study,
        EdgeText::Family(EdgeLaw::Family(Visit.Blade)));
}
}
