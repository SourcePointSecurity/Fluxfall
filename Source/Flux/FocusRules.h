#pragma once
#include "SightlineRules.h"

// Common policy for controller movement and replay tests. No HUD, actors or input bindings.
namespace FocusPad
{
using FluxPad::Bound;
using FluxPad::FPair;
inline double Fraction(double Value,double Target,double Dt)
{
    // Exactly FInterpTo(16) at 60 Hz. Integrate one 60 Hz envelope over
    // the measured frame instead of flooring a low-rate ramp to one step.
    const double Result=Target+(Value-Target)*std::exp(-18.609295698*Bound(Dt,0.,.05));
    return std::abs(Result-Target)<.0001?Target:Result;
}
inline FluxPad::FSmoothed Turn(FPair Previous,FPair Target,double Dt,bool Radial)
{
    // Old 60 Hz classic step accumulates ~14.58ms of turn lag. Preserve its
    // integral, including quick aim strokes, at every supported frame rate.
    // Rest or reversal on one axis must not drag it into the other.
    if(Previous.X*Target.X<=0.)Previous.X=0.;
    if(Previous.Y*Target.Y<=0.)Previous.Y=0.;
    return FluxPad::Filter(Previous,Target,Dt*(Radial?1.:1./(44.*(1./32.-1./60.))));
}
inline double Scope(bool Active,double Zoom,double Blend)
{
    // Relative to the normal 68 degree ADS view. Keep hip fire and the
    // standard rifle unchanged. Never accelerate shallow magnifications.
    if(!Active||Zoom<=26.||Blend<=0.)return 1.;
    constexpr double HalfRad=.008726646259971648;
    const double T=Bound(Blend,0.,1.);
    return std::tan((94.-T*Bound(Zoom,26.,76.))*HalfRad)/std::tan((94.-26.*T)*HalfRad);
}
inline double Score(double Error,bool Same)
{
    return Error<5.?Error-(Same?.37:0.):10.;
}
struct FAdjust
{
    double Brake=0.,Pull=0.;
};
inline FAdjust Adjust(double Gap,double Along,double Travel,double Intent,double Gain,double Dt)
{
    // Along is the signed cosine between manual aim and target correction.
    // Aim-away and flicks veto both effects, including tracked targets.
    if(Gain<=0.||Gap>=5.||Dt<=0.||Intent>=.82||(Travel>.000001&&Along<-.12))return {};
    const double Weight=Bound((.82-Intent)/.38,0.,1.)*Bound((5.-Gap)/1.1,0.,1.);
    const double Ease=Bound((Gap-.34)/1.2,0.,1.);
    const double Near=Bound((3.6-Gap)/2.1,0.,1.);
    const double Brake=Travel>.000001?.36*Near*Weight*Bound(Gain,0.,1.5):0.;
    const double Pull=FluxPad::AssistAlpha(Gain,Dt)*Weight*Ease*(Travel>.000001?.32:1.);
    return {Brake,Pull};
}
// Legacy charge weapons consume a digital pull. Don't synthesize a
// release because one analog reading grazed the actuation threshold.
inline bool Pull(bool WasDown,double Depth,bool Enabled)
{
    return Enabled&&Depth>(WasDown?.18f:.22f);
}
inline double DashLens(double Evade,double Motion)
{
    return Motion>.5?Bound(Evade*42.,0.,10.):0.;
}
}
