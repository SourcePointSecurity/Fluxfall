#pragma once
#include <cmath>

// Centimeters in the scaled chest's local coordinates. The parent supplies
// the existing 1.5 factor. Time since reward is negative while approaching.
namespace HeirloomMotion
{
constexpr float Lifetime=.96f;
constexpr float Alert=465.f;
constexpr float HingeX=-29.f,HingeZ=34.f;
constexpr float CatchX=31.f,CatchY=23.f,CatchZ=21.f;
struct FPose
{
    float Lock[2],Pitch,Rose,Spring,SeedZ,SeedSize,Spin,Bloom,Scale;
};
inline float Ease(float A,float B,float T)
{
    if(T<=A)return 0.f;
    if(T>=B)return 1.f;
    const float U=(T-A)/(B-A);
    return U*U*(3.f-2.f*U);
}
inline float Nearness(float Distance)
{
    return 1.f-Ease(205.f,545.f,Distance);
}
inline FPose Solve(float NearnessAtTouch,float Time)
{
    const float T=Time>0.f?Time:0.f;
    const float U=NearnessAtTouch+(1.f-NearnessAtTouch)*Ease(0,.095f,T);
    const float Fly=Ease(.055f,.36f,T);
    const float Lift=Ease(.205f,.54f,T);
    const float Settle=Ease(.32f,.52f,T);
    const float Fade=Ease(.64f,Lifetime,T);
    FPose Out{};
    for(int I=0;I<2;++I)
    {
        const float Delay=I*.095f;
        Out.Lock[I]=-29*Ease(.10f+Delay,.72f+Delay,U)-34*Ease(0,.115f,T)+8*Ease(.125f,.26f,T);
    }
    Out.Pitch=5.3f*Ease(.58f,1,U)+71*Fly-6*Settle;
    Out.Rose=65*Ease(.04f,.73f,U)+162*Ease(.01f,.42f,T);
    Out.Spring=1.55f*Ease(.2f,.85f,U)+1.75f*Fly-1.75f*Settle;
    Out.SeedZ=34.f+37*Lift+10*Ease(.54f,.86f,T);
    Out.SeedSize=Ease(.235f,.505f,T)*(1-Ease(.59f,.81f,T));
    Out.Spin=248*Ease(.19f,.88f,T);
    Out.Bloom=Time<0?1+.62f*U:(1.04f+1.28f*Ease(0,.14f,T)+.51f*Fly)*(1-Fade);
    Out.Scale=1.f-.985f*Fade;
    return Out;
}
inline int Layer(int Rarity){return Rarity>=4?398:Rarity==3?399:0;}
}
