#include "LifelineAssist.h"
#include "LifelinePrivate.h"
#include "Field.h"
#include "Hero.h"
#include "Misc/CommandLine.h"

namespace LifelineOps
{
bool FRun::PairedCalls()const
{
#if !UE_BUILD_SHIPPING
    static const bool Classic=FParse::Param(FCommandLine::Get(),TEXT("ClassicLifelineAssists"));
    if(Classic)return false;
#endif
    return Paired::Available(Wave,IndividualOrders());
}

int32 FRun::KitPatient(const AField& F)const
{
    const auto& Medic=Team[0];
    if(!PairedCalls()||!Paired::Ordered(Medic.Up(),Medic.Personal.Action,Medic.Personal.Left,EOrder::Cover))
        return INDEX_NONE;
    const auto From=Floor(F);
    const double Size=Paired::Radius(Wave);
    if(!Close(F,Medic.Feet,From,Size))return INDEX_NONE;
    int32 Best=INDEX_NONE;
    for(int32 I=1;I<Wing;++I)
    {
        const auto& Peer=Team[I];
        if(!Peer.Down()||Peer.Patched)continue;
        if(Paired::Treat(Peer.Bleed,Peer.Patched,Close(F,Peer.Feet,From,Size),
            Clear(F,Medic.Eye(),Peer.Eye()),Best<0?0.f:Team[Best].Bleed))Best=I;
    }
    return Best;
}

bool FRun::PatchAlly(AField& F)
{
    const int32 Patient=KitPatient(F);
    if(Patient<0)return false;
    auto& Fallen=Team[Patient];
    Fallen.Patched=true;
    Fallen.Bleed+=Paired::ExtraBleed;
    Fallen.Help=Paired::Stabilize(Fallen.Help);
    const auto& Medic=Team[0];
    F.TraceLight(Medic.Eye(),Fallen.Eye(),1,4.f,.41f);
    F.Flare(Fallen.Eye(),FLinearColor(.19f,1.7f,.79f),123,.45f,1,1.48f);
    Say(FString::Printf(TEXT("%s aided %s    /    +6 s"),Crew::Name(Medic.Hero),Crew::Name(Fallen.Hero)));
    return true;
}

bool FRun::ScoutReady(const AField& F,int32 Enemy)const
{
    const auto& Scout=Team[2];
    if(!PairedCalls()||Scout.Supporting||!F.Bots.IsValidIndex(Enemy)||
        !Paired::Ordered(Scout.Up(),Scout.Personal.Action,Scout.Personal.Left,EOrder::Focus))return false;
    const auto& B=F.Bots[Enemy];
    return Scout.Personal.Target.IsValid()&&Scout.Personal.Target.Get()==B.Actor&&B.HP>0&&!B.Cloaked&&
        FVector::DistSquared2D(Scout.Feet,B.Pos)<=FMath::Square(double(ReachFor(2)))&&
        Clear(F,Scout.Eye(),Wildhunt::Aim(B));
}

bool FRun::BreachReady(const AField& F,int32 Enemy,FVector Center)const
{
    if(!F.Bots.IsValidIndex(Enemy)||!Ward.IsValid()||Ward.Get()!=F.Bots[Enemy].Actor||!Patrol.Active())
        return false;
    const auto& B=F.Bots[Enemy];
    const auto& Peer=Team[1];
    const bool Willing=!Peer.Personal.Active()||Peer.Personal.Target.Get()==B.Actor||
        Peer.Personal.Action==EOrder::Cover||Peer.Personal.Action==EOrder::Rally;
    return Paired::Interrupt(Willing,Peer.Up()&&!Peer.Supporting,Clear(F,Peer.Eye(),Wildhunt::Aim(B)),
        PoweredLinks(F,B)>0,FVector::DistSquared(Peer.Feet,B.Pos),FVector::DistSquared(Center,B.Pos));
}

// Only resolve the original actor. A removed target or a different focus
// leaves a normal stationary volley at the last point seen by the scout.
bool FRun::DirectStrike(AField& F,int32 Enemy)
{
    Volley=FSpotterVolley{};
    if(!ScoutReady(F,Enemy))return false;
    Volley.Target=F.Bots[Enemy].Actor;
    Volley.Origin=Strike;
    Volley.Following=true;
    Say(FString::Printf(TEXT("%s guiding    /    Sky lances"),Crew::Name(Team[2].Hero)));
    return true;
}

void FRun::FollowStrike(AField& F,float Dt)
{
    if(!Volley.Following||Pulse!=3)return;
    const int32 Id=Find(F,Volley.Target);
    const bool Ready=Id>=0&&ScoutReady(F,Id);
    const auto AimPoint=Ready?F.Bots[Id].Pos:Strike;
    const FVector Rise(0,0,81);
    const bool Visible=Ready&&Clear(F,Volley.Origin+Rise,AimPoint+Rise);
    const bool Free=Visible&&(Strike.Equals(Volley.Origin)||Clear(F,Strike+Rise,AimPoint+Rise));
    if(!Paired::Follow(Ready,Visible,Team[2].Personal.Target==Volley.Target,Free,
        FVector::DistSquared2D(Volley.Origin,AimPoint),AimPoint.Z-Volley.Origin.Z))
    {
        Volley=FSpotterVolley{};
        F.Flare(Strike+FVector(0,0,11),FLinearColor(.22f,1.2f,2.3f),595,FMath::Max(.1f,Barrage),1,1.16f,true);
        if(Recovery<=0)Say(TEXT("Lost sight    /    Aim fixed"),1.35f);
        return;
    }
    Strike=AimPoint;
    Volley.Glow-=Dt;
    if(Volley.Glow>0)return;
    Volley.Glow=.105f;
    F.TraceLight(Team[2].Eye(),Wildhunt::Aim(F.Bots[Id]),1,2.3f,.13f);
    F.Flare(Strike+FVector(0,0,11),FLinearColor(.22f,1.2f,2.3f),595,.16f,1,1.16f,true);
}

// Called inside the existing impact visibility check, before regular damage.
// A direct first impact can disrupt a linked Warden once. Later pulses never
// steer or add damage, and every paid volley keeps its three original pulses.
void FRun::BreachStrike(AField& F,int32 Enemy)
{
    if(Pulse!=2||!Volley.Following||!Volley.Target.IsValid()||!F.Bots.IsValidIndex(Enemy)||
        F.Bots[Enemy].Actor!=Volley.Target.Get()||!BreachReady(F,Enemy,Strike))return;
    auto& B=F.Bots[Enemy];
    B.Disrupt=FMath::Max(B.Disrupt,Paired::BreakTime);
    F.TraceLight(Team[1].Eye(),Wildhunt::Aim(B),0,3.f,.29f);
    F.Flare(B.At(75),FLinearColor(1.9f,.87f,.09f),135,.38f,1,1.5f);
    Say(FString::Printf(TEXT("%s + %s    /    Disrupted"),Crew::Name(Team[2].Hero),Crew::Name(Team[1].Hero)));
}
}
