#pragma once
#include "Lagoon.h"

// Geometry and vertex channels for M_Spindrift. All positions in channel
// coordinates. Each style stays in its own immutable slice of one draw.
namespace Breakshore::Spindrift
{
enum EStyle : int { Shore, Lip, Backwash, Arrow, Beacon, Whitecap, Wake, Ring, Drop, Count };
struct FPaint { float Guide,Taper,Round,Fade,Width; };
constexpr FPaint Paint(EStyle Style)
{
    switch(Style){
    case Shore:    return {.36f,0,0,.06f,2.15f};
    case Lip:      return {.41f,0,0,.15f,1.97f};
    case Backwash: return {.08f,.49f,0,.95f,2.85f};
    case Arrow:    return {.84f,.54f,0,.12f,1.36f};
    case Beacon:   return {.98f,0,0,.04f,1.43f};
    case Whitecap: return {.08f,.25f,0,1.f,2.35f};
    case Wake:     return {.47f,0,0,.12f,2.23f};
    case Ring:     return {.42f,0,0,.11f,1.93f};
    case Drop:     return {.41f,0,1,1.f,1.36f};
    default:       return {};
    }
}
constexpr int Breaks=24,Turns=4;
struct FNode { double X,Y,Z; };
inline FNode Roll(int Seat,double Phase,double Motion,int Index,bool Follow)
{
    // Lagoon::Bake's transverse displacement plus a short wind ripple.
    const double Across=2.*Index/Breaks-1.;
    const double Peak=Breaker(Phase);
    const double StartY=Across*Bank(Strand,Peak,Seat);
    const double Lean=26.*std::sin(StartY*.016+Seat);
    const double Ripple=std::sin(StartY*.038+Phase*6.28318530718-Seat*.6);
    const double X=Peak+Lean+Ripple*5.5+(Follow?71.-Ripple*5.:0.);
    const double Y=(Bank(Strand,X,Seat)-11.)*Across;
    const double M=Lagoon::Unit(1.-Across*Across*Across*Across);
    return {X,Y,5.29+M*(2.25+Motion*(Follow?7.9:10.61))};
}
inline FNode Dart(double Phase,int Row,int Side,int Index)
{
    // Concave arms meet at a crisp point. All four chevrons point in the
    // direction that actually earns the movement bonus. Ease over the seam.
    const double U=double(Index)/Turns;
    const double A=Phase+.25*Row;
    const double X=-730.+1560.*(A-std::floor(A));
    return {X-147.*(1.-U),Side*(1.-U)*(151.-U*61.),7.21+.47*U};
}
constexpr double EndFade(double Phase)
{
    const double U=Lagoon::Unit((Phase<.5?Phase:1.-Phase)*24.);
    return U*U*(3.-2.*U);
}
}
