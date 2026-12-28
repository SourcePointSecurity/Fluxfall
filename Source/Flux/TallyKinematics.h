#pragma once
#include "BrandRules.h"
#include <cmath>

// Angles in degrees, receiver coordinates in centimetres. Shared with the CPU
// probe and Blender samples. No gameplay feedback or random stream.
namespace WeatherTally
{
struct FFoot { double X,Y,Z,Travel; };
inline constexpr FFoot Shoes[][4]={
#include "TallySeats.inl"
};
static_assert(sizeof(Shoes)/sizeof(Shoes[0])==62);
constexpr int State(bool Coupler,bool Core){return (Coupler?1:0)+(Core?2:0);}
constexpr const FFoot* Foot(int Seat,bool Coupler,bool Core)
{
    if(Seat<0||Seat>=62)return nullptr;
    const auto& Pick=Shoes[Seat][State(Coupler,Core)];
    return Pick.Travel>0?&Pick:nullptr;
}
constexpr double Limit(double N,double A,double B){return N<A?A:N>B?B:N;}
constexpr int Bands(int K,int R){return HuntBrand::Valid(K)&&HuntBrand::Rank(R)?R:0;}
constexpr double Pi=3.141592653589793;
constexpr double Angle=14.,Facing=-158.,Pin=.437;
constexpr double SwingMin=-20.,SwingMax=12.;

struct FSample
{
    double Clock=0,Heading=0,Gravity=0,Kick=0,Sight=0,Flash=0;
    bool Move=true,Dim=false;
};
struct FReading
{
    double Swing=0,Open=0,Face=0,Glow=0;
};
struct FPendulum
{
    double Rotation=0,Speed=0,PreviousKick=0,Heading=0,Unfurl=0;
    bool Sampled=false;
    // Exact underdamped solution for the current target. A hard travel stop
    // clears outward velocity only. Hinge energy cannot diverge after hitches.
    void Advance(double Dt,double Goal)
    {
        constexpr double Loss=8.7,Frequency=19.;
        const double Delta=Rotation-Goal;
        const double D=std::exp(-Loss*Dt),C=std::cos(Frequency*Dt),S=std::sin(Frequency*Dt);
        const double A=Loss*Delta+Speed;
        Rotation=Goal+D*(Delta*C+A*S/Frequency);
        Speed=D*(Speed*C-(Frequency*Delta+Loss*A/Frequency)*S);
        if(Rotation<SwingMin){Rotation=SwingMin;if(Speed<0)Speed=0;}
        if(Rotation>SwingMax){Rotation=SwingMax;if(Speed>0)Speed=0;}
    }
    FReading Tick(const HuntBrand::FMeter& Gauge,const FSample& P,double DeltaTime)
    {
        const bool Fire=Gauge.Kind==HuntBrand::Kilnheart;
        const double DT=Limit(DeltaTime,0.,.1);
        const double ADS=Limit(P.Sight,0.,1.);
        const double Kick=Limit(P.Kick,0.,1.3);
        const double Charge=Limit(double(Gauge.Charge)/HuntBrand::Slots,0.,1.);
        const double Snap=Limit(P.Flash/.42,0.,1.);
        const bool Active=Gauge.Active(static_cast<float>(P.Clock));
        const double Demand=Active?1.:Limit(Charge+Snap*1.8,0.,1.);
        if(!P.Move||!Sampled||DeltaTime>.18)
        {
            Rotation=Speed=0;Unfurl=Demand;
        }
        else if(DT>0)
        {
            // Camera inertia, world gravity and individual shot impulses.
            const double Swipe=std::remainder(P.Heading-Heading,360.);
            const double Target=Limit(P.Gravity*.38,-11.,8.)-Limit(Swipe/DT*.027,-9.,9.);
            const double Recoil=Limit(Kick-PreviousKick,0.,1.);
            Speed-=Recoil*194.*(1.-.71*ADS);
            Advance(DT,Target*(1.-.8*ADS));
            Unfurl+=(Demand-Unfurl)*(1.-std::exp(-DT*(Demand>Unfurl?19.:7.5)));
        }
        Heading=P.Heading;PreviousKick=Kick;Sampled=P.Move;
        FReading Q;
        Q.Swing=Rotation;
        Q.Open=Fire?3.-Unfurl*24.:16.-Unfurl*32.;
        Q.Face=Fire?3.+Unfurl*13.:Unfurl*7.;
        // Amber vents remain open for the damage window. The electrical
        // pair snaps out only on discharge. Suppress pulses for comfort.
        Q.Glow=P.Dim?.84+.29*Charge+.4*Active:
            .86+Charge*.74+(Active?.92:0.)+1.62*Snap;
        return Q;
    }
};
}
