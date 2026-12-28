#pragma once
#include <cmath>

// All angles below are Unreal degrees. The first two slots always identify
// the airframe and emitter. Every joint depends only on this call's inputs.
namespace Tandem::Linkage
{
constexpr int Capacity=10;
constexpr int Count(int Role){return Role==0?8:Role==1?10:0;}
constexpr int Parent(int Role,int I)
{
    return I==0?-1:I==4||I==5?I-2:Role==0&&I>=8?-1:0;
}
constexpr float Nose(int Role){return Role==0?2.7f:3.925f;}
inline float Unit(float U){return U>0.f?std::fmin(U,1.f):0.f;}
inline float Smooth(float U){U=Unit(U);return U*U*(3-2*U);}
struct FJoint
{
    float X=0,Y=0,Z=0,Pitch=0,Yaw=0,Roll=0;
};
struct FFrame
{
    FJoint Part[Capacity]{};
    int Lamp=0,Power=0;
};
inline FFrame Solve(int Role,float Time,float Speed,float Work,float Hit,float Cheer)
{
    const float T=std::isfinite(Time)?std::fmod(Time,628.31853072f):0;
    const float Travel=Smooth(Speed),Task=Smooth(Work);
    const float Hurt=Smooth(Hit),Wave=Smooth(Cheer)*(1-Task);
    const float Beat=std::sin(8.f*T),Breathe=std::sin(3.1f*T);
    const float Drift=std::sin(2.6f*T),Pitch=std::sin(3.8f*T);
    const float Lively=Wave*std::sin(12.4f*T);
    const float Free=1-Task;
    FFrame F;
    F.Lamp=Hurt>.16f?3:Task>.36f?2:Wave>.14f?1:0;
    F.Power=int(5.f*(1.84f+.14f*Breathe+Task*(1.86f+.28f*Beat)+Hurt*1.7f+Wave*(.91f+.45f*Pitch))+.5f);
    auto& P=F.Part;
    if(Role==0)
    {
        P[0].Pitch=Free*(Pitch*2.1f-6*Travel+7*Lively-9*Hurt);
        P[0].Roll=Free*(Drift*(3+4*Travel)+10*Hurt+16*Lively);
        P[1]={26+13*Smooth((Work-.19f)/.81f),0,0,0,0,87*Task+7*Breathe};
        const float Doors=Smooth(Work/.72f);
        P[6]={21,0,10,2+35*Doors+4*Lively+Hurt*5};
        P[7]={21,0,-10,-3-30*Doors-10*Wave*(1+Beat)-8*Hurt};
        // The wrist trails the upper spar. Cruise flattens the stroke and
        // draws back the tip, while targeting holds both wings as steady fins.
        const float Stroke=(1-.58f*Travel)*(1-.75f*Task);
        for(int J=0;J<2;++J)
        {
            const float S=J==0?-1.f:1.f;
            const float Arm=-4+Stroke*(13*Beat+4*Breathe)+8*Hurt-11*Wave;
            const float Fan=4+Stroke*(15*std::sin(8*T-.87f)-3*Breathe)+4*Task+9*Hurt;
            P[2+J]={-2,S*15,3,0,0,S*Arm};
            P[4+J]={-4,S*22,4,0,S*(2+10*Travel+2*Hurt),S*Fan};
        }
    }
    else if(Role==1)
    {
        P[0].Pitch=Free*(1.4f*Pitch-3*Travel+4*Lively-5*Hurt);
        P[0].Roll=Free*(Drift*(1.6f+2*Travel)+6*Hurt+5*Lively);
        const float Extend=Smooth((Work-.15f)/.85f);
        P[1]={26+13*Extend,0,-9,0,0,36*Breathe+270*Task};
        for(int J=0;J<2;++J)
        {
            const float S=J==0?-1.f:1.f;
            // Strongback pivots beneath the hull before the digits close.
            const float Lower=Smooth((Work-.035f*J)/.88f);
            const float Deploy=Smooth(Work/.38f),Catch=Smooth((Work-.70f)/.30f);
            const float Arm=-141+136*Lower+Free*(3*Drift+4*Wave*S*Beat-3*Hurt);
            P[2+J]={16,S*24,-10,Arm,S*(-16+10*Lower)};
            P[4+J]={21,0,0,-5-29*Deploy+36*Catch-9*Wave*(1+Beat)};
            P[6+J]={-2,S*37,2,0,S*std::fmod(241.2f*T+46*Travel+155*Task,360.f)};
            P[8+J]={-1,S*55,2,0,0,S*(-4+8*Pitch+9*Task+12*Hurt+14*Lively)};
        }
    }
    return F;
}
}
