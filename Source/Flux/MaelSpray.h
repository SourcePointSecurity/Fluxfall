#pragma once
#include <cmath>
#include <initializer_list>
#include "MaelRules.h"

namespace Maelstrom::Spray
{
// Spawn by distance along the attack, including the end point once. The
// game's projectiles and hit windows do not depend on this cosmetic clock.
constexpr int Rows=17;
constexpr int Limit=204;
constexpr int PerRow=3;
inline int Count(double Position,double Distance)
{
    if(!(Distance>0.)||!std::isfinite(Distance)||!std::isfinite(Position)||Position<=0.)return 0;
    if(Position>=Distance)return Rows;
    return int(Position*Rows/Distance);
}
struct FDrop
{
    double Side,Height,Inward,Up,Width,Life;
};
inline FDrop Drop(int Row,int Column,int Arm)
{
    const double Angle=Row*2.399963+Column*1.61+Arm*.87;
    const double Bend=std::cos(Angle),Crown=std::sin(Angle);
    const double Side=(Column-1)*.59+.204*Bend;
    return {Side*HalfBlade,8.+4.*Crown,-Side*83.,137.+64.*Crown,3.3+1.17*Bend,.19+.049*Bend};
}
inline bool Check()
{
    if(Count(-1.,100.)||Count(0.,0.)||Count(98.,-1.))return false;
    for(int Rate=20;Rate<=240;++Rate)
    for(double D:{217.,714.,1526.,1940.})
    {
        int Total=0;
        double At=0;
        for(int I=1;I<=Rate;++I)
        {
            const double To=Reach(double(I)/Rate,D);
            const int Span=Count(To,D)-Count(At,D);
            if(Span<0||Span>1)return false;
            Total+=Span;
            At=To;
        }
        if(Total!=Rows)return false;
    }
    for(int I=1;I<=Rows;++I)for(int K=0;K<PerRow;++K)for(int J=0;J<2;++J)
    {
        const auto D=Drop(I,K,J);
        for(int N=0;N<=24;++N)
        {
            const double T=D.Life*N/24.;
            const double Z=27.+D.Height+D.Up*T-400.*T*T;
            if(!(Z>=3.&&Z<=76.)||std::abs(D.Side+D.Inward*T)+D.Width>=HalfBlade||D.Width<1.)return false;
        }
    }
    return true;
}
}
