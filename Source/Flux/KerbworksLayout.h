#pragma once
#include "KerbworksBounds.inl"

// World-independent stamping math also used by the portable geometry test.
// All distances in cm. P.Y is positive towards the viewer in a face stamp.
namespace Kerbworks
{
enum class EPad : int { Brake, Cargo, Drum, Box, Through, Tram, Counter, Step, Orbital, Forge, Glacier, Ward, Count };
constexpr int Units=11;
constexpr int Cells=9;
constexpr int TriangleLimit=22000;
static_assert(sizeof(Limits)/sizeof(*Limits)==Units);

inline int Slot(unsigned RGB)
{
    for(int I=0;I<16;++I)if(Pigments[I]==RGB)return I;
    return -1;
}
template<class Point> inline bool Inside(int Part,const Point& P)
{
    if(Part<0||Part>=Units)return false;
    const auto& E=Limits[Part];
    return P.X>=E.X0-.001&&P.X<=E.X1+.001&&P.Y>=E.Y0-.001&&P.Y<=E.Y1+.001&&P.Z>=E.Z0-.001&&P.Z<=E.Z1+.001;
}
struct FSite
{
    EPad Pad;
    double X,Y,Z,C,S;
    bool Selected=false;
    int Part() const {return int(Pad)-(Pad>=EPad::Counter?1:0);}
    int Halves() const {return Pad==EPad::Glacier?1:(Pad>=EPad::Tram&&Pad<=EPad::Step?4:2);}
    int Cost() const {return Limits[Part()].Faces*Halves();}
    int Cell() const
    {
        auto Id=[](double A){return A< -3000.?0:A>3000.?2:1;};
        return Id(X)+3*Id(Y);
    }
    double Distance2() const {return X*X+Y*Y;}
    bool Clear() const
    {
        // Horizon's two shoe sockets, existing side gauges and the gate pier.
        // Suppress a whole stamp even if a new plan puts a new lot across them.
        if(Pad<EPad::Brake||Pad>=EPad::Count)return false;
        const double Radius=Pad>=EPad::Through&&Pad<=EPad::Step?805.:264.;
        return X+Radius<420.||X-Radius>2492.||Y+Radius< -851.||Y-Radius>851.;
    }
    template<class Point> Point World(const Point& Local) const
    {
        return {X+C*Local.X-S*Local.Y,Y+S*Local.X+C*Local.Y,Z+Local.Z};
    }
    template<class Point> Point LocalPoint(int Copy,const Point& V) const
    {
        // Rotations, never negative scale. Every fan retains its winding.
        const double Side=(Copy&1)?-1.:1.;
        if(Pad==EPad::Through)return {Side*V.X,Side*(V.Y-530.5),V.Z};
        if(Pad>=EPad::Tram&&Pad<=EPad::Step)
        {
            const bool Long=Pad==EPad::Counter;
            const double Face=(Copy&2)?1.:-1.;
            const double Bay=Long?539.:Pad==EPad::Step?444.:611.;
            const double Depth=Long?83.:Pad==EPad::Step?165.5:51.;
            return {Side*((Long?204.:0.)+Face*(Long?1.46:1.)*V.X),Side*(Bay+Face*(Depth+V.Y)),
                V.Z+(Long&&V.Z>100.?13.:0.)};
        }
        return {Side*V.X,Side*V.Y,V.Z};
    }
    bool operator<(const FSite& B) const
    {
        if(Distance2()!=B.Distance2())return Distance2()<B.Distance2();
        if(X!=B.X)return X<B.X;
        if(Y!=B.Y)return Y<B.Y;
        return Pad<B.Pad;
    }
};
// Sorted nearest first. Reserve one example per type before taking repeats.
// Neither FRandomStream nor any input to gameplay changes when the budget fills.
inline int Plan(FSite* Sites,int Num)
{
    unsigned Found=0;
    int Total=0;
    for(int Pass=0;Pass<2;++Pass)
    for(int I=0;I<Num;++I)
    {
        auto& Site=Sites[I];
        if(!Pass)Site.Selected=false;
        if(Site.Selected||!Site.Clear())continue;
        const unsigned Bit=1u<<int(Site.Pad);
        if(!Pass&&(Found&Bit))continue;
        const int Cost=Site.Cost();
        if(Total+Cost>TriangleLimit)continue;
        Total+=Cost;Found|=Bit;Site.Selected=true;
    }
    return Total;
}
}
