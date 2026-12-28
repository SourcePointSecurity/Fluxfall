#pragma once
#include <cmath>
namespace SignalPlan
{
// This axis is shared by the physical reflector, visible shaft, illumination
// and the quest's measurements. The rack dwells at its turnarounds.
inline double OpticalYaw(double Seconds)
{
    return 180.+47.*std::sin(Seconds*.411-.84);
}
inline double Gust(double Seconds,int I)
{
    return .63*std::sin(Seconds*3.14+.69*I)+.24*std::sin(Seconds*4.91+.24*I)
        +.13*std::sin(Seconds*1.7+.47*I);
}
inline double Brightness(bool On,int Done)
{
    return On?1.:.28+.13*Done;
}
inline double Track(double Current,double Target,double Elapsed)
{
    return Current+(Target-Current)*(1.-std::exp(-Elapsed*2.6));
}
}
