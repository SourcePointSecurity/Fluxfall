#pragma once
#include "SightlineMotion.h"
#include "RailSoles.h"

// Presentation only. Never writes a combat clock, target, strike or navigation state.
namespace PursuitMotion
{
using SightlineMotion::FJoint;
using SightlineMotion::FInput;
using SightlineMotion::At;
using SightlineMotion::Clamp;
using SightlineMotion::Ease;
constexpr int Index(int Type){return Type==0?0:Type==4?1:-1;}
inline float Mix(float A,float B,float T){return A+(B-A)*T;}
inline float Stage(float T,float A,float B){return Ease((T-A)/(B-A));}

// A dash ends at contact, rather than on a guaranteed frame. Latch only the
// duration of its cosmetic follow-through. Re-tier never advances this value.
inline float Follow(float Remaining,float Dash,float Dt)
{
    return Dash>0?.19f:Clamp(Remaining-Dt,0,.19f);
}
struct FAction
{
    float Raise,Contact,Sweep,Recoil,Drive;
};
inline FAction Read(const FInput& I,float Trail)
{
    const float Stagger=Ease(I.Stun*5.f);
    const float U=1-Stagger;
    const float Wind=I.Wind;
    const float Live=I.Strike>0?I.Strike/.34f:0.f;
    // The melee call applies damage at release. Reach full extension as
    // the wind ends, hold on travel, then cross the target and recover.
    const bool Blade=I.Type==4;
    const float Plant=Stage(Trail,0,.123f);
    const float Drive=Stage(Trail,.125f,.19f);
    const float Load=Stage(Wind,0,Blade?.53f:.62f);
    const float Snap=Stage(Wind,Blade?.66f:.60f,1.f);
    const float Stretch=Stage(Live,.09f,.85f);
    const float Hit=std::fmax(Snap,std::fmax(Stretch,Plant));
    const float Cut=std::fmax(Stage(1-Live,0,.39f)*Stage(Live,.04f,.61f),
         Stage(Trail,0,.128f)*Stage(.19f-Trail,0,.104f));
    const float Retract=Stage(1-Live,.35f,.72f)*Stage(Live,0,.28f)*(1-Plant);
    return {U*Load*(1-Snap),U*Hit,U*Cut*(1-Drive),U*Retract,U*Drive};
}
inline float Brace(const FInput& I,float Trail)
{
    const float Wind=Stage(I.Wind,0,.53f);
    const float Release=Stage(I.Strike,.004f,.167f);
    return std::fmax(Wind,std::fmax(Release,Stage(Trail,.01f,.135f)))*(1-Ease(I.Stun*5));
}
inline float Evaluate(const FInput& I,float Trail,FJoint (&J)[12],const StudioMotion::FStride* Feet,
                      float Reaction)
{
    // Preserve the shared two-link legs, ankle travel and sole support.
    SightlineMotion::Evaluate(I,J,Feet,Reaction);
    const bool Blade=I.Type==4,Near=I.Tier==0;
    const auto Key=Read(I,Trail);
    const float W=Key.Raise,F=Key.Contact,K=Key.Sweep,H=Key.Recoil,D=Key.Drive;
    const float Stun=Ease(I.Stun*5);
    const float Flinch=Reaction<0?Ease(I.Flash/.13f):Ease(Reaction);
    const float Shock=Flinch*(1-.87f*Clamp(W+F,0,1))*(1-Stun);
    const float Side=I.Alternation;
    const float Active=Clamp(W+F+.58f*H+.3f*K,0,1);
    const float Weight=Near?Brace(I,Trail):0.f;
    const float Sway=std::sin(I.Phase)*I.Stride*(1-Active)*(1-Stun);
    const float Breath=std::sin(I.Clock*3.78f+.37f*I.Phase)*(1-Active);
    const float Roll=I.Strafe*3.f+Side*(3.2f*W-3.f*F+6.f*Shock)+Sway*2;
    float Lean=-4.f*I.Stride*(1-Active)+5.f*W-(Blade?9.f:8.f)*F-3.f*D+6.f*Shock-8.f*Stun;
    const float Twist=Side*((Blade?12.f:16.f)*W-(Blade?7.f:14.f)*F-6.f*K+5.f*H+5.f*Shock);
    J[4].X=Near?2.5f*F-2.2f*Shock:0;
    J[4].Pitch=Near?Lean:Clamp(Lean,-2.35f,3.5f);
    J[4].Roll=Near?Roll:Roll*.39f;
    J[4].Yaw=4.f*Sway+Twist;
    if(Near)
    {
        const FJoint Neck=At(J[4],1,0,67);
        J[5]={Clamp(Neck.X*.6f,-3,2.4f),Clamp(Neck.Y,-2.4f,2.4f),Clamp(Neck.Z,65.77f,69),
              Clamp(I.Aim*.76f-3*D-6*Shock-8*Stun,-8,10),-1.4f*Sway+Side*(3*W+5*Shock),.28f*Roll+6*Stun};
    }
    for(int N=0;N<2;++N)
    {
        const float S=N?1.f:-1.f;
        const bool Lead=S==Side;
        // Step onto the off-hand foot and pivot the rear heel under load.
        // Feet are solved against the same ground curve as travel, so a
        // retier or a higher-rate clip never accumulates any root motion.
        if(Weight>0)
        {
            auto& Foot=J[8+N];
            const float Rock=Weight*(1-Weight)*4;
            Foot.X=Mix(Foot.X,Lead?-14.f:18.f,Weight);
            Foot.Y=Mix(Foot.Y,S*(Blade?24.f:22.f),Weight);
            Foot.Yaw=Mix(Foot.Yaw,S*(Lead?18.f:5.f),Weight);
            Foot.Pitch=Mix(Foot.Pitch,0,Weight);
            Foot.Z=Mix(Foot.Z,-75.f,Weight)+Rock*(Lead?3.f:5.f);
            RailSoles::Close(J[N],J[6+N],Foot);
        }
        const auto Axis=At(J[4],0,S*(Blade?39.f:36.f),53);
        // The lead shoulder chambers behind the ribs. The other arm
        // protects the edge of the mask without crossing the critical eye.
        const float Walk=S*(Blade?27:24)*Sway;
        const float ArmHome=(Blade?-18.f:-10.f)-Walk+Breath*1.27f;
        const float GripHome=(Blade?44.f:34.f)-Walk*.64f+Breath*.88f;
        float Arm=Mix(ArmHome,Lead?-42.f:28.f,W);
        float Grip=Mix(GripHome,Blade?(Lead?133.f:113.f):(Lead?81.f:127.f),W);
        Arm+=((Lead?(Blade?69.f:75.f):-29.f)-ArmHome)*F;
        Grip+=((Lead?(Blade?79.f:88.f):(Blade?49.f:60.f))-GripHome)*F;
        Arm+=Lead?(-19.f*K-13.f*H):(21.f*K+12.f*H);
        Grip+=Lead?((Blade?-23.f:-16.f)*K+13.f*H):(18.f*K-9.f*H);
        Arm+=Shock*(Lead?-12.f:18.f);
        Grip+=Shock*(Lead?22.f:-16.f);
        const float Reach=Lead?F:0;
        const float ArmYaw=S*(10.f+6.f*W-(Blade?23.f:24.f)*Reach-5.f*K+5.f*Shock);
        const float GripYaw=S*((Blade?20.f:11.f)+(Blade?14.f:8.f)*W-
                 (Blade?34.f:25.f)*Reach-(Lead?(Blade?12.f:3.f):0.f)*K);
        const float Splay=(Blade?11.f:7.f)+13*W+4*Shock+(Lead?0.f:6.f*F);
        Arm=Mix(Arm,-22,Stun);
        Grip=Mix(Grip,Blade?27.f:12.f,Stun);
        const float Rest=Blade?55.f:31.f;
        const float Pose=Near?Arm:Mix(Arm,Grip-Rest,.69f);
        J[2+N]={Axis.X,Axis.Y,Axis.Z,Pose,Near?ArmYaw:Mix(ArmYaw,GripYaw,.58f),-S*Splay};
        if(Near)
        {
            const auto Elbow=At(J[2+N],0,0,-29);
            J[10+N]={Elbow.X,Elbow.Y,Elbow.Z,Grip,GripYaw,
                S*(-5.f+5.f*Reach+3.f*K),1.f+(Blade?.037f:.094f)*Reach};
        }
    }
    return (3.28f+3.28f*W+2.53f*F+1.4f*Shock)*(1-.72f*Stun);
}
}
