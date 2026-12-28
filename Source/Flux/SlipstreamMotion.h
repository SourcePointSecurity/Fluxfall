#pragma once
#include "SightlineMotion.h"

// Only the rendering layer consumes this solver. All positions in unscaled cm
// relative to B.At(85), pitch/yaw/roll in UE degrees. Clock shared across LODs.
namespace SlipstreamMotion
{
using SightlineMotion::At;
using SightlineMotion::Clamp;
using SightlineMotion::Ease;
using SightlineMotion::FInput;
using SightlineMotion::FJoint;
constexpr int Index(int T) { return T==3?0:T==4?1:T==8?2:T==20?3:-1; }
constexpr bool Supports(int T) { return Index(T)>=0; }
constexpr float FanY(int T) {return T==3?58.f:T==8?71.f:61.f;}
constexpr float FanZ(int T) {return T==3?43.f:T==8?62.f:32.f;}
constexpr float FanX(int T) {return T==3?-4.f:T==8?-10.f:-17.f;}
constexpr float LinkY(int T) {return T==3?19.f:T==8?22.f:20.f;}
constexpr int Lamp(int T) {return T==3?0xff485e:T==4?0xff2564:T==8?0xff980b:0xff4334;}
inline float Evaluate(const FInput& I,float Dash,FJoint (&J)[12])
{
    const bool Near=I.Tier==0,Bomber=I.Type==8,Jet=I.Type==20;
    const float Hurt=Ease(I.Flash/.13f),Stun=Ease(I.Stun*5);
    const float Follow=I.Strike>0?Ease((.34f-I.Strike)/.09f):0;
    const float Load=(I.Strike>0?1-Follow:Ease(I.Wind))*(1-Stun);
    const float Fire=Follow*Ease(I.Strike/.25f)*(1-Stun);
    const float Surge=Ease(Dash*9)*(1-Stun);
    const float Walk=I.Stride*(1-Stun);
    const float Twist=Walk*std::sin(I.Phase);
    const float Drift=std::sin(I.Clock*3.6f+I.Phase*.29f);
    const float Bright=(3.9f+Load*(5.f+.67f*std::sin(28.f*I.Clock))+2.f*Fire+Hurt*3.f)*(1-.72f*Stun);
    if(I.Type==4)
    {
        // Reuse the ground rig's two-link contact solver and four hip anchors.
        // A blade folds beside the elbow while aiming, extends on the lunge
        // and crosses the leading shoulder as the second blade opens.
        SightlineMotion::Evaluate(I,J);
        const float Sign=I.Alternation;
        J[4].Pitch-=7*Surge;
        J[4].Yaw=Sign*(7*Load-11*Fire)+4*Twist;
        if(Near)J[5].Pitch-=4*Surge;
        else J[4].Pitch=Clamp(J[4].Pitch,-3.5f,4);
        for(int K=0;K<2;++K)
        {
            const float S=K?1.f:-1.f;
            const float Lead=S*Sign;
            const float Arc=1-.36f*Lead;
            const float Crouch=1-Stun;
            const auto A=At(J[4],0,S*36,53);
            const float Shoulder=(-16-26*S*Twist+27*Load*Arc+80*Fire+6*Hurt)*Crouch-19*Stun;
            const float Blade=(39-11*S*Twist+(116+8*Lead)*Load+(41-19*Lead)*Fire+13*Surge)*Crouch+7*Stun;
            const float Turn=S*(16+11*Load-18*Fire+8*Surge);
            J[2+K]={A.X,A.Y,A.Z,Near?Shoulder:Shoulder+.69f*(Blade-Shoulder-55),Turn,-S*(7+16*Load)};
            if(Near)
            {
                const auto Elbow=At(J[2+K],0,0,-29);
                J[10+K]={Elbow.X,Elbow.Y,Elbow.Z,Blade,Turn-8*Sign*Fire,-6*S};
            }
        }
        return Bright;
    }
    // Keep the chassis axis inside the four existing collision samples while
    // the two independent thrust pods brake, feather and recover from impact.
    const float Roll=4*I.Strafe+1.25f*Drift+3*Hurt*I.Alternation;
    const float Lean=-3*Walk+4*Load-5*Fire+5*Hurt-7*Stun;
    J[4]={-3*Hurt,0,Drift-4*Fire-5*Stun,Clamp(Lean,-8,6),2*Twist,Clamp(Roll,-6,6)};
    if(!Near)J[4].Pitch=Clamp(J[4].Pitch,-3.5f,4);
    if(Near)
    {
        const auto Neck=At(J[4],0,0,66);
        J[5]={Clamp(Neck.X,-4,3),Clamp(Neck.Y,-4,4),Neck.Z,
              Clamp(I.Aim-4*Hurt+3*Load-8*Stun,-13,12),3*Twist+5*Hurt*I.Alternation,Roll*.4f};
    }
    for(int K=0;K<2;++K)
    {
        const float S=K?1.f:-1.f;
        const auto Hip=At(J[4],0,S*LinkY(I.Type),-6);
        const float Pitch=Jet? -14*Walk+18*Load+9*Fire:Bomber? -5*Walk+10*Load-13*Fire:-12*Walk+16*Load-9*Fire;
        const float Spread=5+Load*(Bomber?22:8)+5*Fire+Stun*6;
        J[K]={Hip.X,Hip.Y,Hip.Z,Pitch+Hurt*4+Drift*2,S*(Jet?8.f:3.f),-S*Spread};
        const auto Shaft=At(J[4],FanX(I.Type),S*FanY(I.Type),FanZ(I.Type));
        // Speed is integrated analytically, so changes in cargo state do not
        // teleport the turbine vanes. Finite angles are wrapped by the adapter.
        const float Phase=S*((Jet?645.f:Bomber?405.f:527.f)*I.Clock+9*std::sin(4*I.Clock));
        const float ScoutTilt=(Bomber?-16.f:8.f)-9*Walk;
        const float Tilt=J[4].Pitch+(Near?1.f:0.f)*(Jet?12*Load-7*Fire:ScoutTilt+8*Load+4*Fire);
        if(Jet)J[2+K]={Shaft.X,Shaft.Y,Shaft.Z,Tilt,J[4].Yaw,Phase+J[4].Roll};
        else
        {
            // Convert local Z spin in a pitched shaft frame to UE Euler order.
            // atan2 preserves the orientation when the heading wraps at pi.
            using SightlineMotion::ToRadians;
            using SightlineMotion::ToDegrees;
            const FJoint Basis={0,0,0,Tilt,J[4].Yaw,J[4].Roll};
            const float C=std::cos(Phase*ToRadians),H=std::sin(Phase*ToRadians);
            const auto XAxis=At(Basis,C,H,0);
            const auto YAxis=At(Basis,-H,C,0);
            const auto ZAxis=At(Basis,0,0,1);
            J[2+K]={Shaft.X,Shaft.Y,Shaft.Z,std::asin(Clamp(XAxis.Z,-1,1))*ToDegrees,
                    std::atan2(XAxis.Y,XAxis.X)*ToDegrees,std::atan2(-YAxis.Z,ZAxis.Z)*ToDegrees};
        }
        if(Near)
        {
            // Aft flaps share the same axis as their corresponding duct.
            J[8+K]={Shaft.X,Shaft.Y,Shaft.Z,Tilt,J[4].Yaw,J[4].Roll};
            const auto End=At(J[K],0,0,-34);
            J[6+K]={End.X,End.Y,End.Z,Pitch*.54f+Load*13-17*Fire,0,-S*(4+8*Load)};
            const auto Mount=At(J[4],Jet?5.f:12.f,17*S,Jet?29.f:19.f);
            J[10+K]={Mount.X-7*Fire,Mount.Y,Mount.Z,
                    (Jet?0.f:-9.f)+I.Aim*.6f+3*Hurt+6*Load-7*Fire,S*(Jet?2.f:6.f),-S*(3+Load*11)};
        }
    }
    return Bright;
}
}

