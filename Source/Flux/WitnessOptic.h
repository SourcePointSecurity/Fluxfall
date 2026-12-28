#pragma once
#include "VanguardKinetics.h"

// Purely presentational. Never return a direction, radius, phase, or damage to combat.
namespace WitnessOptic
{
constexpr int Index(int Style,int Rank){return Rank?3+Rank:Style-1;}
struct FHit
{
    float Time=-1000;
    int Side=1;
    bool Touch(float At)
    {
        if(At>=Time&&At-Time<.30f)return false;
        Side=-Side;
        Time=At;
        return true;
    }
};
struct FPair
{
    MoonStride::FJoint Leaf[2];
    float Blink=0;
};
inline FPair Detail(VanguardKinetics::FFrame& Frame,const VanguardKinetics::FInput& I,
                    int Rank,const FHit& Last,bool Reduced)
{
    using MoonStride::Ease;
    using MoonStride::Clamp;
    const int Style=Index(I.Kind,Rank);
    const float Clock=I.Age+I.Seed;
    const float Since=I.Age-Last.Time;
    // One short compression and a settling overshoot. No repeated white pulse.
    const float Lift=Since>=0&&Since<.32f&&!Reduced?Ease(Since/.056f)*(1-Ease((Since-.056f)/.159f)):0;
    const float Return=Since>=.118f&&Since<.32f&&!Reduced?VanguardKinetics::Wave((Since-.118f)/.2f):0;
    const float Twitch=Lift-.27f*Return;
    const float Open=Clamp(Frame.Open);
    const float Loose=Clamp(Frame.Interrupted);
    const float Cast=Ease(I.Strike/.36f);
    const float Ambient=(1-Open)*(1-Loose)*(1-Cast)*(Reduced?0.f:1.f);
    const float Read=std::sin(Clock*2.28f+Style)*Ambient;
    const float Scan=std::sin(Clock*1.44f)*Ambient;
    const float Focus=Open-Loose;
    const float Accent=Last.Side*Twitch;
    auto& Hull=Frame.Part[1];
    auto& Head=Frame.Part[2];
    auto& Iris=Frame.Part[3];
    const float Force=Style==1||Style==5?.68f:1.f;
    Hull.Yaw+=3.6f*Accent*Force;
    Hull.Pitch+=3.1f*Twitch*Force;
    Head.Roll+=2.4f*Scan+5*Accent*Force;
    Head.Pitch+=Read+3.7f*Twitch*Force;
    Head.Yaw+=2.8f*Read+2*Accent;
    // Keep the optic in front of the actual target point even during the old head bob.
    Iris.P.X=20.f+(Iris.P.X-20.f)*.46f+1.25f*Open-1.10f*Twitch;
    Iris.P.Z=164.f+(Iris.P.Z-164.f)*.45f+.53f*Read;
    Iris.P.Y=.77f*Scan;
    Iris.Pitch=.59f*Iris.Pitch+1.4f*Read+2*Twitch;
    Iris.Yaw=.67f*Iris.Yaw+3.1f*Scan+2*Accent;
    Iris.Roll=.57f*Iris.Roll+(Style%2?1.f:-1.f)*(4*Read+8*Open)+8*Accent;
    // Counterweight pinions recoil locally. None of the reach, foot, muzzle,
    // attack tools, or tip transforms are changed by these pose refinements.
    const float Cant[7]={0,90,45,0,90,0,27};
    const float Weight[7]={1.f,.75f,1.f,1.f,.91f,.64f,1.f};
    FPair Out;
    Out.Blink=Lift;
    for(int J=0;J<2;++J)
    {
        const float Sign=J?1.f:-1.f;
        auto& Wing=Frame.Part[17+J];
        Wing.Roll+=Sign*Weight[Style]*(2*Read+8*Twitch);
        Wing.Pitch+=Weight[Style]*(2*Scan+4.1f*Twitch);
        // Both leaves share one mesh. The bottom is rolled 180 degrees to
        // maintain positive scales and normal winding, including in motion.
        const float Clockwise=Cant[Style]+(J?180.f:0.f)+Sign*(5*Focus-6*Lift)+3*Scan;
        const float Travel=.28f+2.75f*Open-.93f*Loose+.48f*Read-4.3f*Twitch;
        const float Angle=Clockwise*MoonStride::Rad;
        Out.Leaf[J]={{.58f*Lift,std::sin(Angle)*Travel,std::cos(Angle)*Travel},0,0,Clockwise};
    }
    return Out;
}
}
