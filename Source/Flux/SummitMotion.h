#pragma once
#include <cmath>
namespace SummitPlan
{
struct FIndex
{
    int State=0;
    float Fraction=0.f;
    float LastAngle=-10000.f;
    float Pulse=0.f;
    float LastSound=-10.f,ResolveAt=-1.f;
    // The deployment calls all three with state 1 and no progress. Only
    // sustained work starts the latch. Completion is permanent until teardown.
    bool Set(int InState,float Value,float Now)
    {
        if(State==2||InState<0||InState>2||!std::isfinite(Value))return false;
        const float Fill=InState==2?1.f:InState==0||Value<0.f?0.f:Value>1.f?1.f:Value;
        bool Start=InState==1&&Fill>0.f&&Fraction<=0.f&&Now-LastSound>=2.f;
        if(Start)LastSound=Now;
        if(InState==2){Pulse=1.f;ResolveAt=Now+1.32f;}
        State=InState;Fraction=Fill;
        return Start;
    }
    bool Advance(float Now,float Dt)
    {
        if(Pulse>0.f){Pulse-=Dt*1.72f;if(Pulse<0.f)Pulse=0.f;}
        if(ResolveAt<0.f||Now<ResolveAt)return false;
        ResolveAt=-1.f;return true;
    }
    float Angle(float Now)const
    {
        if(!State)return 0.f;
        if(State==2)return 360.f-22.f*Pulse*Pulse;
        // The moving dial becomes a physical countdown once stepped on.
        return 16.f*std::sin(Now*.81f)*(1.f-Fraction)+338.f*Fraction;
    }
};
inline double Pendant(int I,double Time)
{
    return 4.4*std::sin(Time*1.74+I*.68)+1.85*std::sin(Time*2.7+I*1.57);
}
inline double Spin(int Zone,double Time)
{
    return Zone==0?std::sin(Time*.31)*34.:Zone==1?23.*Time:-Time*5.5;
}
}
