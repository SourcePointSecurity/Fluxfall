#pragma once
#include "CrewRules.h"

// Times measured in seconds of live simulation. Gun releases own a credit,
// while all damage sources and the shape of a cast stay pinned at launch.
namespace FurnaceLogic
{
constexpr float OutSpeed=3800.f, ReturnSpeed=3400.f, Fuse=.68f, Brake=.55f;
constexpr float MaxFlight=4.5f, SampleTime=.10f;
constexpr double CrossReach=1600., CrossWidth=500., CrossDepth=145., SkyReach=2400.;
constexpr unsigned Next(unsigned Epoch){return Epoch==~0u?1u:Epoch+1u;}
constexpr bool Eligible(int Owner,int Source,int Pilot,unsigned Epoch,unsigned Shot,bool Used)
{
    return !Used&&Epoch!=0&&Epoch==Shot&&Owner==Source&&Source==Pilot;
}

enum class EPass { Idle, Out, Wait, Back };

struct FSpin
{
    EPass Pass=EPass::Idle;
    int Charge=0;
    float Hold=0;
    void Start(){Pass=EPass::Out;Charge=0;Hold=0;}
    bool Power(const Crew::FCast& S,bool& Used)
    {
        if(Used||S.Hero!=Crew::Juno||Charge>=S.Capacity||(Pass!=EPass::Out&&Pass!=EPass::Wait))return false;
        ++Charge;Used=true;
        return true;
    }
    bool Reached(const Crew::FCast& S)
    {
        if(Pass==EPass::Out){Pass=EPass::Wait;Hold=S.Duration;return false;}
        Pass=EPass::Idle;return true;
    }
    // Keep the part of a frame after recall. A low frame rate cannot
    // amplify the charge or silently erase part of the return sweep.
    void Wait(float& Time)
    {
        if(Pass!=EPass::Wait)return;
        if(Time<Hold){Hold-=Time;Time=0;}
        else {Time-=Hold;Hold=0;Pass=EPass::Back;}
    }
};

struct FFracture
{
    int Remaining=0;
    float Until=0,Bonus=0;
    void Set(const Crew::FCast& S,float Now)
    {
        Remaining=S.Hero==Crew::Cairn?S.Capacity:0;
        Until=Now+S.Mark;Bonus=S.Control;
    }
    bool Live(float Now) const {return Remaining>0&&Now<Until;}
    float Hit(float Now,bool& Used)
    {
        if(Used||!Live(Now))return 1.f;
        --Remaining;Used=true;
        return 1.f+Bonus;
    }
};

// A blocked arc costs neither ammunition nor a queued instant volley.
// Search again briefly, then pack away when the battery expires.
struct FRack
{
    float Ready=Brake;
    int Fired=0;
    bool CanFire(const Crew::FCast& S,float Time) const
    {
        return S.Hero==Crew::Cairn&&Time>=Ready&&Time<S.Duration&&Fired<S.Shots;
    }
    void Commit(const Crew::FCast& S,float Time,bool Shot)
    {
        if(!CanFire(S,Time))return;
        if(Shot)++Fired;
        Ready=Time+(Shot?S.Interval:.12f);
    }
};

constexpr double Arch(double Fraction){return 4.*Fraction*(1.-Fraction);}
constexpr bool InBand(double Side,double Depth,double Height)
{
    return Side>=-CrossWidth&&Side<=CrossWidth&&Depth>=-CrossDepth&&Depth<=CrossDepth&&Height>=-175&&Height<=175;
}
constexpr float FollowDamage(int Level){return 56.f+2.6f*Crew::Bound(Level,1,100000000);}
}
