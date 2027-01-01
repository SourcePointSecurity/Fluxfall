#pragma once
#include "LifelineCampaign.h"

// Deterministic, portable rules shared by the game, editor tests and the
// standalone balance probe. Distances are centimetres, time is in seconds.
namespace LifelineOps
{
enum class EJob : unsigned char { Beacon, Courier, Hunt, Listen };
enum class EStage : unsigned char { First, Second, Warden, Lift, Escaped, Lost };
enum class EOrder : unsigned char { Rally, Post, Focus, Cover };
enum class ECall : unsigned char { Mark, Post, Shelters, Rally, Barrage, Cover };
enum class EEnd : unsigned char { None, Lift, Clock, Wipe, Fall };
constexpr int Wing=3,JobCount=4,CallCount=6,Stations=5;
constexpr int Link=2,Detour=3,Pad=4;
constexpr float Reach=340.f,Pickup=225.f,Board=440.f,Block=390.f;
constexpr int BankCap=1000000000;

// Work only on presentation. Shooter, navigation, bleed and support clocks
// keep full simulation cadence, even when a distant body is out of view.
constexpr float PosePeriod(double SqDistance,double Forward,bool Fallen)
{
    if(Fallen&&SqDistance>1400.*1400.)return .05f;
    if(SqDistance>975.*975.&&Forward<-.36)return .05f;
    if(SqDistance>3300.*3300.)return 1.f/30.f;
    return 0.f;
}

constexpr unsigned Mix(unsigned A)
{
    A^=A>>16;A*=0x7feb352du;A^=A>>15;A*=0x846ca68bu;
    return A^(A>>16);
}
constexpr int Tier(int Freight)
{
    return Freight>=100?5:Freight>=62?4:Freight>=35?3:Freight>=16?2:Freight>=6?1:0;
}
constexpr int Next(int Rank)
{
    constexpr int At[]={6,16,35,62,100,100};
    return At[Rank<0?0:Rank>5?5:Rank];
}
constexpr int Bump(int Current,int By)
{
    return Current<0?0:By<=0?Current:Current>=BankCap-By?BankCap:Current+By;
}
constexpr float Toughness(int Wave)
{
    return Wave<2?1.f:Wave>31?1.75f:1.f+float(Wave-1)*.025f;
}
constexpr float CombatScale(int Wave)
{
    const int W=Wave>1?Wave:1;
    return 1.f+.088f*float(W-1)+.055f*float(W>15?W-15:0);
}
struct FPlan
{
    unsigned Seed=0;
    EJob Jobs[2]={EJob::Beacon,EJob::Courier};
    int Boss=5,Pressure=0;
    float Time=0,Hold=0;
    constexpr bool UsesLink()const{return Jobs[0]==EJob::Courier||Jobs[1]==EJob::Courier;}
};
constexpr FPlan Plan(unsigned Seed,int Wave,int Losses)
{
    FPlan P;
    P.Seed=Mix(Seed^Mix(unsigned(Wave)+0xff736u)^Mix(unsigned(Losses)));
    const unsigned First=P.Seed%JobCount;
    P.Jobs[0]=EJob(First);
    P.Jobs[1]=EJob((First+1+(P.Seed/JobCount)%(JobCount-1))%JobCount);
    constexpr int Hosts[]={5,6,11,12,13,14,21,22,23,24,25,26,30,31,32};
    P.Boss=Hosts[Mix(P.Seed+91u)%(Wave<2?4:Wave<4?8:15)];
    if(Road::Final(Wave))P.Boss=Road::Group(Wave).Warden;
    // A rougher route always pays more. High levels retain a finite hold.
    P.Pressure=(Wave>=2?1:0)+(Wave>=5?1:0)+(Wave>=10?1:0)+(Wave>=18?1:0)+(Wave>=31?1:0);
    P.Time=245.f-10.f*P.Pressure+(P.UsesLink()?18.f:0.f)+(Road::Final(Wave)?14.f:0.f);
    P.Hold=14.f+1.5f*P.Pressure+(Road::Final(Wave)?1.f:0.f);
    return P;
}
struct FManifest
{
    EStage Stage=EStage::First;
    EEnd Reason=EEnd::None;
    int Load=0,OrderCharge=2;
    float Time=0,Hold=0;
    bool Side=false;
    constexpr bool Running()const{return Reason==EEnd::None;}
    constexpr bool Working()const{return Stage==EStage::First||Stage==EStage::Second;}
    constexpr int JobIndex()const{return Stage==EStage::First?0:1;}
    constexpr int Capacity()const{return 3;}
    void Power(int Gain=1){OrderCharge+=Gain;if(OrderCharge>Capacity())OrderCharge=Capacity();}
    bool Spend(int Cost)
    {
        if(!Running()||Cost<1||Cost>OrderCharge)return false;
        OrderCharge-=Cost;return true;
    }
    bool Complete(EStage Expected)
    {
        if(!Running()||Stage!=Expected||!Working())return false;
        Stage=Stage==EStage::First?EStage::Second:EStage::Warden;
        ++Load;Power();return true;
    }
    bool Bonus()
    {
        if(!Running()||Stage==EStage::First||Side||Hold>0)return false;
        Side=true;Load+=3;Power();return true;
    }
    bool Intercept()
    {
        if(!Running()||Stage!=EStage::Warden)return false;
        Stage=EStage::Lift;Load+=2;Power();return true;
    }
    // A charged lift is not a victory outside its circle. Banking, failure
    // and the last frame of overtime all go through one, single-use latch.
    bool Finish(EEnd Why)
    {
        if(!Running()||Why==EEnd::None||(Why==EEnd::Lift&&(Stage!=EStage::Lift||Time<=0)))return false;
        Reason=Why;
        Stage=Why==EEnd::Lift?EStage::Escaped:EStage::Lost;
        return true;
    }
    bool Clock(float Dt)
    {
        if(!Running()||Dt<=0)return false;
        Time-=Dt;
        if(Time>0)return false;
        Time=0;return Finish(EEnd::Clock);
    }
    bool Depart(float Dt,float Need,bool Aboard,bool Contested)
    {
        if(!Running()||Stage!=EStage::Lift||Dt<=0||Need<=0||!Aboard||Contested)return false;
        Hold+=Dt;
        if(Hold<Need)return false;
        Hold=Need;return Finish(EEnd::Lift);
    }
};
struct FPay
{
    int Freight=0,Alloy=0,Mastery=0;
};
constexpr FPay Pay(const FManifest& Run,int Together,int Risk)
{
    if(Run.Stage!=EStage::Escaped||Run.Reason!=EEnd::Lift)return {};
    const int Freight=Run.Load+(Together==Wing?1:0)+Risk/2;
    return {Freight,Freight*9+6*Risk,Freight*35+15*Risk};
}
constexpr int Reinforcements(int Rank){return Rank>=3?2:1;}
constexpr int Cost(ECall Call){return Call==ECall::Barrage?2:Call==ECall::Shelters?1:0;}
constexpr float Cooldown(ECall Call,int Rank)
{
    return (Call==ECall::Barrage?15.f:12.f)-(Rank>=4?3.f:0.f);
}
constexpr int Officer(int Role,int Hero)
{
    constexpr int Main[]={24,17,41},Reserve[]={30,23,45};
    return Main[Role]==Hero?Reserve[Role]:Main[Role];
}
constexpr int Gun(int Role){return Role==0?0:Role==1?2:5;}
constexpr int Magazine(int Role){return Role==0?15:Role==1?6:4;}
constexpr float Interval(int Role){return Role==0?.37f:Role==1?.88f:1.45f;}
constexpr float Damage(int Role){return Role==0?4.8f:Role==1?17.f:24.f;}
constexpr float Range(int Role){return Role==0?2300.f:Role==1?1510.f:4200.f;}
constexpr float Health(int Role,int Rank){return (Role==0?94.f:Role==1?142.f:85.f)*(1.f+.05f*Rank);}
constexpr float Channel(EJob Job){return Job==EJob::Beacon?6.5f:Job==EJob::Listen?2.25f:1.f;}
constexpr int ThreatCap(int Pressure,bool Evac){return 7+Pressure+(Evac?3:0);}
constexpr float Interval(int Pressure,bool Evac,bool Side){return (Evac?2.65f:4.8f)-.2f*Pressure-(Side?.38f:0.f);}
}
