#pragma once
#include "SightlineMotion.h"

namespace BattalionMotion
{
inline constexpr int Index(int T)
{
    return T==7?0:T==9?1:T==10?2:T==15?3:T==16?4:T==18?5:T==19?6:-1;
}
inline constexpr bool Supports(int T){return Index(T)>=0;}
inline constexpr int Lamp(int T)
{
    return T==7?0xff5720:T==9?0xff35aa:T==10?0x40ffd1:T==15?0x54cbff:
           T==16?0xff352f:T==18?0xff7720:0x6ad1ff;
}
// All angles in degrees. Rigid distant arms solve to the elbow's baked neutral bend.
inline float Evaluate(const SightlineMotion::FInput& I,float Dash,float Guard,SightlineMotion::FJoint (&J)[12],const StudioMotion::FStride* Feet=nullptr,float Reaction=-1.f)
{
    using namespace SightlineMotion;
    FInput Base=I;
    Base.Type=(I.Type==7||I.Type==15)?2:(I.Type==10||I.Type==19)?1:0;
    const float Power=SightlineMotion::Evaluate(Base,J,Feet,Reaction);
    const float Limp=Ease(I.Stun*5);
    const float Release=I.Strike>0?Ease((.34f-I.Strike)/.105f):0;
    const float Load=(I.Strike>0?1-Release:Ease(I.Wind))*(1-Limp);
    const float Hit=Release*Ease(I.Strike/.235f)*(1-Limp);
    const float Cover=I.Type==15?Ease(Guard*6)*(1-Limp):0;
    const float Snap=I.Type==16?Ease(Dash*12)*(1-Limp):0;
    const float Walk=I.Stride*(1-.82f*Load-.67f*Hit)*(1-Limp);
    const float Pulse=std::sin(I.Clock*3.1f+.31f*I.Phase);
    const float Hurt=Ease(Reaction<0?I.Flash/.13f:Reaction);
    for(int K=0;K<2;++K)
    {
        const float S=K?1.f:-1.f,Lead=S*I.Alternation;
        const float Swing=-S*std::sin(I.Phase)*Walk;
        float Arm,Fore,Yaw,Flare,Turn,Bend,Twist=0;
        switch(I.Type)
        {
        case 7: // Winding paired pile drivers into a radial slam.
            Bend=47;Arm=1+13*Swing+69*Load-9*Hit;
            Fore=36+9*Swing+88*Load-35*Hit;
            Flare=8+9*Load;Yaw=6;Turn=5+12*Load; break;
        case 9: // Hooked scatter casters scissor from outside the eyeline.
            Bend=61;Arm=12+14*Swing+21*Load+9*Hit;
            Fore=71+7*Swing+(19+I.Aim)*Load+(26+I.Aim)*Hit;
            Flare=8+7*Hit;Yaw=-6;Turn=4-14*Load+15*Hit;Twist=18*Load-12*Hit; break;
        case 10: // Conductors tilt skyward, then converge on a wounded ally.
            Bend=62;Arm=7+11*Swing+(27+Lead*6)*Load+30*Hit;
            Fore=61+7*Swing+56*Load+(31+I.Aim)*Hit;
            Flare=6+14*Load;Yaw=4;Turn=5+19*Load-17*Hit;Twist=22*Load; break;
        case 15: // Bastion hinges forward to present the reinforced shutters.
            Bend=25;Arm=8+7*Swing+20*Cover+22*Load+13*Hit;
            Fore=28+4*Swing+12*Cover+26*Load+15*Hit;
            Flare=6-4*Cover+4*Load;Yaw=-5*Cover;Turn=-14*Cover+5*Load; break;
        case 16: // Spread before the dash. Both claws close at the end.
            Bend=48;Arm=10+16*Swing+9*Load+37*Snap+23*Hit;
            Fore=59+9*Swing+16*Load+26*Snap+8*Hit;
            Flare=8+18*Load;Yaw=8+13*Load-18*Snap;Turn=4+23*Load-15*Snap; break;
        case 18: // Stagger the two mortar cradles, kick upward on discharge.
            Bend=59;Arm=12+11*Swing+(20+Lead*7)*Load+14*Hit;
            Fore=66+8*Swing+(44+Lead*6)*Load+52*Hit;
            Flare=9+5*Hit;Yaw=-4;Turn=2-9*Load+5*Hit; break;
        default: // Fingers fan out at the apex, then compress on release.
            Bend=67;Arm=5+10*Swing+22*Load+36*Hit;
            Fore=68+8*Swing+59*Load+(22+I.Aim)*Hit;
            Flare=7+12*Load;Yaw=6;Turn=5+21*Load-18*Hit;Twist=30*Load-21*Hit; break;
        }
        Arm+=Pulse*1.4f-7*Hurt-11*Limp;
        Fore+=Pulse*2+8*Hurt-24*Limp;
        const FJoint H=At(J[4],0,S*36,53);
        const float Blend=I.Tier?.63f:0;
        J[2+K]={H.X,H.Y,H.Z,Arm+Blend*(Fore-Arm-Bend),S*(Yaw+Blend*(Turn-Yaw)),-S*(Flare-Blend*(Flare+Twist-2))};
        if(!I.Tier)
        {
            const FJoint E=At(J[2+K],0,0,-29);
            J[10+K]={E.X,E.Y,E.Z,Fore,S*Turn,S*(Twist-2)};
        }
    }
    return Power+Cover*.55f+Snap*.35f;
}
}
