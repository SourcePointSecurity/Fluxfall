#pragma once
#include <cmath>

// No gameplay clock except active sector time. The stamp is compared as a
// high-water mark so even an older checkpoint cannot pay a second time.
namespace DeadLetter
{
enum class EState { Absent, Asleep, Carry, Window, Normal, Heroic, Paid, Gone };
enum class ECue { None, Start, Raise, Carry, Boost, NormalPay, HeroicPay, Quiet };
constexpr int Alloy(bool Hero){return Hero?36:15;}
constexpr int Mastery(bool Hero){return Hero?125:55;}
constexpr int Post(int Seed,int Wave)
{
    if(Wave<1)return 0;
    const int Block=(Wave-1)/4;
    unsigned Key=unsigned(Seed)^unsigned(Block)*0x27d4eb2dU;
    Key^=Key>>15;Key*=0x846ca68bU;Key^=Key>>16;
    return 4*Block+(Block==0?2:1+int(Key%3U));
}
template<class Save>bool Credit(Save& P,int Room,bool Heroic)
{
    if(P.JourneyId!=1||P.Wave!=Room||Room<1||Room!=Post(P.CampaignSeed,Room)||P.RescuePaidWave>=Room)return false;
    P.RescuePaidWave=Room;
    P.AwardMastery(Mastery(Heroic));
    P.GrantAlloy(Alloy(Heroic));
    return true;
}
constexpr double Alert=.55,Decision=4.6,Challenge=.8,Lead=3.35,Delivery=5.75,Dash=3.8,Countdown=13.;
struct FSignal
{
    bool Near=false,Linked=false,Looking=false,Zoom=false,Idle=false,Enough=false;
};
struct FRun
{
    EState State=EState::Absent;
    double Elapsed=0.,Leg=0.,Hold=0.,Since=0.,Lost=0.;
    bool Primed=false;
    int Kills=0;
    bool Escort()const{return State==EState::Carry||State==EState::Window||State==EState::Normal||State==EState::Heroic;}
    bool Finished()const{return State==EState::Paid||State==EState::Gone;}
    bool Record(bool Linked)
    {
        if(State!=EState::Heroic||Since>=Countdown||!Linked||Kills>=2)return false;
        ++Kills;
        return true;
    }
    ECue Enter(EState Next,ECue Cue)
    {
        State=Next;Since=Hold=0.;return Cue;
    }
    ECue Finish()
    {
        return Enter(EState::Paid,State==EState::Heroic?ECue::HeroicPay:ECue::NormalPay);
    }
    ECue LostLink(){return Enter(EState::Gone,ECue::Quiet);}
    ECue Tick(double Dt,const FSignal& S)
    {
        if(!(Dt>0.)||State==EState::Absent)return ECue::None;
        if(Finished()){Since+=Dt;return ECue::None;}
        Since+=Dt;
        if(State==EState::Asleep)
        {
            Hold=S.Near&&S.Looking&&S.Idle&&!S.Zoom?Hold+Dt:0.;
            if(Hold+1.e-6>=Alert)return Enter(EState::Carry,ECue::Start);
            return ECue::None;
        }
        Elapsed+=Dt;
        Lost=S.Linked?0.:Lost+Dt;
        if(Lost>6.5||Elapsed>32.)return LostLink();
        if(State==EState::Carry)
        {
            if(S.Linked)Leg+=Dt/Lead;
            if(Leg>=1.-1.e-6){Leg=1.;return Enter(EState::Window,ECue::Raise);}
        }
        else if(State==EState::Window)
        {
            // Deliberate new ADS required. Carrying an existing zoom into
            // the stop cannot accidentally commit the optional gamble.
            if(!S.Zoom)Primed=true;
            Hold=Primed&&S.Zoom&&S.Looking&&S.Idle&&S.Near&&S.Enough?
                Hold+(Since>Decision?std::fmax(0.,Dt-(Since-Decision)):Dt):0.;
            if(Hold+1.e-6>=Challenge)return Enter(EState::Heroic,ECue::Boost);
            if(Since>=Decision-1.e-6)return Enter(EState::Normal,ECue::Carry);
        }
        else if(State==EState::Heroic)
        {
            Leg=std::fmin(2.,1.+Since/Dash);
            if(Leg>=2.-1.e-6&&Kills>=2&&S.Linked&&Since<=Countdown+1.e-6)return Finish();
            if(Since>=Countdown-1.e-6)return LostLink();
        }
        else if(State==EState::Normal)
        {
            if(S.Linked)Leg+=Dt/Delivery;
            if(Leg>=2.-1.e-6){Leg=2.;return Finish();}
        }
        return ECue::None;
    }
};
}
