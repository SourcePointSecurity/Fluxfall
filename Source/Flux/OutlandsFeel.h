#pragma once
#include <cmath>

// Time constants and release thresholds are shared by the frame code and
// the portable response checks. No changes to the user's aim calibration.
namespace Outland::Feel
{
inline double Smooth(double From,double To,double Rate,double Dt)
{
    if(Dt<=0.)return From;
    const double Value=To+(From-To)*std::exp(-Rate*(Dt>.05?.05:Dt));
    return std::abs(Value-To)<.000001?To:Value;
}
inline double Shoulder(double Current,bool Left,double Dt)
{
    // A 220 ms half orbit has zero side velocity at each shoulder. Recover
    // phase from the last sample so a reversal cannot jump to the other arc.
    if(Dt<=0.)return Current;
    constexpr double HalfPi=1.57079632679489662;
    const double Phase=std::asin(Current<-1.?-1.:Current>1.?1.:Current);
    const double Advance=(Left?-1.:1.)*(2.*HalfPi/.22)*(Dt>.05?.05:Dt);
    const double Next=Phase+Advance;
    return Next<=-HalfPi?-1.:Next>=HalfPi?1.:std::sin(Next);
}
inline float Duck(float Current,bool Tucked,double Dt)
{
    return float(Smooth(Current,Tucked?1.:0.,18.609296,Dt));
}
inline double Reach(double Arm,double Limit,double Dt)
{
    return Limit<=Arm?Limit:Smooth(Arm,Limit,11.5,Dt);
}
inline double Guide(double Inverse,double Range,double Dt)
{
    // Depth affects orientation, never impact or shot direction. Filtering
    // inverse distance avoids bias toward long shots as a target crosses.
    const double Goal=1./(Range<480.?480.:Range>4200.?4200.:Range);
    return Inverse<=0.?Goal:Smooth(Inverse,Goal,13.5,Dt);
}
constexpr bool HideRig(bool Hidden,double Radius,double Height)
{
    return Hidden?Radius<78.&&Height<162.:Radius<58.&&Height<144.;
}
struct FRelease
{
    double Withdraw=0,Turn=0;
    bool Fenced=false;
    void Reset(){Withdraw=Turn=0.;}
    void Observe(bool Interrupted,bool Neutral)
    {
        if(Interrupted){Fenced=true;Reset();}
        else if(Neutral)Fenced=false;
    }
    bool Leave(double Pull,double Facing,double Dt,bool Keyboard)
    {
        if(Fenced&&!Keyboard){Reset();return false;}
        Dt=Dt<0.?0.:Dt>.05?.05:Dt;
        Withdraw=Pull>.49?Withdraw+Dt:0.;
        Turn=Facing>.72?Turn+Dt:0.;
        return Pull>=.87||Withdraw>=.070||Turn>=.15;
    }
};
}
