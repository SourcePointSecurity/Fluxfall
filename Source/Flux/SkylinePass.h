#pragma once
#include <cmath>

namespace SkylineCourse
{
// Radius has a minimum at 3 pi / 2. Once we pass the closest point to
// the yard centre, no menu or interruption can queue a later replay.
struct FPass
{
    bool Spent=false;
    static double Orbit(double T,int District,int Mood)
    {
        const double Phase=.65*(.082*T+District*.751+Mood*.541);
        return std::floor((Phase-4.71238898038469)/6.283185307179586);
    }
    bool Cross(double A,double B,int District,int Mood)
    {
        if(Spent||B<=A||Orbit(A,District,Mood)>=Orbit(B,District,Mood))return false;
        Spent=true;
        return A>0.&&B-A<=.24;
    }
};
}
