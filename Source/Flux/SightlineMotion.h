#pragma once
#include <cmath>
#include "StudioMotion.h"

// Pure kinematics, in unscaled actor-local cm. Shared by the in-engine adapter,
// the offline motion tests and the Blender pose fixture. No engine state here.
namespace SightlineMotion
{
struct FInput
{
    int Type, Tier;
    float Phase, Stride, Strafe, Clock, Wind, Strike, Flash, Stun, Aim, Alternation;
};
struct FJoint
{
    float X=0,Y=0,Z=0,Pitch=0,Yaw=0,Roll=0,Stretch=1;
};
constexpr float ToRadians=.01745329252f;
constexpr float ToDegrees=57.29577951f;
inline float Clamp(float Value,float Lo,float Hi)
{
    return Value<Lo?Lo:Value>Hi?Hi:Value;
}
inline float Ease(float X)
{
    const float T=Clamp(X,0,1);
    return T*T*(3-2*T);
}
inline FJoint At(const FJoint& J,float X,float Y,float Z)
{
    const float P=J.Pitch*ToRadians,R=J.Roll*ToRadians,A=J.Yaw*ToRadians;
    const float Z0=std::cos(R)*Z-std::sin(R)*Y,Y0=std::cos(R)*Y+std::sin(R)*Z;
    const float X1=std::cos(P)*X-std::sin(P)*Z0;
    return {J.X+std::cos(A)*X1-std::sin(A)*Y0,J.Y+std::cos(A)*Y0+std::sin(A)*X1,
            J.Z+std::cos(P)*Z0+std::sin(P)*X};
}
// Return a brightness envelope, independent of renderer and frame rate.
inline float Evaluate(const FInput& I,FJoint (&Out)[12],const StudioMotion::FStride* Feet=nullptr,float Reaction=-1.f)
{
    const bool Heavy=I.Type==2, Gunner=I.Type==1, Near=I.Tier==0;
    const float Disabled=Ease(I.Stun*5);
    const float Release=I.Strike>0?Ease((.34f-I.Strike)/.105f):0;
    const float Load=(I.Strike>0?1-Release:Ease(I.Wind))*(1-Disabled);
    const float Hit=Release*Ease(I.Strike/.235f)*(1-Disabled);
    const float Light=Ease(I.Flash/.13f);
    const float Kick=Reaction<0?Light:Ease(Reaction);
    const float Walk=I.Stride*(1-.58f*Load-.47f*Hit)*(1-Disabled);
    const float Sin=std::sin(I.Phase), Cos=std::cos(I.Phase);
    const float Sway=Sin*Walk;
    const float Breath=std::sin(I.Clock*3.5f+.34f*I.Phase);
    // Load both hammer heads, snap their impact cells down and rebound once
    // before recovering. The gameplay zone expands independently on the floor.
    const float Bounce=I.Strike>0&&I.Strike<.19f?
        std::sin(3.14159265f*Ease(I.Strike/.19f))*(1-Disabled):0.f;
    const float Dip=Heavy?9*Hit-2.5f*Bounce:4*Hit;
    const float Bob=.83f*Breath-2.6f*Walk*Sin*Sin-2*Load-Dip-3.5f*Disabled;
    const float Twist=I.Alternation*(Gunner?0.f:Heavy?1.f:7.f)*(Load-Hit);
    const float Lean=-4*Walk+6*Kick+(Heavy?5.f:3.f)*Load-(Heavy?10.f:6.f)*Hit-9*Disabled;
    const float Bank=3.4f*I.Strafe+2*Sway;
    Out[4]={-1.5f*Kick,0,Near?Bob:Clamp(Bob,-7.f,2.f),
            Near?Lean:Clamp(Lean,-2.6f,5.f),4*Sway+Twist,Near?Bank:Bank*.62f};
    if(Near)
    {
        const FJoint Neck=At(Out[4],1,0,67);
        // Counter-rotate the sight. Limit horizontal deflection to keep
        // the face inside the 28 cm critical sample at all aim angles.
        Out[5]={Clamp(Neck.X,-4,1.8f),Clamp(Neck.Y,-4,4),Clamp(Neck.Z,61,69),Clamp(I.Aim-5*Kick-9*Disabled,-14,13),
                -2*Sway-1.5f*Kick,.24f*Bank+Disabled*6};
    }
    for(int J=0;J<2;++J)
    {
        const float Side=J?1.f:-1.f;
        const float Reach=Side*Sway;
        float Rise=Clamp(Cos*Side,0,1);
        float Lift=Rise*Rise*Walk*(Heavy?10.f:15.f);
        float Dx=Reach*(Heavy?19.f:26.f)*(1-.62f*std::abs(I.Strafe));
        float Dy=Reach*I.Strafe*20+Side*(Heavy?4.f:2.f)*Load;
        float Toe=5*Rise*Walk;
        if(Feet){
            Feet->Endpoint(Side,Heavy,Dx,Dy,Rise,Lift,Toe);
            Dy+=Side*(Heavy?4.f:2.f)*Load*(1.f-Feet->Blend);
        }
        const float Y=Side*17;
        const float Ground=75+Bob-Lift;
        if(Near)
        {
            // Two-link solution with a shared lateral bank. The sagittal
            // projection shortens both links by the same factor.
            const float Roll=-std::asin(Dy/82);
            const float A=40*std::cos(Roll), B=42*std::cos(Roll);
            const float D=std::sqrt(Dx*Dx+Ground*Ground);
            const float Aim=std::atan2(Dx,Ground);
            const float P=Aim+std::acos(Clamp((A*A+D*D-B*B)/(2*A*D),-1,1));
            const float Q=Aim-std::acos(Clamp((B*B+D*D-A*A)/(2*B*D),-1,1));
            Out[J]={0,Y,Bob,P*ToDegrees,0,Roll*ToDegrees};
            Out[6+J]={A*std::sin(P),Y+Dy*(40.f/82),Bob-A*std::cos(P),Q*ToDegrees,0,Roll*ToDegrees};
            Out[8+J]={Dx,Y+Dy,-75+Lift,Toe,Side*4+I.Strafe*7,0};
        }
        else
        {
            // Rigid distant boots. Preserve the lowest edge by adjusting
            // leg length along local Z as the whole limb swings.
            const float P=std::atan2(Dx,75.f),R=-std::asin(Dy/85);
            const float Half=Heavy?13.5f:Gunner?9.5f:10.5f;
            const float Edge=Dx>=0?-12.f:Heavy?29.f:Gunner?19.f:23.f;
            const float Height=85+Bob-Lift+Edge*std::sin(P)-Half*std::abs(std::sin(R))*std::cos(P);
            Out[J]={0,Y,Bob,P*ToDegrees,0,R*ToDegrees,Height/(85*std::cos(R)*std::cos(P))};
        }

        const FJoint Shoulder=At(Out[4],0,Side*36,53);
        const float Rest=Gunner?73.f:Heavy?55.f:31.f;
        const float Lead=Side*I.Alternation;
        float Arm,Forearm,Yaw,Flare;
        if(Gunner)
        {
            // Both longitudinal rails follow a central charge at B.At(128).
            Arm=6-6*Reach+29*Load+9*Hit;
            Forearm=79-4*Reach+(12+I.Aim*.45f)*Load+18*Hit;
            Yaw=-Side*(4+12*Load);
            Flare=6+3*Load;
        }
        else if(Heavy)
        {
            Arm=-13-14*Reach+94*Load+39*Hit-6*Bounce;
            Forearm=42-13*Reach+117*Load-43*Hit+16*Bounce;
            Yaw=Side*(8+8*Load);
            Flare=9+16*Load+3*Hit;
        }
        else
        {
            Arm=-9-24*Reach+(28-17*Lead)*Load+(64+21*Lead)*Hit;
            Forearm=22-18*Reach+(77-11*Lead)*Load+(47+28*Lead)*Hit;
            Yaw=Side*(7+5*Load-16*Hit);
            Flare=7+13*Load;
        }
        Arm+=4*Kick+Breath;
        Forearm+=7*Kick+Breath;
        Arm+=(-18-Arm)*Disabled;
        Forearm+=(4-Forearm)*Disabled;
        const float P=Near?Arm:Arm+.67f*(Forearm-Arm-Rest);
        Out[2+J]={Shoulder.X,Shoulder.Y,Shoulder.Z,P,Yaw,-Side*Flare};
        if(Near)
        {
            const FJoint Elbow=At(Out[2+J],0,0,-29);
            Out[10+J]={Elbow.X,Elbow.Y,Elbow.Z,Forearm,Yaw,-Side*2};
        }
    }
    return (3.6f+Load*3.8f+Hit*1.5f+Light*1.7f)*(1-.76f*Disabled);
}
}

