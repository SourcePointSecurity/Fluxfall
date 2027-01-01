#pragma once

// Unitless trajectory laws shared between hit tests and visible devices.
// A pulse samples the end of its travel interval. Slow frames step through
// every interval, including both halves of the counterweight's return.
namespace SignalCrew
{
constexpr double Fraction(double V){return V<0.?0.:V>1.?1.:V;}
// Visible strokes are a clipped subset of the simulated ray. Never project
// a solid from the eye, including when a sweep returns towards the player.
struct FStroke
{
    double First=0.,Last=1.,Thickness=0.;
    constexpr bool Visible()const{return Thickness>0.&&First<Last;}
};
constexpr FStroke Stroke(double A,double B,double Width,bool Full)
{
    constexpr double Near=142.;
    if((A<Near&&B<Near)||Width<=0.)return {};
    const double First=A<Near?(Near-A)/(B-A):0.;
    const double Last=B<Near?(Near-A)/(B-A):1.;
    const double Depth=A<Near||B<Near?Near:A<B?A:B;
    const double Maximum=Depth*(Full?.010:.0052);
    const double Requested=Full?Width*1.48:1.18;
    return {First,Last,Requested<Maximum?Requested:Maximum};
}
constexpr double FanRise(double T){return -8.+17.*Fraction(T);}
constexpr double FanWidth(double T){return 8.+22.*Fraction(T);}
constexpr double BellLeg(double T){return T<.5?Fraction(T*2.):Fraction(2.-T*2.);}
constexpr double BellSide(double T)
{
    const double Leg=BellLeg(T);
    return 4.*Leg*(1.-Leg)*(T<=.5?1.:-1.);
}
constexpr double Well(int Pulse){return Pulse%3==1?-.84:Pulse%3==2?.84:0.;}
constexpr double RailJoint(double T){return .16+.66*Fraction(T);}
constexpr double Cage(double T){return 1.18-.61*Fraction(T);}
constexpr double Drum(double T){return .65+.57*Fraction(T);}
constexpr double Pin(double T){return .94*(1.-Fraction(T));}
constexpr double Spiral(double T)
{
    const double V=1.-Fraction(T);
    return V*(.78+.42*V);
}
constexpr double Convoy(double T)
{
    // Two brief holds before the exit. The guard begins close enough to
    // catch a round during wind-up and follows the same plate as damage.
    const double V=Fraction(T);
    return V<.25?V*.72:V<.33?.18:V<.7?.18+(V-.33)*1.27:V<.77?.6499:.6499+(V-.77)*(.3501/.23);
}
static_assert(BellLeg(.5)==1.&&BellLeg(1.)==0.&&BellSide(.75)<0.);
static_assert(Well(0)==0.&&Well(1)<0.&&Well(2)>0.);
static_assert(Cage(1.)<Cage(0.)&&Spiral(1.)==0.&&Drum(1.)>Drum(0.));
static_assert(Convoy(0.)==0.&&Convoy(1.)>.9999999);
}
