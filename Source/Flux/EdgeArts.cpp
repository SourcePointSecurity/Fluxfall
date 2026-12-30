#include "EdgeArts.h"
#include "EdgeFight.h"
#include "Field.h"
#include "AudioFX.h"

bool FFluxEdgeArts::Eligible(const AField& F)
{
    return F.P&&F.Ready&&!F.Menu&&!F.Chart&&!F.Practice&&!F.Proof.Active&&!F.Dead&&!F.Clear&&
        F.Wait<=0.f&&F.HP>0.f&&!F.ConfirmQuit;
}

void FFluxEdgeArts::Tick(AField& F,float Dt)
{
    const bool Reset=!Eligible(F)||F.P->Wave!=LastWave||F.Age+.001f<Age;
    const bool Changed=F.P&&Flow.Swing.Item>=0&&
        (F.P->Edges.Worn()!=Flow.Swing.Item||Flow.Swing.Code!=F.P->Edges.ArtChoice(Flow.Swing.Family()));
    if((Reset||Changed)&&Flow.Swing.Live()&&F.Blades.Active())
    {
        // Loading a different weapon or sector cannot turn a reserved art
        // into an ordinary free heavy hit on the next available frame.
        F.Blades.Playback=1.f;
        F.Blades.Length=F.Blades.Buffered=F.Blades.ChainTime=0.f;
        F.Blades.Repeating=false;
    }
    if(Reset||Changed){Rune.Clear();Reply.Clear();}
    if(Reset)
    {
        Flow={};Event=0;EventTime=0.f;
    }
    if(Changed){Flow.Cancel();Event=0;EventTime=0.f;}
    LastWave=F.P?F.P->Wave:-1;
    Age=F.Age;
    if(!Eligible(F))return;
    if(EventTime>0.f)EventTime=FMath::Max(0.f,EventTime-Dt);
    const int Worn=F.P->Edges.Worn();
    const float Before=Flow.Rest(Worn);
    Flow.Tick(Dt,Worn);
    Rune.Tick(F,Dt);
    Reply.Tick(F,Dt);
    if(Before>0.f&&Flow.Rest(Worn)<=0.f&&Flow.Drive(Worn)==EdgeArts::Full)
    {
        Event=2;
        EventTime=3.f;
    }
}

bool FFluxEdgeArts::Start(AField& F,int Item,bool Tapped)
{
    if(!Eligible(F)){Flow.Cancel();return false;}
    const int Kind=EdgeLaw::Family(Item);
    const auto& B=F.P->Edges;
    Flow.Start(Item,B.ArtChoice(Kind),B.Marks(Kind),Tapped);
    if(!Flow.Swing.Live())return false;
    EventTime=0.f;
    FluxSoundAtGain(F.GetWorld(),EdgeLaw::Sound(Kind,true),Flow.Swing.Counter()?.41f:.55f);
    return true;
}

float FFluxEdgeArts::Intercept(AField& F,float Incoming,bool Major)
{
    if(!Eligible(F)||F.P->Wave!=LastWave||F.Age+.001f<Age||F.Proof.Active)return Incoming;
    if(Rune.Active()){
        const float After=Rune.Intercept(F,Incoming,Major);
        if(After<Incoming)return After;
    }
    if(Flow.GuardTime<=0.f)return Incoming;
    const int Worn=F.P->Edges.Worn();
    if(F.P->Edges.ArtChoice(EdgeLaw::Family(Worn))!=Flow.Swing.Code)return Incoming;
    const float Out=Flow.Intercept(Worn,Incoming,Major);
    if(Out<Incoming)
    {
        Event=1;EventTime=Flow.CounterTime;
        FluxSoundAtGain(F.GetWorld(),EdgeLaw::Sound(EdgeLaw::Family(Worn),true),.36f);
#if !UE_BUILD_SHIPPING
        ++Caught;
#endif
    }
    return Out;
}

void FFluxEdgeArts::Miss(const AField& F)
{
    if(Eligible(F)&&Flow.Swing.Live()&&!Flow.Swing.Paid)
    {
        Event=6;
        EventTime=1.6f;
    }
}

void FFluxEdgeArts::Pay(AField& F,FFluxEdgeFight& Blade,const EdgeArts::FResult& Result)
{
    if(!F.P||F.Practice||F.Proof.Active||F.Dead||F.HP<=0.f||Result.Count<=0||
       F.P->Edges.Worn()!=Blade.Id)return;
    const int Prior=Flow.Drive(Blade.Id);
    if(!Flow.Confirm(Blade.Id,Blade.Heavy))return;
    if(!Flow.Swing.Live())
    {
        if(Prior<EdgeArts::Full&&Flow.Drive(Blade.Id)==EdgeArts::Full)
        {
            Event=2;EventTime=3.f;
        }
#if !UE_BUILD_SHIPPING
        ++Credits;
#endif
        return;
    }
    const auto Payoff=EdgeArts::Benefits(Flow.Swing,Result);
    const float BaseHP=F.P->MaxHP();
    const float Health=Payoff.Heal*BaseHP;
    const float Excess=Payoff.Overflow?FMath::Min(Health,FMath::Max(0.f,F.HP+Health-BaseHP)):0.f;
    if(Health>0.f&&F.HP<BaseHP)F.HP=FMath::Min(BaseHP,F.HP+Health);
    F.Shield=FMath::Max(F.Shield,FMath::Max(Excess,Payoff.Shield*BaseHP));
    auto Cut=[](float& Value,float Seconds)
    {
        if(Value>0.f&&Seconds>0.f)Value=FMath::Max(0.f,Value-Seconds);
    };
    if(Payoff.ReadyDash)F.DashCD=0.f;else Cut(F.DashCD,Payoff.Dash);
    Cut(F.HeroCD,Payoff.Hero);
    Cut(F.Pets.Cooldown,Payoff.Pet);
    Cut(F.Pulse,Payoff.Nova);
    Cut(F.Heal,Payoff.Medic);
    for(float& Timer:F.Magic.Cooldown)Cut(Timer,Payoff.Spell);
    if(Payoff.Haste>0.f)F.Turbo=FMath::Max(F.Turbo,Payoff.Haste);
    if(Payoff.Mana>0.f)F.Magic.Mana=FMath::Min(F.Magic.MaxMana,F.Magic.Mana+Payoff.Mana);
    if(Payoff.Reload>0.f&&F.Reload>0.f)
    {
        // The gun loop grants ammunition when a positive timer crosses zero.
        F.Reload=FMath::Min(F.Reload,FMath::Max(.001f,F.Reload-Payoff.Reload));
    }
    if(Payoff.Prime>0.f)
    {
        if(Blade.Source!=Blade.Id||Blade.Boost<=0.f)Blade.Boost=Blade.BoostPower=0.f;
        Blade.Source=Blade.Id;
        Blade.Boost=FMath::Max(Blade.Boost,Payoff.Seconds);
        Blade.BoostPower=FMath::Max(Blade.BoostPower,Payoff.Prime);
    }
    Event=Result.Takedown?5:Flow.Swing.Counter()?4:3;
    EventTime=2.2f;
#if !UE_BUILD_SHIPPING
    ++Paid;
    Counters+=int(Flow.Swing.Counter());
    Finishes+=int(Result.Takedown);
#endif
}
