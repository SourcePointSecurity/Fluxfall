#pragma once
#include <cmath>

namespace StormPennantMotion
{
struct FAnchor { float Span,Height; };
constexpr FAnchor Socket(int Type)
{
    // Actor-local centimeters. Leave room for the twin lanterns, lateral
    // Maelstrom counters, bells and seed pods, including at district scale.
    switch(Type)
    {
        case 5:return {141,147};
        case 6:return {122,139};
        case 11:return {176,150};
        case 12:return {134,164};
        case 13:return {141,153};
        case 14:return {143,133};
        case 21:return {159,151};
        case 22:return {142,153};
        case 23:return {174,145};
        case 24:return {141,156};
        case 25:return {137,151};
        case 26:return {151,145};
        case 30:return {163,157};
        case 31:return {245,251};
        case 32:return {314,253};
        default:return {152,146};
    }
}
constexpr float Clamp(float A,float L=0.f,float H=1.f){return A<L?L:(A>H?H:A);}
constexpr float Ease(float A){const float V=Clamp(A);return V*V*(3.f-2.f*V);}
struct FSwing
{
    float Out=0,Up=0,Roll=0,Tilt=0,Size=0;
    float Lift=0,Spin=0,Spark=0,Surge=0;
};
inline FSwing Pose(float Time,float Flash,int Side,bool Bolt,bool Spent,bool Still)
{
    FSwing P;
    if(Spent&&(Still||Flash<=.045f))return P;
    const float H=Clamp(Flash),T=1-H;
    const float Sign=Side==0?-1.f:1.f;
    const float A=Still?0.f:Time*2.41f+Side*1.36f;
    const float Float=Still?0.f:std::sin(A);
    const float Rock=Still?0.f:std::sin(A*1.31f);
    const float Beat=Still?0.f:std::sin(A*2.f);
    P.Surge=Still?0.f:H;
    P.Up=5.4f*Float;
    P.Roll=Sign*(7.5f+2.1f*Rock);
    P.Lift=(Bolt?2.4f:3.2f)*Beat;
    P.Spin=(Bolt?5.f:-4.f)*Rock;
    P.Spark=1.f+.035f*Float;
    P.Size=1.f;
    if(Spent)
    {
        // The plate sheds outboard. The charged glyph briefly tears up
        // through the top bracket before going out on its own trajectory.
        const float K=Ease(T*1.32f);
        P.Out=40.f*K;
        P.Up+=T*(23.f-91.f*T);
        P.Size=1.f-Ease((T-.035f)/.72f);
        P.Roll+=Sign*98.f*K;P.Tilt=Sign*64.f*K;
        P.Lift+=72.f*Ease(T*1.4f);
        P.Spark=(1.f+.12f*K)*(1.f-Ease((T-.18f)/.78f));
        P.Spin-=Sign*112.f*K;
    }
    else if(!Still)
    {
        P.Out=6.f*H;
        P.Size+=.066f*H;
    }
    return P;
}
constexpr float Size(float Scale,float Distance)
{
    // Comfortable even when a boss on the next level is directly overhead.
    return Clamp(.54f+.26f*Scale,.76f,1.09f)*Ease((Distance-524.f)/244.f);
}
constexpr bool ClearSight(double Forward,double MissSq,double SizeCM,double Extra)
{
    const double Limit=SizeCM*74.+Forward*.0175+Extra;
    return Forward>135.&&MissSq>Limit*Limit;
}
}
