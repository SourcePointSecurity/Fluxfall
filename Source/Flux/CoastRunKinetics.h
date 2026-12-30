#pragma once
#include "CoastRunRules.h"
#include "WildcoastRules.h"
#include <cmath>

namespace CoastRun
{
inline constexpr double Turn=6.283185307179586,ArcLength=Turn*.5;
inline double Wrap(double Value){return Value-std::floor(Value);}
inline double Clamp(double Value){return Value<0.?0.:Value>1.?1.:Value;}
inline double Smooth(double Value)
{
    const double A=Clamp(Value);
    return A*A*(3.-2.*A);
}
inline double Wave(double Distance,double HalfLength)
{
    const double A=Clamp(1.-std::abs(Distance)/HalfLength);
    return A*A*(3.-2.*A);
}
inline double Answer(double Since)
{
    return Smooth(Since/.28)*(1.-Smooth((Since-.28)/2.12));
}

// Every showpiece is posed in its mount's local coordinate system. The
// breast and both fins of the reef ray share one uninterrupted flight arc.
struct FPose
{
    double X=0.,Y=0.,Z=0.,Pitch=0.,Yaw=0.,Roll=0.;
    double Scale=1.,Stretch=1.,Flap=0.,Spray=0.;
};

inline FPose Pose(int Kind,double Seconds,double Response)
{
    FPose V;
    switch(Kind)
    {
    case Wildcoast::Cinder:
    {
        // Four settling beats followed by a short pressurized eruption.
        const double Phase=Wrap(Seconds/6.8);
        const double Jet=Wave(Phase-.33,.24)+.39*Wave(Phase-.71,.15);
        V.Z=605.;
        V.Yaw=Seconds*13.;
        V.Stretch=.24+.07*std::sin(Seconds*3.9)+1.11*Jet+.36*Response;
        V.Spray=.3+.7*Jet;
        break;
    }
    case Wildcoast::Water:
        V.Z=632.;
        V.Roll=Seconds*34.+4.*std::sin(Seconds*.88);
        V.Spray=.74+.21*std::sin(Seconds*1.88);
        break;
    case Wildcoast::Island:
    {
        // Cross the viewer's horizon on a ballistic arc, turn around well
        // underwater. The boost increases the height of the whole arc.
        const double A=Wrap(Seconds/8.2);
        const double Lift=4.*A*(1.-A);
        V.X=11505.+118.*std::sin(A*Turn);
        V.Y=(A-.5)*5040.;
        V.Z=-990.+Lift*(2450.+Response*235.);
        V.Pitch=std::atan2((2450.+Response*235.)*4.*(1.-2.*A),5040.)*360./Turn;
        V.Yaw=90.+7.*std::cos(A*Turn);
        V.Roll=11.*std::sin(A*Turn);
        V.Flap=9.+29.*std::sin(A*Turn*2.0-.52);
        V.Spray=Wave(V.Z+68.,430.);
        break;
    }
    case Wildcoast::Desert:
        V.X=377.*std::sin(Seconds*.68);
        V.Y=155.*std::cos(Seconds*.94);
        V.Z=1580.+142.*std::sin(Seconds*1.14)+169.*Response;
        V.Pitch=-11.+8.*std::sin(Seconds*1.42);
        V.Roll=19.*std::cos(Seconds*1.37);
        V.Yaw=158.+28.*std::sin(Seconds*.93);
        V.Spray=.37+.46*Response;
        break;
    case Wildcoast::Stadium:
        // Clamped pole end. The billowing panel pivots around the spar.
        V.X=11250.;
        V.Y=8360.;
        V.Z=3750.;
        V.Yaw=12.*std::sin(Seconds*1.84)+10.*Response;
        V.Roll=5.*std::sin(Seconds*2.32+.24);
        V.Spray=.66+.34*Response;
        break;
    case Wildcoast::Hills:
        V.X=389.*std::cos(Seconds*.72);
        V.Y=283.*std::sin(Seconds*.72);
        V.Z=1396.+132.*std::cos(Seconds*1.11)+108.*Response;
        V.Pitch=12.*std::cos(Seconds*.82);
        V.Roll=9.*std::sin(Seconds*.94);
        V.Yaw=Seconds*63.;
        V.Spray=.61+.23*std::sin(Seconds*2.5);
        break;
    default:break;
    }
    return V;
}

inline constexpr int Rows=8,Sides=4,Sections=Rows*Sides;
inline constexpr double TerraceX=10800.+196.*4.,TerraceZ=181.+138.*4.+52.;
inline constexpr double TerraceY(int Row){return (Row-(Rows-1)*.5)*2450.;}
inline double Cheer(double Seconds,int Index)
{
    // A single wave travels around all four banks in just over 13 seconds.
    const double Phase=Wrap(Seconds/13.4-double(Index)/Sections);
    return Wave(Phase-.17,.167);
}
inline int MountCount(int Kind,bool Rich)
{
    if(Kind==Wildcoast::Stadium)return Rich?4:2;
    if(Kind==Wildcoast::Island)return Rich?2:1;
    return Rich?3:1;
}
inline constexpr int Fragments=22,Wake=28,Seats=4,MaxParticles=Sections*Seats+Wake;
static_assert(MaxParticles>=4*Fragments+Wake);
}
