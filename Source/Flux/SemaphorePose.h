#pragma once
#include "RehearsalRules.h"
#include <cmath>

// Same coordinates as ProofDummy's actor. Local X faces the shooter.
// The six scales count down the one five-second window, not six seconds.
namespace BrassSign
{
constexpr int Pieces=8;
constexpr float Height=228.f;
constexpr float GlowLife=.84f;
constexpr float Sat(float X){return X<=0?0:X>=1?1:X;}
constexpr float Smooth(float X){return Sat(X)*Sat(X)*(3-2*Sat(X));}
struct FAnchor
{
    float X=0,Y=0,Z=0,Roll=0,Length=1,Scale=1;
    bool Show=false;
};
struct FDisplay
{
    FAnchor Piece[Pieces];
    int Target=-1;
    int Signal=0;
    bool Mint=false;
};
inline FDisplay Show(const Rehearsal::FTrack& Run,bool Live,double Elapsed,float Glow)
{
    FDisplay Out;
    if(!Live||!std::isfinite(Elapsed)||!std::isfinite(Glow))return Out;
    const int Beat=Run.Index(Elapsed);
    if(Beat<0)return Out;
    const double T=Elapsed-Beat*Rehearsal::Period;
    Out.Mint=Run.Won(Beat)&&Glow>0;
    if(!Out.Mint&&(!Run.Open(Beat)||T>=Rehearsal::Cutoff))return Out;
    Out.Target=Run.Next(Beat);
    const float U=Sat(float(T/Rehearsal::Cutoff));
    const float V=1-Sat(Glow/GlowLife);
    const float Spring=Out.Mint?Smooth(V*5.f)+.24f*std::sin(15.f*V)*std::exp(-2.7f*V):0;
    const float Settle=Out.Mint?1-Smooth((V-.75f)*4.f):Smooth(float(T)*9.f);
    Out.Signal=Out.Mint?18+int(9*Sat(1-V*2)):
        11+int((1+std::sin(U*13+U*U*10))*(.8f+2.7f*U));
    const float Reach=Run.Study==0?4.8f:Run.Study==1?1.2f:3.9f;
    const float Twist=Run.Study==0?16.f:Run.Study==1?23.f:-9.f;
    for(int K=0;K<2;++K)
    {
        const float S=K?1.f:-1.f;
        auto& P=Out.Piece[K];
        P.Show=true;
        P.Y=S*(Reach*Spring+(1-Settle)*1.7f);
        P.Z=Height+(Run.Study==1?S*Spring*1.7f:0.f);
        P.Roll=Twist*Spring*(Run.Study==1?1.f:S);
        if(Run.Study==1&&(Run.Weapons&(1<<Beat)))P.Roll+=180.f;
        P.Scale=1.f-.14f*(1-Settle);
    }
    for(int K=0;K<6;++K)
    {
        auto& P=Out.Piece[K+2];
        const float Fill=Out.Mint?1.f:Sat(1.f+K-6.f*U);
        P.Show=Fill>.035f;
        const float A=60.f*(1-K);
        const float Angle=A*.01745329252f;
        const float C=std::cos(Angle),S=std::sin(Angle);
        const float Arc=1.f+Spring*.079f;
        P.Y=29.5f*C*Arc;
        P.Z=Height+20.4f*S*Arc;
        P.Roll=90-A+(Out.Mint?9.f*Spring:3.f*(1.f-Fill));
        P.Length=Fill;
        P.Scale=.87f+.13f*Settle;
        P.X=-1+Spring*2.f;
    }
    return Out;
}
}
