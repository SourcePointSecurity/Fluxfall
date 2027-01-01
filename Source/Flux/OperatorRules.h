#pragma once
#include <cmath>

// One immutable tuning record per performance. Snapshotted modes and ranks
// survive a menu change until the last committed pulse. No engine dependency.
namespace OperatorRules
{
constexpr int First=22,Last=59,Total=Last-First+1,MaxPulses=9,MaxTargets=5,MaxCatches=7;
constexpr bool Valid(int H){return H>=First&&H<=Last;}
enum class ESkill:int
{
    Shears,Piston,Spring,Comb,Hook,Orbit,Eclipse,Rivet,Still,Rail,Wire,Twins,
    Glass,Drone,Scope,Flare,Mines,Venom,Catch,Lances,Saw,Drill,Tide,Relay,Mirror,Bloom,
    DawnFan,Bell,Aquifer,Scissor,Pressure,Outriders,Breakwater,WakeDrum,PinRain,MoonPool,Convoy,Vortex
};
enum class EProc:int
{
    Expose,Stagger,Mend,Siphon,Reel,Haste,Veil,Rack,Chill,Shove,Guard,Fire,Repair,Break
};
enum class EStyle:int
{
    Normal,Focus,Wide,Drive,Long,Heavy,Aegis,Restore,Capacitor,Reach,Point
};
struct FSpec
{
    ESkill Form;
    EProc Effect;
    EStyle A,B;
    int Pulses,Targets;
    float Interval,Charge,Reach,Radius,Force;
    int Hue;
};
inline constexpr FSpec Data[]={
#include "OperatorData.inl"
};
static_assert(sizeof(Data)/sizeof(Data[0])==Total);
constexpr const FSpec& At(int H){return Data[Valid(H)?H-First:0];}
constexpr EStyle Style(int H,int Mode)
{
    return !Valid(H)?EStyle::Normal:Mode==1?At(H).A:Mode==2?At(H).B:EStyle::Normal;
}
constexpr int Sound(int H,int Moment)
{
    return Valid(H)&&Moment>=0&&Moment<3?(H>=48?2900+3*(H-48):1726+3*(H-First))+Moment:-1;
}
static_assert(Sound(22,0)==1726&&Sound(47,2)==1803&&Sound(48,0)==2900&&Sound(59,2)==2935&&Sound(60,0)<0);
constexpr bool Planted(ESkill S)
{
    return S==ESkill::Piston||S==ESkill::Spring||S==ESkill::Still||S==ESkill::Flare||
        S==ESkill::Tide||S==ESkill::Bloom||S==ESkill::Aquifer||S==ESkill::Pressure||
        S==ESkill::PinRain||S==ESkill::Vortex;
}
constexpr bool Blocks(ESkill S)
{
    return S==ESkill::Eclipse||S==ESkill::Glass||S==ESkill::Catch||S==ESkill::Breakwater||S==ESkill::Convoy;
}
constexpr bool Swept(ESkill S)
{
    return S==ESkill::Rail||S==ESkill::Saw||S==ESkill::Drill||S==ESkill::Bell||
        S==ESkill::Scissor||S==ESkill::WakeDrum||S==ESkill::Convoy;
}
constexpr bool Heavy(ESkill S)
{
    return S==ESkill::Drill||S==ESkill::Piston||S==ESkill::Rail||S==ESkill::Mines||
        S==ESkill::Bell||S==ESkill::WakeDrum||S==ESkill::Pressure;
}
constexpr bool Anchored(ESkill S)
{
    return Planted(S)||Swept(S)||S==ESkill::Relay||S==ESkill::Twins||S==ESkill::Catch;
}
constexpr bool Primary(int H){return Valid(H)&&At(H).Form==ESkill::Hook;}
constexpr int Clamp(int N,int A,int B){return N<A?A:N>B?B:N;}
template<class Cast>
inline void Tune(Cast& S)
{
    if(!Valid(S.Hero))return;
    const auto& P=At(S.Hero);
    using M=EStyle;
    const M Mode=Style(S.Hero,S.Mode);
    S.Range=P.Reach*(Mode==M::Reach?1.35f:Mode==M::Point?.8f:1.f);
    S.Radius=P.Radius*(1.f+.12f*S.Rank(1))*(Mode==M::Focus?.72f:Mode==M::Wide?1.37f:Mode==M::Reach?.88f:1.f);
    S.Hit=(1.f+.14f*S.Rank(2))*(Mode==M::Focus?1.31f:Mode==M::Wide?.8f:Mode==M::Drive?.86f:
        Mode==M::Long?.89f:Mode==M::Heavy?1.22f:Mode==M::Aegis?.79f:Mode==M::Restore?.81f:
        Mode==M::Capacitor?.83f:Mode==M::Point?1.26f:1.f);
    S.Shots=P.Pulses+S.Rank(4)+int(Mode==M::Long);
    S.Interval=P.Interval*(1.f-.09f*S.Rank(3))*(Mode==M::Drive?.77f:Mode==M::Long?1.08f:Mode==M::Heavy?1.17f:1.f);
    S.Duration=P.Charge+S.Interval*(S.Shots-1)+.27f;
    S.Targets=P.Targets;
    S.Capacity=Blocks(P.Form)?Clamp(S.Shots+1,3,MaxCatches):0;
    S.Stun=P.Effect==EProc::Stagger?.32f+.12f*S.Rank(5):P.Effect==EProc::Break?.6f+.4f*S.Rank(5):0.f;
    S.Mark=P.Effect==EProc::Expose?1.4f+.5f*S.Rank(5):0.f;
    S.Control=P.Effect==EProc::Chill?1.25f+.35f*S.Rank(5):P.Effect==EProc::Fire?1.4f+.4f*S.Rank(5):0.f;
    S.Dash=P.Effect==EProc::Reel||P.Effect==EProc::Shove?130.f+55.f*S.Rank(5):0.f;
    S.Regen=P.Effect==EProc::Mend?.026f+.01f*S.Rank(5):P.Effect==EProc::Repair?.012f+.01f*S.Rank(5):0.f;
    S.Shield=P.Effect==EProc::Guard?.035f+.02f*S.Rank(5):P.Effect==EProc::Veil?.015f*(1+S.Rank(5)):0.f;
    S.Mana=P.Effect==EProc::Siphon?2.f+S.Rank(5):0.f;
    S.Mag=P.Effect==EProc::Rack?.05f+.04f*S.Rank(5):0.f;
    S.Lift=P.Effect==EProc::Haste?.75f+.4f*S.Rank(5):0.f;
}
template<class Cast>
inline float Damage(const Cast& S,int Level)
{
    return Valid(S.Hero)?At(S.Hero).Force*(1.f+.05f*Clamp(Level,1,100000000))*S.Hit:0.f;
}
template<class Cast>
inline float BossCeiling(const Cast& S,float Maximum)
{
    return !Valid(S.Hero)||Maximum<=0.f?0.f:Maximum*.038f/Clamp(S.Shots,1,MaxPulses);
}
template<class Cast>
inline int Due(const Cast& S,float Time)
{
    if(!Valid(S.Hero)||!std::isfinite(Time)||S.Interval<=0||Time<0||S.Shots<=0)return 0;
    if(Time>=S.Duration)return Clamp(S.Shots,1,MaxPulses);
    const float Elapsed=Time+.0001f-At(S.Hero).Charge;
    return Elapsed<0?0:Clamp(1+int(Elapsed/S.Interval),0,Clamp(S.Shots,0,MaxPulses));
}
constexpr float Grant(float Fraction,float MaxHP,float Existing)
{
    const float Room=MaxHP*.35f-Existing,Amount=Fraction*MaxHP;
    return Fraction<=0||MaxHP<=0||Room<=0?0.f:Amount<Room?Amount:Room;
}
constexpr float Phase(int Pulse,int TotalPulses)
{
    return TotalPulses<2?1.f:float(Clamp(Pulse,0,TotalPulses-1))/float(TotalPulses-1);
}
constexpr double SawDistance(double Progress){return Progress<=.5?Progress*2.:2.-Progress*2.;}
constexpr float Flash(ESkill Skill,int Pulse,int N)
{
    const bool LastHit=Pulse==N-1;
    if(Skill==ESkill::Shears&&LastHit)return 1.38f;
    if(Skill==ESkill::Tide&&LastHit)return 1.31f;
    if(Skill==ESkill::Drill&&LastHit)return 1.41f;
    if(Skill==ESkill::Bloom&&LastHit)return 1.45f;
    if(Skill==ESkill::PinRain&&LastHit)return 1.38f;
    if(Skill==ESkill::Pressure&&LastHit)return 1.42f;
    if(Skill==ESkill::Outriders&&LastHit)return 1.30f;
    if(Skill==ESkill::Vortex&&LastHit)return 1.35f;
    return 1.f;
}
}
