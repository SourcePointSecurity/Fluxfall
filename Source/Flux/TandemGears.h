#pragma once
#include "TandemLedger.h"
#include <cmath>

// Dimensioned in wrist centimeters. Stateless time sampling keeps the animation
// continuous across weapon swaps, offscreen culling and frame-rate changes.
namespace TandemMark
{
template<class S> int Key(const S& P)
{
    if(P.JourneyId!=1||P.PeakCrest<1||P.PeakCrest>3)return -1;
    const int Z=P.PeakCrest-1;
    if(TandemRun::Clears(P,Z)<=0)return -1;
    return Z+(TandemRun::Best(P,Z)>=12?3:0);
}
struct FMotion { double Yaw,Lift; int Glow; };
inline double Ease(double T)
{
    return T<=0?0:T>=1?1:T*T*(3-2*T);
}
inline FMotion Sample(int K,double Clock,double Reload,double Cast)
{
    const double Sweep=Ease(Reload/.20)*Ease((1.-Reload)/.30);
    const double U=1.-Cast/.4;
    const double Reach=Ease(U/.24)*Ease((1.-U)/.40);
    const double Pulse=Reach>Sweep?Reach:Sweep;
    const double T=std::fmod(Clock,180.);
    const double Cycle=std::sin(T*3.141592653589793/2.);
    const double Ratchet=T*2.;
    const double Tooth=std::floor(Ratchet);
    const int Glint=int(11.+2.*Cycle+6.*Pulse)+(K>=3?3:0);
    switch(K%3)
    {
        case 0:return {20.*T+14.*Cycle+34.*Pulse,.49+.035*Cycle+.178*Pulse,Glint};
        case 1:return {-40.*(Tooth+Ease((Ratchet-Tooth)/.53))-58.*Pulse,.51+.03*Cycle+.13*Pulse,Glint};
        default:return {-32.*T+71.*Pulse,.52-.04*Cycle+.13*Pulse,Glint};
    }
}
// Bound the entire lifted head and shoe and reserve the central .08 radian cone.
inline bool Safe(double Forward,double Side,double Height)
{
    const double Gap=3.35+.081*Forward;
    return Forward>15.&&Side*Side+Height*Height>Gap*Gap;
}
}
