#pragma once
#include "TandemRun.h"
namespace TandemFlight
{
struct FPosition
{
    double X=0,Y=0,Z=0;
    FPosition operator+(const FPosition B)const{return {X+B.X,Y+B.Y,Z+B.Z};}
    FPosition operator-(const FPosition B)const{return {X-B.X,Y-B.Y,Z-B.Z};}
    FPosition operator*(double S)const{return {X*S,Y*S,Z*S};}
    double Length()const{return std::sqrt(X*X+Y*Y+Z*Z);}
};
inline FPosition Over(int I,int Role)
{
    // Aft of the relay chevron, facing its emitter. These landing marks
    // are checked against SummitPlan::Seal by the editor flight trial.
    const double H=Role?432.:587.;
    if(I==2)return {6120.,0,H};
    return {1700.,I?2910.:-2910.,H};
}
inline FPosition Approach(int Role)
{
    return Role?FPosition{355.,292.,293.}:FPosition{375.,-271.,394.};
}
inline FPosition Point(const TandemRun::FRelay& R,int Role,double Time)
{
    const int Phase=R.Assigned();
    auto A=Phase==0?Approach(Role):Over(R.Partner(Role,Phase-1),Role);
    auto B=Over(R.Partner(Role,Phase),Role);
    const double Travel=R.FlightRatio(),Arc=4.*Travel*(1.-Travel);
    // Finch crosses above Cradle even when their first goals swap sides.
    // A gentle curve to the inner court keeps them away from corner towers.
    const double Bias=Role?.18:.23;
    const auto Offset=FPosition{3200,0,0}-(A+B)*.5;
    const double W=Time*(Role?2.14:2.68)+Role;
    return A+(B-A)*Travel+FPosition{Offset.X*Bias*Arc+19.*std::sin(W*.55),
        Offset.Y*Bias*Arc+21.*std::cos(W*.55),(Role?354.:650.)*Arc+11.*std::sin(W)};
}
}
