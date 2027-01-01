#pragma once
#include "OperatorSignals.h"
#include <cmath>

// Projection-space limits apply to each *end* of a stroke. Perspective
// interpolation keeps an eye-bound ray narrow when it approaches the lens.
namespace SignalCrew::Wake
{
constexpr int Capacity=144,MaxArcs=12;
constexpr double Radius=.037;
constexpr double Coverage(bool Full){return Full?.036:.011;}
constexpr double Half(double Requested,bool Full)
{
    const double Wide=.00112+.00049*Requested;
    return Full?(Wide>.0036?.0036:Wide):(Wide>.00136?.00136:Wide);
}
constexpr double Along(double ScreenFraction,double Depth0,double Depth1)
{
    const double First=Depth0*ScreenFraction;
    return First/(First+Depth1*(1.-ScreenFraction));
}
struct FWindow
{
    double Left=1.,Right=1.;
    constexpr bool Split()const{return Right>Left;}
};
inline FWindow Sight(double X0,double Y0,double X1,double Y1)
{
    const double DX=X1-X0,DY=Y1-Y0;
    const double Len=DX*DX+DY*DY;
    if(Len<1.e-12)return X0*X0+Y0*Y0<Radius*Radius?FWindow{0.,1.}:FWindow{};
    const double Pivot=-(X0*DX+Y0*DY)/Len;
    const double X=X0+Pivot*DX,Y=Y0+Pivot*DY;
    const double Delta=Radius*Radius-X*X-Y*Y;
    if(Delta<=0.)return {};
    const double Span=std::sqrt(Delta/Len);
    return {Fraction(Pivot-Span),Fraction(Pivot+Span)};
}
constexpr float DisplayPose(float Remaining,float Left)
{
    // Retain the existing .4 s wind-up, hold the wrist through the pulses,
    // and use the same authored withdrawal at the end of the cast.
    const float Show=Left>.173f?.173f:Left;
    return Remaining>Show?Remaining:Show;
}
static_assert(Half(10.,true)<=.0036&&Half(10.,false)<Half(1.,true));
static_assert(Along(.5,200.,800.)==.2&&DisplayPose(0,.5f)==.173f);
}
