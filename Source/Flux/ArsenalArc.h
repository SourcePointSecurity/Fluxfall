#pragma once
#include "ArsenalCycle.h"

// The game calls this same integrator for motion, conservative sweeps and
// the short dotted sight guide. Units are cm and seconds.
namespace Arsenal
{
constexpr double Velocity(const FDesign& D)
{
    return D.Flight==EFlight::Meteor?3990.+D.House*149.:
           D.Flight==EFlight::Seed?5420.+D.House*127.:4680.+D.House*104.;
}
constexpr double Gravity(const FDesign& D,double WorldZ)
{
    return WorldZ*(D.Flight==EFlight::Meteor?1.32:D.Flight==EFlight::Seed?.97:1.14);
}
constexpr double Zero(const FDesign& D,float ADS)
{
    return D.Flight==EFlight::Skip?0.:D.Flight==EFlight::Seed?702.+710.*ADS:840.+655.*ADS;
}
constexpr double Rise(const FDesign& D,double WorldZ,float ADS)
{
    return -.5*Gravity(D,WorldZ)*Zero(D,ADS)/Velocity(D);
}
constexpr double MaxStep=.0125,MaxAge=2.61;
constexpr int Capacity=128;
template<class V> inline V Travel(V Speed,double Z,double Dt)
{
    V Span=Speed*Dt;
    Span.Z+=.5*Z*Dt*Dt;
    return Span;
}
constexpr bool Reflect(EFlight K,bool Inside,double Z,double Dot)
{
    return !Inside&&Dot<-.05&&(K==EFlight::Bank||(K==EFlight::Skip&&Z>=.49));
}
template<class V> inline V Rebound(V Speed,V Normal,double Retain,double Elasticity)
{
    return Speed*Retain-Normal*((Retain+Elasticity)*(Speed|Normal));
}
constexpr int Samples(EFlight K)
{
    if(K==EFlight::Weft)return 14;
    if(K==EFlight::Facet)return 9;
    return K==EFlight::Spiral||K==EFlight::Braid?12:K==EFlight::Sine?10:K==EFlight::Hook||K==EFlight::Vault?7:1;
}
struct FKnot{double Run,Side,Up;};
inline FKnot Knot(const FPlan& Plan,int Ray,int N)
{
    const auto& D=Rule(Plan.Id);
    const EFlight K=D.Flight;
    const int Steps=Samples(K);
    const double Sign=((Ray?Ray:Plan.Phase)&1)?1.:-1.;
    if(N>=Steps)return {double(D.Reach),0,0};
    if(N<=0)return {0,0,0};
    const double T=double(N)/(Steps-1);
    const double A=3.14159265359*T;
    const double Span=1410.+D.House*114.+59.*D.Rays;
    const double Halo=(1.-.69*Plan.Aim)*(Plan.Boost&&D.Gift==EGift::Needle?.14:1.);
    const double Envelope=Halo*std::sin(A);
    const double Run=T*Span;
    const double Phase=A*3.+Plan.Phase*.7853981634;
    if(K==EFlight::Weft)return {Run,Sign*29.*Envelope*std::sin(5.*A),12.*Envelope*std::sin(2.*A)};
    if(K==EFlight::Facet){
        // Straight segments between alternating faces meet on the sight line.
        constexpr double Side[]={0.,1.,0.,-1.,0.,1.,0.,-1.,0.};
        constexpr double Up[]={0.,.3,1.,.36,0.,-.36,-1.,-.3,0.};
        return {Run,Sign*31.*Side[N]*Envelope,23.*Up[N]*Envelope};
    }
    if(K==EFlight::Spiral)return {Run,Sign*17.*Envelope*std::cos(Phase),Sign*17.*Envelope*std::sin(Phase)};
    if(K==EFlight::Sine)return {Run,Sign*23.*Envelope*std::sin(4.*A),-3.1*Envelope};
    if(K==EFlight::Hook)return {Run,Sign*36.*Envelope*(1.-.5*T),5.*Envelope};
    if(K==EFlight::Vault)return {Run,Sign*4.*Envelope,33.*Envelope};
    if(K==EFlight::Braid)return {Run,Sign*15.*Envelope*std::cos(3.*A),10.*Envelope*std::sin(3.*A)};
    return {Run,0,0};
}
}
