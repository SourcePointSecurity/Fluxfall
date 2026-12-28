#pragma once
#include <cmath>

// Analytic, seekable motions. The actual portcullis follows this curve, and
// the stage collision is never put back over the player during an encounter.
namespace TheatreClock
{
inline double Ease(double T){return T<=0.?0.:T>=1.?1.:T*T*(3.-2.*T);}
inline double Part(double T){return T-std::floor(T);}
inline double Salt(int I,int Stream){return Part(.754877666*(I+1)+.56984029*(Stream+1)+.17385*(I+1)*(Stream+1));}
inline double Raise(double T){return Ease((T-.34)/.91);}
inline double Slide(double T){return Raise(T)*696.;}
inline bool Pass(double T){return T>=.79&&Slide(T)>275.;}
inline double Latch(double T){return 90.*Ease(T/.39)+90.*Raise(T);}
inline double After(double T){return Ease((T-.28)/2.2);}
inline double Cloth(double T,int I)
{
    const double D=.64*std::sin(T*1.8+I*2.71)+.27*std::sin(T*2.83+I*.91)+.09*std::cos(T*4.+I*3.11);
    return D*6.;
}
inline double Hoist(double T)
{
    // Two ends of a counterweight, 1 revolution per 13 s.
    return std::sin(.483321946706122*T);
}
inline double Traverse(double T){return 420.*std::sin(.207423334*T);}
inline double Tide(double T){return 12.*std::sin(.844*T)+5.*std::sin(.651*T)+2.*std::cos(1.821*T);}
inline double Glance(double T,int I){return .51+.31*std::sin(T*.841+I*3.023)+.18*std::cos(T*1.54+I*.709);}
inline double LockPower(double T){return .55+.45*Ease(T/.25)-.63*Raise(T);}
inline double Brass(double T){return 1.-Ease((T-800.)/625.);}
}
