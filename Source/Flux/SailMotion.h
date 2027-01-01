#pragma once
#include <cmath>

// In centimetres, degrees and seconds. Gameplay never reads this solver.
// Scene wind points along the same +Y axis as the harbour particles.
namespace Mainsail
{
constexpr double Radians=0.017453292519943295;
constexpr double Clamp(double X,double Low,double High){return X<Low?Low:X>High?High:X;}
constexpr double Unit(double X){return Clamp(X,0.,1.);}
constexpr double Weight(double Z,double Length)
{
    return Unit((-Z-12.)/(Length>13.?Length-12.:1.));
}
constexpr double Fit(double Height,double Length)
{
    // Keep six cm between the hem and the feet when crouching or vaulting.
    return Length>0.?Clamp((Height-6.)/Length,.36,1.):1.;
}
struct FSpring
{
    double Place=0.,Speed=0.;
    void Chase(double Goal,double Dt,double Rate,double Low,double High)
    {
        // Closed form for critical damping. Even an uneven device cadence
        // can't explode the response or carry momentum through a hard stop.
        const double Q=Place-Goal;
        const double V=Speed+Q*Rate;
        const double Air=std::exp(-Rate*Dt);
        const double Next=Goal+(Q+V*Dt)*Air;
        Place=Clamp(Next,Low,High);
        Speed=Place==Next?(Speed-V*Rate*Dt)*Air:0.;
    }
};
struct FShape
{
    double Drag=0.,Side=0.,Rise=0.,Twist=0.;
    double X=1.,Y=0.,Wave=0.,Curl=0.;
};
struct FMotion
{
    bool Awake=false;
    double LastYaw=0.,Clock=0.;
    FSpring Drag,Side,Rise,Twist;
    FShape Now,Before;
    void Sleep(){*this={};}
    void Step(double Dt,double Yaw,double Forward,double Right,double Up,
              double Duck,double Wind,double Release,bool Enabled)
    {
        if(!Enabled||!std::isfinite(Yaw)||!std::isfinite(Dt)||!std::isfinite(Forward)||
           !std::isfinite(Right)||!std::isfinite(Up)||!std::isfinite(Duck)||
           !std::isfinite(Wind)||!std::isfinite(Release)){Sleep();return;}
        Dt=Clamp(Dt,0.,1./12.);
        if(Dt<=0.){Before=Now;return;}
        const bool Begin=!Awake;
        const double Turn=Begin?0.:Clamp(std::remainder(Yaw-LastYaw,360.)/(Dt*228.),-1.,1.);
        Awake=true;
        LastYaw=Yaw;
        const double X=std::cos(Yaw*Radians),Y=std::sin(Yaw*Radians);
        const double Run=Clamp(Forward/580.,-1.,1.);
        const double Slip=Clamp(Right/580.,-1.,1.);
        const double Jump=Unit(std::abs(Up)/560.);
        const double Crouch=Unit(Duck);
        const double Kick=Unit(Release);
        const double Breeze=Clamp(Wind,0.,2.25);
        Clock=std::fmod(Clock+Dt*(2.18+1.09*Breeze+4.22*std::abs(Run)),6.283185307179586);
        // Separate response rates let the hem catch the wind after the
        // shoulders change direction and settle again after a leap.
        const double Draft=Clamp(.32+Breeze*(.39+.26*std::sin(Clock))-Run*.21,0.,1.65);
        const double Tail=4.88+13.*Run+Jump*5.+5.*std::abs(Slip)+Kick*13.-Y*Draft*3.;
        Drag.Chase(Clamp(Tail,1.,25.)*(1.-.34*Crouch),Dt,12.,0.,25.);
        Side.Chase(X*Draft*4.56-Slip*11.+12.*Turn,Dt,9.3,-18.,18.);
        Rise.Chase(8.1*Jump+5.*std::abs(Run)+4.6*Crouch+5.*Kick,Dt,10.4,0.,17.);
        Twist.Chase(4.7*Turn+1.6*Slip+1.59*std::sin(Clock),Dt,10.,-6.,6.);
        const double Amplitude=Clamp(.54+Draft*.75+std::abs(Run)+Kick,.45,2.74);
        Before=Now;
        Now={Drag.Place,Side.Place,Rise.Place,Twist.Place,X,Y,
             Amplitude*std::sin(Clock),Amplitude*std::cos(Clock)};
        if(Begin)Before=Now;
    }
};

// Independent CPU reference for the two material passes and the fit tests.
// Both the clasp and the first twelve cm remain rigid in every pose.
struct FOffset { double X,Y,Z; };
inline FOffset Sample(const FShape& Data,double Across,double T)
{
    const double U=Clamp(Across,-1.,1.),V=Unit(T);
    const double Hem=V*V*(1.62-.62*V);
    const double Phase=V*4.8-U*2.09;
    const double Ripple=Data.Wave*std::cos(Phase)-Data.Curl*std::sin(Phase);
    const double Fan=U*Data.Twist;
    const double Rear=Clamp(Data.Drag+Fan+Ripple,0.,64.);
    const double Sway=Data.Side+.48*Ripple;
    const double Lift=Clamp(Data.Rise+.42*Fan+.54*Ripple,0.,64.);
    return {Hem*(-Data.X*Rear-Data.Y*Sway),Hem*(-Data.Y*Rear+Data.X*Sway),Hem*Lift};
}
}
