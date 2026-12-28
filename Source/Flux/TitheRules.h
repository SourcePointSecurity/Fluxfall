#pragma once
#include <cmath>
#include "RescueRules.h"

namespace SkyTithe
{
// One transit in one of the two ordinary rooms the letter doesn't visit.
// The first chapter introduces escort on 2 and interception on 3.
constexpr int Visit(int Seed,int Wave)
{
    if(Wave<=0)return 0;
    const int Origin=((Wave-1)/4)*4;
    if(!Origin)return 3;
    unsigned H=unsigned(Seed)+unsigned(Origin)*0x83597bcdu;
    H=(H^(H>>16))*0x7feb352du;
    const int Letter=DeadLetter::Post(Seed,Wave);
    const int Which=Origin+1+int((H^(H>>9))&1u);
    return Which+(Which>=Letter?1:0);
}
enum class EPath : unsigned char { Cash, Race, Duel };
enum class EStage : unsigned char { Absent, Drift, Lower, Bid, Fly, Coast, Tell, Break, Paid, Gone };
enum class EMark : unsigned char { None, Core, Fork, Gun };
enum class EBeat : unsigned char { Quiet, Catch, Send, Gate, Wind, Impact, Crack, Bank, Leave };
constexpr int Metal(EPath P){return P==EPath::Duel?34:P==EPath::Race?28:12;}
constexpr int Weapon(EPath P){return P==EPath::Race?120:45;}
constexpr int Book(EPath P){return P==EPath::Duel?65:0;}
constexpr double Delay=1.32,Choose=10.,Lap=6.8,Charge=1.85,Radius=247.,Grab=172.,BaseRange=175.;
inline double Unit(double X){return X<0?0:X>1?1:X;}
inline double Ease(double X){X=Unit(X);return X*X*(3.-2.*X);}
inline double RadiusAt(EMark Mark,double Depth)
{
    if(Depth<31.||Depth>2900.||Mark==EMark::None)return 0.;
    const bool Core=Mark==EMark::Core;
    const double Lo=Core?36.:35.,Hi=Core?59.:72.;
    const double RadiusCm=Core?34.+.012*Depth:33.+.019*Depth;
    return RadiusCm<Lo?Lo:RadiusCm>Hi?Hi:RadiusCm;
}
inline bool Threatened(double Distance,double Height)
{
    return Distance<=Radius&&Height> -87.&&Height<87.;
}
inline double Glide(double Time){return 1.+.73*std::sin(.67*Time+.12);}
inline double Flyway(double Dock,bool Outbound,double Seconds)
{
    return Dock+(Outbound?2.-Dock:-Dock)*Ease(Seconds/3.7);
}
template<class S>bool Pay(S& P,int Wave,EPath How)
{
    if(Wave<1||P.Wave!=Wave||P.JourneyId!=1||P.TithePaidWave>=Wave||Visit(P.CampaignSeed,Wave)!=Wave)return false;
    P.TithePaidWave=Wave;
    P.GrantAlloy(Metal(How));
    P.AwardMastery(Weapon(How));
    if(Book(How))P.AwardSpellXP(P.SpellSlot(0),Book(How));
    return true;
}

struct FSample
{
    EMark Tap=EMark::None;
    bool Base=false,Gate=false,Far=false,Line=false;
};
struct FRun
{
    EStage Stage=EStage::Absent;
    EPath Payoff=EPath::Cash;
    double Age=0.,Since=0.,Loss=0.,Clock=0.;
    int Wins=0,Slips=0;
    bool Away=false,Reverse=false;
    bool Engaged()const{return Stage>=EStage::Lower&&Stage<=EStage::Break;}
    bool Terminal()const{return Stage==EStage::Paid||Stage==EStage::Gone;}
    EMark Vent()const{return Wins==0?EMark::Gun:EMark::Fork;}
    bool Last()const{return (Wins==1)!=Reverse;}
    EBeat Enter(EStage Next,EBeat Event)
    {
        Stage=Next;Since=0.;return Event;
    }
    EBeat Collect(){return Engaged()?Enter(EStage::Paid,EBeat::Bank):EBeat::Quiet;}
    EBeat Close(){return Engaged()?Collect():Enter(EStage::Gone,EBeat::Leave);}
    EBeat Step(double Dt,FSample In)
    {
        if(!(Dt>0.&&Dt<=.25)||Stage==EStage::Absent)return EBeat::Quiet;
        Since+=Dt;Age+=Dt;
        if(Terminal())return EBeat::Quiet;
        if(Stage==EStage::Drift){
            if(In.Tap==EMark::Core)return Enter(EStage::Lower,EBeat::Catch);
            return EBeat::Quiet;
        }
        if(Stage==EStage::Lower){
            if(Since+1.e-6>=Delay){Away=!In.Base;return Enter(EStage::Bid,EBeat::Quiet);}
            return EBeat::Quiet;
        }
        if(Stage==EStage::Break){
            if(Since>=.54)return Collect();
            return EBeat::Quiet;
        }
        if(Stage==EStage::Bid){
            if(!In.Base)Away=true;
            if(Since<=Choose+1.e-6){
                if(In.Tap==EMark::Fork)return Enter(EStage::Fly,EBeat::Send);
                if(In.Tap==EMark::Gun)return Enter(EStage::Coast,EBeat::Send);
                if(Away&&In.Base)return Collect();
            }
            if(Since>=Choose)return Collect();
            return EBeat::Quiet;
        }
        if(Stage==EStage::Fly){
            if(In.Gate&&Since<=Lap+1.e-6){
                if(++Wins==2){
                    Payoff=EPath::Race;
                    return Enter(EStage::Break,EBeat::Gate);
                }
                return Enter(EStage::Fly,EBeat::Gate);
            }
            if(Since>=Lap)return Collect();
            return EBeat::Quiet;
        }
        // Do not project a tell at a different level or on the other side
        // of a wall. Leaving the engagement always preserves the basic box.
        Clock+=Dt;
        Loss=In.Far?Loss+Dt:0.;
        if(Clock>=18.||Loss>=3.4)return Collect();
        if(Stage==EStage::Coast){
            if(Since>=.99&&In.Line)return Enter(EStage::Tell,EBeat::Wind);
            return EBeat::Quiet;
        }
        if(Stage==EStage::Tell){
            if(In.Tap==Vent()&&Since<=Charge+1.e-6){
                if(++Wins==2){
                    Payoff=EPath::Duel;
                    return Enter(EStage::Break,EBeat::Crack);
                }
                return Enter(EStage::Coast,EBeat::Crack);
            }
            if(Since+1.e-6>=Charge){
                ++Slips;
                return Enter(Slips>=3?EStage::Break:EStage::Coast,EBeat::Impact);
            }
        }
        return EBeat::Quiet;
    }
};
}
