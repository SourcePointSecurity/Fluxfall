#pragma once
#include <cmath>
// Shared travel maths for the live rig, wardrobe collision probes and native replay.
namespace PassagePlan
{
struct FClock
{
    static constexpr double Tau=6.2831853071795864769;
    static constexpr double Spread=352.;
    static constexpr double Shutter=1.38;
    static double Sag(int District,double A){return (District==2?0.:District==0?186.:143.)*A*(1.-A)*4.;}
    static double Duration(int District){return District==0?25.8:District==1?31.:15.4;}
    static double Trip(int District,double Time,int Lane)
    {
        const double Travel=std::cos(Tau*Time/Duration(District));
        return .5+(Lane==1?.444:-.444)*Travel;
    }
    static double Gap(double ClockTime)
    {
        if(ClockTime>=Shutter)return 1.;
        if(ClockTime<=0.)return 0.;
        const double A=ClockTime/Shutter;
        return A*A*(3.-2.*A);
    }
    static double Grade(int District,double A,double Length,double Rise)
    {
        const double DZ=Rise-(District==2?0.:District==0?186.:143.)*4.*(1.-2.*A);
        return std::atan2(DZ,Length)*360./Tau;
    }
    static double Return(double Time){return .5-.5*std::cos(Tau*Time/5.7);}
};
}
