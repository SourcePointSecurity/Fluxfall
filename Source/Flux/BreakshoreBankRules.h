#pragma once

#include "BreakshoreRules.h"
#include <cmath>

// Placement uses only the district, channel and side. No draw is consumed
// from the procedural world, combat, loot, weather or wildlife streams.
namespace Breakshore::Banks
{
constexpr int MaxVertices=17700;
constexpr int FanSize=7;
constexpr int LeafStart(int K){return 7+6*K;}
constexpr int HeadStart(int K){return LeafStart(FanSize)+10*K;}
constexpr int VerticesPerPatch=HeadStart(2);
static_assert(VerticesPerPatch==69);
constexpr double MaxHeight=42.,MaxRadius=49.;
constexpr double Period=1./15.,Lifetime=.76;
constexpr int Density(int Water,bool Sparse){
    const int Full=Water==Strand?6:Water==Offshore?3:Water==Delta?5:0;
    return Sparse?(Full+1)/2:Full;
}
struct FRoot
{
    double X,Y,Ground;
    int Seed;
};
inline FRoot Place(int District,int Seat,int Side,int Number,bool Sparse)
{
    const int Water=Coast(District);
    const int N=Density(Water,Sparse);
    if(!N||Seat<0||Number<0||Number>=N||(Side!=1&&Side!=-1))return {};
    const int Seed=(District*389+(Seat+1)*317+Number*149+(Side+1)*557+Seat*Number*11)%7907;
    const int K=Number*(Sparse?2:1);
    constexpr double Dune[]={-803.,-507.,-178.,169.,511.,816.};
    constexpr double Quay[]={-775.,-348.,454.};
    constexpr double Fen[]={-768.,-394.,-16.,377.,769.};
    const double X=(Water==Strand?Dune[K]:Water==Offshore?Quay[K]:Fen[K])+((Seed*17)%75)-37.;
    const double W=Bank(Water,X,Seat);
    const double Y=Side*(W+95.+((Seed*31)%8));
    // The pads stand above the decorative wet rim, boardwalk or slats.
    // Root and tip bounds stay inside the containing 20 m lot.
    return {X,Y,Water==Strand?1.52:Water==Offshore?2.13:2.58,Seed};
}
constexpr double Unit(double X){return X<0.?0.:X>1.?1.:X;}
constexpr double Smooth(double X){return X*X*(3.-2.*X);}
inline double Recoil(double Elapsed)
{
    // Ease into a bend, then release past neutral once. Compact support
    // makes the stem return to exactly its normal wind response.
    if(Elapsed<=0.||Elapsed>=Lifetime)return 0.;
    const double T=Elapsed/Lifetime;
    if(T<.16)return Smooth(T/.16);
    const double Tail=(T-.16)/.84;
    return (1.-Smooth(Tail))*std::cos(Tail*4.47);
}
struct FBreeze { double Sway, Along, Across; };
inline FBreeze Breeze(double Time,int Seed,int Water,double X,double Y)
{
    // A wind front travels across neighbouring clumps. A smaller rotating
    // gust reaches each blade in turn, including the two heavier seed heads.
    // The maximum combined deflection remains 4.02 cm in any direction.
    const double T=Time*(Water==Delta?3.16:Water==Offshore?2.17:2.61);
    const double Front=T-X*.0014-Y*.0011+.005*(Seed%83);
    const double Gust=Front*1.67+.037*(Seed%107);
    return {2.64*std::sin(Front),1.38*std::sin(Gust),1.38*std::cos(Gust)};
}
inline double Spring(double Distance,bool Spray,double Speed)
{
    if(!Spray&&Speed<90.)return 0.;
    const double Scale=Spray?14.:10.+5.*Unit((Speed-575.)/800.);
    const double Outer=Spray?218.:127.;
    return Scale*Smooth(Unit((Outer-Distance)/(Outer*(Spray?.79:.84))));
}
}
