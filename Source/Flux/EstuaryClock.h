#pragma once
#include <cmath>

// Stateless motion in seconds. Cargo follows the tangent everywhere,
// including at the two wide banks over the gardens.
namespace EstuaryClock
{
constexpr double Rad=57.29577951308232;
struct FCargo { double X,Y,Z,Heading,Heel; };
inline FCargo Packet(double T)
{
    const double A=T*.09817477042468103+.1;
    const double S=std::sin(A),C=std::cos(A),B=std::sin(A*2.);
    return {6990.*C,5380.*S-1380.*C,2670.+224.*B,
        Rad*std::atan2(5380.*C+1380.*S,-6990.*S),7.*B};
}
inline double Phase(double Q){return Q-std::floor(Q);}
inline double Ease(double Q)
{
    return Q<=0.?0.:Q>=1.?1.:Q*Q*(3.-2.*Q);
}
inline double Sway(double T,int I)
{
    return .52*std::sin(T*1.38+I*1.3)+.29*std::sin(T*1.91+I*2.1)+.19*std::cos(T*3.06+I*.85);
}
inline double Mix(double Start,double End,double Rate,double Step)
{
    return Start+(End-Start)*(-std::expm1(-Rate*Step));
}
inline double Turn(double Start,int I,double Charge,double After,double Elapsed)
{
    // Trapezoidal integral so that re-arming doesn't kick the shaft.
    return Start+(I==0?8.:I==1?-15.:19.)*(1.+.96*(After+Charge))*Elapsed;
}
inline double Seed(int A,int B)
{
    return Phase((A+1)*.7548776662466927+(B+1)*.5698402909980532+(A+1)*(B+1)*.11779823);
}
}
