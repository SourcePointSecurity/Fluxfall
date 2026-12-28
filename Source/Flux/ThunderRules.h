#pragma once
#include "Pursuit.h"

namespace Thunder
{
enum EKind:int {None, Furnaceback, Rayvolt};
constexpr unsigned Scramble(unsigned X)
{
    X^=X>>16;X*=0x7feb352du;X^=X>>15;X*=0x846ca68bu;
    return X^(X>>16);
}
// Two hunts per non-warden triplet. Each appears once per chapter.
// First pair is deterministic at 2 and 3, with the order varying by profile.
constexpr int Ticket(unsigned Seed,int Wave)
{
    if(Wave<2||!(Wave&3))return None;
    const unsigned Chapter=unsigned(Wave-1)/4u;
    const unsigned Roll=Scramble(Seed+0xb5297a4du*(Chapter+1u));
    const int Blank=Chapter?int((Roll>>5)%3u):0;
    const int Slot=(Wave-1)%4;
    if(Slot==Blank)return None;
    return 1+((Slot-(Slot>Blank?1:0))^int(Roll&1u));
}
// Campaign and Swarm vary their first warden among local slots 3..5.
// Number the six eligible slots in order so a displaced fourth slot
// inherits the same hunt or empty draw without touching the boss deck.
constexpr int Scheduled(unsigned Seed,int Wave,int FirstSlot)
{
    if(Wave<2||FirstSlot<3||FirstSlot>5)return None;
    const int Local=(Wave-1)%8+1;
    if(Local==FirstSlot||Local==8)return None;
    const int Ordinal=Local-(Local>FirstSlot?1:0);
    return Ticket(Seed,Wave-Local+Ordinal+(Ordinal>3?1:0));
}
constexpr float Life(int Kind,int W)
{
    const float Depth=float(W<2?0:W-2);
    const float Root=Kind==Rayvolt?1260.f:1330.f;
    return Root*(1.f+.119f*Depth-.026f*(Depth>16?Depth-16:0));
}
constexpr float Power(int W,float MaxHP,float Raw)
{
    const float Scale=1.032f+.05f*float(W-1)+.078f*float(W>15?W-15:0);
    const float Cap=MaxHP*(W<=4?.139f:W<=12?.185f:.235f)/Scale;
    return Raw<Cap?Raw:Cap;
}
constexpr int ActiveLimit(int Wave){return Wave<=4?3:Wave<=12?4:5;}
constexpr int Window(int Wave,int Regulars)
{
    return (Regulars*(Wave<=4?44:42)+50)/100;
}
constexpr float Delay(int K,int P,bool Furious,int Wave)
{
    const float Base=P==1?1.45f:P==2?1.80f:1.60f;
    return Base+(Wave<=4?.22f:0.f)-(Furious?.12f:0.f)+(K==Furnaceback&&P==1?.06f:0.f);
}
constexpr float Rest(bool Furious,int W){return W<=4?1.85f:Furious?1.05f:1.45f;}
constexpr bool Rush(int Kind,int Pattern)
{
    return Kind==Furnaceback?Pattern==3:Pattern==2;
}
constexpr int Choose(int K,int Index,bool Furious)
{
    constexpr int Forge[]={2,3,1,3,2,1};
    constexpr int Ray[]={1,3,2,3,1,2};
    return (K==Furnaceback?Forge:Ray)[(Index+(Furious?2:0))%6];
}
constexpr int Radius(int K){return K==Furnaceback?199:234;}
constexpr float Recover=1.8f;
constexpr float Grace=.9f;
constexpr float Alert=1.05f;
constexpr float FanSpeed=1120.f;
constexpr float MotionSpan(int K){return K==Furnaceback?.86f:.74f;}
constexpr float Fall(float T,float Dt){return T>Dt?T-Dt:0.f;}
constexpr float Ease(float T){return T<=0?0.f:T>=1?1.f:T*T*(3-2*T);}

// Warden shifts happen on the real deck. Work from the original two
// tickets per triplet, never insert another combat slot or consume RNG.
constexpr bool StormTicket(unsigned Seed,int W,int First,int Mode)
{
    if(Mode<0||Mode>2||W<(Mode==1?10:17))return false;
    const int K=Scheduled(Seed,W,First);
    if(!K)return false;
    const int Local=(W-1)%8+1,Order=Local-(Local>First?1:0);
    const int Chapter=2*((W-1)/8)+(Order>3?1:0);
    // W10 (or W11 when W10 was blank) starts the signed rotation.
    // Alternate the featured species even if both tickets swap order.
    const int Opening=Mode==1?(Ticket(Seed,10)?Ticket(Seed,10):Ticket(Seed,11)):
        1+int(Scramble(Seed^0x6a24bde1u)&1u);
    return K==((Chapter&1)?3-Opening:Opening);
}
// An existing signed Stormfront every fifth chapter. A single keeper
// of the encounter ticket and health bar, regardless of active form.
constexpr bool Converges(unsigned Seed,int W,int First,int Mode)
{
    return Mode==1&&First==4&&W>=17&&(W-17)%20<3&&StormTicket(Seed,W,First,Mode);
}
constexpr float Handoff=2.12f;
constexpr float EyeTime=1.70f;
constexpr float RelayLife=2.05f;
constexpr float ComboTime=1.10f;
// The live broken state supplies the first 1.35 in AField::Damage.
// This component applies only to a physical eye contact in an early chain.
constexpr float EyeBoost(const FPursuitState& S)
{
    return S.Quick&&S.Grounded&&S.Relay>0&&S.Broken>0?2.f/1.35f:1.f;
}
constexpr bool CanEarth(const FPursuitState& S)
{
    return S.Convergence&&S.Relay>0&&S.Relay<=EyeTime&&!S.Grounded;
}
constexpr float StormScale(int W)
{
    return 1.36f+.30f*(W<=10?0.f:W>=42?1.f:float(W-10)/32.f);
}
constexpr float StormPower(int W,float HP)
{
    // Independent of the player's weapon and bonuses. Keep ordinary
    // difficulty modifiers, shields and defensive passives downstream.
    const float Strength=1.032f+.05f*float(W-1)+.078f*float(W>15?W-15:0);
    const float Limit=W<=10?.15f:W>=30?.185f:.15f+.00175f*(W-10);
    const float Nominal=W<16?15.f:18.f;
    return Power(W,HP,Nominal*Strength>HP*Limit?HP*Limit/Strength:Nominal);
}
constexpr float StormTime(int K){return K==Furnaceback?2.16f:2.04f;}
constexpr float StormLatch=.24f;
constexpr bool Special(int Index){return Index%3==0;}

// Four corners in cyclic order. The renderer and the release query
// use these exact cells. Shared edges count once, including the cross.
struct FPane
{
    struct XY {double X=0,Y=0;};
    XY P[4]{};
    bool Covers(double X,double Y)const
    {
        bool Pos=false,Neg=false;
        for(int I=0;I<4;++I)
        {
            const auto A=P[I],B=P[(I+1)%4];
            const double Side=(B.X-A.X)*(Y-A.Y)-(B.Y-A.Y)*(X-A.X);
            Pos|=Side>.001;
            Neg|=Side<-.001;
        }
        return !(Pos&&Neg);
    }
};
constexpr int Panes(int K){return K==Furnaceback?12:5;}
constexpr FPane Face(int K,int I)
{
    using XY=FPane::XY;
    constexpr double A=.8660254037844386;
    constexpr XY D[]={{1,0},{A,.5},{.5,A},{0,1},{-.5,A},{-A,.5},
                      {-1,0},{-A,-.5},{-.5,-A},{0,-1},{.5,-A},{A,-.5},{1,0}};
    if(K==Furnaceback)
    {
        const auto L=D[I],R=D[I+1];
        return {{{L.X*151,L.Y*151},{L.X*464,L.Y*464},
                 {R.X*464,R.Y*464},{R.X*151,R.Y*151}}};
    }
    constexpr double W=106,End=469;
    if(!I)return {{{-W,-W},{W,-W},{W,W},{-W,W}}};
    const auto Q=D[3*(I-1)];
    return {{{W*(Q.X+Q.Y),W*(Q.Y-Q.X)},{End*Q.X+W*Q.Y,End*Q.Y-W*Q.X},
             {End*Q.X-W*Q.Y,End*Q.Y+W*Q.X},{W*(Q.X-Q.Y),W*(Q.Y+Q.X)}}};
}
constexpr bool Due(bool Front,int Index){return Front&&Special(Index);}

struct FCycle
{
    int Index=0;
    float Age=0,Recovering=0,Winding=0,Wait=0,Swing=0,Crossing=0;
    int Locked=0;
    bool Hit=false;
    bool Available()const{return Age>=Grace&&!Recovering&&!Winding&&!Wait&&!Crossing;}
    void Advance(FPursuitState& S,float Dt)
    {
        Age+=Dt;
        Recovering=Fall(Recovering,Dt);
        Wait=Fall(Wait,Dt);
        Swing=Fall(Swing,Dt);
        S.Hit=Fall(S.Hit,Dt/.16f);
        S.Arrival=Fall(Grace,Age)/Grace;
        S.Strike=Swing/.42f;
        S.Broken=Recovering/Recover;
    }
    void Start(FPursuitState& S,int P,int W)
    {
        S.Side=1+((Index+S.Kind)&1);
        ++Index;
        S.Pattern=P;S.Tell=.001f;Locked=0;
        Winding=Delay(S.Kind,P,S.Enraged,W);
    }
    bool TickTell(FPursuitState& S,float Dt,float Length)
    {
        Winding=Fall(Winding,Dt);
        S.Tell=Winding>0?1.f-Winding/Length:1.f;
        return Winding<=0;
    }
    void Cancel(FPursuitState& S,float RestTime)
    {
        Locked=0;
        S.Charging=S.Mapped=S.InDanger=false;
        S.Tell=S.Rush=Crossing=Winding=0;
        Wait=RestTime;
    }
    bool Cut(FPursuitState& S,int Slot)
    {
        if(Slot!=S.Side||Slot<1||Slot>2||Winding<=0||S.Tell<=0||Crossing||Recovering)return false;
        ++S.Breaks;
        Cancel(S,Recover+.54f);
        Recovering=Recover;
        S.Hit=S.Broken=1.f;
        Swing=S.Strike=0;
        return true;
    }
    void Release(FPursuitState& S,int W)
    {
        Cancel(S,Rest(S.Enraged,W));
        Swing=.42f;S.Strike=1;
        if(Rush(S.Kind,S.Pattern))
        {
            Crossing=MotionSpan(S.Kind);
            Wait+=Crossing;
            Hit=false;
        }
    }
    float Move(FPursuitState& S,float Dt)
    {
        Crossing=Fall(Crossing,Dt);
        S.Rush=1.f-Crossing/MotionSpan(S.Kind);
        return Ease(S.Rush);
    }
};
}
