#pragma once

// Timing, lineup and short-range steering policy. No actor pointers or engine RNG.
// World units are centimetres. The encounter owns the pressure and navigation tests.
namespace FieldOrders
{
constexpr int Capacity=3, Limit=18;
constexpr float Recovery=1.38f, LostSeconds=.85f, Mana=18.f;
enum class EPlay : unsigned char { Crossfire, Screen, Relay };
enum class EPhase : unsigned char { Rest, Call, Move, Recover };
enum class EResult : unsigned char { None, Leader, Shock, Hidden, Isolated, Withdraw, Done };
enum class EEvent : unsigned char { None, Scout, Contact, Finish, Released };
enum class ETask : unsigned char { Hold, Flank, Protect, Bound, Peek, Push, Scatter };
constexpr unsigned Choice(unsigned Seed,int Wave,int Round)
{
    unsigned H=Seed^0x5a07ee15u^(unsigned(Wave)*0x9e3779b9u)^(unsigned(Round)*0x85ebca77u);
    H=(H^(H>>16))*0x27d4eb2du;
    return H^(H>>15);
}
constexpr bool Allowed(int Wave,bool Solo,bool Test,bool Trial,bool Practice,bool Warden)
{
    return !Solo&&(!Test||Trial)&&Wave>=5&&!Practice&&!Warden;
}
constexpr bool Gun(int Type){return Type==1||Type==9||Type==15||Type==19;}
constexpr bool Front(int Type){return Type==0||Type==2||Type==4||Type==7||Type==16;}
constexpr bool Officer(int Type){return Gun(Type)||Type==2||Type==7;}
constexpr bool Breaks(EResult Result)
{
    return Result==EResult::Leader||Result==EResult::Shock||Result==EResult::Hidden||Result==EResult::Isolated;
}
constexpr int Maximum(int Wave){return Wave<5?0:Wave<11?1:Wave<22?2:3;}
constexpr float Gather(int Wave){return Wave<11?3.45f:Wave<22?3.10f:2.8f;}
constexpr float Interval(int Wave){return Wave<11?1.24f:Wave<22?1.1f:1.f;}
constexpr float Gap(int Wave){return Wave<11?.94f:.81f;}
constexpr float Pause(EPlay Play)
{
    return Play==EPlay::Crossfire?.68f:Play==EPlay::Screen?.36f:1.05f;
}
// Incoming troops can keep the existing cadence or wait longer. A screen
// leaves a single gap, a crossfire arrives in pairs and a relay trickles in.
constexpr float Breather(EPlay Play,int Index)
{
    return Play==EPlay::Screen?(Index==0?.75f:0.f):
           Play==EPlay::Crossfire?(Index%2?.56f:0.f):.25f;
}
constexpr int Turn(EPlay Play,int Count,int Slot)
{
    return Play==EPlay::Screen?(Slot==0?Count-1:Slot-1):
           Play==EPlay::Relay?(Slot==1?0:Slot==0?1:2):Slot;
}
constexpr int Side(int Right,int Slot){return Slot==0?0:Slot==1?Right:-Right;}
struct FPressure
{
    float Health=1,SinceHit=10;
    int Busy=0,Nearby=0;
    bool Threat=false,Boss=false,Trapped=false;
    bool Ready(int Wave) const
    {
        return !Boss&&!Threat&&!Trapped&&Health>=(Wave<11?.60f:.50f)&&
           SinceHit>=(Wave<11?1.55f:1.10f)&&Busy<=(Wave<11?1:2)&&Nearby<2;
    }
    bool Retreat() const {return Boss||Health<=.30f||Trapped||(SinceHit<.15f&&Health<.44f);}
};
struct FCandidate
{
    int Type=-1;
    float Distance=0,Forward=0,Hull=0;
    bool Idle=false,Seen=false;
    bool Suitable() const
    {
        return Idle&&Hull>=.15f&&Distance>=340&&Distance<=2450&&Forward>=-.18f&&(Gun(Type)||Front(Type));
    }
    float Weight() const
    {
        return Suitable()&&Officer(Type)&&Distance>=500&&Distance<=2090&&Forward>=.41f&&Hull>=.35f?
          105*Forward+55*Hull+(Gun(Type)?46:0)-.022f*Distance:-999.f;
    }
};
struct FLine
{
    int Id[Capacity]={-1,-1,-1};
    int Count=0;
    EPlay Play=EPlay::Crossfire;
    int Right=1;
};
// Distance is queried in 2D without new raycasts, including when all 18 bots are present.
template<class Distance>
FLine Draft(const FCandidate* Candidates,int Num,unsigned Key,int Wave,Distance Separation)
{
    FLine Best;
    float BestScore=-999.f;
    for(int I=0;I<Num;++I)
    {
        const auto& L=Candidates[I];
        if(!L.Seen||L.Weight()<0)continue;
        for(int J=0;J<Num;++J)
        {
            const auto& R=Candidates[J];
            if(I==J||!R.Suitable())continue;
            const float GapToLeader=Separation(I,J);
            if(GapToLeader>1590)continue;
            // Every formation has a shooter. No new unit types are spawned to fill slots.
            if(!Gun(L.Type)&&!Gun(R.Type))continue;
            const bool Duo=Gun(L.Type)&&Gun(R.Type);
            const auto Plan=!Duo?EPlay::Screen:((Key&1u)&&Wave>=8)?EPlay::Relay:EPlay::Crossfire;
            const float Score=L.Weight()-.032f*GapToLeader+10*R.Hull+
                (unsigned(Plan)==((Key>>2)%3u)?36:0)+(R.Seen?12:0);
            if(Score<=BestScore)continue;
            BestScore=Score;
            Best.Id[0]=I;Best.Id[1]=J;Best.Count=2;Best.Play=Plan;
            Best.Right=(Key&2u)?1:-1;
        }
    }
    if(Best.Count==2&&Wave>=9)
    {
        float Fit=-999.f;
        for(int K=0;K<Num;++K)
        {
            const auto& B=Candidates[K];
            if(K==Best.Id[0]||K==Best.Id[1]||!B.Suitable())continue;
            const float GapToLead=Separation(K,Best.Id[0]);
            if(GapToLead>1400)continue;
            const bool Prefer=Best.Play==EPlay::Screen?Front(B.Type):Gun(B.Type);
            const float Score=20*B.Hull+(Prefer?30:0)-.026f*GapToLead;
            if(Score>Fit){Best.Id[2]=K;Best.Count=3;Fit=Score;}
        }
    }
    return Best;
}

struct FMachine
{
    EPhase Phase=EPhase::Rest;
    EResult Result=EResult::None;
    EPlay Play=EPlay::Crossfire;
    int Wave=0,Round=0,Count=0,Right=1,Spent=0,Arrived=0;
    unsigned Seed=0;
    float Time=0,Next=0,Unseen=0,Probe=0;
    bool Live()const{return Phase==EPhase::Call||Phase==EPhase::Move;}
    bool Assigned()const{return Live()||Phase==EPhase::Recover;}
    bool Calling()const{return Phase==EPhase::Call;}
    unsigned Key()const{return Choice(Seed,Wave,Round);}
    void Reset(unsigned Profile,int Sector)
    {
        *this=FMachine{};
        Seed=Profile;Wave=Sector;
        Probe=2.65f+float((Key()>>9)%7)*.11f;
    }
    float Duration()const
    {
        return Calling()?Gather(Wave):Phase==EPhase::Recover?Recovery:Count*Interval(Wave)+.93f;
    }
    float Remaining()const{return Time>=Duration()?0.f:Duration()-Time;}
    bool Begin(const FLine& Line)
    {
        if(Phase!=EPhase::Rest||Round>=Maximum(Wave)||Line.Count<2||Line.Count>Capacity)return false;
        Count=Line.Count;Right=Line.Right;Play=Line.Play;
        Phase=EPhase::Call;Result=EResult::None;
        Time=Next=Unseen=0;Spent=Arrived=0;++Round;
        return true;
    }
    float NextArrival(float Normal)
    {
        return Live()?Normal+Breather(Play,Arrived++):Normal;
    }
    EEvent Finish(EResult Reason)
    {
        if(!Live()||Reason==EResult::None)return EEvent::None;
        Phase=EPhase::Recover;Result=Reason;Time=0;
        return EEvent::Finish;
    }
    EEvent Step(float Dt,const FPressure& P,int Alive,bool LeadAlive,bool Stopped,bool Seen)
    {
        if(Dt<=0)return EEvent::None;
        if(Phase==EPhase::Rest)
        {
            if(Round>=Maximum(Wave)||P.Boss)return EEvent::None;
            Probe-=Dt;
            if(Probe>0)return EEvent::None;
            Probe=.52f;
            return P.Ready(Wave)?EEvent::Scout:EEvent::None;
        }
        Time+=Dt;
        if(Phase==EPhase::Recover)
        {
            if(Time<Recovery)return EEvent::None;
            Phase=EPhase::Rest;Probe=8.f+float((Key()>>14)%7)*.51f;
            return EEvent::Released;
        }
        if(P.Boss)return Finish(EResult::Withdraw);
        if(!LeadAlive)return Finish(EResult::Leader);
        if(Stopped)return Finish(EResult::Shock);
        if(Alive<2)return Finish(EResult::Isolated);
        Unseen=Seen?0:Unseen+Dt;
        if(Unseen>=LostSeconds)return Finish(EResult::Hidden);
        if(P.Retreat())return Finish(EResult::Withdraw);
        if(Time<Duration())return EEvent::None;
        if(Calling())
        {
            if(P.Threat||P.Busy>2||Unseen>0)return Finish(EResult::Withdraw);
            Time=0;Phase=EPhase::Move;
            return EEvent::Contact;
        }
        return Finish(EResult::Done);
    }
    float Start(int Slot)const{return Turn(Play,Count,Slot)*Interval(Wave);}
    bool CanTell(int Slot)const
    {
        if(Slot<0||Slot>=Count||Phase!=EPhase::Move||Unseen>0||Time<Next||(Spent&(1<<Slot)))return false;
        return Time>=Start(Slot)&&Time<Start(Slot)+Interval(Wave);
    }
    bool Reserve(int Slot)
    {
        if(!CanTell(Slot))return false;
        Next=Time+Gap(Wave);
        Spent|=1<<Slot;
        return true;
    }
    ETask Task(int Slot,int Type)const
    {
        if(Phase==EPhase::Recover)return ETask::Scatter;
        if(Slot==0&&Calling())return ETask::Hold;
        if(Front(Type))return Calling()?ETask::Protect:ETask::Push;
        if(Slot==0)return ETask::Hold;
        if(Play==EPlay::Relay)
        {
            if(Calling()&&Time<Gather(Wave)-.92f)return ETask::Bound;
            if(!Calling()&&Time>Start(Slot)+Interval(Wave))return ETask::Bound;
            return ETask::Peek;
        }
        return ETask::Flank;
    }
};
// Slot offsets from a frozen player-to-leader bearing. Close-range attackers
// retain ordinary final pursuit once the screen opens.
struct FPost { float Forward,Right,Speed; bool Shade; };
constexpr FPost Post(ETask Task,int Lane,float Range)
{
    switch(Task)
    {
        case ETask::Flank:return {Range<930?645.f:900.f,585.f*Lane,.89f,false};
        case ETask::Protect:return {Range<930?365.f:565.f,155.f*Lane,.83f,false};
        case ETask::Bound:return {920.f,490.f*Lane,.86f,true};
        case ETask::Peek:return {785.f,375.f*Lane,.92f,false};
        case ETask::Push:return {32.f,33.f*Lane,.97f,false};
        case ETask::Scatter:return {500.f,282.f*Lane,.77f,true};
        default:return {0,0,0,false};
    }
}
constexpr float Bonus(float Current,float LimitMana)
{
    return Current>=LimitMana?0.f:LimitMana-Current<Mana?LimitMana-Current:Mana;
}
int Check();
}
