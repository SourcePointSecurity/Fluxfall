#pragma once
#include "SightlineMotion.h"

// One spawn-local choice. No gameplay random draw and no replicated/save state.
// The animation layer modifies only a close rig's free upper joints.
namespace RivetGuardMotion
{
inline constexpr int Index(int Type)
{
    return Type>=0&&Type<=2?Type:Type==4?3:Type==7?4:Type==9?5:Type==10?6:
        Type==15?7:Type==16?8:Type==18?9:Type==19?10:-1;
}
inline constexpr unsigned Mix(unsigned Seed,unsigned Type,unsigned Phase,unsigned Left)
{
    unsigned V=Seed^(Type*0x9E3779B9u)^(Phase*0xB5297A4Du)^(Left*0x68E31DA4u);
    V^=V>>16;V*=0x7FEB352Du;V^=V>>15;V*=0x846CA68Bu;
    return V^(V>>16);
}

struct FDetail
{
    signed char House=-1;
    unsigned char Offset=0;
    bool Fitted=false,Still=false;
    float Rest=0,Gain=1;

    void Select(unsigned Seed,int Type,float Phase,unsigned Remaining)
    {
        if(Index(Type)<0||House>=0)return;
        const unsigned Key=Mix(Seed,unsigned(Type),unsigned(Phase*4096.f),Remaining);
        House=static_cast<signed char>(Key&3);
        Offset=static_cast<unsigned char>((Key>>8)&255);
    }
    void Travel(float Dt,int Tier,bool Committed)
    {
        if(!Fitted||Still||Tier!=0||Committed){Rest=0;return;}
        Rest=SightlineMotion::Clamp(Rest+Dt*2.82f,0.f,1.f);
    }
    void Apply(const SightlineMotion::FInput& I,bool Locked,SightlineMotion::FJoint (&J)[12])const
    {
        using SightlineMotion::Ease;
        using SightlineMotion::At;
        if(!Fitted||Still||Locked||Rest<=0||House<0||I.Tier!=0||Index(I.Type)<0||
           I.Wind>0||I.Strike>0||I.Stun>0||I.Flash>0)return;
        const float Free=Ease(Rest)*(1.f-.81f*Ease(I.Stride));
        const bool Heavy=I.Type==2||I.Type==15;
        const float Rate=Heavy?.84f:I.Type==4||I.Type==16?1.15f:I.Type==19?.72f:1.f;
        const float Time=I.Clock*Rate+Offset*.06237f;
        const float Rise=std::sin(Time*2.35f);
        // Brief head-led search with a lagging guard hand. Neither animation
        // crosses the optical volume or displaces a boot from its landing.
        const float Side=Offset&1?1.f:-1.f;
        const float Sweep=Ease((std::sin(Time*1.44f)-.28f)*1.62f)*Free;
        const float Grip=Ease((std::sin(Time*1.44f-.45f)-.41f)*1.88f)*Free;
        const float Scan=Side*(I.Type==1?8.25f:Heavy?4.f:6.5f)*Sweep;
        J[5].Yaw+=Scan;
        J[5].Roll+=Side*1.88f*Grip;
        for(int K=0;K<2;++K)
        {
            auto& Arm=J[2+K];
            auto& Hand=J[10+K];
            const float S=K?1.f:-1.f;
            const bool Lead=S==Side;
            const float Lift=(Lead?1.f:-.47f)*Grip;
            const float Breathe=Rise*Free;
            Arm.Z+=.51f*Breathe+.68f*Lift;
            Arm.Pitch+=1.17f*Breathe+(I.Type==2?1.54f:3.25f)*Lift;
            Arm.Roll-=S*(.64f*Breathe+2.1f*Lift);
            Arm.Yaw+=Scan*.27f;
            switch(I.Type)
            {
                case 7: // Brace the guard arm just below the sightline.
                    Arm.Pitch+=2.25f*Grip;Hand.Roll+=S*4.6f*Grip;break;
                case 9: // Fold the hooked blades inward in turn.
                    Hand.Yaw-=S*7.15f*Lift;Hand.Roll-=S*6.3f*Grip;break;
                case 10: // Turn the tool palms up, then settle.
                    Hand.Roll+=S*12.8f*Grip;Hand.Pitch+=3.25f*Grip;break;
                case 15: // Set each shield against the torso.
                    Arm.Roll+=S*2.47f*Grip;Hand.Pitch-=3.4f*Grip;break;
                case 16: // Open a claw while its opposite resets.
                    Arm.Roll-=S*3.6f*Lift;Hand.Yaw+=S*8.72f*Lift;break;
                case 18: // Lightly articulate the mortar cradles.
                    Arm.Pitch+=1.72f*Breathe;Hand.Pitch-=4.7f*Lift;break;
                case 19: // Draw palms toward the center seal.
                    Hand.Yaw-=S*10.6f*Grip;Arm.Roll+=S*2.5f*Grip;break;
                default:break;
            }
            const auto E=At(Arm,0,0,-29);
            Hand.X=E.X;Hand.Y=E.Y;Hand.Z=E.Z;
            Hand.Pitch+=(I.Type==4?8.75f:I.Type==1?3.5f:6.25f)*Lift-.68f*Breathe;
            Hand.Yaw+=Scan*(Lead?.46f:.19f);
            Hand.Roll+=S*(I.Type==4?8.f:5.f)*Lift;
        }
    }
};
}

