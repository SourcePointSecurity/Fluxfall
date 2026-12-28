#pragma once
#include <cmath>

// Stateless in world cm. Coordinate origin matches the arena root.
// Angles in degrees. Keep this independent of any world random streams.
namespace NightglassMotion
{
constexpr double Rad=.017453292519943295;
enum { Hull=0,Mechanism,Packet,Terraces,Count };
struct FJoint
{
    double X=0.,Y=0.,Z=0.,Yaw=0.,Roll=0.;
};
struct FFrame
{
    FJoint Part[Count];
};
inline double Bearing(int Climate,int District,int Mood,bool Skyline)
{
    const double Side=!Skyline||((District+Climate+Mood)%2==0)?1.:-1.;
    constexpr double Window[]={25.7,28.3,25.7,25.5};
    return Side*(Window[Climate]+.55*(District%4));
}
inline FJoint Orbit(double Degrees,double Radius,double Height,double Turn)
{
    return {Radius*std::cos(Degrees*Rad),Radius*std::sin(Degrees*Rad),Height,180.+Degrees+Turn};
}
inline FJoint Local(const FJoint& Body,double Forward,double Right,double Up,double Yaw=0.,double Roll=0.)
{
    const double C=std::cos(Body.Yaw*Rad),S=std::sin(Body.Yaw*Rad);
    return {Body.X+Forward*C-Right*S,Body.Y+Forward*S+Right*C,Body.Z+Up,Body.Yaw+Yaw,Roll};
}
inline FFrame Pose(int Climate,int District,int Mood,bool Skyline,double Time)
{
    constexpr double Distances[]={23200.,24100.,21300.,23800.};
    constexpr double Heights[]={7370.,7520.,7250.,7450.};
    const double A=Bearing(Climate,District,Mood,Skyline);
    const double Side=A<0.?-1.:1.;
    const double Offset=District*.83+Mood*.57+Climate*.29;
    const double U=Time*(.060+.008*Climate)+Offset;
    const double S=std::sin(U);
    const double Turn=Side*(Climate==0?11.:Climate==2?8.:-7.)+3.*std::sin(U*.73);
    const double Sweep=Climate==1?.85:Climate==0?2.1:1.36;
    FFrame F;
    auto& Base=F.Part[Hull];
    Base=Orbit(A+Sweep*S,Distances[Climate],Heights[Climate]+107.*std::sin(U*1.71),Turn);
    auto& Drive=F.Part[Mechanism];
    if(Climate==0)Drive=Local(Base,1750.,-1800.,0.,0.,-5.1*Time+20.*Offset);
    else if(Climate==1)Drive=Local(Base,325.,1010.*std::sin(Time*.204+Offset),400.);
    else if(Climate==2)Drive=Local(Base,0.,0.,1540.,33.*std::sin(Time*.152+Offset));
    else Drive=Local(Base,0.,0.,1200.,4.6*Time+17.*Offset);
    const double Route=Time*.104+Offset*2.;
    F.Part[Packet]=Orbit(Side*(37.+13.*std::sin(Route)),18100.+430.*std::cos(Route),
                            3940.+435.*std::sin(Route*1.41),-Side*7.+11.*std::cos(Route));
    F.Part[Terraces]={};
    return F;
}
}
