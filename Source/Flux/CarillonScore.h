#pragma once

#include <cmath>

namespace Carillon
{
inline constexpr int Type=31, Samples=15;
inline constexpr float Intro=1.48f,Expose=3.42f,OpenAfter=.43f,LockTime=.88f,Collapse=1.42f;
inline constexpr double Radius=123.,PendulumX=130.,PivotZ=215.;
enum class ECall { Hammers, Toll, Pendulum };

inline float Ease(float X)
{
    const float T=X<=0?0:X>=1?1:X;
    return T*T*(3-2*T);
}
inline int Stage(float HP)
{
    return HP<=.24f?2:HP<=.50f?1:0;
}
inline float Warning(int Phase){return Phase==2?1.51f:Phase==1?1.63f:1.81f;}
inline float Rest(int Phase){return Phase==2?.46f:Phase==1?.53f:.65f;}
inline bool Window(float Remaining,float Span)
{
    return Remaining>0&&Remaining<=Span-OpenAfter;
}

// A missed note costs time but keeps the notes earned earlier. Each of
// the three physical bells must sound exactly once to complete a phrase.
struct FPhrase
{
    int Selected=-1,Mask=0;
    int Count()const{return (Mask&1)+((Mask>>1)&1)+((Mask>>2)&1);}
    int Begin()
    {
        for(int I=0;I<3;++I)
        {
            Selected=(Selected+1)%3;
            if(!(Mask&(1<<Selected)))break;
        }
        return Selected;
    }
    bool Play(int Index)
    {
        if(Index<0||Index>2||Index!=Selected||(Mask&(1<<Index)))return false;
        Mask|=1<<Index;
        return true;
    }
};

// All braces fire projectiles down previously indicated lanes. Positive
// and negative offsets straddle a safe centre in the pendulum attack.
// Toll uses floor markers and leaves the forward and rearward axes clear.
struct FScore
{
    ECall Call=ECall::Hammers;
    int Phase=0,Hand=1;
    int Count() const
    {
        if(Call==ECall::Toll)return Phase==0?1:3;
        if(Call==ECall::Hammers)return Phase==0?2:4;
        return Phase==0?4:6;
    }
    int Side(int I)const{return (I%2?-1:1)*Hand;}
    double Offset(int I)const
    {
        if(Call==ECall::Toll)return I==0?0.:-Side(I)*420.;
        if(Call==ECall::Hammers)return I<2?0.:Side(I)*362.;
        return Side(I)*(227.+(I/2)*207.);
    }
    float Speed(int I)const
    {
        return (Call==ECall::Pendulum?723.f+I*39.f:792.f-I*49.f)+Phase*45.f;
    }
    float Delay(int I)const{return 1.14f+.19f*I-.055f*Phase;}
    float RadiusAt(int I)const{return I?165.f:210.f;}
};

inline double LegPitch(double HipZ,double Lift)
{
    const double L=std::sqrt(94.*94.+58.*58.);
    return (std::asin((112.+Lift-HipZ)/L)+std::atan2(58.,94.))*57.29577951308232;
}
}
