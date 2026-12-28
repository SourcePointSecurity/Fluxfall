#pragma once
#include <cmath>
namespace Skyvault
{
// The press window changes the arc speed. The ring is always usable.
constexpr double Cycle=2.4,Grace=.51;
inline double Phase(double Seconds)
{
    const double Mod=std::fmod(Seconds,Cycle);
    return Mod<0?Mod+Cycle:Mod;
}
inline bool Crest(double Seconds){return Phase(Seconds)<Grace;}
inline double Bound(double V,double A,double B){return V<A?A:V>B?B:V;}
struct FLift
{
    int Target=-1,From=-1;
    double Elapsed=0,Span=0,Initial=0,Gravity=0,HeightDelta=0;
    bool Fast=false;
    bool Active()const{return Target>=0;}
    void Launch(int FromPad,int Goal,bool Peak,double G,double Rise)
    {
        From=FromPad;Target=Goal;Fast=Peak;Elapsed=0;Gravity=Bound(G,475.,1420.);
        HeightDelta=Rise;
        // Elevated crossings must clear both parapets even on the most
        // forward edge of a pad. Low gravity lengthens flight naturally.
        const double Arc=Peak?388.:562.;
        Span=std::sqrt(8.*Arc/Gravity);
        Initial=HeightDelta/Span+.5*Gravity*Span;
    }
    double LiftAt(double T)const{return T*(Initial-.5*Gravity*T);}
    double Remaining(double Up,double DeltaZ)const
    {
        const double D=Up*Up-2.*Gravity*DeltaZ;
        return (Up+std::sqrt(D>0?D:0.))/Gravity;
    }
    // Match current motion during flight, then bleed speed over the last
    // 90 ms so the next step belongs to the player. All values in cm/s.
    static double Guide(double Delta,double Left)
    {
        return Bound(Delta/Bound(Left-.044,.088,3.8),-3220.,3220.);
    }
    static double Steering(double Wish,double Left)
    {
        return Bound(Wish,-1.,1.)*127.*Bound(Left/.16,0.,1.);
    }
    void Stop(){Target=From=-1;}
};
}
