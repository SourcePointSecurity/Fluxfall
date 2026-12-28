#pragma once
#include "RivetCycle.h"
namespace MachinedPose
{
constexpr bool Handles(int Model){return Model==5||Model==6||Model==7||Model==8||Model==9||Model==12;}
struct FStep
{
    float X=0,Y=0,Z=0,Pitch=0,Yaw=0,Roll=0;
};
inline FStep Resolve(int Model,const Rivet::FCycle& Drive,float Reload)
{
    const float U=Rivet::Bound(Drive.Age/Drive.Interval);
    const auto P=Drive.Sample(Model,Reload);
    const float Rack=Rivet::Smooth(.6f,.77f,Reload)*(1-Rivet::Smooth(.81f,.92f,Reload));
    const float Pressure=std::fmax(P.Stroke,Rack);
    const float Turn=Rivet::Smooth(.03f,.96f,U);
    switch(Model)
    {
    case 5:return {-11.82f,-2.36f,4.41f,0,0,-44+96*Pressure+27*Drive.Heat};
    case 6:return {50.62f-2.71f*Pressure,0,6.24f};
    case 7:return {31.22f,0,2.5f,0,0,P.Pitch};
    case 8:return {54.18f-1.39f*Pressure,0,2.5f};
    // These dials are threefold and fivefold symmetric. A completed cycle
    // reaches the next blade rather than playing an inverted recoil.
    case 9:return {47.41f,0,2.5f,0,0,120*(Turn-1)+24*Drive.Heat};
    case 12:return {52.26f,-7.92f,3.11f,72*(1-Turn)-34*Drive.Heat};
    default:return {};
    }
}
}
