#pragma once
#include <cmath>

namespace WatchPlan
{
struct FClock
{
    static constexpr double Tau=6.2831853071795864769;
    static constexpr double Lip=205.;
    static double Ease(double T){return T<=0.?0.:T>=1.?1.:T*T*(3.-2.*T);}
    static double Stroke(int Arena){return Arena==0?15.8:Arena==1?12.6:18.4;}
    static double Reach(int Arena,double X)
    {
        // Physical linkages are periodic under time reversal as well.
        const double A=.5-.5*std::cos(Tau*X/Stroke(Arena));
        if(Arena==1)return 882.*Ease(A);
        if(Arena==2)return 768.*Ease(A);
        return 152.*A;
    }
    static double Sweep(int Arena,double X)
    {
        if(Arena==0)return 360.*X/Stroke(Arena);
        if(Arena==1)return 9.*std::sin(Tau*X/Stroke(Arena));
        return -18.+36.*Ease(.5-.5*std::cos(Tau*X/Stroke(Arena)));
    }
    static bool Intent(double Dist,double Feet,double Forward,double Move)
    {
        return Dist<=Lip&&std::abs(Feet-512.)<=15.&&Forward>.77&&Move>.52;
    }
    static double Horizon(double Gravity,double Rise)
    {
        // Air time for a 512 cm descent. Incoming vertical speed is overridden.
        return (Rise+std::sqrt(Rise*Rise+1024.*Gravity))/Gravity;
    }
    static double LaunchZ(int Arena){return Arena==0?478.:Arena==1?431.:529.;}
    static double Planar(int Arena,double StartRadius,double Gravity)
    {
        const double V=(StartRadius-1160.)/Horizon(Gravity,LaunchZ(Arena));
        return V>3025.?3025.:V;
    }
};
}
