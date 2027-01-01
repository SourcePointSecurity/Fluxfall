#pragma once
// A channel is twenty metres long and overlaps solid ground. The wave rises
// above the floor but never moves the collision plane, actors or aim target.
#include "BreakshoreRules.h"
#include <cmath>

namespace Breakshore::Lagoon
{
constexpr int Columns=32,Rows=12,Nodes=(Columns+1)*(Rows+1);
constexpr double Along(int Col){return -Reach+2.*Reach*Col/Columns;}
constexpr double Across(int Row){return 2.*Row/Rows-1.;}
constexpr double Unit(double V){return V<0.?0.:V>1.?1.:V;}
constexpr double Bell(double V){
    // Compact smooth support. No optical wave survives a cycle reset.
    const double T=Unit(1.-V*V);
    return T*T;
}
struct FSample
{
    float Base,Waterline,S1,C1,S2,C2,Lean;
    double X;
};
inline FSample Bake(int Type,int Seat,int Col,int Row)
{
    const double X=Along(Col),V=Across(Row),Y=V*Bank(Type,X,Seat);
    const double A=.018*X+.0061*Y+Seat*.89,B=.0086*X-.021*Y+Seat*3.2;
    const double Coastline=V*V*V*V;
    return {float((1.-Coastline)*Unit((Reach-std::abs(X))*.009)),
        float(.03+.89*Coastline*Coastline),float(std::sin(A)),float(std::cos(A)),
        float(std::sin(B)),float(std::cos(B)),float(26.*std::sin(Y*.016+Seat)),X};
}
struct FLight
{
    double S1,C1,S2,C2,Phase,High;
    int Water;
    FLight(int Type,double T,int Index):Water(Type)
    {
        Phase=TideAt(Water,T,Index);
        const double A=T*(Water==Delta?-3.9:2.7),B=T*2.16;
        S1=std::sin(A);C1=std::cos(A);S2=std::sin(B);C2=std::cos(B);
        High=1.05-.92*std::cos(Phase*6.283185307179586);
    }
    struct FWater { double Height,Mask; };
    FWater At(const FSample& P,double Energy=1.) const
    {
        const double A=P.S1*C1+P.C1*S1,B=P.S2*C2+P.C2*S2;
        // The moving band is the same width as the dodge timing window.
        const double Peak=Water==Strand?Bell((P.X-Breaker(Phase)-P.Lean)/175.):0.;
        const double Spread=Water==Offshore?High:0.;
        const double Height=2.62+P.Base*(1.43+Energy*(A*1.16+B*.72+Peak*12.2+Spread));
        const double Mask=Unit(P.Waterline+P.Base*(.73*Peak+.21*Unit((A+.63*B-.61)*1.29)));
        return {Height,Mask};
    }
};

constexpr int WakeLimit=7,Arcs=2,Slices=9;
constexpr double Lifetime=.83;
struct FRipple
{
    double Born=-8.,Speed=0.;
    constexpr bool Alive(double T)const{return T>=Born&&T<Born+Lifetime;}
    // Rounded toes entering water generate an expanding crescent and a
    // narrower following curl. The wake stays tied to the point of impact.
    constexpr double Age(double T)const{return Unit((T-Born)/Lifetime);}
    constexpr double Radius(double T,int Arc)const{
        const double U=Age(T);
        return (10.+(132.+55.*Unit(Speed/900.))*U*(1.45-.45*U))*(1.-.22*Arc);
    }
    constexpr double Width(double T,int Arc)const{
        const double V=1.-Age(T);
        return (Arc==0?7.5:4.)*V*V;
    }
};
}
