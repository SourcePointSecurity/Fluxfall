#pragma once
#include "SlipstreamPath.h"

namespace Longreach
{
constexpr float Cycle=4.8f;
constexpr double Release=.842;
constexpr double Delivery=3040.;
struct FTrace
{
    using V=Slipstream::V;
    V From,Along,Across;
    double Length=0,Shift=0,Duration=1;
    static bool Facing(V Direction,V Sight)
    {
        // Aim, never move-stick position, selects a launch.
        return Direction.Dot(Sight)>.814&&std::abs(Sight.Z)<.56;
    }
    void Make(V Origin,V Direction,V Start)
    {
        Along=Direction;
        Across={-Along.Y,Along.X,0.};
        From=Start;
        Length=Delivery-(Start-Origin).Dot(Along);
        Shift=(Start-Origin).Dot(Across);
        Duration=Length/2390.;
    }
    double Input(double Rail,double Gesture,double Dt)const
    {
        return Rail+Slipstream::Limit(Slipstream::Limit(Gesture,-1.,1.)*224.-Rail,-498.*Dt,498.*Dt);
    }
    double Progress(V Here)const
    {
        return Slipstream::Limit((Here-From).Dot(Along)/Length,0.,1.);
    }
    V At(double T,double Rail)const
    {
        const double Mix=Slipstream::Ease(Slipstream::Limit(T*1.8,0.,1.));
        V P=From+Along*(T*Length)+Across*((Rail-Shift)*Mix);
        P.Z=Slipstream::Blend(From.Z,114.,T)+844.*T*(1.-T);
        return P;
    }
    // A handoff retains ownership of the same arc ticket, with one
    // small immediate reward. The normal blue-arc hit still matters.
    static bool Match(double Gap,double Progress)
    {
        return Gap<3.&&Progress>=.33&&Progress<Release;
    }
};
struct FFlight
{
    FTrace Path;
    int32_t Current=-1,Station=-1,Count=0,Transfers=0,Cuts=0,Brakes=0,Released=0,Rejected=0;
    float Chime=0,Gain=0,Linked=0,Stalled=0,Denied=0,Blend=0;
    bool Aligned=false,Present=false;
    double Phase=0,Rail=0;
    Slipstream::V Goal;
    bool Active()const{return Current>=0;}
};
}

