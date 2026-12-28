#pragma once
#include "RegaliaCounts.inl"

namespace Regalia
{
constexpr int Begin=12,Styles=3,Joints=6;
constexpr int Body=4,Core=5;
enum EShape : int { Shell,Leg,Main,Other,Engine,Shapes };
enum ELayer : int { Enamel,Signal,ColorPlate,Alloy,Layers };
constexpr int Piece[Joints]={Leg,Leg,Other,Main,Shell,Engine};
constexpr bool Dynamic(int Shape){return Shape==Main||Shape==Other||Shape==Engine;}
constexpr bool Supported(int Type){return Type>=Begin&&Type<Begin+Styles;}

template<class Point> Point Anchor(int Joint)
{
    if(Joint==Core)return Point(30.,0.,45.);
    if(Joint==Body)return Point(0.,0.,0.);
    return Point(0.,(Joint%2?1.:-1.)*(Joint<2?17.:36.),Joint<2?0.:53.);
}
template<class Point> bool Bounds(int Shape,const Point& P)
{
    const double X=P.X,Y=P.Y,Z=P.Z;
    switch(Shape)
    {
    case Shell:return X>=-55.&&X<=50.&&Y>=-110.&&Y<=110.&&Z>=-64.&&Z<=154.;
    case Leg:return X>=-32.&&X<=38.&&Y>=-23.&&Y<=23.&&Z>=-86.&&Z<=16.;
    case Main:case Other:return X>=-59.&&X<=93.&&Y>=-50.&&Y<=50.&&Z>=-109.&&Z<=26.;
    case Engine:return X>=-7.&&X<=8.&&Y>=-18.&&Y<=18.&&Z>=-18.&&Z<=18.;
    default:return false;
    }
}
inline int Assembled(int Style)
{
    int Total=0;
    for(int Joint=0;Joint<Joints;++Joint)Total+=Faces[Style][Piece[Joint]];
    return Total;
}
// Signal at local .00, .38 and .87 of the existing eased warning. A narrow
// release peak drops with the same strike envelope as the arm animation.
struct FSignal
{
    float R,G,B;
};
inline FSignal Light(int Style,bool Heart,float Wind,float Strike,float Flash,bool Stunned)
{
    constexpr float Band[Styles][3]={{.095f,.79f,.98f},{1.f,.172f,.032f},{.572f,.242f,1.f}};
    const float W=Stunned?0.f:Wind;
    const float Hit=Flash>1.f?1.f:Flash;
    if(Heart)
    {
        const float K=2.77f+.81f*W+.51f*Strike;
        return {K,K*(.054f+.073f*W+.23f*Hit),K*(.031f+.047f*W+.097f*Hit)};
    }
    if(Stunned)return {.12f,.18f,.21f};
    const float Push=W<=.38f?W*.54f:.2052f+(W-.38f)*1.28f;
    const float K=.55f+3.39f*Push+1.74f*Strike;
    const float Gold=W>.87f?(W-.87f)*3.13f:.0f;
    return {K*(Band[Style][0]+Gold),K*(Band[Style][1]+.88f*Gold),K*(Band[Style][2]+.55f*Gold)};
}
}
