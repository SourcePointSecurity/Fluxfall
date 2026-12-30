#pragma once
#include "SaltVowRules.h"

namespace SaltVow
{
// Boundary and hatch ink share the damage frame. The safe five-centimeter
// inset absorbs chord error even on the short-radius tips of a blade.
template<class FPaint>
inline void Sketch(const FPattern& Pattern,FPaint Stroke)
{
    for(int I=0;I<Pattern.Used;++I)
    {
        const auto& M=Pattern.Mark[I];
        const int CountEdges=M.Half>0.?40:M.Hole>0.?48:28;
        for(int Inner=0;Inner<=int(M.Hole>0.);++Inner)
        {
            auto Prev=M.Outline(0.,!!Inner);
            for(int J=1;J<=CountEdges;++J)
            {
                const auto Next=M.Outline(double(J)/CountEdges,!!Inner);
                Stroke(Prev,Next,7.,true);
                Prev=Next;
            }
        }
        if(M.Half>0.)
        {
            const auto A=M.Axis,Side=A.Turn();
            const int Teeth=M.Radius>=90.?4:3;
            for(int J=-Teeth;J<=Teeth;++J)
            {
                const auto Start=M.Center+A*(M.Half*J/Teeth);
                const auto Reach=Start+A*24.;
                Stroke(Start+Side*(M.Radius*.69),Reach,3.8,false);
                Stroke(Start-Side*(M.Radius*.69),Reach,3.8,false);
            }
        }
        else if(M.Hole>0.)
        {
            for(int N=0;N<28;++N)
            {
                const double T=2.*Pi*N/28.;
                Stroke(M.Center+Polar(T,M.Hole+24.),M.Center+Polar(T+.17,M.Radius-23.),5.,false);
            }
        }
        else
        {
            for(int N=0;N<8;++N)
            {
                const double T=Pi*N*.25;
                const auto Tip=M.Center+Polar(T,M.Radius*.42);
                Stroke(M.Center+Polar(T-.17,M.Radius*.78),Tip,3.8,false);
                Stroke(M.Center+Polar(T+.17,M.Radius*.78),Tip,3.8,false);
            }
            Stroke(M.Center-FPoint{18.,0.},M.Center+FPoint{18.,0.},4.8,false);
            Stroke(M.Center-FPoint{0.,18.},M.Center+FPoint{0.,18.},4.8,false);
        }
    }
}
inline bool Space(const FPattern& Pattern,FPoint End)
{
    // Permit the player and their 34 cm capsule plus a small continuation.
    if(Pattern.Danger(End,0.))return false;
    for(int J=0;J<12;++J)
        if(Pattern.Danger(End+Polar(J*Pi/6.,38.),0.))return false;
    return true;
}
}
